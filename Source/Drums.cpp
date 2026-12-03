#include "Drums.h"
#include <algorithm>
#include <cmath>
#include <mutex>

namespace sette
{
namespace
{
constexpr float twoPi = 6.283185307179586f;

// insiemi di frequenze per gli oscillatori "metallici"
const float set808[6]  { 205.3f, 304.4f, 369.6f, 522.7f, 540.f, 800.f };
const float set606[6]  { 245.f, 306.f, 365.f, 415.f, 437.f, 619.f };
// piatti acustici: dodici parziali inarmoniche fitte, come un bronzo vero
const float setAc[12]  { 1183.f, 1297.f, 1471.f, 1589.f, 1766.f, 1951.f, 2113.f, 2347.f, 2531.f, 2797.f, 3061.f, 3349.f };

Recipe R (const char* code, const char* name, int gm, float mix)
{
    Recipe r; r.code = code; r.name = name; r.gm = gm; r.mix = mix; return r;
}
Recipe fixedPitch (Recipe r) { r.tuned = false; return r; }
void body (Recipe& r, float lvl, float hz, float ratio, float pitchT, float decay, float shape = 0)
{
    r.body = lvl; r.bodyHz = hz; r.bodyRatio = ratio; r.bodyPitchT = pitchT; r.bodyDecay = decay; r.bodyShape = shape;
}
void mode (Recipe& r, float hz, float amp, float dec)
{
    if (r.modes >= 8) return;
    r.mHz[r.modes] = hz; r.mAmp[r.modes] = amp; r.mDec[r.modes] = dec; ++r.modes;
}
// pelle: modi di una membrana circolare (rapporti 1, 1.59, 2.14, 2.30, 2.65)
void membrane (Recipe& r, float hz, float amp, float dec, float bright)
{
    const float ratio[5] { 1.f, 1.593f, 2.136f, 2.296f, 2.653f };
    const float a[5] { 1.f, .55f, .35f, .25f, .18f };
    for (int i = 0; i < 5; ++i) mode (r, hz * ratio[i], amp * a[i] * (i == 0 ? 1.f : bright), dec * (i == 0 ? 1.f : .55f / (1.f + .25f * (float) i)));
}
// campana: parziali inarmoniche
void bell (Recipe& r, float hz, float amp, float dec)
{
    const float ratio[5] { 1.f, 2.41f, 3.73f, 5.06f, 6.64f };
    const float a[5] { 1.f, .6f, .4f, .25f, .15f };
    for (int i = 0; i < 5; ++i) mode (r, hz * ratio[i], amp * a[i], dec / (1.f + .45f * (float) i));
}
void metal (Recipe& r, float lvl, const float* hz, int n, float bp, float q, float hp, float decay, float attack = 0, float scale = 1)
{
    r.metal = lvl; r.metalN = n; for (int i = 0; i < n; ++i) r.metalHz[i] = hz[i] * scale;
    r.metalBP = bp; r.metalQ = q; r.metalHP = hp; r.metalDecay = decay; r.metalAttack = attack;
}
void band2 (Recipe& r, float lvl, float bp, float q) { r.metal2 = lvl; r.metalBP2 = bp; r.metalQ2 = q; }
void tail (Recipe& r, float amount, float decay) { r.metalTail = amount; r.metalTailDecay = decay; }
void noise (Recipe& r, float lvl, int modeType, float hz, float q, float decay, float attack = 0)
{
    r.noise = lvl; r.noiseMode = modeType; r.noiseHz = hz; r.noiseQ = q; r.noiseDecay = decay; r.noiseAttack = attack;
}
void noise2 (Recipe& r, float lvl, int modeType, float hz, float q, float decay)
{
    r.noise2 = lvl; r.noise2Mode = modeType; r.noise2Hz = hz; r.noise2Q = q; r.noise2Decay = decay;
}
void clap (Recipe& r, int bursts, float gap, float burstDecay, float tl, float tailDecay)
{
    r.bursts = bursts; r.burstGap = gap; r.burstDecay = burstDecay; r.tail = tl; r.tailDecay = tailDecay;
}
void click (Recipe& r, float lvl, float hz) { r.click = lvl; r.clickHz = hz; }

// ---- batteria acustica per le macchine a campioni ----
Recipe pcmKick (const char* code, float hz, float decay, float punch, int gm)
{
    auto r = R (code, "CASSA", gm, 1.f);
    body (r, 1.f, hz, 1.9f, .022f, decay * .38f, .15f);              // la pelle colpita scende di intonazione
    mode (r, hz * 1.593f, .18f, decay * .2f);                // primi modi della membrana
    mode (r, hz * 2.136f, .1f, decay * .14f);
    r.mRatio = 1.4f; r.mPitchT = .02f;
    click (r, punch, 3200);                                   // il battente
    noise2 (r, .45f, 0, 1800, .8f, .012f);                    // il tonfo del battente sulla pelle
    noise (r, .06f, 0, 300, .7f, .05f);                       // aria nella cassa
    r.drive = .15f;
    return r;
}
Recipe pcmSnare (const char* code, float hz, float snap, float decay, int gm)
{
    auto r = R (code, "RULLANTE", gm, .85f);
    membrane (r, hz, .75f, .13f, .8f);
    r.mRatio = 1.15f; r.mPitchT = .01f;
    noise (r, snap, 1, 5200, .45f, decay);                    // cordiera
    noise2 (r, .55f, 1, 1600, .6f, .035f);                    // schiocco della pelle
    click (r, .3f, 4200);
    return r;
}
Recipe pcmTom (const char* code, const char* name, float hz, float decay, int gm)
{
    auto r = R (code, name, gm, .8f);
    membrane (r, hz, 1.f, decay, .55f);
    r.mRatio = 1.22f; r.mPitchT = .07f;
    noise2 (r, .3f, 1, 1400, .7f, .02f);                      // bacchetta sulla pelle
    noise (r, .06f, 0, 900, .7f, decay * .5f);                // cordiera del rullante che risuona
    click (r, .2f, 2600);
    return r;
}
Recipe pcmRim (float scale = 1)
{
    auto r = R ("RS", "RIM", 37, .55f);
    mode (r, 420 * scale, .5f, .03f); mode (r, 1650 * scale, .6f, .014f); mode (r, 2980 * scale, .35f, .009f); mode (r, 5100 * scale, .2f, .006f);
    noise2 (r, .4f, 1, 3200, 1.2f, .006f);
    click (r, .6f, 5200);
    return r;
}
Recipe pcmClap (float bright = 1)
{
    auto r = R ("CP", "BATTIMANI", 39, .75f);
    noise (r, 1.f, 1, 1150 * bright, 1.3f, .1f);
    clap (r, 4, .0115f, .0075f, .5f, .16f);                   // più mani che non battono insieme
    noise2 (r, .3f, 1, 2600 * bright, 1.5f, .02f);
    return r;
}
Recipe pcmCowbell()
{
    auto r = R ("CB", "CAMPANACCIO", 56, .55f);
    mode (r, 562, .6f, .25f); mode (r, 845, .5f, .2f); mode (r, 1323, .3f, .12f); mode (r, 1890, .2f, .08f);
    const float hz[4] { 562.f, 845.f, 1327.f, 2011.f };          // onde quadre: armonici dispari fitti, suono di lamiera
    metal (r, 1.f, hz, 4, 2300, .6f, 420, .03f);
    band2 (r, .6f, 4800, .9f);
    tail (r, .55f, .26f);
    click (r, .4f, 3800);
    r.drive = .55f;                                           // sporco: la saturazione mescola gli armonici tra loro
    return fixedPitch (r);
}
Recipe pcmHat (bool open, float decay)
{
    auto r = R (open ? "OH" : "CH", open ? "CHARLESTON APERTO" : "CHARLESTON CHIUSO", open ? 46 : 42, open ? .5f : .45f);
    r.choke = 1;
    metal (r, 1.f, setAc, 12, 9000, .7f, 6200, decay, 0, 2.6f);
    noise (r, .45f, 2, 7500, .7f, decay * .7f);
    noise2 (r, open ? .2f : .35f, 1, 11000, 1.f, .008f);       // il colpo della bacchetta sul bordo
    if (open) tail (r, .35f, decay * 2.2f);
    return fixedPitch (r);
}
Recipe pcmCrash (float decay = 1.4f)
{
    auto r = R ("CR", "CRASH", 49, .5f);
    metal (r, .9f, setAc, 12, 6000, .45f, 2600, decay * .35f, .003f, 1.5f);
    band2 (r, .5f, 3600, .6f);
    tail (r, .55f, decay);
    noise (r, .6f, 1, 7500, .4f, decay * .75f, .004f);
    return fixedPitch (r);
}
Recipe pcmRide (float decay = 1.8f)
{
    auto r = R ("RD", "RIDE", 51, .45f);
    bell (r, 520, .5f, decay * .7f);                          // la campana del ride
    metal (r, .55f, setAc, 12, 5200, .8f, 3200, .12f, 0, 1.7f);
    tail (r, .6f, decay);
    noise (r, .15f, 2, 6500, .7f, decay * .5f);
    noise2 (r, .25f, 1, 8000, 1.2f, .01f);                    // il ping della bacchetta
    return fixedPitch (r);
}
Recipe tambourine()
{
    auto r = R ("TB", "TAMBURELLO", 54, .5f);
    metal (r, .9f, setAc, 12, 8500, .6f, 5500, .14f, 0, 3.2f);
    noise (r, .45f, 2, 8000, .7f, .12f);
    clap (r, 3, .019f, .035f, .6f, .16f);                     // i sonagli che arrivano in ritardo
    return fixedPitch (r);
}
Recipe conga (const char* code, const char* name, float hz, float decay, float slap, int gm)
{
    auto r = R (code, name, gm, .7f);
    membrane (r, hz, 1.f, decay, .45f);
    r.mRatio = 1.07f; r.mPitchT = .025f;
    noise2 (r, slap, 1, 2400, 1.f, .012f);                    // la mano sulla pelle
    click (r, slap * .5f, 1900);
    return r;
}
Recipe timbale (const char* code, const char* name, float hz, int gm)
{
    auto r = R (code, name, gm, .6f);
    mode (r, hz, .8f, .3f); mode (r, hz * 1.69f, .5f, .24f); mode (r, hz * 2.51f, .35f, .18f); mode (r, hz * 3.62f, .25f, .12f);
    mode (r, hz * 5.1f, .15f, .3f);                           // il fusto di metallo che suona a lungo
    noise2 (r, .35f, 1, 3800, .8f, .015f);
    click (r, .35f, 3000);
    return r;
}
Recipe agogo (const char* code, const char* name, float hz, int gm)
{
    auto r = R (code, name, gm, .5f);
    bell (r, hz, .7f, .4f);
    const float sq[4] { hz, hz * 1.493f, hz * 2.41f, hz * 3.07f };
    metal (r, .9f, sq, 4, hz * 3.2f, .6f, hz * .7f, .04f);
    band2 (r, .5f, hz * 6.f, 1.f);
    tail (r, .5f, .35f);
    click (r, .35f, 5000);
    r.drive = .45f;
    return fixedPitch (r);
}
Recipe shaker (const char* code, const char* name, float hz, float attack, float decay, int gm)
{
    auto r = R (code, name, gm, .45f);
    noise (r, 1.f, 2, hz, .7f, decay, attack);
    noise2 (r, .4f, 1, hz * 1.4f, 2.f, decay * .5f);
    return r;
}

// ---- strumenti analogici: oscillatori e rumore, come nei circuiti ----
Recipe hat808 (bool open, const float* set, float decay)
{
    auto r = R (open ? "OH" : "CH", open ? "CHARLESTON APERTO" : "CHARLESTON CHIUSO", open ? 46 : 42, open ? .6f : .65f);
    r.choke = 1;
    metal (r, 1.f, set, 6, 8800, 1.1f, 6800, decay);
    band2 (r, .45f, 7100, 1.4f);
    return fixedPitch (r);
}

std::array<Machine, numMachines> build()
{
    std::array<Machine, numMachines> M;
    // ---------- 505: campioni a 8 bit, banda stretta ----------
    {
        auto& m = M[0]; m.id = "505"; m.name = "MACCHINA 505"; m.kind = "PCM 8 BIT"; m.pcm = true; m.bits = 8; m.rate = 25000; m.lp = 8500;
        auto& p = m.pads;
        p[0] = pcmKick ("BD", 62, .2f, .5f, 36);
        p[1] = pcmSnare ("SD", 205, .75f, .15f, 38);
        p[2] = pcmTom ("LT", "TOM BASSO", 105, .3f, 43);
        p[3] = pcmTom ("MT", "TOM MEDIO", 145, .26f, 47);
        p[4] = pcmTom ("HT", "TOM ALTO", 195, .22f, 50);
        p[5] = pcmRim();
        p[6] = pcmClap (.9f);
        p[7] = pcmHat (false, .05f);
        p[8] = pcmHat (true, .3f);
        p[9] = pcmCrash (1.1f);
        p[10] = pcmRide (1.4f);
        p[11] = pcmCowbell();
        p[12] = conga ("LCG", "CONGA BASSA", 190, .25f, .4f, 64);
        p[13] = conga ("HCG", "CONGA ALTA", 285, .2f, .45f, 63);
        p[14] = timbale ("LTI", "TIMBALE BASSO", 330, 66);
        p[15] = timbale ("HTI", "TIMBALE ALTO", 470, 65);
    }
    // ---------- 606: analogica, piccola e secca ----------
    {
        auto& m = M[1]; m.id = "606"; m.name = "MACCHINA 606"; m.kind = "ANALOGICA";
        auto& p = m.pads;
        { auto r = R ("BD", "CASSA", 36, 1.f); body (r, 1.f, 64, 1.25f, .012f, .075f, .1f); click (r, .4f, 1500); r.drive = .1f; p[0] = r; }
        { auto r = R ("SD", "RULLANTE", 38, .85f); mode (r, 225, .55f, .055f); mode (r, 390, .3f, .04f);
          noise (r, .9f, 2, 2200, .7f, .12f); noise2 (r, .25f, 1, 5500, .8f, .05f); p[1] = r; }
        { auto r = R ("LT", "TOM BASSO", 43, .8f); body (r, .9f, 125, 1.1f, .04f, .22f); noise (r, .07f, 0, 1300, .7f, .05f); p[2] = r; }
        { auto r = R ("HT", "TOM ALTO", 50, .8f); body (r, .9f, 180, 1.1f, .04f, .18f); noise (r, .07f, 0, 1600, .7f, .05f); p[4] = r; }
        p[7] = hat808 (false, set606, .035f);
        p[8] = hat808 (true, set606, .25f);
        { auto r = R ("CY", "PIATTO", 49, .45f); metal (r, 1.f, set606, 6, 7400, .6f, 3800, .25f, .001f);
          band2 (r, .55f, 3500, .8f); tail (r, .6f, .9f); noise (r, .12f, 2, 6000, .7f, .5f); p[9] = fixedPitch (r); }
    }
    // ---------- 626: 8 bit compressi ----------
    {
        auto& m = M[2]; m.id = "626"; m.name = "MACCHINA 626"; m.kind = "PCM 8 BIT COMPRESSO"; m.pcm = true; m.bits = 8; m.companded = true; m.rate = 25000; m.lp = 11000;
        auto& p = m.pads;
        p[0] = pcmKick ("BD", 58, .28f, .6f, 36);
        p[1] = pcmSnare ("SD", 198, .8f, .18f, 38);
        p[2] = pcmTom ("LT", "TOM BASSO", 95, .36f, 43);
        p[3] = pcmTom ("MT", "TOM MEDIO", 135, .31f, 47);
        p[4] = pcmTom ("HT", "TOM ALTO", 185, .26f, 50);
        p[5] = pcmRim (1.05f);
        p[6] = pcmClap (1.05f);
        p[7] = pcmHat (false, .055f);
        p[8] = pcmHat (true, .38f);
        p[9] = pcmCrash (1.6f);
        p[10] = pcmRide (2.f);
        p[11] = pcmCowbell();
        p[12] = tambourine();
        { auto r = pcmKick ("BD2", 50, .4f, .35f, 35); r.name = "CASSA LUNGA"; p[13] = r; }
        { auto r = pcmSnare ("SD2", 240, 1.f, .26f, 40); r.name = "RULLANTE ALTO"; p[14] = r; }
        p[15] = agogo ("AGO", "AGOGO", 820, 67);
    }
    // ---------- 707: 8 bit, piatti a 6 bit ----------
    {
        auto& m = M[3]; m.id = "707"; m.name = "MACCHINA 707"; m.kind = "PCM 8 BIT"; m.pcm = true; m.bits = 8; m.rate = 25000; m.lp = 10000;
        auto& p = m.pads;
        p[0] = pcmKick ("BD", 60, .24f, .65f, 36);
        p[1] = pcmSnare ("SD", 205, .85f, .17f, 38);
        p[2] = pcmTom ("LT", "TOM BASSO", 100, .34f, 43);
        p[3] = pcmTom ("MT", "TOM MEDIO", 140, .29f, 47);
        p[4] = pcmTom ("HT", "TOM ALTO", 190, .24f, 50);
        p[5] = pcmRim();
        p[6] = pcmClap();
        p[7] = pcmHat (false, .05f);
        p[8] = pcmHat (true, .34f);
        p[9] = pcmCrash(); p[9].crushBits = 6;
        p[10] = pcmRide(); p[10].crushBits = 6;
        p[11] = pcmCowbell();
        p[12] = tambourine();
        { auto r = pcmKick ("BD2", 53, .34f, .4f, 35); r.name = "CASSA 2"; p[13] = r; }
        { auto r = pcmSnare ("SD2", 232, 1.1f, .21f, 40); r.name = "RULLANTE 2"; p[14] = r; }
    }
    // ---------- 727: percussioni latine a 8 bit ----------
    {
        auto& m = M[4]; m.id = "727"; m.name = "MACCHINA 727"; m.kind = "PCM 8 BIT LATINO"; m.pcm = true; m.bits = 8; m.rate = 25000; m.lp = 10000;
        auto& p = m.pads;
        p[0] = conga ("HBG", "BONGO ALTO", 410, .14f, .55f, 60);
        p[1] = conga ("LBG", "BONGO BASSO", 300, .17f, .5f, 61);
        { auto r = conga ("MHC", "CONGA ALTA CHIUSA", 330, .05f, .85f, 62); r.mix = .65f; p[2] = r; }
        p[3] = conga ("OHC", "CONGA ALTA APERTA", 330, .3f, .4f, 63);
        p[4] = conga ("LCG", "CONGA BASSA", 235, .34f, .4f, 64);
        p[5] = timbale ("HTI", "TIMBALE ALTO", 510, 65);
        p[6] = timbale ("LTI", "TIMBALE BASSO", 370, 66);
        p[7] = agogo ("HAG", "AGOGO ALTO", 910, 67);
        p[8] = agogo ("LAG", "AGOGO BASSO", 640, 68);
        p[9] = shaker ("CAB", "CABASA", 5200, .012f, .06f, 69);
        p[10] = shaker ("MAR", "MARACAS", 7500, .003f, .035f, 70);
        { auto r = R ("SWH", "FISCHIO CORTO", 71, .4f); body (r, 1.f, 2250, 1.f, .01f, .03f); r.bodyAttack = .01f; r.bodyHold = .09f;
          r.vibHz = 18; r.vibSemi = .35f; noise (r, .12f, 1, 2300, 2.f, .1f, .01f); p[11] = r; }
        { auto r = R ("LWH", "FISCHIO LUNGO", 72, .4f); body (r, 1.f, 2250, 1.f, .01f, .06f); r.bodyAttack = .02f; r.bodyHold = .42f;
          r.vibHz = 18; r.vibSemi = .35f; noise (r, .12f, 1, 2300, 2.f, .4f, .02f); p[12] = r; }
        { auto r = R ("QUI", "QUIJADA", 58, .45f); mode (r, 2500, .6f, .5f); mode (r, 3700, .3f, .35f);
          noise (r, 1.f, 1, 2700, 1.4f, .2f); clap (r, 14, .028f, .006f, 0, .1f); r.crushBits = 6; p[13] = r; }
        { auto r = R ("STC", "CAMPANELLE", 81, .35f); bell (r, 2600, .7f, 1.6f); mode (r, 3170, .3f, 1.2f); mode (r, 4420, .2f, 1.f);
          noise (r, .1f, 2, 9000, .7f, .6f, .05f);
          const float sq[4] { 2600.f, 3170.f, 4420.f, 6270.f }; metal (r, .7f, sq, 4, 7000, .5f, 2000, .3f); tail (r, .5f, 1.2f);
          r.drive = .35f; r.crushBits = 6; p[14] = fixedPitch (r); }
    }
    // ---------- 808: analogica ----------
    {
        auto& m = M[5]; m.id = "808"; m.name = "MACCHINA 808"; m.kind = "ANALOGICA";
        auto& p = m.pads;
        // cassa: risonatore che suona quasi senza scendere di intonazione, con un impulso morbido davanti
        { auto r = R ("BD", "CASSA", 36, 1.f); body (r, 1.f, 56, 1.12f, .03f, .17f, .1f); click (r, .3f, 900); r.drive = .12f; p[0] = r; }
        { auto r = R ("SD", "RULLANTE", 38, .85f); mode (r, 185, .7f, .1f); mode (r, 330, .45f, .07f);
          noise (r, .6f, 2, 1800, .7f, .15f); noise2 (r, .2f, 1, 6000, .7f, .06f); p[1] = r; }
        { auto r = R ("LT", "TOM BASSO", 43, .8f); body (r, 1.f, 82, 1.08f, .06f, .4f); noise (r, .07f, 0, 900, .7f, .08f); p[2] = r; }
        { auto r = R ("MT", "TOM MEDIO", 47, .8f); body (r, 1.f, 120, 1.08f, .06f, .32f); noise (r, .07f, 0, 1100, .7f, .07f); p[3] = r; }
        { auto r = R ("HT", "TOM ALTO", 50, .8f); body (r, 1.f, 165, 1.08f, .06f, .26f); noise (r, .07f, 0, 1400, .7f, .06f); p[4] = r; }
        { auto r = R ("RS", "RIM", 37, .55f); mode (r, 455, .5f, .012f); mode (r, 1667, .6f, .009f); noise (r, .05f, 2, 5000, .7f, .005f); p[5] = r; }
        { auto r = R ("CP", "BATTIMANI", 39, .75f); noise (r, 1.f, 1, 1000, 1.6f, .1f); clap (r, 4, .0105f, .0065f, .55f, .15f); p[6] = r; }
        p[7] = hat808 (false, set808, .042f);
        p[8] = hat808 (true, set808, .3f);
        // piatto: tre bande dagli stessi sei oscillatori, la bassa si spegne prima
        { auto r = R ("CY", "PIATTO", 49, .45f); metal (r, 1.f, set808, 6, 7100, .6f, 2800, .3f, .001f);
          band2 (r, .7f, 3440, .9f); tail (r, .55f, 1.2f); noise (r, .08f, 2, 7000, .7f, .5f); p[9] = fixedPitch (r); }
        p[10] = shaker ("MA", "MARACAS", 5500, .003f, .028f, 70);
        { auto r = R ("CB", "CAMPANACCIO", 56, .8f); const float hz[2] { 540.f, 800.f }; metal (r, 1.f, hz, 2, 2640, .6f, 380, .015f);
          band2 (r, .8f, 1100, .9f); tail (r, .5f, .24f); r.drive = .5f; p[11] = fixedPitch (r); }
        { auto r = R ("CL", "CLAVES", 75, .5f); mode (r, 2500, 1.f, .025f); p[12] = r; }
        { auto r = R ("LC", "CONGA BASSA", 64, .7f); body (r, 1.f, 165, 1.04f, .03f, .22f); p[13] = r; }
        { auto r = R ("MC", "CONGA MEDIA", 63, .7f); body (r, 1.f, 250, 1.04f, .03f, .18f); p[14] = r; }
        { auto r = R ("HC", "CONGA ALTA", 62, .7f); body (r, 1.f, 370, 1.04f, .03f, .15f); p[15] = r; }
    }
    // ---------- 909: tamburi analogici, piatti a campioni da 6 bit ----------
    {
        auto& m = M[6]; m.id = "909"; m.name = "MACCHINA 909"; m.kind = "ANALOGICA + PIATTI 6 BIT";
        auto& p = m.pads;
        // cassa: forma quasi triangolare con una discesa d'intonazione lunga e udibile, impulso e rumore davanti
        { auto r = R ("BD", "CASSA", 36, 1.f); body (r, 1.f, 52, 3.1f, .019f, .13f, .45f); click (r, .5f, 2800);
          noise (r, .25f, 0, 2800, .7f, .007f); r.drive = .25f; p[0] = r; }
        { auto r = R ("SD", "RULLANTE", 38, .85f); mode (r, 182, .65f, .08f); mode (r, 328, .4f, .055f); r.mRatio = 1.3f; r.mPitchT = .014f;
          noise (r, .75f, 2, 1400, .7f, .2f); noise2 (r, .35f, 0, 6000, .7f, .07f); r.drive = .15f; p[1] = r; }
        { auto r = R ("LT", "TOM BASSO", 43, .8f); body (r, 1.f, 95, 1.6f, .04f, .36f, .25f); noise (r, .12f, 0, 1800, .7f, .1f); p[2] = r; }
        { auto r = R ("MT", "TOM MEDIO", 47, .8f); body (r, 1.f, 135, 1.6f, .04f, .3f, .25f); noise (r, .12f, 0, 2200, .7f, .09f); p[3] = r; }
        { auto r = R ("HT", "TOM ALTO", 50, .8f); body (r, 1.f, 185, 1.6f, .04f, .25f, .25f); noise (r, .12f, 0, 2600, .7f, .08f); p[4] = r; }
        { auto r = R ("RS", "RIM", 37, .55f); mode (r, 500, .5f, .01f); mode (r, 1220, .6f, .008f); mode (r, 2100, .35f, .006f); click (r, .4f, 5000); p[5] = r; }
        { auto r = R ("CP", "BATTIMANI", 39, .75f); noise (r, 1.f, 1, 1200, 1.3f, .1f); clap (r, 4, .0115f, .006f, .7f, .2f); p[6] = r; }
        auto cym = [] (Recipe& r) { r.crushBits = 6; r.crushRate = 32000; r.crushLP = 14000; };
        { auto r = pcmHat (false, .045f); cym (r); p[7] = r; }
        { auto r = pcmHat (true, .4f); cym (r); p[8] = r; }
        { auto r = pcmCrash (1.5f); cym (r); p[9] = r; }
        { auto r = pcmRide (2.f); cym (r); p[10] = r; }
    }
    return M;
}

std::array<Machine, numMachines> table;
std::once_flag tableOnce;
}

const std::array<Machine, numMachines>& machines()
{
    std::call_once (tableOnce, []
    {
        table = build();
        // picco di ogni suono a impostazioni neutre: il kit esce già bilanciato
        for (auto& m : table)
            for (auto& r : m.pads)
            {
                if (r.code.empty()) continue;
                Engine::Voice v;
                PadParams pp;
                pp.pan = 0;
                v.start (m, r, 0, pp, 1.f, 48000.f, 777);
                float pk = 1e-6f;
                for (int i = 0; i < 48000 && v.active; ++i) pk = std::max (pk, std::abs (v.tick()));
                r.norm = 1.f / pk;
            }
    });
    return table;
}

int padForNote (int machine, int note, bool chromatic)
{
    if (chromatic) { const int p = note - 36; return p >= 0 && p < numPads && machines()[(size_t) machine].has (p) ? p : -1; }
    const auto& m = machines()[(size_t) machine];
    for (int p = 0; p < numPads; ++p) if (m.has (p) && m.pads[(size_t) p].gm == note) return p;
    // note GM senza uno strumento uguale: il più vicino per funzione
    static const int alias[][2] { { 35, 36 }, { 40, 38 }, { 44, 42 }, { 41, 43 }, { 45, 47 }, { 48, 50 }, { 57, 49 }, { 52, 49 },
                                  { 55, 49 }, { 59, 51 }, { 53, 51 }, { 49, 51 }, { 51, 49 }, { 46, 42 }, { 39, 38 }, { 37, 38 } };
    for (auto& a : alias)
        if (a[0] == note)
            for (int p = 0; p < numPads; ++p) if (m.has (p) && m.pads[(size_t) p].gm == a[1]) return p;
    return -1;
}

int defaultGmNote (int pad)
{
    static const int gm[numPads] { 36, 38, 43, 47, 50, 37, 39, 42, 46, 49, 51, 56, 54, 35, 40, 67 };
    return pad >= 0 && pad < numPads ? gm[pad] : 0;
}

double stepsPerBeat (int scale)
{
    switch (scale) { case 1: return 6; case 2: return 3; case 3: return 8; default: return 4; }
}
const char* scaleName (int scale)
{
    switch (scale) { case 1: return "1/16T"; case 2: return "1/8T"; case 3: return "1/32"; default: return "1/16"; }
}

const std::vector<Factory>& factoryPatterns()
{
    // righe: 0 BD 1 SD 2 LT 3 MT 4 HT 5 RS 6 CP 7 CH 8 OH 9 CY 10 RD/MA 11 CB ... 16 accento
    static const std::vector<Factory> f {
        { "DRITTA", 16, 0, { { 0, "x...x...x...x..." }, { 6, "....x.......x..." }, { 7, "xx.xxx.xxx.xxx.x" }, { 8, "..x...x...x...x." }, { 16, "x...x...x...x..." } } },
        { "ELECTRO", 16, 0, { { 0, "x......x..x....." }, { 1, "....x.......x..." }, { 7, "x.x.x.x.x.x.x.x." }, { 11, "......x.......x." }, { 16, "....x.......x..." } } },
        { "HOUSE", 16, 0, { { 0, "x...x...x...x..." }, { 6, "....x.......x..." }, { 8, "..x...x...x...x." }, { 10, "x.x.x.x.x.x.x.x." }, { 16, "..x...x...x...x." } } },
        { "BOOM BAP", 16, 0, { { 0, "x......xx.x....." }, { 1, "....x.......x..." }, { 7, "x.x.x.x.x.x.x.x." }, { 8, "..............x." } } },
        { "BREAK", 16, 0, { { 0, "x.x.......x..x.." }, { 1, "....x..x.x..x..x" }, { 7, "x.x.x.x.x.x.x.x." }, { 16, "....x.......x..." } } },
        { "MIAMI", 16, 0, { { 0, "x..x..x...x..x.." }, { 1, "....x.......x..." }, { 6, "....x.......x..." }, { 7, "xxxxxxxxxxxxxxxx" }, { 16, "x.x.x.x.x.x.x.x." } } },
        { "SHUFFLE", 12, 2, { { 0, "x.....x.x..." }, { 1, "...x.....x.." }, { 7, "x.xx.xx.xx.x" } } },
        { "LATINO 727", 16, 0, { { 0, "x...x.x.x...x.x." }, { 1, "..x.....x.x....." }, { 3, "...x..x....x..x." }, { 4, "x.......x......." },
                                 { 7, "x..x..x...x.x..." }, { 8, "..x.....x....x.." }, { 9, ".x.x.x.x.x.x.x.x" }, { 10, "x.x.x.x.x.x.x.x." } } },
        { "BALLATA", 16, 0, { { 0, "x.....x.x......." }, { 5, "....x.......x..." }, { 7, "x.x.x.x.x.x.x.x." } } },
        { "GIRO DI TOM", 16, 0, { { 0, "x..............." }, { 1, "x.x.x..........." }, { 4, "......x.x......." }, { 3, "..........x.x..." },
                                  { 2, "..............xx" }, { 16, "x...x...x...x..." } } },
    };
    return f;
}

void loadFactory (std::array<Pattern, numPatterns>& bank)
{
    for (auto& p : bank) p.clear();
    const auto& f = factoryPatterns();
    for (size_t i = 0; i < f.size() && i < bank.size(); ++i)
    {
        bank[i].length = f[i].length; bank[i].scale = f[i].scale;
        for (auto& [row, s] : f[i].rows)
            for (int k = 0; s[k] != 0 && k < numSteps; ++k) if (s[k] == 'x') bank[i].set (row, k, true);
    }
}

// ================= voce =================
void Engine::Svf::set (float fc, float q, float sampleRate)
{
    fc = std::clamp (fc, 20.f, sampleRate * .45f);
    g = std::tan (3.14159265f * fc / sampleRate); k = 1.f / std::max (.05f, q);
    a1 = 1.f / (1.f + g * (g + k)); a2 = g * a1; a3 = g * a2;
}
void Engine::Svf::run (float x, float& lp, float& bp, float& hp)
{
    const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
    lp = v2; bp = v1; hp = x - k * v1 - v2;
}

void Engine::Voice::start (const Machine& mach, const Recipe& rec, int padIndex, const PadParams& p, float g, float sampleRate, uint32_t s)
{
    r = &rec; m = &mach; pad = padIndex; active = true; t = 0; sr = sampleRate; smp = nullptr; chokeGroup = rec.choke;
    ratio = std::exp2 ((p.tune + (rec.tuned ? baseTune : 0.f)) / 12.f);
    speed = mach.pcm ? ratio : 1.f;
    dec = std::exp2 ((p.decay - .5f) * 3.f);
    toneMul = std::exp2 ((p.tone - .5f) * 2.4f);
    clickMul = .3f + 1.4f * p.tone;
    gain = g;
    const float a = (p.pan + 1.f) * .785398f;
    gl = std::cos (a) * 1.41421f; gr = std::sin (a) * 1.41421f;
    fade = 1; fadeStep = 0;
    rng = s * 2654435761u + 1;
    bodyPh = 0;
    for (auto& ph : mPh) ph = 0;
    for (int i = 0; i < 12; ++i) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; metPh[i] = (rng & 0xffff) / 65536.0; }
    metBp.reset(); metBp2.reset(); metHp.reset(); noiseF.reset(); noise2F.reset(); post.reset();
    metBp2.set (rec.metalBP2 * toneMul * speed, rec.metalQ2, sr);
    noise2F.set (rec.noise2Hz * toneMul * speed, rec.noise2Q, sr);
    metBp.set (rec.metalBP * toneMul * speed, rec.metalQ, sr);
    metHp.set (rec.metalHP * toneMul * speed, .7f, sr);
    noiseF.set (rec.noiseHz * toneMul * speed, rec.noiseQ, sr);
    bits = rec.crushBits ? rec.crushBits : mach.bits;
    comp = rec.crushBits ? false : mach.companded;
    rate = rec.crushRate > 0 ? rec.crushRate : mach.rate;
    const float lp = rec.crushLP > 0 ? rec.crushLP : mach.lp;
    crPh = 1; hold = 0; pre1 = pre2 = 0;
    if (bits > 0)
    {
        preA = 1.f - std::exp (-twoPi * std::min (lp, sr * .45f) / sr);
        post.set (std::min (rate * .45f, lp * 1.1f), .6f, sr);
    }
    float tau = 0;
    if (rec.body > 0) tau = std::max (tau, rec.bodyAttack + rec.bodyHold + rec.bodyDecay * dec);
    for (int i = 0; i < rec.modes; ++i) tau = std::max (tau, rec.mDec[i] * dec);
    if (rec.metal > 0) tau = std::max (tau, rec.metalAttack + (rec.metalTail > 0 ? std::max (rec.metalDecay, rec.metalTailDecay) : rec.metalDecay) * dec);
    if (rec.noise2 > 0) tau = std::max (tau, rec.noise2Decay * dec);
    if (rec.noise > 0)
        tau = std::max (tau, rec.bursts > 0 ? (float) rec.bursts * rec.burstGap + std::max (rec.burstDecay, rec.tail > 0 ? rec.tailDecay * dec : 0.f)
                                             : rec.noiseAttack + rec.noiseDecay * dec);
    life = (tau * 7.f + .02f) / speed;
}

