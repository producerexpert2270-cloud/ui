#include "EqEngine.h"
#include <chrono>
#include <cstdio>
#include <random>
using namespace eq;

static int fails = 0;
static void check (const char* name, double got, double want, double tol)
{
    const bool ok = std::fabs (got - want) <= tol;
    if (! ok) ++fails;
    std::printf ("%-66s obtido %9.4f  esperado %9.4f  %s\n", name, got, want, ok ? "OK" : "FALHOU");
}
static void checkTrue (const char* name, bool v)
{
    if (! v) ++fails;
    std::printf ("%-66s %s\n", name, v ? "OK" : "FALHOU");
}

static const double SR = 48000.0;

// Toca uma senoide pelo motor e devolve o pico (medido na ultima parte)
static double runSine (EqEngine& e, double freq, double amp, double seconds, double& phase, double measureLastSeconds = 0.25)
{
    const int total = (int) (seconds * SR), block = 512;
    std::vector<float> L (block), R (block);
    double peak = 0.0;
    int done = 0;
    while (done < total)
    {
        const int n = std::min (block, total - done);
        for (int i = 0; i < n; ++i)
        {
            L[i] = R[i] = (float) (amp * std::sin (phase));
            phase += 2.0 * 3.14159265358979 * freq / SR;
        }
        e.process (L.data(), R.data(), n);
        if (done + n > total - (int) (measureLastSeconds * SR))
            for (int i = 0; i < n; ++i) peak = std::max (peak, (double) std::fabs (L[i]));
        done += n;
    }
    return peak;
}

