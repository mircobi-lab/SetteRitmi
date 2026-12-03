// Prova del motore: scrive un WAV per macchina (tutti i pad in fila) e un pattern a tempo.
// Uso: sette_render <cartella>
#include "Drums.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
using namespace sette;

static void wav (const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    const int n = (int) L.size(), bytes = n * 4;
    auto w32 = [&] (int v) { std::fwrite (&v, 4, 1, f); };
    auto w16 = [&] (short v) { std::fwrite (&v, 2, 1, f); };
    std::fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); std::fwrite ("WAVEfmt ", 1, 8, f);
    w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 4); w16 (4); w16 (16);
    std::fwrite ("data", 1, 4, f); w32 (bytes);
    for (int i = 0; i < n; ++i)
    {
        w16 ((short) std::lround (std::fmax (-1, std::fmin (1, L[(size_t) i])) * 32767));
        w16 ((short) std::lround (std::fmax (-1, std::fmin (1, R[(size_t) i])) * 32767));
    }
    std::fclose (f);
}

int main (int argc, char** argv)
{
    const std::string dir = argc > 1 ? argv[1] : ".";
    const int sr = 48000;
    for (int mi = 0; mi < numMachines; ++mi)
    {
        const auto& m = machines()[(size_t) mi];
        Engine e; e.prepare (sr);
        GlobalParams g; g.machine = mi; std::array<PadParams, numPads> pp {};
        e.setParams (g, pp);
        std::vector<float> L, R;
        std::printf ("%s %s\n", m.id.c_str(), m.kind.c_str());
        for (int p = 0; p < numPads; ++p)
        {
            if (! m.has (p)) continue;
            const int n = sr * 7 / 10;
            std::vector<float> l ((size_t) n), r ((size_t) n);
            Event ev { 0, p, 1.f, false };
            float pk = 0, sum = 0;
            for (int b = 0; b < n; b += 256)
            {
                const int c = std::min (256, n - b);
                e.process (l.data() + b, r.data() + b, c, {}, &ev, b == 0 ? 1 : 0);
            }
            for (int i = 0; i < n; ++i) { pk = std::fmax (pk, std::fabs (l[(size_t) i])); sum += l[(size_t) i] * l[(size_t) i]; }
            std::printf ("  %2d %-4s %-20s picco %6.1f dB  rms %6.1f dB  norm %.2f\n", p + 1, m.pads[(size_t) p].code.c_str(), m.pads[(size_t) p].name.c_str(),
                         20 * std::log10 (pk + 1e-9f), 10 * std::log10 (sum / n + 1e-12f), m.pads[(size_t) p].norm);
            L.insert (L.end(), l.begin(), l.end()); R.insert (R.end(), r.begin(), r.end());
        }
        wav (dir + "/kit-" + m.id + ".wav", L, R, sr);
        // un pattern a 120 BPM per due battute
        Engine q; q.prepare (sr);
        g.run = true; g.pattern = mi == 4 ? 7 : 0; g.tempo = 120;
        q.setParams (g, pp);
        const int n = sr * 4;
        std::vector<float> l ((size_t) n), r ((size_t) n);
        for (int b = 0; b < n; b += 512) q.process (l.data() + b, r.data() + b, std::min (512, n - b), {}, nullptr, 0);
        float pk = 0; for (float x : l) pk = std::fmax (pk, std::fabs (x));
        std::printf ("  pattern: picco %.1f dB\n", 20 * std::log10 (pk + 1e-9f));
        wav (dir + "/pattern-" + m.id + ".wav", l, r, sr);
    }
}