float Engine::Voice::tick()
{
    const Recipe& R = *r;
    const float te = (float) t * speed;
    const double inv = 1.0 / sr;
    float s = 0;
    if (R.body > 0)
    {
        float f = R.bodyHz * ratio * (1.f + (R.bodyRatio - 1.f) * std::exp (-te / R.bodyPitchT));
        if (R.vibHz > 0) f *= std::exp2 (R.vibSemi / 12.f * std::sin (twoPi * R.vibHz * te));
        bodyPh += f * inv; bodyPh -= std::floor (bodyPh);
        float w = std::sin (twoPi * (float) bodyPh);
        if (R.bodyShape > 0) { const float d = 1.f + R.bodyShape * 4.f; w = std::tanh (w * d) / std::tanh (d); }
        const float att = R.bodyAttack > 0 ? std::min (1.f, te / R.bodyAttack) : 1.f;
        const float held = te - R.bodyAttack - R.bodyHold;
        const float env = held < 0 ? 1.f : std::exp (-held / (R.bodyDecay * dec));
        s += R.body * w * att * env;
    }
    if (R.modes > 0)
    {
        const float pm = 1.f + (R.mRatio - 1.f) * std::exp (-te / R.mPitchT);
        for (int i = 0; i < R.modes; ++i)
        {
            mPh[i] += R.mHz[i] * ratio * pm * inv; mPh[i] -= std::floor (mPh[i]);
            s += R.mAmp[i] * std::sin (twoPi * (float) mPh[i]) * std::exp (-te / (R.mDec[i] * dec));
        }
    }
    if (R.metal > 0)
    {
        float sum = 0;
        for (int i = 0; i < R.metalN; ++i)
        {
            metPh[i] += R.metalHz[i] * ratio * inv; metPh[i] -= std::floor (metPh[i]);
            sum += metPh[i] < .5 ? 1.f : -1.f;
        }
        sum /= (float) R.metalN;
        float lp, bp, hp, l2, b2, h2;
        metBp.run (sum, lp, bp, hp);
        float mixed = bp;
        if (R.metal2 > 0) { float a, b, c; metBp2.run (sum, a, b, c); mixed += R.metal2 * b; }
        metHp.run (mixed, l2, b2, h2);
        const float att = R.metalAttack > 0 ? std::min (1.f, te / R.metalAttack) : 1.f;
        const float tm = std::max (0.f, te - R.metalAttack);
        float env = std::exp (-tm / (R.metalDecay * dec));
        if (R.metalTail > 0) env = (1.f - R.metalTail) * env + R.metalTail * std::exp (-tm / (R.metalTailDecay * dec));
        s += R.metal * h2 * 3.f * att * env;
    }
    float wn = 0;
    if (R.noise > 0 || R.noise2 > 0)
    {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        wn = (float) (int32_t) rng * (1.f / 2147483648.f);
    }
    if (R.noise2 > 0)
    {
        float lp, bp, hp;
        noise2F.run (wn, lp, bp, hp);
        const float x = R.noise2Mode == 0 ? lp : R.noise2Mode == 1 ? bp * 1.5f : hp;
        s += R.noise2 * x * std::exp (-te / (R.noise2Decay * dec));
    }
    if (R.noise > 0)
    {
        float lp, bp, hp;
        noiseF.run (wn, lp, bp, hp);
        const float x = R.noiseMode == 0 ? lp : R.noiseMode == 1 ? bp * 1.5f : hp;
        float env = 0;
        if (R.bursts > 0)
        {
            for (int b = 0; b < R.bursts; ++b)
            {
                const float tb = te - (float) b * R.burstGap;
                if (tb >= 0) env += std::exp (-tb / R.burstDecay);
            }
            const float tt = te - (float) (R.bursts - 1) * R.burstGap;
            if (R.tail > 0 && tt >= 0) env += R.tail * std::exp (-tt / (R.tailDecay * dec));
        }
        else
        {
            const float att = R.noiseAttack > 0 ? std::min (1.f, te / R.noiseAttack) : 1.f;
            env = att * std::exp (-std::max (0.f, te - R.noiseAttack) / (R.noiseDecay * dec));
        }
        s += R.noise * x * env;
    }
    if (R.click > 0 && te < .02f)
        s += R.click * clickMul * std::exp (-te / .0012f) * std::sin (twoPi * R.clickHz * ratio * te);
    if (R.drive > 0) { const float d = 1.f + R.drive * 3.f; s = std::tanh (s * d) / std::tanh (d); }
    s *= R.norm;
    if (bits > 0)
    {
        pre1 += preA * (s - pre1); pre2 += preA * (pre1 - pre2);
        crPh += rate / sr;
        if (crPh >= 1)
        {
            crPh -= std::floor (crPh);
            const float q = (float) (1 << (bits - 1));
            if (comp)
            {
                // compressione logaritmica (tipo mu-law): i finali dei suoni restano piu' puliti
                constexpr float mu = 255.f, lmu = 5.5451774f;
                const float x = std::clamp (pre2, -1.f, 1.f);
                const float y = std::round (std::copysign (std::log1p (mu * std::abs (x)) / lmu, x) * q) / q;
                hold = std::copysign ((std::exp (std::abs (y) * lmu) - 1.f) / mu, y);
            }
            else hold = std::clamp (std::round (pre2 * q) / q, -1.f, 1.f);
        }
        float lp, bp, hp;
        post.run (hold, lp, bp, hp);
        s = lp;
    }
    t += inv;
    if (fadeStep != 0) { fade += fadeStep; if (fade <= 0) { fade = 0; active = false; } }
    if (t > life) active = false;
    return s * fade;
}

