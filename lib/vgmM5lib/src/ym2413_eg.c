#if defined(__GNUC__)
#if defined(VGMM5_CARDPUTER_OPLL_FAST_FLOAT)
/* FIX7: Cardputer native YM2413 hot loops only. Keep IEEE rounding;
 * -ffast-math remains forbidden to preserve the golden FIX6 WAV PCM. */
#pragma GCC optimize ("O3")
#else
#pragma GCC optimize ("O2")
#endif
#endif
#include "ym2413_eg.h"
#include <string.h>
#include <math.h>
static const uint8_t decay_steps[4][8] = {
    {0,1,0,1,0,1,0,1}, {0,1,0,1,1,1,0,1},
    {0,1,1,1,0,1,1,1}, {0,1,1,1,1,1,1,1}
};
static unsigned eg_rate_high(unsigned base, unsigned rks);
/* 128-value static attenuation lookup: no pow() in the 50kHz/native EG path.
 * The same 0.375 dB level steps are preserved exactly (apart from the
 * one-time initialization rounding inherent to double). */
#if defined(VGMM5_CARDPUTER_OPLL_FAST_FLOAT)
/* Fixed amplitude ROM: exactly 128 dB steps, rounded to float at compile
 * time. This avoids 124 libm pow() calls on the first played note, and uses
 * hardware float in the ~900k EG slot steps per second on ESP32-S3. */
static const opll_amp_t eg_amplitude_table[128] = {
    1.00000000f, 0.957745235f, 0.917275935f, 0.878516656f, 0.841395142f, 0.805842188f, 0.771791516f, 0.739179647f,
    0.707945784f, 0.678031702f, 0.649381632f, 0.621942163f, 0.595662144f, 0.570492580f, 0.546386550f, 0.523299115f,
    0.501187234f, 0.480009685f, 0.459726989f, 0.440301333f, 0.421696503f, 0.403877817f, 0.386812055f, 0.370467402f,
    0.354813389f, 0.339820833f, 0.325461783f, 0.311709472f, 0.298538262f, 0.285923598f, 0.273841963f, 0.262270836f,
    0.251188643f, 0.240574726f, 0.230409298f, 0.220673407f, 0.211348904f, 0.202418406f, 0.193865264f, 0.185673532f,
    0.177827941f, 0.170313863f, 0.163117291f, 0.156224808f, 0.149623566f, 0.143301257f, 0.137246096f, 0.131446795f,
    0.125892541f, 0.120572981f, 0.115478198f, 0.110598694f, 0.105925373f, 0.101449521f, 0.0971627952f, 0.0930572041f,
    0.0891250938f, 0.0853591339f, 0.0817523038f, 0.0782978794f, 0.0749894209f, 0.0718207606f, 0.0687859912f, 0.0658794553f,
    0.0630957344f, 0.0604296390f, 0.0578761988f, 0.0554306537f, 0.0530884444f, 0.0508452047f, 0.0486967525f, 0.0466390827f,
    0.0446683592f, 0.0427809082f, 0.0409732110f, 0.0392418976f, 0.0375837404f, 0.0359956483f, 0.0344746607f, 0.0330179420f,
    0.0316227766f, 0.0302865636f, 0.0290068120f, 0.0277811360f, 0.0266072506f, 0.0254829675f, 0.0244061907f, 0.0233749128f,
    0.0223872114f, 0.0214412450f, 0.0205352503f, 0.0196675381f, 0.0188364909f, 0.0180405594f, 0.0172782598f, 0.0165481710f,
    0.0158489319f, 0.0151792390f, 0.0145378439f, 0.0139235507f, 0.0133352143f, 0.0127717380f, 0.0122320712f, 0.0117152079f,
    0.0112201845f, 0.0107460783f, 0.0102920053f, 0.00985711901f, 0.00944060876f, 0.00904169806f, 0.00865964323f, 0.00829373204f,
    0.00794328235f, 0.00760764082f, 0.00728618175f, 0.00697830585f, 0.00668343918f, 0.00640103202f, 0.00613055792f, 0.00587151264f,
    0.00562341325f, 0.00538579725f, 0.00515822165f, 0.00494026221f, 0.0f, 0.0f, 0.0f, 0.0f
};
static inline opll_amp_t to_amplitude(uint8_t a) {
    return eg_amplitude_table[a & 127u];
}
#else
static double eg_amplitude_table[128];
static int eg_amplitude_ready;
static double to_amplitude(uint8_t a) {
    if (!eg_amplitude_ready) {
        for (unsigned i=0;i<124u;i++)
            eg_amplitude_table[i]=pow(10.0,-(double)i*0.375/20.0);
        for (unsigned i=124u;i<128u;i++)eg_amplitude_table[i]=0.0;
        eg_amplitude_ready=1;
    }
    return eg_amplitude_table[a&127u];
}
#endif
void opll_eg_init(opll_eg *e, uint8_t ar, uint8_t dr, uint8_t sl, uint8_t rr, uint8_t sustained, uint8_t sus, uint8_t rks) {
    memset(e,0,sizeof(*e));
    e->phase=OPLL_EG_OFF; e->attenuation=127;
    e->rate_ar=ar&15; e->rate_dr=dr&15; e->sustain_level=sl&15;
    e->rate_rr=rr&15; e->sustained=sustained!=0; e->sus=sus!=0;
    e->rks=rks>15?15:rks;
}
/* YM2413 does not jump directly to ATTACK on a rising key edge.
 * It enters DAMP at rate 12 to quiet a preceding note without discontinuous
 * instant-mute before (re)starting the oscillator envelope. */
