#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#include "EqDsp.h"

//==============================================================================
// Rdeq - modelo de bandas (independente do JUCE)
//
// Guarda todas as bandas do equalizador. A interface escreve aqui e o motor de
// audio le daqui. Todos os campos sao "atomic", entao os dois lados nao precisam
// de travas (locks) e o audio nunca engasga.
//
// A capacidade (quantidade maxima de bandas) e definida na criacao do modelo.
// O padrao e 64; para mudar, altere BandModel::defaultCapacity (ou passe outro
// valor ao construtor).
//==============================================================================
namespace eq
{
    constexpr float minFreq = 20.0f,   maxFreq = 20000.0f;
    constexpr float minGain = -24.0f,  maxGain = 24.0f;
    constexpr float minQ    = 0.1f,    maxQ    = 18.0f;

    // Dados de uma banda (um "slot" do modelo)
    struct BandSlot
    {
        std::atomic<bool>          exists   { false };   // a banda foi criada (e nao excluida)?
        std::atomic<bool>          enabled  { true };    // estado de ativacao (liga/desliga)
        std::atomic<bool>          selected { false };   // estado de selecao
        std::atomic<int>           id       { 0 };       // identificador unico
        std::atomic<int>           type     { Bell };
        std::atomic<float>         freq     { 1000.0f };
        std::atomic<float>         gain     { 0.0f };
        std::atomic<float>         q        { 1.0f };
        std::atomic<std::uint32_t> colour   { 0xff2ee66bu }; // cor identificadora (ARGB)
    };

    // Copia "congelada" de uma banda (para salvar o estado do plug-in)
    struct BandInfo
    {
        int id = 0;
        bool enabled = true;
        bool selected = false;
        int type = Bell;
        float freq = 1000.0f, gain = 0.0f, q = 1.0f;
        std::uint32_t colour = 0xff2ee66bu;
    };

    class BandModel
    {
    public:
        static constexpr int defaultCapacity = 64;

        explicit BandModel (int capacity = defaultCapacity)
            : cap (capacity > 0 ? capacity : 1),
              slots (new BandSlot[(size_t) (capacity > 0 ? capacity : 1)])
        {
        }

        int getCapacity() const { return cap; }
        BandSlot& slot (int i) { return slots[(size_t) i]; }
        const BandSlot& slot (int i) const { return slots[(size_t) i]; }

        int getNumBands() const
        {
            int n = 0;
            for (int i = 0; i < cap; ++i)
                if (slots[(size_t) i].exists.load()) ++n;
            return n;
        }

        // Cor de cada banda, escolhida pelo identificador
        static std::uint32_t paletteColour (int id)
        {
            static const std::uint32_t palette[] =
            {
                0xff2ee66bu, 0xff4cc3ffu, 0xffffc94au, 0xffff6b6bu, 0xffc77dffu, 0xff5eead4u,
                0xffff9f43u, 0xfff368e0u, 0xffa3e635u, 0xff60a5fau, 0xfffacc15u, 0xff94a3b8u
            };
            const int n = (int) (sizeof (palette) / sizeof (palette[0]));
            return palette[((id - 1) % n + n) % n];
        }

        //======================================================================
        // Criar, excluir, selecionar (usados pela interface)
        //======================================================================

        // Cria uma banda no primeiro espaco livre. Retorna o numero do slot, ou -1 se estiver cheio.
        int addBand (int type, float freq, float gain)
        {
            for (int i = 0; i < cap; ++i)
            {
                auto& s = slots[(size_t) i];
                if (s.exists.load())
                    continue;

                type = std::max (0, std::min ((int) numTypes - 1, type));

                const int newId = nextId++;
                s.id.store (newId);
                s.type.store (type);
                s.freq.store (clampFreq (freq));
                s.gain.store (usesGain (type) ? clampGain (gain) : 0.0f);
                s.q.store ((float) defaultQ (type));
                s.enabled.store (true);
                s.colour.store (paletteColour (newId));

                for (int j = 0; j < cap; ++j)
                    slots[(size_t) j].selected.store (false);

                s.selected.store (true);
                s.exists.store (true); // por ultimo: so agora o audio enxerga a banda

                bump();
                return i;
            }

            return -1;
        }