void Engine::Voice::startSample (const Sample& s, int padIndex, const PadParams& p, float g, float sampleRate, int choke)
{
    smp = &s; r = nullptr; m = nullptr; pad = padIndex; active = true; t = 0; sr = sampleRate; chokeGroup = choke;
    pos = 0;
    step = s.rate / sr * std::exp2 (p.tune / 12.f);          // i suoni caricati non seguono l'accordatura del kit
    // DECADIMENTO: da meta' in su il suono resta naturale, sotto si accorcia fino a 20 ms
    envTau = p.decay >= .5f ? 0.f : .02f * std::exp2 (p.decay * 2.f * 6.f);
    // TONO: sotto meta' chiude un passa basso, sopra aggiunge brillantezza
    const float fc = p.tone < .5f ? 200.f * std::exp2 (p.tone * 2.f * 6.6f) : 1200.f;
    lpA = 1.f - std::exp (-twoPi * std::min (fc, sr * .45f) / sr);
    hpAmt = p.tone > .5f ? (p.tone - .5f) * 2.f * 1.5f : 0.f;
    lpL = lpR = hpL = hpR = 0;
    gain = g;
    const float a = (p.pan + 1.f) * .785398f;
    gl = std::cos (a) * 1.41421f; gr = std::sin (a) * 1.41421f;
    fade = 1; fadeStep = 0;
    life = (float) ((double) s.l.size() / s.rate / std::max (.01, step * sr / s.rate)) + .05f;
}

