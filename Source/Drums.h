// MBStudio91 SetteRitmi - motore di batteria, senza JUCE.
// Nessun campione: ogni suono nasce da una "ricetta" (corpo, modi, metallo, rumore, schiocco)
// suonata in tempo reale. Le macchine a campioni (505, 626, 707, 727 e i piatti della 909)
// passano poi da un convertitore a pochi bit e bassa frequenza, che dà il carattere PCM.
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <vector>

namespace sette
{
constexpr int numPads = 16;
constexpr int numMachines = 7;
constexpr int numPatterns = 16;
constexpr int numSteps = 16;
constexpr int accentRow = numPads;   // riga 16 = accento
constexpr float baseTune = -2.f;     // tutto il kit e' accordato due semitoni sotto

struct Recipe
{
    std::string code, name;          // "BD", "CASSA"
    int gm = 0;                      // nota General MIDI
    int choke = 0;                   // gruppo di smorzamento (charleston chiuso/aperto)
    float mix = 1.f;                 // livello relativo nel kit
    bool tuned = true;               // false: piatti e campane non seguono l'accordatura del kit
    float norm = 1.f;                // calcolato: porta il picco a 0 dB circa

    // corpo: oscillatore con caduta di intonazione
    float body = 0, bodyHz = 0, bodyRatio = 1, bodyPitchT = .01f, bodyDecay = .2f, bodyAttack = 0, bodyHold = 0, bodyShape = 0;
    float vibHz = 0, vibSemi = 0;
    // modi: parziali sinusoidali (pelli, legni, campane)
    int modes = 0;
    float mHz[8] {}, mAmp[8] {}, mDec[8] {};
    float mRatio = 1, mPitchT = .02f;
    // metallo: oscillatori a onda quadra in passa banda (piatti, campanaccio)
    int metalN = 0;
    float metalHz[12] {};
    float metal = 0, metalBP = 8000, metalQ = 1.2f, metalHP = 5000, metalDecay = .1f, metalAttack = 0;
    float metal2 = 0, metalBP2 = 3400, metalQ2 = .8f;          // seconda banda (corpo del piatto)
    float metalTail = 0, metalTailDecay = .3f;                 // inviluppo a due tempi (campanaccio, piatti)
    // rumore filtrato, anche a raffiche (battito di mani)
    float noise = 0;
    int noiseMode = 2;               // 0 passa basso, 1 passa banda, 2 passa alto
    float noiseHz = 5000, noiseQ = .7f, noiseDecay = .1f, noiseAttack = 0;
    float noise2 = 0;                // secondo strato: cordiera, colpo del battente
    int noise2Mode = 0;
    float noise2Hz = 1500, noise2Q = .7f, noise2Decay = .05f;
    int bursts = 0;
    float burstGap = .01f, burstDecay = .006f, tail = 0, tailDecay = .1f;
    // schiocco iniziale
    float click = 0, clickHz = 3000;
    float drive = 0;
    // convertitore proprio (piatti a 6 bit della 909); 0 = quello della macchina
    int crushBits = 0;
    float crushRate = 0, crushLP = 0;
};

struct Machine
{
    std::string id, name, kind;      // "808", "MACCHINA 808", "ANALOGICA"
    bool pcm = false;                // intonazione che cambia anche la durata, come un campione
    int bits = 0;                    // 0 = nessun convertitore
    bool companded = false;          // 8 bit compressi in scala logaritmica
    float rate = 0, lp = 0;
    std::array<Recipe, numPads> pads;
    bool has (int p) const { return ! pads[(size_t) p].code.empty(); }
};

const std::array<Machine, numMachines>& machines();   // 505 606 626 707 727 808 909
int padForNote (int machine, int note, bool chromatic);

// suono caricato dall'utente (kit): resta di proprieta' del processore
struct Sample { std::vector<float> l, r; double rate = 48000; std::string name; };
int defaultGmNote (int pad);

struct PadParams { float level = .8f, tune = 0, decay = .5f, tone = .5f, pan = 0; };
struct GlobalParams
{
    int machine = 5, pattern = 0;
    bool run = false;
    float tempo = 120, swing = .5f, accent = .5f, volume = .8f, drive = 0;
};
struct Transport { bool hostPlaying = false; double ppq = 0, bpm = 120; };
struct Event { int offset = 0; int pad = 0; float velocity = 1; bool record = false; };

struct Pattern
{
    std::array<std::atomic<uint16_t>, numPads + 1> rows {};
    std::atomic<int> length { 16 }, scale { 0 };     // scala: 1/16, 1/16T, 1/8T, 1/32
    void clear() { for (auto& r : rows) r = 0; length = 16; scale = 0; }
    bool get (int row, int step) const { return (rows[(size_t) row].load() >> step) & 1; }
    void toggle (int row, int step) { rows[(size_t) row].fetch_xor ((uint16_t) (1u << step)); }
    void set (int row, int step, bool on)
    {
        if (on) rows[(size_t) row].fetch_or ((uint16_t) (1u << step));
        else rows[(size_t) row].fetch_and ((uint16_t) ~(1u << step));
    }
};
double stepsPerBeat (int scale);
const char* scaleName (int scale);
struct Factory { const char* name; int length, scale; std::vector<std::pair<int, const char*>> rows; };
const std::vector<Factory>& factoryPatterns();
void loadFactory (std::array<Pattern, numPatterns>& bank);

class Engine
{
public:
    Engine();
    void prepare (double sampleRate);
    void setParams (const GlobalParams& g, const std::array<PadParams, numPads>& p) { gp = g; pp = p; }
    // eventi (pad, MIDI) in ordine di offset; il sequencer aggiunge i suoi passi
    void process (float* L, float* R, int n, const Transport& t, const Event* ev, int numEvents);
    void panic();

