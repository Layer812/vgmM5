// Cardputer FIX9: ORIGINAL R6 YM2413 code in a separate namespace.
// The exact cardputer/src/fm_engine.c and its matching header remain unchanged.
// Only this wrapper is compiled; the old shared FM globals stay isolated.
#define g_fm_engine r6_opll_legacy_unused_global
#define fm_engine_init r6_opll_internal_init
#define fm_engine_tick r6_opll_internal_tick
#define fm_engine_write_ym2151 r6_opll_internal_write_ym2151
#define fm_engine_write_ym2612 r6_opll_internal_write_ym2612
#define fm_engine_write_opl r6_opll_internal_write_opl
#define fm_engine_synthesize_tick r6_opll_internal_synthesize_tick
#define fm_engine_synthesize_ym2151_tick r6_opll_internal_synthesize_ym2151_tick
#define fm_engine_register_write r6_opll_internal_register_write
#include "fm_engine.c"

// The R6 source owns its own FMSoundEngine data structure. This interface
// never exposes it to vgmM5lib (whose engine struct has since changed).
static FMSoundEngine r6_opll_legacy_engine;
void r6_opll_compat_init(uint32_t output_hz, uint32_t chip_hz) {
    r6_opll_internal_init(&r6_opll_legacy_engine, output_hz,
                          chip_hz, CHIP_YM2413);
}
void r6_opll_compat_write(uint8_t reg, uint8_t data) {
    r6_opll_internal_register_write(&r6_opll_legacy_engine, reg, data);
}
void r6_opll_compat_tick(int32_t* left, int32_t* right) {
    r6_opll_internal_tick(&r6_opll_legacy_engine, left, right);
}