void Engine::Voice::tickSample (float& l, float& rr)
{
    const auto& S = *smp;
    const size_t n = S.l.size();
    const size_t i = (size_t) pos;
    if (i + 1 >= n) { active = false; l = rr = 0; return; }
    const float f = (float) (pos - (double) i);
    float a = S.l[i] + (S.l[i + 1] - S.l[i]) * f;
    float b = S.r.empty() ? a : S.r[i] + (S.r[i + 1] - S.r[i]) * f;
    pos += step;
    if (lpA < 1.f || hpAmt > 0)
    {
        lpL += lpA * (a - lpL); lpR += lpA * (b - lpR);
        if (hpAmt > 0) { a += hpAmt * (a - lpL); b += hpAmt * (b - lpR); }
        else { a = lpL; b = lpR; }
    }
    float env = envTau > 0 ? std::exp (-(float) t / envTau) : 1.f;
    t += 1.0 / sr;
    if (envTau > 0 && t > envTau * 8) active = false;
    if (fadeStep != 0) { fade += fadeStep; if (fade <= 0) { fade = 0; active = false; } }
    env *= fade;
    l = a * env; rr = b * env;
}

// ================= motore =================
Engine::Engine() { machines(); loadFactory (bank); }

void Engine::prepare (double sampleRate)
{
    sr = sampleRate;
    panic();
}