        bool removeBand (int i)
        {
            if (! valid (i) || ! slots[(size_t) i].exists.load())
                return false;

            slots[(size_t) i].selected.store (false);
            slots[(size_t) i].exists.store (false);
            bump();
            return true;
        }

        // slot = -1 limpa a selecao
        void select (int i)
        {
            for (int j = 0; j < cap; ++j)
                slots[(size_t) j].selected.store (j == i && slots[(size_t) j].exists.load());

            bump();
        }

        int getSelectedSlot() const
        {
            for (int i = 0; i < cap; ++i)
                if (slots[(size_t) i].exists.load() && slots[(size_t) i].selected.load())
                    return i;

            return -1;
        }

        int findSlotById (int id) const
        {
            for (int i = 0; i < cap; ++i)
                if (slots[(size_t) i].exists.load() && slots[(size_t) i].id.load() == id)
                    return i;

            return -1;
        }

        //======================================================================
        // Edicao
        //======================================================================
        void setType (int i, int type)
        {
            if (! valid (i)) return;
            slots[(size_t) i].type.store (std::max (0, std::min ((int) numTypes - 1, type)));
            bump();
        }

        void setFreq (int i, float v)    { if (valid (i)) { slots[(size_t) i].freq.store (clampFreq (v)); bump(); } }
        void setGain (int i, float v)    { if (valid (i)) { slots[(size_t) i].gain.store (clampGain (v)); bump(); } }
        void setQ (int i, float v)       { if (valid (i)) { slots[(size_t) i].q.store (clampQ (v)); bump(); } }
        void setEnabled (int i, bool on) { if (valid (i)) { slots[(size_t) i].enabled.store (on); bump(); } }

        static float clampFreq (float v) { return std::max (minFreq, std::min (maxFreq, v)); }
        static float clampGain (float v) { return std::max (minGain, std::min (maxGain, v)); }
        static float clampQ (float v)    { return std::max (minQ, std::min (maxQ, v)); }

        //======================================================================
        // Salvar e restaurar o estado
        //======================================================================
        std::vector<BandInfo> getSnapshot() const
        {
            std::vector<BandInfo> list;

            for (int i = 0; i < cap; ++i)
            {
                const auto& s = slots[(size_t) i];
                if (! s.exists.load())
                    continue;

                BandInfo b;
                b.id = s.id.load();
                b.enabled = s.enabled.load();
                b.selected = s.selected.load();
                b.type = s.type.load();
                b.freq = s.freq.load();
                b.gain = s.gain.load();
                b.q = s.q.load();
                b.colour = s.colour.load();
                list.push_back (b);
            }

            return list;
        }

        void restore (const std::vector<BandInfo>& list, int storedNextId)
        {
            for (int i = 0; i < cap; ++i)
            {
                slots[(size_t) i].selected.store (false);
                slots[(size_t) i].exists.store (false);
            }

            int maxId = 0;
            int i = 0;

            for (const auto& b : list)
            {
                if (i >= cap)
                    break;

                auto& s = slots[(size_t) i++];
                s.id.store (b.id);
                s.type.store (std::max (0, std::min ((int) numTypes - 1, b.type)));
                s.freq.store (clampFreq (b.freq));
                s.gain.store (clampGain (b.gain));
                s.q.store (clampQ (b.q));
                s.enabled.store (b.enabled);
                s.colour.store (b.colour);
                s.selected.store (b.selected);
                s.exists.store (true);

                maxId = std::max (maxId, b.id);
            }

            nextId = std::max (std::max (1, storedNextId), maxId + 1);
            bump();
        }

        int getNextId() const { return nextId; }

        // Aumenta a cada alteracao: a interface compara para saber se precisa redesenhar
        std::uint32_t getVersion() const { return version.load(); }

    private:
        bool valid (int i) const { return i >= 0 && i < cap; }
        void bump() { version.fetch_add (1); }

        int cap;
        std::unique_ptr<BandSlot[]> slots;
        int nextId = 1;
        std::atomic<std::uint32_t> version { 0 };
    };
}
