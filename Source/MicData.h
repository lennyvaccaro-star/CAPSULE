#pragma once
// CAPSULE - base de micros.
// Les courbes sont des approximations construites a partir des reponses en frequence
// publiees par les fabricants et de mesures publiques : ecart par rapport a une reponse plate,
// mesuree en champ lointain (~1 m), dans l'axe, en cardioide (ou figure en 8 pour les rubans).

#include <cstdint>

namespace capsule
{
enum class BandType { LowShelf, HighShelf, Peak };

struct Band { BandType type; float freq, gainDb, q; };

enum Family { Tube = 0, Studio, Dynamic, Ribbon, NumFamilies };
enum Pattern { Cardioid = 0, Omni, Figure8, NumPatterns };
enum : uint8_t { PC = 1, PO = 2, PF = 4, PALL = 7 };

constexpr int kMaxBands = 6;

struct MicModel
{
    const char* id;
    const char* name;
    int family;
    int numBands;
    Band bands[kMaxBands];
    uint8_t patterns;      // directivites disponibles
    float gradientScale;   // 1 = gradient de pression classique, <1 = effet de proximite reduit (Variable-D)
    uint32_t colour;       // pastel ARGB
};

#define LS(f,g) Band { BandType::LowShelf, f, g, 0.707f }
#define HS(f,g) Band { BandType::HighShelf, f, g, 0.707f }
#define PK(f,g,q) Band { BandType::Peak, f, g, q }

// Couleurs pastel (reutilisees en boucle)
constexpr uint32_t kPastels[10] = { 0xFFF7B8C8, 0xFFB8EBD0, 0xFFCDBEF2, 0xFFFFCFA8, 0xFFB5DDF7,
                                    0xFFF9EFA0, 0xFFFFB3A7, 0xFFCFE3B5, 0xFFE9C2EC, 0xFFC3E7EC };

// ---------------- micros cibles (33) ----------------
inline const MicModel kTargets[] = {
 { "c800g",  "Sony C800G",               Tube, 4, { PK(3000,1.0f,1.0f), HS(7000,3.5f), PK(12000,1.5f,1.2f), LS(120,-1.0f) }, PC|PF, 1, kPastels[0] },
 { "c12",    "AKG C12",                  Tube, 4, { PK(11000,4,0.9f), PK(3500,1,1.2f), LS(150,1), HS(16000,-1) }, PALL, 1, kPastels[1] },
 { "u47",    "Neumann U47",              Tube, 4, { LS(130,2), PK(6000,2.5f,1.2f), HS(12000,-4), PK(800,0.8f,0.8f) }, PC|PO, 1, kPastels[2] },
 { "tu47",   "Telefunken U47 (vintage)", Tube, 4, { LS(120,2.5f), PK(5500,2,1.1f), HS(11000,-5), PK(500,1,0.8f) }, PC|PO, 1, kPastels[3] },
 { "u67",    "Neumann U67",              Tube, 4, { PK(9000,2.5f,0.9f), PK(2500,1,1), LS(100,1), HS(15000,-1.5f) }, PALL, 1, kPastels[4] },
 { "m49",    "Neumann M49",              Tube, 3, { PK(4500,2,0.9f), HS(12000,-3), LS(150,1.5f) }, PALL, 1, kPastels[5] },
 { "m149",   "Neumann M 149 Tube",       Tube, 3, { PK(8000,2,0.8f), HS(14000,1), LS(100,0.5f) }, PALL, 1, kPastels[6] },
 { "ela251", "Telefunken ELA M 251",     Tube, 4, { HS(8000,3), PK(12000,2,1), PK(1500,-1,0.8f), LS(120,1) }, PALL, 1, kPastels[7] },
 { "bock251","Bock 251",                 Tube, 3, { HS(7500,3), PK(4000,1,1), LS(130,1.5f) }, PALL, 1, kPastels[8] },
 { "vm1",    "Brauner VM1",              Tube, 3, { HS(9000,4), PK(2500,-1,1), LS(100,2) }, PC, 1, kPastels[9] },
 { "c37a",   "Sony C-37A",               Tube, 3, { PK(10000,2,0.7f), LS(200,1.5f), PK(3000,0.8f,1) }, PC|PO, 1, kPastels[0] },
 { "manley", "Manley Reference Cardioid",Tube, 3, { PK(10000,4,0.8f), PK(3000,2,1), LS(150,-1) }, PC, 1, kPastels[1] },
 { "u87ai",  "Neumann U87 Ai",           Studio, 4, { PK(9000,2.5f,0.9f), PK(4500,1,1.2f), LS(80,-0.5f), HS(16000,-1) }, PALL, 1, kPastels[2] },
 { "u87i",   "Neumann U87 i (vintage)",  Studio, 3, { PK(8500,2,0.9f), LS(120,1), HS(14000,-2) }, PALL, 1, kPastels[3] },
 { "u47fet", "Neumann U47 fet",          Studio, 4, { LS(100,2), PK(4500,2.5f,1), HS(12000,-2.5f), PK(300,1,0.9f) }, PC, 1, kPastels[4] },
 { "tlm103", "Neumann TLM 103",          Studio, 3, { HS(6000,3.5f), PK(10000,1,1.2f), LS(150,-0.5f) }, PC, 1, kPastels[5] },
 { "c414xl", "AKG C414 XLII",            Studio, 3, { PK(8500,4,0.9f), PK(3500,1,1), LS(100,-0.5f) }, PALL, 1, kPastels[6] },
 { "c414eb", "AKG C414 EB (vintage)",    Studio, 3, { PK(9000,1.5f,0.8f), LS(100,0.5f), HS(15000,-1.5f) }, PALL, 1, kPastels[7] },
 { "origin", "Aston Origin",             Studio, 3, { PK(4000,2,0.9f), PK(10000,1.5f,1), LS(150,1) }, PC, 1, kPastels[8] },
 { "spirit", "Aston Spirit",             Studio, 3, { PK(10000,2.5f,0.8f), PK(5000,1,1), LS(150,0.5f) }, PALL, 1, kPastels[9] },
 { "nt1",    "Rode NT1",                 Studio, 3, { PK(5000,1.5f,1), PK(12000,2,1), LS(100,0.5f) }, PC, 1, kPastels[0] },
 { "lct640", "Lewitt LCT 640 TS",        Studio, 2, { PK(10000,3,0.9f), PK(4000,1,1.2f) }, PALL, 1, kPastels[1] },
 { "wa87",   "Warm Audio WA-87",         Studio, 3, { PK(9000,2.5f,0.9f), PK(4500,1.2f,1.2f), LS(100,0.5f) }, PALL, 1, kPastels[2] },
 { "sm7b",   "Shure SM7B",               Dynamic, 4, { LS(150,-1), PK(4500,2,0.9f), HS(9000,-4), PK(1000,0.5f,1) }, PC, 1, kPastels[3] },
 { "sm58",   "Shure SM58",               Dynamic, 4, { LS(250,-4), PK(5000,5,0.9f), HS(10000,-6), PK(150,1,1) }, PC, 1, kPastels[4] },
 { "re20",   "Electro-Voice RE20",       Dynamic, 3, { LS(100,-1), HS(10000,-2), PK(3000,0.5f,1) }, PC, 0.3f, kPastels[5] },
 { "md421",  "Sennheiser MD 421",        Dynamic, 3, { LS(150,-2), PK(4000,4,0.8f), HS(11000,-4) }, PC, 1, kPastels[6] },
 { "stealth","Aston Stealth",            Dynamic, 3, { LS(150,1), PK(3500,1,1), HS(7000,-3) }, PC, 1, kPastels[7] },
 { "element","Aston Element",            Dynamic, 3, { PK(4500,3,0.8f), LS(150,1), HS(11000,-3) }, PC, 1, kPastels[8] },
 { "r121",   "Royer R-121",              Ribbon, 3, { HS(6000,-5), PK(12000,-3,1), LS(120,1.5f) }, PF, 1, kPastels[9] },
 { "c4038",  "Coles 4038",               Ribbon, 3, { HS(5000,-6), LS(100,2), PK(1500,0.5f,1) }, PF, 1, kPastels[0] },
 { "rca44",  "RCA 44",                   Ribbon, 3, { HS(4000,-8), LS(150,3), PK(800,1,0.8f) }, PF, 1, kPastels[1] },
 { "r84",    "AEA R84",                  Ribbon, 3, { HS(5500,-6), LS(120,2.5f), PK(2500,0.5f,1) }, PF, 1, kPastels[2] },
};
constexpr int kNumTargets = (int) (sizeof (kTargets) / sizeof (kTargets[0]));

// ---------------- micros sources (16) ----------------
inline const MicModel kSources[] = {
 { "st1mk2", "Prodipe ST1 MK2",         Studio, 3, { HS(8000,4), PK(3500,2,1.2f), LS(150,-1) }, PC, 1, 0 },
 { "nt1",    "Rode NT1 (5th gen)",      Studio, 3, { PK(5000,1.5f,1), PK(12000,2,1), LS(100,0.5f) }, PC, 1, 0 },
 { "tlm103", "Neumann TLM 103",         Studio, 3, { HS(6000,3.5f), PK(10000,1,1.2f), LS(150,-0.5f) }, PC, 1, 0 },
 { "sm7b",   "Shure SM7B",              Dynamic, 4, { LS(150,-1), PK(4500,2,0.9f), HS(9000,-4), PK(1000,0.5f,1) }, PC, 1, 0 },
 { "origin", "Aston Origin",            Studio, 3, { PK(4000,2,0.9f), PK(10000,1.5f,1), LS(150,1) }, PC, 1, 0 },
 { "spirit", "Aston Spirit",            Studio, 3, { PK(10000,2.5f,0.8f), PK(5000,1,1), LS(150,0.5f) }, PC, 1, 0 },
 { "nt1a",   "Rode NT1-A",              Studio, 2, { PK(12000,4,0.8f), PK(5000,2,1) }, PC, 1, 0 },
 { "at2020", "Audio-Technica AT2020",   Studio, 3, { PK(7000,3,0.9f), PK(10000,-1,1.5f), LS(150,-1) }, PC, 1, 0 },
 { "at4040", "Audio-Technica AT4040",   Studio, 1, { PK(8000,2,0.8f) }, PC, 1, 0 },
 { "c214",   "AKG C214",                Studio, 2, { PK(10000,4,0.9f), PK(3500,1,1) }, PC, 1, 0 },
 { "sm58",   "Shure SM58",              Dynamic, 4, { LS(250,-4), PK(5000,5,0.9f), HS(10000,-6), PK(150,1,1) }, PC, 1, 0 },
 { "c1",     "Behringer C-1",           Studio, 3, { PK(11000,5,0.9f), PK(3500,3,1.2f), LS(150,-1) }, PC, 1, 0 },
 { "x1s",    "sE Electronics X1 S",     Studio, 2, { PK(8000,3,0.9f), PK(4000,1,1) }, PC, 1, 0 },
 { "lct440", "Lewitt LCT 440 Pure",     Studio, 2, { PK(10000,3,0.9f), PK(3500,1.5f,1.2f) }, PC, 1, 0 },
 { "wa87r2", "Warm Audio WA-87 R2",     Studio, 3, { PK(9000,2.5f,0.9f), PK(4500,1.2f,1.2f), LS(100,0.5f) }, PC, 1, 0 },
 { "neutral","Neutral (no removal)",    Studio, 0, {}, PC, 0, 0 },
};
constexpr int kNumSources = (int) (sizeof (kSources) / sizeof (kSources[0]));

#undef LS
#undef HS
#undef PK

inline const char* familyName (int f)
{
    static const char* n[] = { "TUBE", "STUDIO", "DYNAMIC", "RIBBON" };
    return n[f];
}
inline const char* patternName (int p)
{
    static const char* n[] = { "cardioid", "omni", "figure-8" };
    return n[p];
}
inline int effectivePattern (const MicModel& m, int wanted)
{
    if (m.patterns & (1 << wanted)) return wanted;
    for (int p = 0; p < NumPatterns; ++p) if (m.patterns & (1 << p)) return p;
    return Cardioid;
}
} // namespace capsule