    std::array<Pattern, numPatterns> bank;
    std::atomic<int> step { -1 };                   // passo che suona, per il display
    std::array<std::atomic<uint32_t>, numPads> hits {};   // contatore colpi, per i LED dei pad
    std::atomic<float> peak { 0 };
    std::array<std::atomic<const Sample*>, numPads> samples {};   // nullptr = suono della macchina
    bool runningInternally() const { return clockOn && ! followingHost; }
    bool followingHostNow() const { return clockOn && followingHost; }

    // suono di un solo colpo, per esportare il kit in WAV
    static std::vector<float> renderHit (int machine, int pad, const PadParams& p, double sr, float seconds, bool stereoRight = false);

    // una voce: pubblica perché serve anche a bilanciare il kit e a esportarlo
    struct Svf
    {
        float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
        void set (float fc, float q, float sr);
        void reset() { ic1 = ic2 = 0; }
        void run (float x, float& lp, float& bp, float& hp);
    };
    struct Voice
    {
        const Recipe* r = nullptr;
        const Machine* m = nullptr;
        bool active = false;
        int pad = 0;
        double t = 0;
        float sr = 48000, ratio = 1, speed = 1, dec = 1, toneMul = 1, clickMul = 1, gain = 0, gl = 0, gr = 0;
        float fade = 1, fadeStep = 0, life = 1;
        double bodyPh = 0, mPh[8] {}, metPh[12] {};
        Svf metBp, metBp2, metHp, noiseF, noise2F, post;
        uint32_t rng = 1;
        int bits = 0; bool comp = false; float rate = 0, crPh = 0, hold = 0, pre1 = 0, pre2 = 0, preA = 0;
        uint64_t order = 0;
        int chokeGroup = 0;
        // riproduzione di un suono caricato
        const Sample* smp = nullptr;
        double pos = 0, step = 1;
        float envTau = 0, lpA = 1, hpAmt = 0, lpL = 0, lpR = 0, hpL = 0, hpR = 0;
        void startSample (const Sample&, int pad, const PadParams&, float gain, float sr, int choke);
        void tickSample (float& l, float& r);
        void start (const Machine&, const Recipe&, int pad, const PadParams&, float gain, float sr, uint32_t seed);
        float tick();
    };
private:
    void trigger (int pad, float velocity, bool accent);
    void renderVoices (float* L, float* R, int n);
    void recordAt (int pad, double stepPos);

    double sr = 48000;
    GlobalParams gp;
    std::array<PadParams, numPads> pp {};
    std::array<Voice, 48> voices {};
    uint64_t counter = 0;
    uint32_t seed = 12345;
    bool clockOn = false, followingHost = false, lastHostPlaying = false;
    double internalPpq = 0, lastPpq = 0;
    long long lastStepIndex = -1;
    std::array<int, numPads> skipStep {};
    float driveState = 0;
};
}