void Engine::panic()
{
    for (auto& v : voices) v.active = false;
    skipStep.fill (-1);
    driveState = 0;
}

void Engine::trigger (int pad, float velocity, bool accent)
{
    const auto& m = machines()[(size_t) gp.machine];
    if (pad < 0 || pad >= numPads) return;
    const Sample* smp = samples[(size_t) pad].load();
    if (smp == nullptr && ! m.has (pad)) return;
    const auto& r = m.pads[(size_t) pad];
    const int choke = m.has (pad) ? r.choke : 0;
    const float quick = -1.f / (.004f * (float) sr);
    for (auto& v : voices)
        if (v.active && (v.pad == pad || (choke != 0 && v.chokeGroup == choke)) && v.fadeStep == 0)
            v.fadeStep = quick;
    Voice* best = nullptr;
    for (auto& v : voices) if (! v.active) { best = &v; break; }
    if (best == nullptr)
    {
        best = &voices[0];
        for (auto& v : voices) if (v.order < best->order) best = &v;
    }
    const auto& p = pp[(size_t) pad];
    const float lvl = (p.level / .8f) * (p.level / .8f);
    const float vel = .18f + .82f * std::pow (std::clamp (velocity, 0.f, 1.f), 1.4f);
    const float acc = accent ? 1.f + gp.accent * 1.2f : 1.f;
    if (smp != nullptr) best->startSample (*smp, pad, p, lvl * vel * acc * .5f, (float) sr, choke);
    else best->start (m, r, pad, p, r.mix * lvl * vel * acc * .4f, (float) sr, ++seed);
    best->order = ++counter;
    hits[(size_t) pad].fetch_add (1);
}

