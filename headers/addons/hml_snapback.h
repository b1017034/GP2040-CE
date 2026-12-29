// Snapback filter: cuts the bounce past center after a stick is let go.
// Modelled on the documented behaviour of FireBird's filter: predict the bounce
// range from the flick, then cut input inside it for a set time.
// No Pico dependencies, so it can be tested on the host.
#ifndef _HML_SNAPBACK_H_
#define _HML_SNAPBACK_H_

#include <cmath>
#include <cstdint>

// The peak of each side fades with this time constant, so at the center
// crossing it is large after a release and small after a slow move.
#define HML_SNAP_PEAK_TAU_MS 30.0f
// Predicted ranges below this are left alone (fine aim, noise at rest)
#define HML_SNAP_MIN_RANGE 0.03f
// The other axis is this far out and not falling: the stick is being rolled,
// not let go
#define HML_SNAP_OTHER_MAX 0.4f
#define HML_SNAP_OTHER_HELD 0.9f
// A negative RC strength moves the filtered value ahead of the stick
#define HML_SNAP_OTHER_MIN_V 0.15f

struct HMLSnapAxis {
    float peakPos = 0.0f;
    float peakNeg = 0.0f;
    float prev = 0.0f;       // last filter input, for the crossing edge
    float range = 0.0f;      // predicted bounce range of the open window
    float timeLeftMs = 0.0f;
    int8_t side = 0;         // side the stick was let go from, 0 = no window
    bool crossed = false;    // the raw stick has passed center
};

// strength 1..100. 20 covers a bounce of about half the flick for 40 ms, 100
// all of it for 80 ms.
struct HMLSnapParams {
    float gain;
    float timeMs;
    explicit HMLSnapParams(float strength) :
        gain(strength <= 20.0f ? strength * 0.035f : 0.7f + (strength - 20.0f) * 0.00375f),
        timeMs(30.0f + strength * 0.5f) {}
};

// v, vOther: this and the other axis after the RC filter. raw, rawOther: before
// it; a negative RC strength exaggerates the bounce, so the decision is
// made on the raw stick.
static inline __attribute__((always_inline)) float hmlSnapback(HMLSnapAxis& a, const HMLSnapParams& p,
        float v, float raw, float vOther, float rawOther, const HMLSnapAxis& other, float dtMs) {
    float keep = 1.0f - dtMs * (1.0f / HML_SNAP_PEAK_TAU_MS);
    if (keep < 0.0f) keep = 0.0f;
    a.peakPos = (raw > a.peakPos * keep) ? raw : a.peakPos * keep;
    a.peakNeg = (-raw > a.peakNeg * keep) ? -raw : a.peakNeg * keep;

    const float otherOut = fabsf(rawOther);
    const float otherPeak = rawOther > 0.0f ? other.peakPos : other.peakNeg;
    const bool rolling = otherOut > HML_SNAP_OTHER_MAX && otherOut > otherPeak * HML_SNAP_OTHER_HELD
        && (rawOther > 0.0f ? vOther : -vOther) > HML_SNAP_OTHER_MIN_V;
    if (a.side == 0) {
        int8_t from = (a.prev > 0.0f && v <= 0.0f) ? 1 : (a.prev < 0.0f && v >= 0.0f) ? -1 : 0;
        if (from != 0) {
            float range = (from > 0 ? a.peakPos : a.peakNeg) * p.gain;
            if (range >= HML_SNAP_MIN_RANGE) {
                a.side = from;
                a.range = range;
                a.timeLeftMs = p.timeMs;
                a.crossed = false;
            }
        }
    }
    a.prev = v;
    if (a.side == 0) return v;

    const float rawSide = raw * (float)a.side; // > 0: still on the side it came from
    if (rawSide <= 0.0f) a.crossed = true;
    if (a.crossed) a.timeLeftMs -= dtMs;       // the time runs from the real crossing
    const bool pushedAcross = rawSide < -a.range;
    const bool pushedBack = rawSide > a.range && v * (float)a.side > 0.0f;
    if (pushedAcross || pushedBack || a.timeLeftMs <= 0.0f) {
        a.side = 0;
        return v;
    }
    return rolling ? v : 0.0f;
}

#endif
