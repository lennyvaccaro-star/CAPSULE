// Tests hors-ligne du moteur CAPSULE
#include "CapsuleDSP.h"
#include <cstdio>
#include <random>
#include <chrono>
using namespace capsule;

static int find (const MicModel* list, int n, const char* id) { for (int i = 0; i < n; ++i) if (std::string (list[i].id) == id) return i; return -1; }

int main()
{
    const double fs = 48000; int fails = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s %s\n", ok ? "[OK]  " : "[FAIL]", what); if (! ok) ++fails; };

    // 1) Null test : meme micro en source et en cible -> le signal doit ressortir intact (et sans retard)
    {
        Settings s; s.source = find (kSources, kNumSources, "tlm103"); s.target = find (kTargets, kNumTargets, "tlm103");
        Engine e; e.prepare (fs, 1); e.setSettings (s);
        std::mt19937 rng (1); std::normal_distribution<float> nd (0, 0.1f);
        std::vector<float> in (48000), buf; for (auto& v : in) v = nd (rng); buf = in;
        float* p = buf.data(); e.process (&p, 1, (int) buf.size());
        double err = 0, ref = 0; for (size_t i = 0; i < in.size(); ++i) { err += std::pow (buf[i] - in[i], 2); ref += in[i] * in[i]; }
        const double db = 10 * std::log10 (err / ref);
        std::printf ("        erreur null test : %.1f dB\n", db);
        check (db < -100, "meme micro source/cible = signal identique, zero echantillon de retard");
    }
    // 2) Latence : reponse impulsionnelle du pire cas (micros tres colores + proximite 2 cm + coupe-bas)
    {
        Settings s; s.source = find (kSources, kNumSources, "c1"); s.target = find (kTargets, kNumTargets, "rca44");
        s.pro = true; s.yourCm = 30; s.micCm = 2; s.lowcutHz = 120;
        Engine e; e.prepare (fs, 1); e.setSettings (s);
        std::vector<float> buf (4096, 0.f); buf[0] = 1;
        float* p = buf.data(); e.process (&p, 1, 4096);
        int peak = 0; for (int i = 0; i < 4096; ++i) if (std::abs (buf[i]) > std::abs (buf[peak])) peak = i;
        std::printf ("        pic de la reponse impulsionnelle a l'echantillon %d, sortie a t=0 : %.3f\n", peak, buf[0]);
        check (peak <= 1 && std::abs (buf[0]) > 0.05, "aucune latence (pic en t=0, latence declaree = 0)");
    }
    // 3) Stabilite sur tous les reglages
    {
        std::mt19937 rng (7); std::normal_distribution<float> nd (0, 0.3f); bool ok = true; double worst = 0;
        for (int t = 0; t < kNumTargets; ++t) for (int src = 0; src < kNumSources; ++src) for (int pre = 0; pre < NumPreamps; ++pre)
        {
            if ((src + pre) % 3) continue; // echantillonnage des combinaisons
            Settings s; s.source = src; s.target = t; s.preamp = pre; s.drive = 10; s.pattern = t % 3; s.pro = true; s.yourCm = 50; s.micCm = 1;
            Engine e; e.prepare (44100, 2); e.setSettings (s);
            std::vector<float> l (8192), r (8192); for (auto& v : l) v = nd (rng); for (auto& v : r) v = nd (rng);
            float* ch[2] = { l.data(), r.data() }; e.process (ch, 2, 8192);
            for (float v : l) { if (! std::isfinite (v)) ok = false; worst = std::max (worst, (double) std::abs (v)); }
        }
        std::printf ("        crete max observee : %.2f\n", worst);
        check (ok && worst < 20, "stable et fini pour tous les micros / preamplis / drive max / 1 cm");
    }
    // 4) Normalisation : niveau proche quel que soit le micro
    {
        double mn = 1e9, mx = -1e9;
        for (int t = 0; t < kNumTargets; ++t)
        {
            Settings s; s.source = 0; s.target = t;
            Engine e; e.prepare (fs, 1); e.setSettings (s);
            std::mt19937 rng (3); std::normal_distribution<float> nd (0, 0.1f);
            std::vector<float> b (48000); for (auto& v : b) v = nd (rng);
            // bruit "voix" : passe-bande grossier 150 Hz - 5 kHz
            Biquad hp; hp.c = makeHighPass (150, .7, fs); Biquad lp; lp.c = makeBand (BandType::HighShelf, 5000, -20, .7, fs);
            for (auto& v : b) v = (float) lp.process (hp.process (v));
            double pin = 0; for (float v : b) pin += v * v;
            float* p = b.data(); e.process (&p, 1, 48000);
            double pout = 0; for (int i = 4800; i < 48000; ++i) pout += b[i] * b[i];
            const double db = 10 * std::log10 (pout / (pin * 0.9));
            mn = std::min (mn, db); mx = std::max (mx, db); std::printf ("          %-26s %+.1f dB\n", kTargets[t].name, db);
        }
        std::printf ("        ecart de volume entre micros : %.1f a %.1f dB\n", mn, mx);
        check (mx - mn < 3.0, "changer de micro ne fait pas sauter le volume (< 3 dB d'ecart)");
    }
    // 5) A/B a volume egal
    {
        Settings s; s.source = 0; s.target = find (kTargets, kNumTargets, "rca44"); s.outDb = 0; s.preamp = PreTube; s.drive = 6;
        Engine e; e.prepare (fs, 1);
        std::mt19937 rng (5); std::normal_distribution<float> nd (0, 0.1f);
        std::vector<float> b (fs * 4); for (auto& v : b) v = nd (rng);
        auto in = b; Biquad hp; hp.c = makeHighPass (80, .7071, fs); Biquad sh; sh.c = makeBand (BandType::HighShelf, 1500, 4, .7071, fs);
        // 2 s en A, 2 s en B
        e.setSettings (s); float* p = b.data(); e.process (&p, 1, (int) fs * 2);
        s.b = true; e.setSettings (s); p = b.data() + (int) fs * 2; e.process (&p, 1, (int) fs * 2);
        auto loud = [&] (int a, int z) { Biquad h = hp, k = sh; h.reset(); k.reset(); double acc = 0; for (int i = a; i < z; ++i) { double v = k.process (h.process (b[i])); acc += v * v; } return 10 * std::log10 (acc / (z - a)); };
        const double la = loud ((int) (fs * 1), (int) (fs * 2)), lb = loud ((int) (fs * 3), (int) (fs * 4));
        std::printf ("        A = %.2f dB, B = %.2f dB\n", la, lb);
        check (std::abs (la - lb) < 0.5, "A/B a volume egal (< 0.5 dB)");
    }
    // 6) Performances
    {
        Settings s; s.source = 0; s.target = 0; s.preamp = PreBrit; s.drive = 5; s.lowcutHz = 80;
        Engine e; e.prepare (fs, 2); e.setSettings (s);
        std::vector<float> l (512, 0.1f), r (512, 0.1f); float* ch[2] = { l.data(), r.data() };
        auto t0 = std::chrono::steady_clock::now();
        const int blocks = (int) (fs * 10 / 512);
        for (int k = 0; k < blocks; ++k) { s.micCm = 5 + (k % 50); e.setSettings (s); e.process (ch, 2, 512); }
        const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("        10 s de stereo traitees en %.3f s (%.2f %% d'un coeur)\n", sec, sec / 10 * 100);
        check (sec < 1.0, "charge CPU faible");
    }
    // 7) Inversion exacte des filtres (retrait du micro source)
    {
        double worst = 0;
        for (auto t : { BandType::LowShelf, BandType::HighShelf, BandType::Peak })
            for (double f : { 100.0, 3000.0, 12000.0 })
            {
                Coeffs a = makeBand (t, f, 5, 0.8, fs), b = makeBand (t, f, -5, 0.8, fs);
                for (double x : { 50.0, 500.0, 5000.0, 15000.0 }) worst = std::max (worst, std::abs (std::abs (a.response (x, fs) * b.response (x, fs)) - 1));
            }
        check (worst < 1e-9, "les filtres de retrait annulent exactement ceux du micro");
    }
    std::printf ("\n%d echec(s)\n", fails);
    return fails;
}
