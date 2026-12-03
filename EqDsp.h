#pragma once

#include <cmath>
#include <complex>

//==============================================================================
// Rdeq - matematica dos filtros (independente do JUCE)
// Filtros "biquad" no formato classico do Audio EQ Cookbook (Robert Bristow-Johnson)
//==============================================================================
namespace eq
{
    enum BandType
    {
        Bell = 0,
        LowShelf,
        HighShelf,
        LowCut,
        HighCut,
        Notch,
        BandPass,
        TiltShelf,
        numTypes
    };

    inline const char* typeName (int type)
    {
        static const char* names[] = { "Bell", "Low Shelf", "High Shelf", "Low Cut",
                                       "High Cut", "Notch", "Band Pass", "Tilt Shelf" };
        return (type >= 0 && type < numTypes) ? names[type] : "?";
    }

    // Quais tipos usam o ganho e o Q
    inline bool usesGain (int type) { return type == Bell || type == LowShelf || type == HighShelf || type == TiltShelf; }
    inline bool usesQ (int type)    { return type != TiltShelf; }

    inline double defaultQ (int type)
    {
        switch (type)
        {
            case Bell:      return 1.0;
            case Notch:     return 4.0;
            case BandPass:  return 1.0;
            default:        return 0.71;
        }
    }

    struct Coeffs
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    };

    // Um unico filtro. (O Tilt Shelf e formado por dois, veja makeBandCoeffs.)
    inline Coeffs makeCoeffs (int type, double sampleRate, double freq, double gainDb, double q)
    {
        const double pi = 3.14159265358979323846;

        freq = std::fmin (std::fmax (freq, 10.0), sampleRate * 0.49);
        q    = std::fmax (q, 0.05);

        const double w0    = 2.0 * pi * freq / sampleRate;
        const double cosw  = std::cos (w0);
        const double sinw  = std::sin (w0);
        const double alpha = sinw / (2.0 * q);
        const double A     = std::pow (10.0, gainDb / 40.0);

        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a0 = 1.0, a1 = 0.0, a2 = 0.0;

        switch (type)
        {
            case Bell:
                b0 = 1.0 + alpha * A;
                b1 = -2.0 * cosw;
                b2 = 1.0 - alpha * A;
                a0 = 1.0 + alpha / A;
                a1 = -2.0 * cosw;
                a2 = 1.0 - alpha / A;
                break;

            case LowShelf:
            {
                const double s = 2.0 * std::sqrt (A) * alpha;
                b0 =        A * ((A + 1.0) - (A - 1.0) * cosw + s);
                b1 =  2.0 * A * ((A - 1.0) - (A + 1.0) * cosw);
                b2 =        A * ((A + 1.0) - (A - 1.0) * cosw - s);
                a0 =             (A + 1.0) + (A - 1.0) * cosw + s;
                a1 =     -2.0 * ((A - 1.0) + (A + 1.0) * cosw);
                a2 =             (A + 1.0) + (A - 1.0) * cosw - s;
                break;
            }

            case HighShelf:
            {
                const double s = 2.0 * std::sqrt (A) * alpha;
                b0 =        A * ((A + 1.0) + (A - 1.0) * cosw + s);
                b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw);
                b2 =        A * ((A + 1.0) + (A - 1.0) * cosw - s);
                a0 =             (A + 1.0) - (A - 1.0) * cosw + s;
                a1 =      2.0 * ((A - 1.0) - (A + 1.0) * cosw);
                a2 =             (A + 1.0) - (A - 1.0) * cosw - s;
                break;
            }

            case LowCut: // passa-altas
                b0 =  (1.0 + cosw) * 0.5;
                b1 = -(1.0 + cosw);
                b2 =  (1.0 + cosw) * 0.5;
                a0 = 1.0 + alpha;
                a1 = -2.0 * cosw;
                a2 = 1.0 - alpha;
                break;

            case HighCut: // passa-baixas
                b0 = (1.0 - cosw) * 0.5;
                b1 =  1.0 - cosw;
                b2 = (1.0 - cosw) * 0.5;
                a0 = 1.0 + alpha;
                a1 = -2.0 * cosw;
                a2 = 1.0 - alpha;
                break;

            case Notch:
                b0 = 1.0;
                b1 = -2.0 * cosw;
                b2 = 1.0;
                a0 = 1.0 + alpha;
                a1 = -2.0 * cosw;
                a2 = 1.0 - alpha;
                break;

            case BandPass: // passa-faixa com pico de 0 dB na frequencia central
                b0 = alpha;
                b1 = 0.0;
                b2 = -alpha;
                a0 = 1.0 + alpha;
                a1 = -2.0 * cosw;
                a2 = 1.0 - alpha;
                break;

            default:
                break;
        }

        Coeffs c;
        c.b0 = b0 / a0;
        c.b1 = b1 / a0;
        c.b2 = b2 / a0;
        c.a1 = a1 / a0;
        c.a2 = a2 / a0;
        return c;
    }

    inline int numStages (int type) { return type == TiltShelf ? 2 : 1; }

    // Calcula os filtros de uma banda. Preenche out[0] (e out[1] no Tilt Shelf).
    // Retorna quantos filtros foram usados.
    // Tilt Shelf: ganho positivo = agudos sobem e graves descem (mais "brilho"), centro em 0 dB.
    inline int makeBandCoeffs (int type, double sampleRate, double freq, double gainDb, double q, Coeffs* out)
    {
        if (type == TiltShelf)
        {
            out[0] = makeCoeffs (LowShelf,  sampleRate, freq, -gainDb * 0.5, 0.5);
            out[1] = makeCoeffs (HighShelf, sampleRate, freq,  gainDb * 0.5, 0.5);
            return 2;
        }

        out[0] = makeCoeffs (type, sampleRate, freq, gainDb, q);
        return 1;
    }

    // Resposta em frequencia (em dB). z1 = e^(-jw) e z2 = e^(-2jw) podem ser pre-calculados
    // para desenhar a curva sem gastar tempo com senos e cossenos.
    inline double magnitudeDb (const Coeffs& c, const std::complex<double>& z1, const std::complex<double>& z2)
    {
        const auto num = c.b0 + c.b1 * z1 + c.b2 * z2;
        const auto den = 1.0 + c.a1 * z1 + c.a2 * z2;
        return 20.0 * std::log10 (std::fmax (std::abs (num / den), 1.0e-9));
    }

    inline double magnitudeDb (const Coeffs& c, double sampleRate, double freq)
    {
        const double pi = 3.14159265358979323846;
        const double w = 2.0 * pi * freq / sampleRate;
        return magnitudeDb (c, std::polar (1.0, -w), std::polar (1.0, -2.0 * w));
    }

    // Estado de um filtro (um por canal) - forma "transposta direta II", em double
    struct BiquadState
    {
        double z1 = 0.0, z2 = 0.0;

        void reset() { z1 = 0.0; z2 = 0.0; }

        inline double process (const Coeffs& c, double x)
        {
            const double y = c.b0 * x + z1;
            z1 = c.b1 * x - c.a1 * y + z2;
            z2 = c.b2 * x - c.a2 * y;
            return y;
        }
    };
}
