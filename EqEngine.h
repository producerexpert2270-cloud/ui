#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "BandModel.h"

//==============================================================================
// Rdeq - motor de audio (independente do JUCE)
// Le o BandModel e aplica todas as bandas existentes e ativas ao audio.
//==============================================================================
namespace eq
{
    // Rampa suave entre dois valores (evita estalos ao mexer nos botoes)
    struct Ramp
    {
        double current = 0.0, target = 0.0, step = 0.0;
        int remaining = 0, length = 1;
        bool multiplicative = false;

        void configure (int lengthInSamples) { length = std::max (1, lengthInSamples); }

        void setCurrentAndTarget (double v) { current = target = v; remaining = 0; }

        void setTarget (double v)
        {
            if (v == target)
                return;

            target = v;
            remaining = length;
            step = multiplicative ? std::pow (target / current, 1.0 / (double) length)
                                  : (target - current) / (double) length;
        }

        bool isSmoothing() const { return remaining > 0; }

        // Avanca n amostras e devolve o valor
        double skip (int n)
        {
            if (remaining <= 0)
                return target;

            if (n >= remaining)
            {
                current = target;
                remaining = 0;
                return current;
            }

            current = multiplicative ? current * std::pow (step, (double) n) : current + step * (double) n;
            remaining -= n;
            return current;
        }

        // Avanca 1 amostra
        float next()
        {
            if (remaining > 0)
            {
                current = multiplicative ? current * step : current + step;

                if (--remaining == 0)
                    current = target;
            }

            return (float) current;
        }
    };

    class EqEngine
    {
    public:
        explicit EqEngine (BandModel& m)
            : model (m), dsp ((size_t) m.getCapacity())
        {
        }

        void prepare (double sr, float outputGainDb)
        {
            sampleRate = sr;

            for (auto& d : dsp)
            {
                d.freq.multiplicative = true;
                d.q.multiplicative = true;
                d.freq.configure ((int) (sr * 0.03));
                d.q.configure ((int) (sr * 0.03));
                d.gain.configure ((int) (sr * 0.03));
                d.amount.configure ((int) (sr * 0.01));
                d.alive = false;
                d.coeffsValid = false;
                d.resetStates();
            }

            outRamp.configure ((int) (sr * 0.02));
            outRamp.setCurrentAndTarget (std::pow (10.0, outputGainDb / 20.0));
        }

        void setOutputGainDb (float db) { outRamp.setTarget (std::pow (10.0, db / 20.0)); }

        // Processa o audio no proprio buffer. right pode ser nullptr (mono).
        void process (float* left, float* right, int numSamples)
        {
            float* data[2] = { left, right };
            const int numChannels = right != nullptr ? 2 : 1;
            const int cap = model.getCapacity();

            for (int start = 0; start < numSamples; start += subBlockSize)
            {
                const int n = std::min (subBlockSize, numSamples - start);

                for (int s = 0; s < cap; ++s)
                    processSlot (s, data, numChannels, start, n);

                for (int i = 0; i < n; ++i)
                {
                    const float g = outRamp.next();
                    for (int ch = 0; ch < numChannels; ++ch)
                        data[ch][start + i] *= g;
                }
            }
        }

        static constexpr int subBlockSize = 32; // os filtros sao atualizados a cada 32 amostras

    private:
        struct SlotDsp
        {
            Ramp freq, gain, q, amount;
            Coeffs c[2];
            BiquadState st[2][2]; // [filtro][canal]
            int type = -1;
            int stages = 1;
            bool alive = false;       // o filtro esta em uso (inclusive durante o fade-out)
            bool coeffsValid = false;

            void resetStates()
            {
                for (auto& a : st)
                    for (auto& b : a)
                        b.reset();
            }
        };

        void processSlot (int s, float* const* data, int numChannels, int start, int n)
        {
            const auto& m = model.slot (s);
            auto& d = dsp[(size_t) s];

            const bool exists = m.exists.load();
            const bool on = exists && m.enabled.load();

            if (exists)
            {
                const double f = (double) m.freq.load();
                const double g = (double) m.gain.load();
                const double q = (double) m.q.load();
                const int type = m.type.load();

                if (! d.alive)
                {
                    if (! on)
                        return; // banda desligada: nao gasta nada

                    d.alive = true;
                    d.freq.setCurrentAndTarget (f);
                    d.gain.setCurrentAndTarget (g);
                    d.q.setCurrentAndTarget (q);
                    d.amount.setCurrentAndTarget (0.0); // entra com um fade-in curto
                    d.coeffsValid = false;
                    d.resetStates();
                }

                d.freq.setTarget (f);
                d.gain.setTarget (g);
                d.q.setTarget (q);

                if (type != d.type)
                {
                    d.type = type;
                    d.coeffsValid = false;
                }
            }
            else if (! d.alive)
            {
                return;
            }

            d.amount.setTarget (on ? 1.0 : 0.0);

            const bool moving = d.freq.isSmoothing() || d.gain.isSmoothing() || d.q.isSmoothing();
            const double f = d.freq.skip (n);
            const double g = d.gain.skip (n);
            const double q = d.q.skip (n);

            const bool fading = d.amount.isSmoothing();

            if (! fading && d.amount.target <= 0.0)
            {
                d.alive = false; // terminou de sair: libera o filtro
                d.resetStates();
                return;
            }

            // So recalcula os filtros quando algo mudou
            if (moving || ! d.coeffsValid)
            {
                d.stages = makeBandCoeffs (d.type, sampleRate, f, g, q, d.c);
                d.coeffsValid = true;
            }

            float amounts[subBlockSize];
            if (fading)
                for (int i = 0; i < n; ++i)
                    amounts[i] = d.amount.next();

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* x = data[ch] + start;

                double w[subBlockSize];
                for (int i = 0; i < n; ++i)
                    w[i] = (double) x[i];

                for (int stage = 0; stage < d.stages; ++stage)
                {
                    auto& state = d.st[stage][ch];
                    for (int i = 0; i < n; ++i)
                        w[i] = state.process (d.c[stage], w[i]);
                }

                if (fading)
                    for (int i = 0; i < n; ++i)
                        x[i] += amounts[i] * ((float) w[i] - x[i]);
                else
                    for (int i = 0; i < n; ++i)
                        x[i] = (float) w[i];
            }
        }

        BandModel& model;
        std::vector<SlotDsp> dsp;
        Ramp outRamp;
        double sampleRate = 44100.0;
    };
}