void Engine::renderVoices (float* L, float* R, int n)
{
    const float vol = gp.volume * gp.volume * 1.5625f;
    const float drv = 1.f + gp.drive * 4.f;
    float pk = peak.load();
    for (int i = 0; i < n; ++i)
    {
        float l = 0, r = 0;
        for (auto& v : voices)
            if (v.active)
            {
                if (v.smp != nullptr) { float a, b; v.tickSample (a, b); l += a * v.gain * v.gl; r += b * v.gain * v.gr; }
                else { const float x = v.tick() * v.gain; l += x * v.gl; r += x * v.gr; }
            }
        auto shape = [&] (float x)
        {
            x *= vol;
            if (gp.drive > 0) x = std::tanh (x * drv) / std::tanh (drv) * (1.f + gp.drive * .3f);
            const float a = std::abs (x);
            if (a > .85f) x = std::copysign (.85f + .15f * std::tanh ((a - .85f) / .15f), x);   // protezione dai picchi
            return x;
        };
        L[i] = shape (l); R[i] = shape (r);
        pk = std::max (pk, std::max (std::abs (L[i]), std::abs (R[i])));
    }
    peak = pk;
}

void Engine::recordAt (int pad, double stepPos)
{
    auto& pat = bank[(size_t) gp.pattern];
    const long long k = (long long) std::llround (stepPos);
    const int len = std::max (1, pat.length.load());
    const int idx = (int) (((k % len) + len) % len);
    pat.set (pad, idx, true);
    if (k > lastStepIndex) skipStep[(size_t) pad] = (int) (k & 0x7fffffff);
}