int main()
{
    std::printf ("=== Resposta dos 8 tipos de filtro ===\n");
    Coeffs c[2];
    makeBandCoeffs (BandPass, SR, 1000, 0, 2.0, c);
    check ("Band Pass: 0 dB na frequencia central", magnitudeDb (c[0], SR, 1000), 0.0, 0.01);
    check ("Band Pass Q2: 2 oitavas abaixo ~ -17.5 dB", magnitudeDb (c[0], SR, 250), -17.5, 0.5);
    check ("Band Pass Q2: 2 oitavas acima ~ -17.5 dB", magnitudeDb (c[0], SR, 4000), -17.5, 0.5);
    int ns = makeBandCoeffs (TiltShelf, SR, 1000, 12.0, 1.0, c);
    auto tilt = [&] (double f) { return magnitudeDb (c[0], SR, f) + magnitudeDb (c[1], SR, f); };
    check ("Tilt Shelf: usa 2 filtros", ns, 2, 0);
    check ("Tilt +12: centro (1 kHz) = 0 dB", tilt (1000), 0.0, 0.05);
    check ("Tilt +12: graves (20 Hz) ~ -6 dB", tilt (20), -6.0, 0.5);
    check ("Tilt +12: agudos (16 kHz) ~ +6 dB", tilt (16000), 6.0, 0.8);
    check ("Tilt +12: sobe de forma crescente (200 Hz < 5 kHz)", tilt (200) < tilt (5000) ? 1 : 0, 1, 0);
    makeBandCoeffs (Bell, SR, 1000, 9, 1.0, c);
    check ("Bell +9", magnitudeDb (c[0], SR, 1000), 9.0, 0.01);
    makeBandCoeffs (Notch, SR, 1000, 0, 8.0, c);
    check ("Notch fundo (< -60 dB)", magnitudeDb (c[0], SR, 1000) < -60 ? 1 : 0, 1, 0);
    makeBandCoeffs (LowCut, SR, 100, 0, 0.7071, c);
    check ("Low Cut: -3 dB na frequencia", magnitudeDb (c[0], SR, 100), -3.01, 0.05);
    makeBandCoeffs (HighCut, SR, 8000, 0, 0.7071, c);
    check ("High Cut: -3 dB na frequencia", magnitudeDb (c[0], SR, 8000), -3.01, 0.1);

    std::printf ("\n=== Modelo: criar, selecionar, excluir, limites ===\n");
    {
        BandModel m;
        checkTrue ("Capacidade padrao = 64", m.getCapacity() == 64);
        int s0 = m.addBand (Bell, 1000, 6);
        int s1 = m.addBand (LowCut, 80, 0);
        checkTrue ("Slots 0 e 1 usados", s0 == 0 && s1 == 1);
        checkTrue ("IDs unicos e crescentes", m.slot (0).id.load() == 1 && m.slot (1).id.load() == 2);
        checkTrue ("Banda nova fica selecionada", m.getSelectedSlot() == 1);
        m.select (0);
        checkTrue ("Selecionar muda a selecao", m.getSelectedSlot() == 0 && ! m.slot (1).selected.load());
        m.select (-1);
        checkTrue ("Selecao pode ser limpa", m.getSelectedSlot() == -1);
        checkTrue ("Cores diferentes para bandas diferentes", m.slot (0).colour.load() != m.slot (1).colour.load());
        checkTrue ("Low Cut guarda ganho 0 (nao usa ganho)", m.slot (1).gain.load() == 0.0f);
        m.setFreq (0, 5); m.setGain (0, 99); m.setQ (0, 1000);
        checkTrue ("Valores sao limitados (20 Hz, +24 dB, Q 18)", m.slot (0).freq.load() == 20.0f && m.slot (0).gain.load() == 24.0f && m.slot (0).q.load() == 18.0f);
        checkTrue ("Excluir banda", m.removeBand (0) && m.getNumBands() == 1);
        checkTrue ("Excluir de novo falha", ! m.removeBand (0));
        int s2 = m.addBand (Notch, 500, 0);
        checkTrue ("Slot livre e reaproveitado, com ID novo (nunca repete)", s2 == 0 && m.slot (0).id.load() == 3);
        checkTrue ("findSlotById", m.findSlotById (2) == 1 && m.findSlotById (1) == -1);

        BandModel big;
        int last = 0;
        for (int i = 0; i < 64; ++i) last = big.addBand (Bell, 100.0f + i * 50, 1);
        checkTrue ("64 bandas cabem", last == 63 && big.getNumBands() == 64);
        checkTrue ("A 65a banda e recusada (retorna -1)", big.addBand (Bell, 1000, 0) == -1);
        BandModel small (4);
        for (int i = 0; i < 4; ++i) small.addBand (Bell, 1000, 0);
        checkTrue ("Capacidade configuravel (4): a 5a e recusada", small.addBand (Bell, 1000, 0) == -1 && small.getCapacity() == 4);
        BandModel huge (200);
        for (int i = 0; i < 200; ++i) huge.addBand (Bell, 1000, 0);
        checkTrue ("Capacidade configuravel (200) funciona", huge.getNumBands() == 200);

        // snapshot / restore
        m.setEnabled (1, false); m.setType (1, HighShelf); m.setGain (1, -7.5f);
        auto snap = m.getSnapshot();
        BandModel m2;
        m2.restore (snap, m.getNextId());
        auto snap2 = m2.getSnapshot();
        bool same = snap.size() == snap2.size();
        for (size_t i = 0; same && i < snap.size(); ++i)
            same = snap[i].id == snap2[i].id && snap[i].type == snap2[i].type && snap[i].freq == snap2[i].freq
                && snap[i].gain == snap2[i].gain && snap[i].q == snap2[i].q && snap[i].enabled == snap2[i].enabled
                && snap[i].colour == snap2[i].colour;
        checkTrue ("Salvar e restaurar mantem todas as bandas", same);
        int sNew = m2.addBand (Bell, 1000, 0);
        checkTrue ("Depois de restaurar, novos IDs nao repetem os antigos", m2.slot (sNew).id.load() >= m.getNextId());
    }

    std::printf ("\n=== Gráfico -> DSP: cada alteracao do modelo muda o som ===\n");
    {
        BandModel m;
        EqEngine e (m);
        e.prepare (SR, 0.0f);
        double ph = 0;
        check ("Sem bandas: som passa intacto", runSine (e, 1000, 0.1, 0.3, ph), 0.1, 0.0005);

        int s = m.addBand (Bell, 1000, 12);
        check ("Criar Bell +12 dB em 1 kHz: sai ~4x maior", runSine (e, 1000, 0.1, 0.6, ph), 0.1 * std::pow (10, 12.0 / 20), 0.004);
        m.setGain (s, 6);
        check ("Editar ganho para +6 dB: sai ~2x", runSine (e, 1000, 0.1, 0.6, ph), 0.1 * std::pow (10, 6.0 / 20), 0.003);
        m.setFreq (s, 4000);
        check ("Mover freq para 4 kHz: 1 kHz volta ao normal", runSine (e, 1000, 0.1, 0.6, ph), 0.1, 0.006);
        check ("... e 4 kHz agora recebe +6 dB", runSine (e, 4000, 0.1, 0.4, ph), 0.1 * std::pow (10, 6.0 / 20), 0.004);
        m.setFreq (s, 1000); m.setType (s, Notch);
        check ("Trocar para Notch: 1 kHz some (< 0.005)", runSine (e, 1000, 0.1, 0.8, ph) < 0.005 ? 1 : 0, 1, 0);
        m.setType (s, Bell); m.setGain (s, 12);
        m.setEnabled (s, false);
        check ("Desativar banda: som volta intacto", runSine (e, 1000, 0.1, 0.5, ph), 0.1, 0.0006);
        m.setEnabled (s, true);
        check ("Reativar banda: +12 dB de volta", runSine (e, 1000, 0.1, 0.6, ph), 0.1 * std::pow (10, 12.0 / 20), 0.004);
        m.removeBand (s);
        check ("Excluir banda: som volta intacto", runSine (e, 1000, 0.1, 0.5, ph), 0.1, 0.0006);

        // duas bandas somam
        int a = m.addBand (Bell, 1000, 6);
        int b = m.addBand (Bell, 1000, 6);
        (void) a; (void) b;
        check ("Duas bandas Bell +6 dB no mesmo ponto = +12 dB", runSine (e, 1000, 0.1, 0.6, ph), 0.1 * std::pow (10, 12.0 / 20), 0.004);
        e.setOutputGainDb (-6.0f);
        check ("Ganho de saida -6 dB", runSine (e, 1000, 0.1, 0.6, ph), 0.1 * std::pow (10, 6.0 / 20), 0.003);
    }

    std::printf ("\n=== Sem estalos ao mexer durante a reproducao ===\n");
    {
        BandModel m;
        EqEngine e (m);
        e.prepare (SR, 0.0f);
        int s = m.addBand (Bell, 500, 12);
        double ph = 0;
        runSine (e, 1000, 0.3, 0.3, ph);
        // varre a frequencia de 500 Hz a 2 kHz durante 1 s, mexendo no modelo a cada bloco
        const int block = 512, total = (int) SR;
        std::vector<float> L (block), R (block), out;
        for (int done = 0; done < total; done += block)
        {
            m.setFreq (s, 500.0f * std::pow (4.0f, (float) done / total));
            m.setGain (s, 12.0f - 6.0f * (float) done / total);
            for (int i = 0; i < block; ++i) { L[i] = R[i] = (float) (0.3 * std::sin (ph)); ph += 2 * 3.14159265358979 * 1000 / SR; }
            e.process (L.data(), R.data(), block);
            out.insert (out.end(), L.begin(), L.end());
        }
        double maxJump = 0, peak = 0;
        for (size_t i = 1; i < out.size(); ++i) { maxJump = std::max (maxJump, (double) std::fabs (out[i] - out[i - 1])); peak = std::max (peak, (double) std::fabs (out[i])); }
        const double maxSlope = peak * 2 * 3.14159265358979 * 1000 / SR; // maior variacao normal de uma senoide desse tamanho
        check ("Maior salto entre amostras <= 1.3x o normal (sem estalo)", maxJump / maxSlope < 1.3 ? 1 : 0, 1, 0);
        std::printf ("    (salto maximo %.4f; normal para uma senoide desse tamanho: %.4f)\n", maxJump, maxSlope);
    }

    std::printf ("\n=== Estabilidade com 64 bandas aleatorias ===\n");
    {
        std::mt19937 rng (7);
        BandModel m;
        EqEngine e (m);
        e.prepare (SR, 0.0f);
        for (int i = 0; i < 64; ++i)
        {
            const int type = (int) (rng() % numTypes);
            const float f = 20.0f * std::pow (1000.0f, (rng() % 1000) / 1000.0f);
            const float g = ((int) (rng() % 4801) - 2400) / 100.0f;
            int s = m.addBand (type, f, g);
            m.setQ (s, 0.1f * std::pow (180.0f, (rng() % 1000) / 1000.0f));
        }
        std::uniform_real_distribution<float> dist (-0.5f, 0.5f);
        std::vector<float> L (512), R (512);
        double mx = 0; bool finite = true;
        for (int blk = 0; blk < 800; ++blk)
        {
            for (auto& x : L) x = dist (rng);
            R = L;
            e.process (L.data(), R.data(), 512);
            for (float x : L) { if (! std::isfinite (x)) finite = false; mx = std::max (mx, (double) std::fabs (x)); }
        }
        checkTrue ("Todas as amostras sao numeros validos", finite);
        std::printf ("    (pico de saida: %.1f - com todas as bandas em ganhos extremos somados isso e esperado)\n", mx);
    }

    std::printf ("\n=== CPU: 64 bandas, estereo, 48 kHz, blocos de 512 (20 s de audio) ===\n");
    {
        std::mt19937 rng (3);
        for (int mode = 0; mode < 3; ++mode)
        {
            BandModel m;
            EqEngine e (m);
            e.prepare (SR, 0.0f);
            const int nb = mode == 0 ? 8 : 64;
            for (int i = 0; i < nb; ++i)
                m.addBand ((int) (i % 6), 100.0f * std::pow (1.08f, (float) i * 1.0f), 1.0f);
            std::uniform_real_distribution<float> dist (-0.3f, 0.3f);
            std::vector<float> L (512), R (512), src (512);
            for (auto& x : src) x = dist (rng);
            const int blocks = (int) (20 * SR / 512);
            auto t0 = std::chrono::high_resolution_clock::now();
            for (int b = 0; b < blocks; ++b)
            {
                L = src; R = src;
                if (mode == 2)  // mexendo em todas as bandas o tempo todo (pior caso)
                    for (int i = 0; i < nb; ++i) m.setFreq (i, 100.0f * std::pow (1.08f, (float) i) * (1.0f + 0.2f * std::sin (b * 0.05f)));
                e.process (L.data(), R.data(), 512);
            }
            auto t1 = std::chrono::high_resolution_clock::now();
            const double ms = std::chrono::duration<double, std::milli> (t1 - t0).count();
            std::printf ("%-44s %7.1f ms para 20000 ms de audio = %.2f%% de 1 nucleo\n",
                         mode == 0 ? "8 bandas, parado" : (mode == 1 ? "64 bandas, parado" : "64 bandas, todas se movendo (pior caso)"), ms, 100.0 * ms / 20000.0);
        }
    }

    std::printf ("\n%s\n", fails == 0 ? "TODOS OS TESTES PASSARAM" : "HA FALHAS");
    return fails;
}
