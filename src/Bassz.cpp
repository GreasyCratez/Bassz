// GreasyCratez Bassz: an electric bass with its amplifier. No samples, no captured impulses.
//
// Signal flow:
//   keys, chord pads, the drawn neck, or the players (GROOVE, WALK, SONG)
//     -> BassPlayer (src/bz_player.h): which string and fret, plucked, picked, slapped, popped, tapped, slid or hammered
//     -> BassStrings (src/bz_strings.h): four waveguide strings that really hit their frets (or a smooth fretless board)
//     -> BassPickups (src/bz_pickup.h): one of eight pickups, blended between two places you can slide; preamp; compressor
//     -> Amp (src/bz_amp.h): tube or transistor stages, the real tone stack, a power amp with a sagging supply
//     -> Cab (src/bz_amp.h): loudspeaker and box, two microphones, and the clean signal beside them -> Volume -> out
//
// The parameter list lives in tools/panel.py (it writes src/gp_params.h); ids and order are permanent once released.
// Parameter 0 is Volume because the MPC nudges parameter 0 on every load. The last eleven only drive the picture.
#include "bz_bass.h"
#include "bz_pickup.h"
#include "bz_amp.h"
#include "bz_grooves.h"
#include "gc_preset_report.h"

using namespace gp;

class Bassz : public gz::Bass
{
public:
    Bassz() : gz::Bass(info(), kGrooves, kGrooveCount, kgrooveon) { bank_ = gz::cabBank(44100); }

    void prepare(double rate, int block) override
    {
        bank_.store(gz::cabBank(rate));                                // built here, never in process()
        gz::Bass::prepare(rate, block);
    }

protected:
    static mpc::PluginInfo info()
    {
        mpc::PluginInfo i;
        i.name = "Bassz"; i.vendor = "GreasyCratez"; i.isInstrument = true;
        i.uniqueId = MPC_FOURCC('B', 's', 's', 'z');
        i.version = 2010;                                              // 0.2.1 = X*10000 + Y*1000 + Z*10
        i.numInputs = 0; i.numOutputs = 2; i.tailSamples = 441000;
        return i;
    }
    void begin(float fs) override
    {
        pickups_.prepare(fs); amp_.prepare(fs); cab_.prepare(fs, bank_.load());
        on_ = -1; blend_ = -1; tick_ = 0; still_ = 0; at_ = 0; std::memset(late_, 0, sizeof late_);
    }
    void technique(const float* p, gz::BassHands& h) override
    {
        static const gz::HandKind kinds[5] = { gz::kFingers, gz::kPlectrum, gz::kSlapHand, gz::kThumbHand, gz::kTapHand };
        h.hand = kinds[gz::pick(p[khand], 5)];
        h.popFrom = gz::pick(p[kpops], 4);
    }
    void derive(const float* p) override
    {
        gz::BassPickupSet s;
        s.type = gz::pick(p[kpickup], gz::kBassPickups); s.balance = p[kbalance] * 0.01f; s.tone = p[ktone] * 0.01f; s.cable = p[kcable] * 0.01f;
        s.neck = p[kneckat] * 0.01f; s.bridge = p[kbridgeat] * 0.01f; s.flip = p[kphase] > 0.5f; s.level = p[klevel] * 0.01f;
        s.low = p[kplow]; s.high = p[kphigh]; s.comp = p[kcomp] * 0.01f; s.attack = p[kattack] * 0.01f;
        pickups_.set(s);
        set_.model = gz::pick(p[kamp], gz::kAmps);
        set_.gain = p[kgain] * 0.01f; set_.master = p[kmaster] * 0.01f; set_.sag = p[ksag] * 0.01f;
        set_.bass = p[kbass] * 0.01f; set_.middle = p[kmiddle] * 0.01f; set_.treble = p[ktreble] * 0.01f; set_.presence = p[kpresence] * 0.01f;
        cset_.amp = set_.model;
        cset_.cab = gz::pick(p[kcab], gz::kCabs); cset_.mic = p[kmic] * 0.01f; cset_.air = p[kair] * 0.01f; cset_.wild = p[kwild] * 0.01f;
        cset_.thump = p[kthump] * 0.01f;
        want_ = p[kampon] > 0.5f ? 1.0f : 0.0f; blendTo_ = p[kclean] * 0.01f;
        if (on_ < 0) on_ = want_;
        if (blend_ < 0) blend_ = blendTo_;
    }
    void voice(float* l, float* r, int n) override
    {
        if (strings_.count()) still_ = 0;
        else if (still_ < (int)(0.6f * fs_)) still_ += n;              // nothing rings and the room has died away: rest
        else { for (int i = 0; i < n; ++i) l[i] = r[i] = 0; return; }
        for (int i = 0; i < n; ++i)
        {
            if (tick_-- <= 0) { tick_ = 31; amp_.set(set_); cab_.set(cset_); }
            if (strings_.count()) strings_.run();
            neck_ += 0.002f * ((feel_.fretless ? 1.0f : 0.5f) - neck_);          // a smooth board takes some of the swing: give it back
            const float x = neck_ * pickups_.run(strings_) + handNoise() * 0.5f;
            strings_.settled();
            on_ += 0.003f * (want_ - on_); blend_ += 0.001f * (blendTo_ - blend_);
            late_[at_] = x;                                            // the clean signal waits for the amp's oversampling
            const float dry = late_[(at_ + kLate - gz::Amp::kLatency) & (kLate - 1)];
            at_ = (at_ + 1) & (kLate - 1);
            float a = dry, b = dry;
            if (on_ > 0.001f)
            {
                a = b = amp_.run(x);
                cab_.run(a, b, false);
                // even power to the two paths, and the clean one does not thicken the bottom twice
                const float c = on_ * (1 - blend_), d = 1 - c;
                a = c * a + d * dry; b = c * b + d * dry;
            }
            l[i] = 1.9f * a; r[i] = 1.9f * b;
        }
    }
    void flush() override { cab_.flush(); pickups_.flush(); }
    int glow() override { return on_ > 0.5f ? std::min(7, 1 + (int)(amp_.supply() * 9)) : 0; }

private:
    static constexpr int kLate = 32;
    gz::BassPickups pickups_;
    gz::Amp amp_;
    gz::Cab cab_;
    gz::AmpSet set_;
    gz::CabSet cset_;
    std::atomic<const gz::CabBank*> bank_{ nullptr };
    float neck_ = 0.5f, want_ = 1, on_ = -1, blend_ = -1, blendTo_ = 0, late_[kLate] = {};
    int tick_ = 0, still_ = 0, at_ = 0;
};
GC_PLUGIN_ENTRY(Bassz)