void Engine::process (float* L, float* R, int n, const Transport& tr, const Event* ev, int numEvents)
{
    if (gp.run && ! clockOn) { clockOn = true; internalPpq = 0; lastStepIndex = -1; }
    if (! gp.run && clockOn) { clockOn = false; step = -1; }
    if (tr.hostPlaying && (! lastHostPlaying || tr.ppq < lastPpq - 1e-6)) lastStepIndex = -1;   // partenza o ripetizione del DAW
    if (! tr.hostPlaying && lastHostPlaying) { internalPpq = 0; lastStepIndex = -1; }
    lastHostPlaying = tr.hostPlaying;
    followingHost = tr.hostPlaying;

    auto& pat = bank[(size_t) gp.pattern];
    const double spb = stepsPerBeat (pat.scale.load());
    const int len = std::clamp (pat.length.load(), 1, numSteps);
    const double bpm = tr.hostPlaying ? tr.bpm : gp.tempo;
    const double ppqPerSample = std::max (1.0, bpm) / 60.0 / sr;
    const double ppq0 = tr.hostPlaying ? tr.ppq : internalPpq;
    const double ppq1 = ppq0 + n * ppqPerSample;
    lastPpq = tr.hostPlaying ? ppq1 : 0;

    struct Hit { int offset; long long k; };
    std::array<Hit, 64> steps {};
    int numStepHits = 0;
    if (clockOn)
    {
        const double sw = 2.0 * std::clamp ((double) gp.swing, .5, .75) - 1.0;
        for (long long k = (long long) std::floor (ppq0 * spb) - 1; k <= (long long) std::ceil (ppq1 * spb) + 1 && numStepHits < 64; ++k)
        {
            const double tk = ((double) k + ((k & 1) ? sw : 0.0)) / spb;
            if (tk >= ppq0 && tk < ppq1 && k > lastStepIndex)
            {
                steps[(size_t) numStepHits++] = { std::clamp ((int) ((tk - ppq0) / ppqPerSample), 0, n - 1), k };
                lastStepIndex = k;
            }
        }
        if (! tr.hostPlaying) internalPpq = ppq1;
    }

    int done = 0, si = 0, ei = 0;
    while (si < numStepHits || ei < numEvents)
    {
        const bool takeStep = ei >= numEvents || (si < numStepHits && steps[(size_t) si].offset <= ev[ei].offset);
        const int off = std::clamp (takeStep ? steps[(size_t) si].offset : ev[ei].offset, 0, n);
        if (off > done) { renderVoices (L + done, R + done, off - done); done = off; }
        if (takeStep)
        {
            const long long k = steps[(size_t) si++].k;
            const int idx = (int) (((k % len) + len) % len);
            step = idx;
            const bool acc = pat.get (accentRow, idx);
            const auto& m = machines()[(size_t) gp.machine];
            for (int p = 0; p < numPads; ++p)
            {
                if (! pat.get (p, idx) || (! m.has (p) && samples[(size_t) p].load() == nullptr)) continue;
                if (skipStep[(size_t) p] == (int) (k & 0x7fffffff)) { skipStep[(size_t) p] = -1; continue; }
                trigger (p, .8f, acc);
            }
        }
        else
        {
            const auto& e = ev[ei++];
            if (e.record && clockOn) recordAt (e.pad, (ppq0 + off * ppqPerSample) * spb);
            trigger (e.pad, e.velocity, false);
        }
    }
    if (done < n) renderVoices (L + done, R + done, n - done);
}

std::vector<float> Engine::renderHit (int machine, int pad, const PadParams& p, double sampleRate, float seconds, bool)
{
    std::vector<float> out ((size_t) (seconds * sampleRate), 0.f);
    const auto& m = machines()[(size_t) machine];
    if (! m.has (pad)) return out;
    Voice v;
    PadParams c = p; c.pan = 0;
    v.start (m, m.pads[(size_t) pad], pad, c, 1.f, (float) sampleRate, 4242);
    size_t i = 0;
    for (; i < out.size() && v.active; ++i) out[i] = v.tick() * m.pads[(size_t) pad].mix;
    out.resize (i);
    return out;
}
}