void opll_eg_key_on(opll_eg *e) {
    e->phase=OPLL_EG_DAMP;
}
/* emu2413 slotOff() changes the envelope state to RELEASE when an
 * independently releasable slot loses its key, even if fully attenuated. */
void opll_eg_key_off(opll_eg *e) {e->phase=OPLL_EG_RELEASE;}
/* STAGE 7: reference-informed EG rate/counter rules.
 * rks: 4-bit key scale value, upper 2 bits adjust rate, lower 2
 * select one of four increment sequences (emu2413 get_parameter_rate).
 * This laboratory module is NOT yet the sound-producing PCM path.
 */
static unsigned eg_rate_high(unsigned base, unsigned rks) {
    /* emu2413: a zero parameter rate stays zero regardless of RKS.
     * Previously high-key notes incorrectly advanced AR/DR/RR=0. */
    if (base == 0u) return 0u;
    unsigned hi = base + (rks >> 2);
    return hi > 15 ? 15 : hi;
}
static unsigned eg_rate_shift(unsigned hi, int attack) {
    if (attack) return (hi > 0 && hi < 12) ? (13 - hi) : 0;
    return hi < 13 ? (13 - hi) : 0;
}
static unsigned eg_attack_step(unsigned hi, unsigned lo, unsigned counter, unsigned shift) {
    unsigned index;
    if (hi == 0 || hi == 15) return 0;
    if (hi >= 12) {
        index = (counter & 12u) >> 1;
        return (16u - hi) - decay_steps[lo][index];
    }
    index = counter >> shift;
    return decay_steps[lo][index & 7u] ? 4u : 0u;
}
static unsigned eg_decay_step(unsigned hi, unsigned lo, unsigned counter, unsigned shift) {
    unsigned index;
    if (hi == 0) return 0;
    if (hi == 13) {
        index = ((counter & 12u) >> 1) | (counter & 1u);
        return decay_steps[lo][index];
    }
    if (hi == 14) {
        index = (counter & 12u) >> 1;
        return decay_steps[lo][index] + 1u;
    }
    if (hi == 15) return 2;
    index = counter >> shift;
    return decay_steps[lo][index & 7u];
}
static void advance_one_tick(opll_eg *e) {
    ++e->counter;
    if (e->phase == OPLL_EG_OFF) return;
    unsigned base = e->phase == OPLL_EG_ATTACK ? e->rate_ar :
                    e->phase == OPLL_EG_DECAY ? e->rate_dr :
                    e->phase == OPLL_EG_RELEASE ? (e->sus ? 5u : (e->sustained ? e->rate_rr : 7u)) :
                    e->phase == OPLL_EG_DAMP ? 12u :
                    e->rate_rr;
    if (e->phase == OPLL_EG_SUSTAIN && e->sustained) return;
    /* Upstream get_parameter_rate() returns 0 for unkeyed normal modulators,
     * regardless of EG state. This does NOT freeze the global EG counter. */
    if (e->force_zero_rate) base = 0u;
    /* Rate zero freezes attenuation steps, not EG state transitions. */
    unsigned hi = eg_rate_high(base, e->rks);
    unsigned lo = e->rks & 3u;
    unsigned shift = eg_rate_shift(hi, e->phase == OPLL_EG_ATTACK);
    unsigned mask = (1u << shift) - 1u;
    if (e->phase == OPLL_EG_ATTACK) {
        if (e->attenuation && hi && (e->counter & mask & ~3u) == 0) {
            unsigned step = eg_attack_step(hi, lo, e->counter, shift);
            if (step) {
                int next = (int)e->attenuation - ((int)e->attenuation >> step) - 1;
                e->attenuation = (uint8_t)(next < 0 ? 0 : next);
            }
        }
        if (e->attenuation == 0) e->phase = OPLL_EG_DECAY;
    } else {
        if (hi && (e->counter & mask) == 0) {
            unsigned value = e->attenuation + eg_decay_step(hi, lo, e->counter, shift);
            e->attenuation = (uint8_t)(value > 127 ? 127 : value);
        }
        int transitioned_from_damp=0;
        if (e->phase == OPLL_EG_DAMP && e->attenuation >= 123 &&
            (e->counter & mask) == 0u) {
            transitioned_from_damp=1;
            if (eg_rate_high(e->rate_ar,e->rks) == 15u) {
                e->attenuation = 0u;
                e->phase = OPLL_EG_DECAY;
            } else {
                e->phase = OPLL_EG_ATTACK;
            }
        }
        if (!transitioned_from_damp && e->phase == OPLL_EG_DECAY &&
            (e->attenuation >> 3) == e->sustain_level)
            e->phase = OPLL_EG_SUSTAIN;
        /* emu2413 retains the actual RELEASE/SUSTAIN state even when the
         * attenuator reaches 127. No hardware OFF transition occurs here. */
    }
}
opll_amp_t opll_eg_tick(opll_eg *e, uint32_t clock, uint32_t sample_rate) {
    if(!sample_rate)return 0;
    e->amplitude_previous=e->amplitude_target;
    /* Each EG subcycle is nominally clock/72, not one tick per 32 host samples. */
    e->clock_accum+=(uint64_t)clock;
    uint64_t divisor=(uint64_t)72*sample_rate;
    while(e->clock_accum>=divisor){e->clock_accum-=divisor;advance_one_tick(e);}
    e->amplitude_target=to_amplitude(e->attenuation);
    return e->amplitude_target;
}
#if defined(VGMM5_CARDPUTER_OPLL_FAST_FLOAT)
void opll_eg_step_native(opll_eg *e) {
    e->amplitude_previous=e->amplitude_target;
    advance_one_tick(e);
    e->amplitude_target=to_amplitude(e->attenuation);
}
#endif
opll_amp_t opll_eg_tick_native(opll_eg *e) {
#if defined(VGMM5_CARDPUTER_OPLL_FAST_FLOAT)
    opll_eg_step_native(e);
#else
    e->amplitude_previous=e->amplitude_target;
    advance_one_tick(e);
    e->amplitude_target=to_amplitude(e->attenuation);
#endif
    return e->amplitude_target;
}
opll_amp_t opll_eg_smooth_view(const opll_eg *e,opll_amp_t fraction) {
    if (fraction < (opll_amp_t)0) fraction = (opll_amp_t)0;
    if (fraction > (opll_amp_t)1) fraction = (opll_amp_t)1;
    return e->amplitude_previous+(e->amplitude_target-e->amplitude_previous)*fraction;
}
