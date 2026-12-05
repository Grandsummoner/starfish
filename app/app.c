/* SPDX-License-Identifier: MPL-2.0 */
#include "fastmath.h"
#include "dsp.h"
#include "presets_rom.h"

#define SET_MAGIC      0x5354533Au
#define BANKX_MAGIC    0x53545832u
#define SYNTH_LOOP_MAX 256u
#define BOOT_SPLASH_MS 3400u

enum {
    PAGE_HOME = 0, PAGE_FX, PAGE_SEL, PAGE_ENV, PAGE_LFO, PAGE_EDIT,
    PAGE_GLO, PAGE_ARP, PAGE_SEQ, PAGE_SAVE, PAGE_RAND_ASK, PAGE_BLE, PAGE_RESET,
    PAGE_REC
};

enum {
    HUD_NONE = 0, HUD_BANK, HUD_PRESET, HUD_DRUMKIT, HUD_PARAM, HUD_BADGE
};

enum {
    CONF_NONE = 0, CONF_SAVE, CONF_RESET, CONF_RAND_LEAVE, CONF_CLEAR_LOOP
};

/* Simulator OLED Colors (RGB565 matched to Fm1BasePanel.tsx) */
#define COL_BG       RGB(7, 9, 14)
#define COL_BG_HUD   RGB(11, 17, 28)
#define COL_TOPBAR   RGB(13, 19, 31)
#define COL_DOCK     RGB(13, 19, 32)
#define COL_CELL     RGB(20, 27, 41)
#define COL_BAR_BG   RGB(30, 41, 59)
#define COL_SLATE_D  RGB(51, 65, 85)
#define COL_DIM      RGB(71, 85, 105)
#define COL_MUTED    RGB(100, 116, 139)
#define COL_LABEL    RGB(148, 163, 184)
#define COL_LIGHT    RGB(203, 213, 225)
#define COL_TEXT_HI  RGB(248, 250, 252)
#define COL_CYAN     RGB(34, 211, 238)
#define COL_CYAN_DIM RGB(14, 72, 92)
#define COL_AMBER    RGB(251, 191, 36)
#define COL_AMB_DIM  RGB(84, 65, 18)
#define COL_GREEN    RGB(52, 211, 153)
#define COL_GRN_DIM  RGB(16, 74, 56)
#define COL_ORANGE   RGB(249, 115, 22)
#define COL_RED      RGB(239, 68, 68)
#define COL_RED_TXT  RGB(252, 165, 165)
#define COL_RED_DIM  RGB(69, 10, 10)
#define COL_PURPLE   RGB(167, 139, 250)
#define COL_HAIRLINE RGB(32, 41, 58)

typedef struct {
    uint32_t magic;
    uint8_t bank;                       /* 0..7=A..H, 8=I, 9=X */
    uint8_t prog;                       /* 0..127 */
    int8_t octave;                      /* -2..+2 */
    uint8_t palette;                    /* 0..7: MONOLITH..RANDOM */
    uint8_t ble_off;                    /* 0..1 */
    uint16_t bpm;                       /* 1..380 */
    uint8_t swing;                      /* 50..75 (%) */
    uint16_t seq_length;                /* 1..256 (synth up to 16 bars) */
    uint8_t drum_kit;                   /* 0..11 */
    uint8_t synth_vol;                  /* 0..100 */
    uint8_t arp_vol;                    /* 0..100 */
    uint8_t drum_vol;                   /* 0..100 */
    uint8_t duck_amt;                   /* 0..100 */
    uint8_t duck_src;                   /* 0..7 drum voice (0=BD..7=RS) */
    uint16_t duck_rel_ms;               /* 60..480 (default 180) */
    uint8_t prog_vol;                   /* 0..100 */
    uint8_t drum_bus;                   /* 0..5 */
    uint8_t drum_preset;                /* 0..11=presets, 12=CLEAR/CUSTOM */
    uint8_t midi_synth_ch;              /* 0=OMNI, 1..16 */
    uint8_t midi_drum_ch;               /* 0=OFF, 1..16 */
    uint8_t bt_mode;                    /* 0=PC+KYBD, 1=KYBD HOST, 2=PC DEVICE, 3=OFF */
    uint8_t audio_out_mode;             /* 0=AUTO 0dB, 1=LINE -6dB, 2=BOOST +3dB */
    uint8_t scale;                      /* 0..11 */
    uint8_t root;                       /* 0..11 */
    uint8_t chord_mode;                 /* 0..4 */
    uint8_t arp_mode;                   /* 0..8 */
    uint8_t arp_rate;                   /* 0..9 */
    uint8_t arp_octs;                   /* 1..3 */
    uint8_t arp_latch;                  /* 0..1 */
    uint8_t arp_gate;                   /* 20..95 */
    uint8_t arp_density;                /* 10..100 */
    uint8_t arp_accent;                 /* 0..100 */
    uint8_t rand_chaos;                 /* 20..100 */
    uint8_t rand_style;                 /* 0..7 */
    uint8_t voice_mode;                 /* 0=POLY, 1=MONO, 2=LEGATO */
    uint8_t at_dest;                    /* 0=CUTOFF, 1=VIBRATO, 2=RESO, 3=DRIVE, 4=AMP, 5=OFF */
    uint32_t theme_seed;                /* Seed for RANDOM generative theme */
    uint8_t seq_pat[SF_DRUM_VOICES][SF_SEQ_STEPS];
    uint8_t drum_mute;
    int8_t drum_tune[SF_DRUM_VOICES];   /* -12..+12 */
    uint8_t drum_decay[SF_DRUM_VOICES]; /* 25..200 */
    uint8_t drum_tone[SF_DRUM_VOICES];  /* 0..100 */
    uint8_t drum_level[SF_DRUM_VOICES]; /* 0..100 */
    uint8_t euclid_pulses[SF_DRUM_VOICES];
    uint8_t euclid_rot[SF_DRUM_VOICES];
    uint8_t rec_quant;                  /* 1=quantized 16th grid (default), 0=unquantized */
    uint8_t drum_loop_bars;             /* 0=1 BAR (16), 1=2 BAR (32), 2=3 BAR (48), 3=4 BAR (64), 4=SYNC */
    uint8_t drum_bar_lock;              /* 0=FOLLOW (auto-scroll active bar), 1=PINNED (lock to VIEW BAR) */
    uint8_t drum_auto_fill;             /* 0=OFF, 1=LAST BAR, 2=EVERY 4B, 3=EVERY 8B */
    uint8_t rec_count_in;               /* 0=AUTO, 1=1 BAR, 2=OFF */
    uint8_t metro_mode;                 /* 0=OFF, 1=REC, 2=ON */
    uint8_t prog_style;                 /* 0=OFF, 1..16=EDM/Trance styles */
    uint8_t prog_bars;                  /* 4..16 */
    uint8_t prog_voicing;               /* 0=CLOSE, 1=OPEN 5TH, 2=VOICE LD, 3=OCT BASS */
    uint8_t prog_mode;                  /* 0=KEY TRIG, 1=AUTO OVR, 2=AUTO LEAD */
    uint8_t recent_presets[6][2];       /* Last 6 presets {bank, prog} for boot jingle */
    int8_t preset_gain_db[SF_ROM_COUNT + SF_BANK_X_SLOTS]; /* Per-preset -12..+12 dB trim */
    sf_preset_t patch;
} sf_settings_t;

typedef struct {
    uint32_t magic;
    uint8_t used[SF_BANK_X_CHUNK];
    sf_preset_t slots[SF_BANK_X_CHUNK];
} sf_bankx_chunk_t;

_Static_assert(sizeof(sf_settings_t) <= PLAT_STORE_MAX, "sf_settings_t exceeds store object size");
_Static_assert(sizeof(sf_bankx_chunk_t) <= PLAT_STORE_MAX, "sf_bankx_chunk_t exceeds store object size");

typedef struct {
    uint16_t step;
    uint8_t note;
    uint8_t vel;
    uint16_t len_steps;
    uint32_t off_us;
    uint32_t dur_us;
    uint16_t holdoff_ms;
    uint32_t rec_start_ms;
    uint8_t quant;
    uint8_t active_src;                 /* 0=released, 1=panel key, 2=MIDI note */
    uint8_t active_key;
} sf_loop_ev_t;

static sf_settings_t set;
static sf_preset_t patch_baseline;
static uint8_t patch_compare_ab;
static sf_bankx_chunk_t bankx_chunks[3] PLAT_POOL;
static sf_engine_cfg_t eng;
static sf_dsp_vis_t vis;

static volatile uint8_t seq_playing;
static volatile uint16_t seq_step;
static volatile uint32_t seq_total_steps;
static volatile uint32_t tick_acc_us;
static volatile uint32_t loop_cycle_us;
static volatile uint32_t rec_tick_ms;
static volatile uint8_t count_in_active;
static volatile uint8_t count_in_beat;
static volatile uint32_t count_in_acc_us;
static volatile uint8_t arp_active;
static volatile uint8_t arp_auto_by_latch;
static volatile uint8_t arp_held[NKEYS];
static volatile uint8_t arp_latch_buf[NKEYS];
static volatile uint32_t arp_midi_mask[4];
static volatile uint32_t arp_midi_latch_mask[4];
static volatile uint16_t arp_order_buf[24];
static volatile uint8_t arp_order_cnt;
static volatile int8_t arp_cur_note = -1;
static volatile uint8_t arp_pos;
static volatile uint8_t arp_walk_idx;
static volatile uint8_t arp_dir_dn;
static volatile uint32_t arp_tick_us;
static volatile uint32_t arp_gate_us;
static volatile uint32_t arp_rot_ms;
static volatile uint8_t arp_rot_offset;
static volatile uint32_t arp_trig_seq;
static volatile uint8_t arp_led_reset_req;
static volatile uint32_t arp_grid_step;
static volatile uint8_t arp_sync_armed;
static volatile uint8_t arp_prev_seq_play;
static volatile uint8_t arp_prev_rate;
static int8_t cur_patch_gain_db;

static sf_loop_ev_t synth_loop[SYNTH_LOOP_MAX] PLAT_POOL;
static volatile uint16_t synth_loop_cnt;
static volatile uint16_t loop_holdoff_ticks;
static volatile uint8_t loop_has_unquant;
static volatile uint8_t rec_armed;
static volatile uint8_t loop_play_active[SF_MAX_VOICES];
static volatile uint8_t loop_play_note[SF_MAX_VOICES];
static volatile uint32_t loop_play_rem_us[SF_MAX_VOICES];
static volatile uint32_t panel_held_mask;
typedef struct {
    uint8_t active;
    uint8_t in_note;
    uint8_t cnt;
    uint8_t notes[4];
} sf_midi_slot_t;
static sf_midi_slot_t midi_live_slots[32];
static volatile uint8_t midi_live_cnt;

static volatile uint8_t prog_active;
static volatile uint8_t prog_cur_bar;
static volatile uint8_t prog_cur_step;
static volatile uint8_t prog_prev_seq_play;
static volatile uint32_t prog_free_step_us;
static volatile uint32_t prog_free_step;
static volatile int8_t prog_transpose;
static volatile uint8_t prog_held_notes[6];
static volatile uint8_t prog_held_cnt;
static volatile uint16_t prog_held_rem_steps;
static volatile uint32_t prog_free_rem_us;
static volatile uint8_t prog_trig_key_cnt;
static uint8_t prog_panel_held[NKEYS];
static uint32_t prog_midi_mask[4];
static uint8_t live_mutes;

static uint8_t seq_fill_mask;
static uint32_t seq_fill_tick_us;
static uint8_t seq_fill_sub;
static uint8_t seq_perf_used;
static uint8_t auto_fill_step15;
static uint32_t auto_fill_tick_us;

typedef struct {
    uint8_t valid;
    sf_preset_t patch;
    int8_t cur_patch_gain_db;
    uint16_t bpm;
    uint8_t swing;
    uint8_t root;
    uint8_t scale;
    uint8_t chord_mode;
    uint8_t voice_mode;
    uint8_t at_dest;
    uint8_t synth_vol;
    uint8_t prog_vol;
    uint8_t arp_vol;
    uint8_t drum_vol;
    uint8_t duck_amt;
    uint8_t duck_src;
    uint16_t duck_rel_ms;
    uint8_t drum_kit;
    uint8_t drum_bus;
    uint8_t drum_mute;
    int8_t drum_tune[SF_DRUM_VOICES];
    uint8_t drum_decay[SF_DRUM_VOICES];
    uint8_t drum_tone[SF_DRUM_VOICES];
    uint8_t drum_level[SF_DRUM_VOICES];
    uint8_t arp_active;
    uint8_t arp_mode;
    uint8_t arp_rate;
    uint8_t arp_octs;
    uint8_t arp_latch;
    uint8_t arp_gate;
    uint8_t arp_density;
    uint8_t arp_accent;
    uint8_t prog_active;
    uint8_t prog_style;
    uint8_t prog_bars;
    uint8_t prog_voicing;
    uint8_t prog_mode;
} sf_mem_snap_t;
static sf_mem_snap_t mem_snap;

static uint8_t set_dirty;
static uint8_t drum_store_dirty;
static uint32_t drum_edit_ms;
static uint8_t unsaved_random;
static uint8_t rand_origin_bank;
static uint8_t rand_origin_prog;
static uint8_t pending_nav_dir;
static int8_t pending_nav_delta;
static uint16_t rand_count;
static uint8_t target_bankx_slot;
static volatile uint8_t backup_hold;
static uint32_t rand_seed = 0x9E3779B9u;

static const uint8_t PAGE_SUBS[14] = {3u, 3u, 2u, 2u, 3u, 3u, 4u, 3u, 4u, 1u, 1u, 1u, 1u, 1u};
static const char *const BANK_CHAR = "ABCDEFGHIX";
static const char *const BANK_SUBS[10] = {
    "PADS & ATMOS", "LEADS & MONO", "BASS & ACID", "PLUCKS & BELL",
    "KEYS & CHORDS", "ARP & MOTION", "WOBBLE & DUB", "FX & CINEMA",
    "STARFISH ORIGINALS", "USER PRESETS"
};
static const uint8_t OSC_ORDER[SF_NOSC] = {
    SF_OSC_HYPERSAW, SF_OSC_SAW, SF_OSC_PULSE, SF_OSC_WT, SF_OSC_SYNC, SF_OSC_TRI
};
static const char *const OSC_NAMES[SF_NOSC] = {"HYPERSAW", "SAW", "PWM", "TRIANGLE", "SYNC", "WAVETABL"};
static const char *const SUB_NAMES[3] = {"SQUARE", "SINE", "SAWTOOTH"};
static const char *const FLT_NAMES[4] = {"LOWPASS", "BANDPASS", "HIGHPASS", "NOTCH"};
static const char *const FLT_SHORT[4] = {"LP", "BP", "HP", "BS"};
static const char *const ROUTE_NAMES[3] = {"SERIAL", "PARALLEL", "SPLIT"};
static const char *const SAT_NAMES[4] = {"SOFT", "TUBE", "HARD", "OFF"};
static const char *const CAT_NAMES[10] = {
    "LEAD", "BASS", "PAD", "PLUCK", "SYNC", "KEYS", "WOBBLE", "FX", "CHORD", "ATMOS"
};
static const char *const LFO_NAMES[SF_NLFO_DEST] = {
    "FLT1 CUTOFF", "FLT2 CUTOFF", "RESONANCE", "PITCH", "PANNING", "SPREAD", "AMP LEVEL",
    "SHIMMER", "CLOUD", "DELAY", "REVERB", "PW / WT", "OSC2 DETUNE", "FM AMT", "RING MOD", "DRIVE"
};
static const char *const LFO_SHAPES[4] = {"SINE", "TRIANGLE", "SAWTOOTH", "SQUARE"};
static const char *const THEME_NAMES[8] = {
    "MONOLITH", "ABYSSAL", "EMERALD", "SOLARIS", "CORALTID", "VAPOR", "PRISM", "RANDOM"
};
static const char *const THEME_SHORT[8] = {
    "MONO", "ABYS", "EMRL", "SOLR", "CORL", "VAPR", "PRSM", "RND*"
};
static const char *const VOICE_MODE_NAMES[3] = {"POLY", "MONO", "LEGATO"};
static const char *const AT_DEST_NAMES[6] = {"CUTOFF", "VIBRATO", "RESO", "DRIVE", "AMP", "OFF"};
static const char *const DRUM_LOOP_NAMES[5] = {"1 BAR (16)", "2 BAR (32)", "3 BAR (48)", "4 BAR (64)", "SYNC SEQ"};
static const char *const AUTO_FILL_NAMES[4] = {"OFF", "LAST BAR", "EVERY 4B", "EVERY 8B"};
static const char *const COUNT_IN_NAMES[3] = {"AUTO", "1 BAR", "OFF"};
static const char *const METRO_NAMES[3] = {"OFF", "REC", "ON"};
static const char *const DRUM_PAT_NAMES[13] = {
    "TECHNO", "HOUSE", "ELECTRO", "BREAK", "ACID", "TRAP",
    "DNB", "DUBSTEP", "SYNTHWAV", "AFROBEAT", "MINIMAL", "GARAGE", "CUSTOM"
};
static const char *const SCALE_NAMES[SF_NSCALE] = {
    "CHROMATIC", "MAJOR", "NAT MINOR", "HARM MIN", "MEL MIN", "DORIAN",
    "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "LOCRIAN", "MAJ PENT", "MIN PENT"
};
static const char *const CHORD_NAMES[SF_NCHORD] = {"OFF", "OCTAVE", "FIFTH", "MINOR 7", "MAJOR 7"};
static const char *const ARP_MODE_NAMES[SF_NARP_MODE] = {
    "UP", "DOWN", "UP/DN", "RAND", "RND WLK", "ORDER", "ROTATE(S)", "ROTATE(M)", "ROTATE(F)"
};
static const char *const ARP_RATE_NAMES[SF_NARP_RATE] = {"1/4", "1/4T", "1/8", "1/8D", "1/8T", "1/16", "1/16D", "1/16T", "1/32", "1/32T"};
static const char *const DLY_SYNC_NAMES[6] = {"SYNC 1/16", "SYNC 1/8T", "SYNC 1/8", "SYNC 1/8D", "SYNC 1/4", "SYNC 1/4D"};
static const char *const BT_MODE_NAMES[4] = {"PC + KYBD", "KYBD HOST", "PC DEVICE", "OFF"};
static const char *const BT_MODE_DESC[4] = {
    "BT MIDI: PC + KYBD", "BT MIDI: KYBD IN", "BT MIDI: TO/FROM PC", "BT: RADIO OFF"
};
static const char *const OUT_MODE_NAMES[3] = {"AUTO 0dB", "LINE -6dB", "BOOST +3dB"};
static const char *const KIT_NAMES[SF_DRUM_KITS] = {
    "EDM BIG ROOM", "UPLIFT TRANCE", "HOUSE CLASSIC", "TECHNO DRIVING",
    "FUTURE RAVE", "PSYTRANCE", "PROGRESSIVE", "ACID RAVE",
    "MELODIC TECH", "DUBSTEP / BASS", "HARDSTYLE", "DNB / BREAK"
};
static const char *const KIT_SUBS[SF_DRUM_KITS] = {
    "FESTIVAL SUB + CLAP", "UPLIFTING CLUB PUNCH", "CHICAGO CLUB GROOVE", "WAREHOUSE PUNCH + PERC",
    "MAINSTAGE SUB + SNAP", "LASER KICK + PSY PERC", "DEEP WARM MELODIC", "SQUELCH + CLUB CRUNCH",
    "TIGHT PUNCH + CRISP HAT", "HEAVY SUB + CRACK SNARE", "CRUNCH KICK + RAVE CLAP", "SNAPPY BREAK + TIGHT SUB"
};
static const char *const DRUM_NAMES[SF_DRUM_VOICES] = {
    "BD", "SD", "CH", "OH", "CP", "TM", "RD", "RS"
};
static const char *const BUS_NAMES[SF_NBUS] = {
    "CLEAN PCM", "WARM CONSOLE", "PUNCH COMP", "SUB BASS +", "CLUB ROOM", "FM SPARKLE"
};
static const char *const RAND_NAMES[SF_NRAND_STYLE] = {
    "ALL", "PAD", "LEAD", "BASS", "PLUCK", "ARP", "KEYS", "FX"
};
static const char *const MASCOT_TITLES[6] = {
    "BEACH CHILLIN'", "MOON EXPLORER", "SUB CAPTAIN", "CAMPFIRE JAM", "ROCKET SKATER", "STARFISH CHEF"
};
static const char *const WEATHER_NAMES[4] = {
    "SNOW", "RAIN", "SHINE", "WIND"
};
static const char *const JINGLE_NAMES[6] = {
    "CORAL MAJ9", "LUNAR FIFTHS", "LAGOON WAVE", "STAR HOP", "REEF DREAM", "TURBO BOOT"
};
static const char *const NOTE12[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static const char *const GATE_SHAPE_NAMES[12] = {
    "OFF", "1/16 PUMP", "TRANCE 1", "TRANCE 2", "SIDECHAIN", "STUTTER",
    "EURO", "TRIPLET", "OFFBEAT", "GALLOP", "SYNCOPATE", "HOLD CHOP"
};
static const char *const GATE_SHAPE_SHORT[12] = {
    "OFF", "1/16 PMP", "TRANCE 1", "TRANCE 2", "SIDECHN", "STUTTER",
    "EURO", "TRIPLET", "OFFBEAT", "GALLOP", "SYNCOP", "HLD CHOP"
};
static const char *const GATE_RATE_NAMES[4] = {"1/8", "1/16", "1/16T", "1/32"};
static const uint8_t GATE_SHAPE_BARS[12][16] = {
    {100,100,100,100,100,100,100,100,100,100,100,100,100,100,100,100},
    {100,  0,100,  0,100,  0,100,  0,100,  0,100,  0,100,  0,100,  0},
    {100,  0,100,100,  0,100,  0,100,100,  0,100,100,  0,100,  0,100},
    {100,100,  0,100,  0,100,100,  0,100,  0,100,  0,100,100,  0,100},
    {  4, 28, 68,100,  4, 28, 68,100,  4, 28, 68,100,  4, 28, 68,100},
    {100,  0,100,  0,100,100,100,  0,100,  0,100,  0,100,100,100,100},
    {100,  0, 70,100,  0,100,  0, 85,100,  0, 70,100,  0,100, 80,  0},
    {100,  0,  0,100,  0,  0,100,  0,100,  0,  0,100,  0,  0,100,  0},
    {  0,  0,100,100,  0,  0,100,100,  0,  0,100,100,  0,  0,100,100},
    {100,  0,100,100,100,  0,100,100,100,  0,100,100,100,  0,100,100},
    {100,  0,  0,100,  0,  0,100,  0,  0,100,100,  0,100,  0,  0,100},
    {100,100,100,  0,  0,100,100,  0,100,100,100,  0,  0,100,  0,100}
};

enum { PROG_SEC_INTRO = 0, PROG_SEC_VERSE, PROG_SEC_BRIDGE, PROG_SEC_BREAK, PROG_SEC_CHORUS, PROG_SEC_END };
enum { PROG_ART_PAD = 0, PROG_ART_STAB, PROG_ART_OFFBEAT, PROG_ART_STRUM, PROG_ART_RIFF, PROG_ART_MINIMAL };
enum { PROG_EXT_NONE = 0, PROG_EXT_7, PROG_EXT_9, PROG_EXT_SUS2, PROG_EXT_SUS4 };

typedef struct {
    const char *name;
    const char *short_name;
    const char *tag;
    uint8_t deg[4];
    uint8_t ext[4];
    uint8_t turn[4];
    uint8_t def_art;
    uint8_t alt_art;
    uint8_t prefer_min;
} sf_prog_style_t;

static const sf_prog_style_t PROG_STYLES[17] = {
    {"OFF",         "OFF",      "BYPASS",          {0,0,0,0}, {0,0,0,0}, {0,0,0,0}, PROG_ART_PAD,     PROG_ART_PAD,     0u},
    {"01 UPLIFT",   "UPLIFT",   "vi-IV-I-V",       {5,3,0,4}, {1,1,3,0}, {5,3,1,4}, PROG_ART_PAD,     PROG_ART_STRUM,   1u},
    {"02 FESTIVAL", "FESTIVAL", "i-VI-III-VII",    {0,5,2,6}, {0,1,0,4}, {0,5,3,4}, PROG_ART_STAB,    PROG_ART_OFFBEAT, 1u},
    {"03 ANJUNA",   "ANJUNA",   "i-VII-VI-VII",    {0,6,5,6}, {1,3,2,0}, {0,6,5,4}, PROG_ART_PAD,     PROG_ART_STRUM,   1u},
    {"04 EUPHORIA", "EUPHORIA", "IV-V-vi-iii",     {3,4,5,2}, {1,4,1,0}, {3,4,5,0}, PROG_ART_STRUM,   PROG_ART_PAD,     0u},
    {"05 STADIUM",  "STADIUM",  "I-V-vi-IV",       {0,4,5,3}, {3,0,1,1}, {0,4,1,3}, PROG_ART_STAB,    PROG_ART_STRUM,   0u},
    {"06 DARK PSY", "DARK PSY", "i-bII-i-VII",     {0,1,0,6}, {3,0,4,0}, {0,1,5,6}, PROG_ART_RIFF,    PROG_ART_OFFBEAT, 1u},
    {"07 MELO TECH","MELO TECH","i-iv-VI-V",       {0,3,5,4}, {1,1,3,4}, {0,3,1,4}, PROG_ART_OFFBEAT, PROG_ART_RIFF,    1u},
    {"08 DEEP HSE", "DEEP HSE", "i9-iv7-VII7-III", {0,3,6,2}, {2,1,1,1}, {0,3,1,4}, PROG_ART_STAB,    PROG_ART_OFFBEAT, 1u},
    {"09 SYNTHWV",  "SYNTHWV",  "i-VI-VII-v",      {0,5,6,4}, {3,1,0,1}, {0,3,6,4}, PROG_ART_PAD,     PROG_ART_STRUM,   1u},
    {"10 EURO 90S", "EURO 90S", "vi-IV-I-V9",      {5,3,0,4}, {0,0,2,4}, {5,1,3,4}, PROG_ART_STAB,    PROG_ART_OFFBEAT, 0u},
    {"11 CHILL",    "CHILL",    "IV7-iii7-ii7-I9", {3,2,1,0}, {1,1,1,2}, {3,2,1,4}, PROG_ART_STRUM,   PROG_ART_PAD,     0u},
    {"12 PROG ROLL","PROG ROL", "i-III-VII-iv",    {0,2,6,3}, {1,3,0,1}, {0,2,5,4}, PROG_ART_OFFBEAT, PROG_ART_RIFF,    1u},
    {"13 DREAM",    "DREAM",    "I9-iii7-vi7-IV7", {0,2,5,3}, {2,1,1,1}, {0,2,1,4}, PROG_ART_PAD,     PROG_ART_STRUM,   0u},
    {"14 ACID HYP", "ACID HYP", "i-i-VII-VI",      {0,0,6,5}, {0,4,0,1}, {0,1,6,4}, PROG_ART_RIFF,    PROG_ART_STAB,    1u},
    {"15 CYBER",    "CYBER",    "i-bII-iv-V",      {0,1,3,4}, {4,1,0,4}, {0,5,1,4}, PROG_ART_STAB,    PROG_ART_RIFF,    1u},
    {"16 ANTHEM",   "ANTHEM",   "VI-VII-i-V",      {5,6,0,4}, {1,4,2,4}, {5,6,3,4}, PROG_ART_STRUM,   PROG_ART_STAB,    1u}
};

static const char *const PROG_VOICING_NAMES[4] = {"CLOSE", "OPEN 5TH", "VOICE LD", "OCT BASS"};
static const char *const PROG_MODE_NAMES[3] = {"KEY TRIG", "AUTO OVR", "AUTO LEAD"};
static const char *const SECT_NAMES[6] = {"INTRO", "VERSE", "BRIDGE", "BREAK", "CHORUS", "END"};
static const char *const ART_NAMES[6] = {"PAD", "STAB", "OFFBEAT", "STRUM", "RIFF", "MINIMAL"};

typedef struct {
    uint16_t body;
    uint16_t belly;
    uint16_t cheek;
} sf_star_pal_t;

static const sf_star_pal_t STAR_PALS[6] = {
    {RGB(255, 107, 139), RGB(255, 155, 178), RGB(255, 62, 108)}, /* Coral Pink */
    {RGB(34, 211, 238),  RGB(103, 232, 249), RGB(6, 182, 212)},  /* Lagoon Cyan */
    {RGB(251, 191, 36),  RGB(253, 230, 138), RGB(245, 158, 11)}, /* Sunburst Amber */
    {RGB(167, 139, 250), RGB(196, 181, 253), RGB(139, 92, 246)}, /* Nebula Violet */
    {RGB(52, 211, 153),  RGB(110, 231, 183), RGB(16, 185, 129)}, /* Reef Emerald */
    {RGB(251, 146, 60),  RGB(253, 186, 116), RGB(234, 88, 12)},  /* Tangerine */
};

static const sf_star_pal_t THEME_STAR_PALS[6] = {
    {RGB(203, 213, 225), RGB(241, 245, 249), RGB(148, 163, 184)}, /* 0 MONOLITH: Pearl Chalk */
    {RGB(56, 189, 248),  RGB(186, 230, 253), RGB(2, 132, 199)},   /* 1 ABYSSAL: Lagoon Aqua */
    {RGB(45, 212, 191),  RGB(153, 246, 228), RGB(13, 148, 136)},  /* 2 EMERALD: Reef Teal */
    {RGB(245, 158, 11),  RGB(253, 230, 138), RGB(217, 119, 6)},   /* 3 SOLARIS: Sunburst Gold */
    {RGB(255, 107, 139), RGB(255, 155, 178), RGB(255, 62, 108)},  /* 4 CORALTIDE: Coral Pink */
    {RGB(232, 121, 249), RGB(245, 208, 254), RGB(192, 38, 211)},  /* 5 VAPOR: Neon Magenta */
};

static uint32_t xorshift32(void)
{
    uint32_t x = rand_seed ^ plat_ticks24();
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rand_seed = x;
    return x;
}

static void mem_copy(void *dst, const void *src, uint32_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n--) *d++ = *s++;
}

static void mem_zero(void *dst, uint32_t n)
{
    uint8_t *d = (uint8_t *)dst;
    while (n--) *d++ = 0u;
}

static void text_copy(char *d, const char *s, uint32_t max)
{
    uint32_t i;
    if (!max) return;
    for (i = 0; i + 1u < max && s && s[i]; i++) d[i] = s[i];
    d[i] = 0;
}

static void text_cat(char *d, const char *s)
{
    while (*d) d++;
    while (*s) *d++ = *s++;
    *d = 0;
}

static void text_upper(char *d, const char *s, uint32_t max)
{
    uint32_t i;
    if (!max) return;
    for (i = 0; i + 1u < max && s && s[i]; i++) {
        char c = s[i];
        if (c >= 'a' && c <= 'z') c = (char)(c - ('a' - 'A'));
        else if ((uint8_t)c < 32u || (uint8_t)c > 95u) c = ' ';
        d[i] = c;
    }
    d[i] = 0;
}

static void int_text(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}

static void slot3_text(uint32_t n, char out[8])
{
    out[0] = 'X';
    out[1] = (char)('0' + (n / 100u) % 10u);
    out[2] = (char)('0' + (n / 10u) % 10u);
    out[3] = (char)('0' + n % 10u);
    out[4] = 0;
}

static uint16_t hsv_to_rgb565(float h_deg, float s, float v)
{
    int32_t hi;
    float f, p, q, t, r = 0.0f, g = 0.0f, b = 0.0f;
    while (h_deg < 0.0f) h_deg += 360.0f;
    while (h_deg >= 360.0f) h_deg -= 360.0f;
    hi = (int32_t)(h_deg / 60.0f) % 6;
    f = (h_deg / 60.0f) - (float)hi;
    p = v * (1.0f - s);
    q = v * (1.0f - f * s);
    t = v * (1.0f - (1.0f - f) * s);
    if (hi == 0) { r = v; g = t; b = p; }
    else if (hi == 1) { r = q; g = v; b = p; }
    else if (hi == 2) { r = p; g = v; b = t; }
    else if (hi == 3) { r = p; g = q; b = v; }
    else if (hi == 4) { r = t; g = p; b = v; }
    else { r = v; g = p; b = q; }
    return RGB((int32_t)(r * 255.0f), (int32_t)(g * 255.0f), (int32_t)(b * 255.0f));
}

static uint32_t theme_hash_seed(uint32_t s)
{
    uint32_t z = s ? s : 0x6D2B79F5u;
    z ^= z >> 15;
    z *= 0x85EBCA6Bu;
    z ^= z >> 13;
    z *= 0xC2B2AE35u;
    z ^= z >> 16;
    return z;
}

static float theme_hue_for(uint8_t idx, uint32_t seed, uint32_t now_ms, float *sat_out)
{
    uint32_t h = theme_hash_seed(seed);
    if (idx == 6u) {
        if (sat_out) *sat_out = 0.86f;
        return (float)((now_ms * 45u / 1000u) % 360u);
    }
    if (idx == 7u) {
        if (sat_out) *sat_out = 0.65f + (float)((h >> 9) & 63u) * (0.25f / 63.0f);
        return (float)(h % 360u);
    }
    if (sat_out) *sat_out = (idx == 0u) ? 0.14f : 0.85f;
    return 190.0f;
}

static uint16_t theme_accent(void)
{
    uint8_t p = set.palette % 8u;
    if (p == 0u) return RGB(226, 232, 240);
    if (p == 1u) return COL_CYAN;
    if (p == 2u) return COL_GREEN;
    if (p == 3u) return COL_AMBER;
    if (p == 4u) return RGB(251, 113, 133);
    if (p == 5u) return RGB(192, 132, 252);
    {
        float sat = 0.85f;
        float hue = theme_hue_for(p, set.theme_seed, plat_ms(), &sat);
        return hsv_to_rgb565(hue, sat, 0.96f);
    }
}

static uint16_t theme_dim(void)
{
    uint8_t p = set.palette % 8u;
    if (p == 0u) return RGB(51, 65, 85);
    if (p == 1u) return COL_CYAN_DIM;
    if (p == 2u) return COL_GRN_DIM;
    if (p == 3u) return COL_AMB_DIM;
    if (p == 4u) return RGB(82, 22, 40);
    if (p == 5u) return RGB(59, 7, 100);
    {
        float sat = 0.85f;
        float hue = theme_hue_for(p, set.theme_seed, plat_ms(), &sat);
        return hsv_to_rgb565(hue, sat * 0.88f, 0.30f);
    }
}

static uint16_t theme_glow(void)
{
    uint8_t p = set.palette % 8u;
    if (p == 0u) return C_WHITE;
    if (p == 1u) return RGB(224, 242, 254);
    if (p == 2u) return RGB(167, 243, 208);
    if (p == 3u) return RGB(254, 243, 199);
    if (p == 4u) return RGB(254, 205, 211);
    if (p == 5u) return RGB(243, 232, 255);
    {
        float sat = 0.85f;
        float hue = theme_hue_for(p, set.theme_seed, plat_ms(), &sat);
        return hsv_to_rgb565(hue, sat * 0.34f, 1.0f);
    }
}

static uint16_t theme_band(void)
{
    uint8_t p = set.palette % 8u;
    if (p == 0u) return RGB(100, 116, 139);
    if (p == 1u) return RGB(24, 118, 138);
    if (p == 2u) return RGB(16, 110, 82);
    if (p == 3u) return RGB(138, 98, 22);
    if (p == 4u) return RGB(148, 44, 72);
    if (p == 5u) return RGB(107, 33, 168);
    {
        float sat = 0.85f;
        float hue = theme_hue_for(p, set.theme_seed, plat_ms(), &sat);
        return hsv_to_rgb565(hue, sat * 0.85f, 0.56f);
    }
}

static void active_theme_star_pal(uint32_t now_ms, sf_star_pal_t *out)
{
    uint8_t p = set.palette % 8u;
    if (p < 6u) {
        *out = THEME_STAR_PALS[p];
        return;
    }
    if (p == 6u) {
        float h = (float)(((now_ms * 45u / 1000u) + 150u) % 360u);
        out->body = hsv_to_rgb565(h, 0.84f, 0.96f);
        out->belly = hsv_to_rgb565(h + 10.0f, 0.45f, 1.0f);
        out->cheek = hsv_to_rgb565(h - 16.0f, 0.92f, 0.82f);
        return;
    }
    {
        uint32_t h = theme_hash_seed(set.theme_seed);
        float base_h = (float)(h % 360u);
        static const float OFFSETS[3] = {155.0f, 210.0f, 48.0f};
        float star_h = base_h + OFFSETS[(h >> 16) % 3u];
        float sat = 0.72f + (float)((h >> 20) & 31u) * (0.20f / 31.0f);
        out->body = hsv_to_rgb565(star_h, sat, 0.96f);
        out->belly = hsv_to_rgb565(star_h + 8.0f, sat * 0.46f, 1.0f);
        out->cheek = hsv_to_rgb565(star_h - 14.0f, sat, 0.80f);
    }
}

static uint32_t eff_drum_loop_len(uint32_t seq_len)
{
    uint32_t sl = seq_len < 1u ? 1u : (seq_len > SF_SEQ_STEPS ? SF_SEQ_STEPS : seq_len);
    if (set.drum_loop_bars == 1u) return 32u;
    if (set.drum_loop_bars == 2u) return 48u;
    if (set.drum_loop_bars == 3u) return 64u;
    if (set.drum_loop_bars >= 4u) return sl;
    return 16u;
}

static uint8_t bankx_is_used(uint32_t slot)
{
    if (slot >= SF_BANK_X_SLOTS) return 0u;
    return bankx_chunks[slot / SF_BANK_X_CHUNK].used[slot % SF_BANK_X_CHUNK];
}

static sf_preset_t *bankx_slot_ptr(uint32_t slot)
{
    if (slot >= SF_BANK_X_SLOTS) slot = 0u;
    return &bankx_chunks[slot / SF_BANK_X_CHUNK].slots[slot % SF_BANK_X_CHUNK];
}

static uint32_t bankx_used_count(void)
{
    uint32_t i, c = 0u;
    for (i = 0; i < SF_BANK_X_SLOTS; i++)
        if (bankx_is_used(i)) c++;
    return c;
}

static uint8_t bankx_next_free(void)
{
    uint32_t i;
    for (i = 0; i < SF_BANK_X_SLOTS; i++)
        if (!bankx_is_used(i)) return (uint8_t)i;
    return 0u;
}

static uint8_t next_nav_bank(uint8_t cur_bank, int32_t d)
{
    uint8_t has_x = bankx_used_count() > 0u ? 1u : 0u;
    uint8_t b = (uint8_t)(cur_bank % 10u);
    int32_t steps = d < 0 ? -d : d;
    int32_t dir = d < 0 ? -1 : 1;
    int32_t i;
    if (!has_x) {
        return (uint8_t)(((int32_t)(b % 9u) + d + 90) % 9);
    }
    for (i = 0; i < steps; i++) {
        if (dir > 0) {
            b = (uint8_t)((b + 1u) % 10u);
        } else {
            if (b == 9u || b == 0u) b = 8u;
            else b--;
        }
    }
    return b;
}

static void sync_patch_cfg(void)
{
    int hp = plat_headphones();
    uint32_t f = plat_lock();
    mem_copy(&eng.patch, &set.patch, (uint32_t)sizeof(sf_preset_t));
    eng.synth_vol = set.synth_vol;
    eng.arp_vol = set.arp_vol;
    eng.patch_gain_db = cur_patch_gain_db;
    eng.hp_plugged = (uint8_t)(hp == 0 ? 0u : (hp == 1 ? 1u : 255u));
    sf_dsp_set_cfg(&eng);
    plat_unlock(f);
}

static void sync_engine_cfg(void)
{
    int hp = plat_headphones();
    uint32_t f = plat_lock();
    mem_copy(&eng.patch, &set.patch, (uint32_t)sizeof(sf_preset_t));
    eng.bpm = set.bpm;
    eng.swing = set.swing;
    eng.seq_length = set.seq_length;
    eng.drum_kit = set.drum_kit;
    eng.synth_vol = set.synth_vol;
    eng.prog_vol = set.prog_vol;
    eng.arp_vol = set.arp_vol;
    eng.patch_gain_db = cur_patch_gain_db;
    eng.drum_vol = set.drum_vol;
    eng.mute_flags = live_mutes;
    eng.duck_amt = set.duck_amt;
    eng.duck_src = set.duck_src % SF_DRUM_VOICES;
    eng.duck_rel_ms = set.duck_rel_ms;
    eng.audio_out_mode = set.audio_out_mode;
    eng.hp_plugged = (uint8_t)(hp == 0 ? 0u : (hp == 1 ? 1u : 255u));
    eng.drum_bus = set.drum_bus;
    eng.scale = set.scale;
    eng.root = set.root;
    eng.chord_mode = set.chord_mode;
    eng.voice_mode = set.voice_mode;
    eng.at_dest = set.at_dest;
    eng.arp_mode = set.arp_mode;
    eng.arp_rate = set.arp_rate;
    eng.arp_octs = set.arp_octs;
    eng.arp_latch = set.arp_latch;
    eng.arp_gate = set.arp_gate;
    eng.arp_density = set.arp_density;
    eng.arp_accent = set.arp_accent;
    eng.rand_chaos = set.rand_chaos;
    eng.rand_style = set.rand_style;
    eng.seq_playing = seq_playing ? 1u : 0u;
    mem_copy(eng.seq_pat, set.seq_pat, (uint32_t)sizeof(set.seq_pat));
    eng.drum_mute = set.drum_mute;
    mem_copy(eng.drum_tune, set.drum_tune, (uint32_t)sizeof(set.drum_tune));
    mem_copy(eng.drum_decay, set.drum_decay, (uint32_t)sizeof(set.drum_decay));
    mem_copy(eng.drum_tone, set.drum_tone, (uint32_t)sizeof(set.drum_tone));
    mem_copy(eng.drum_level, set.drum_level, (uint32_t)sizeof(set.drum_level));
    sf_dsp_set_cfg(&eng);
    plat_unlock(f);
}

static uint32_t bank_len(uint8_t bank)
{
    if (bank < 8u) return SF_BANK_SIZE;
    if (bank == 8u) return SF_BANK_I_SIZE;
    return SF_BANK_X_SLOTS;
}

static uint32_t preset_flat_idx(uint8_t bank, uint8_t prog)
{
    if (bank < 8u) return (uint32_t)bank * SF_BANK_SIZE + (prog % SF_BANK_SIZE);
    if (bank == 8u) return 256u + (prog % SF_BANK_I_SIZE);
    return (uint32_t)SF_ROM_COUNT + (prog % SF_BANK_X_SLOTS);
}

static const sf_preset_t *get_preset_ptr(uint8_t bank, uint8_t prog)
{
    if (bank < 8u) return &SF_ROM[(uint32_t)bank * SF_BANK_SIZE + (prog % SF_BANK_SIZE)];
    if (bank == 8u) return &SF_ROM[256u + (prog % SF_BANK_I_SIZE)];
    return bankx_slot_ptr(prog % SF_BANK_X_SLOTS);
}

static void seed_recent_presets(void)
{
    uint32_t i;
    for (i = 0; i < 6u; i++) {
        set.recent_presets[i][0] = 8u;
        set.recent_presets[i][1] = (uint8_t)(26u + i); /* Last 6 Bank I originals (I027..I032) */
    }
}

static void record_recent_preset(uint8_t bank, uint8_t prog)
{
    uint32_t i, j;
    if (bank >= 10u) return;
    prog = (uint8_t)(prog % bank_len(bank));
    for (i = 0; i < 6u; i++) {
        if (set.recent_presets[i][0] == bank && set.recent_presets[i][1] == prog) {
            for (j = i; j > 0u; j--) {
                set.recent_presets[j][0] = set.recent_presets[j - 1u][0];
                set.recent_presets[j][1] = set.recent_presets[j - 1u][1];
            }
            set.recent_presets[0][0] = bank;
            set.recent_presets[0][1] = prog;
            return;
        }
    }
    for (j = 5u; j > 0u; j--) {
        set.recent_presets[j][0] = set.recent_presets[j - 1u][0];
        set.recent_presets[j][1] = set.recent_presets[j - 1u][1];
    }
    set.recent_presets[0][0] = bank;
    set.recent_presets[0][1] = prog;
}

static void mark_drum_mix_dirty(uint32_t now)
{
    drum_store_dirty = 1u;
    drum_edit_ms = now;
}

static void send_midi_note_on(uint8_t note, uint8_t vel);
static void send_midi_note_off(uint8_t note);
static void arp_clear_holds(uint8_t turn_off_arp, uint8_t turn_off_latch);

static void load_preset(uint8_t bank, uint8_t prog)
{
    static const uint8_t PRESET_ARP_RATE_MAP[4] = {2u, 5u, 7u, 8u};
    uint32_t i_clr;
    int8_t off_arp;
    uint32_t f_clr;
    sf_dsp_all_notes_off();
    sf_dsp_gate_reset();
    f_clr = plat_lock();
    off_arp = arp_cur_note;
    for (i_clr = 0u; i_clr < NKEYS; i_clr++) arp_latch_buf[i_clr] = 0u;
    for (i_clr = 0u; i_clr < 4u; i_clr++) arp_midi_latch_mask[i_clr] = 0u;
    arp_order_cnt = 0u;
    arp_cur_note = -1;
    arp_pos = 0u;
    arp_tick_us = 0u;
    arp_grid_step = 0u;
    arp_sync_armed = 0u;
    arp_walk_idx = 0u;
    arp_rot_ms = 0u;
    arp_rot_offset = 0u;
    plat_unlock(f_clr);
    if (off_arp >= 0) send_midi_note_off((uint8_t)off_arp);

    set.bank = bank % 10u;
    set.prog = (uint8_t)(prog % bank_len(set.bank));
    mem_copy(&set.patch, get_preset_ptr(set.bank, set.prog), (uint32_t)sizeof(sf_preset_t));
    mem_copy(&patch_baseline, &set.patch, (uint32_t)sizeof(sf_preset_t));
    cur_patch_gain_db = (set.bank == 9u) ? (int8_t)clamp((int32_t)set.preset_gain_db[SF_ROM_COUNT + (set.prog % SF_BANK_X_SLOTS)], -12, 12) : 0;
    patch_compare_ab = 0u;
    record_recent_preset(set.bank, set.prog);

    set.arp_mode = sf_arp_mode(&set.patch);
    set.arp_rate = PRESET_ARP_RATE_MAP[sf_arp_rate(&set.patch) & 3u];
    set.arp_octs = sf_arp_octs(&set.patch);
    arp_active = sf_arp_on(&set.patch);
    set.arp_latch = sf_arp_latch(&set.patch);
    arp_auto_by_latch = (!arp_active && set.arp_latch) ? 1u : 0u;
    if (arp_active || set.arp_latch) {
        arp_active = 1u;
        prog_active = 0u;
        prog_held_cnt = 0u;
        prog_held_rem_steps = 0u;
        prog_free_rem_us = 0u;
    }
    set_dirty = 0u;
    unsaved_random = 0u;
    mark_drum_mix_dirty(plat_ms());
    sync_engine_cfg();
}

static void make_init_patch(sf_preset_t *p, const char *label)
{
    uint32_t i;
    mem_zero(p, (uint32_t)sizeof(*p));
    for (i = 0; i < 15u && label[i]; i++) p->name[i] = label[i];
    p->osc_meta = SF_OSC_HYPERSAW;
    p->pw = 64u;
    p->osc2_detune = 14u;
    sf_set_osc_bal(p, 50u);
    sf_set_sub_vol(p, 60u);
    p->unison_poly = 1u | (7u << 3);
    sf_set_spread(p, 76u);
    sf_set_uni_pan(p, 75u);
    p->f1_cut = 86u;
    p->f1_res = 26u;
    p->f2_cut = 112u;
    p->f2_res = 12u;
    p->f1_env_s = 42;
    sf_set_f_bal(p, 50u);
    sf_set_f_keyfollow(p, 35u);
    p->f2_type_route = (SF_FLT_LP) | (SF_FLT_LP << 2) | (SF_ROUTE_SER << 4) | (SF_SAT_SOFT << 6);
    p->a_atk = 4u;
    p->a_dec = 68u;
    p->a_sus = 96u;
    p->a_rel = 44u;
    p->f_atk = 4u;
    p->f_dec = 52u;
    p->f_sus = 45u;
    p->f_rel = 44u;
    p->lfo1_rate = 28u;
    sf_set_lfo1_depth(p, 18u);
    p->lfo2_rate = 12u;
    sf_set_lfo2_depth(p, 12u);
    p->lfo2_meta = (SF_LFO_PAN) | (1u << 4);
    sf_set_swarm_depth(p, 22u);
    sf_set_swarm_rate(p, 8u);
    sf_set_fx_shimmer(p, 32u);
    sf_set_fx_cloud(p, 24u);
    sf_set_fx_space(p, SF_SPACE_HALL);
    sf_set_fx_del_mix(p, 28u);
    sf_set_fx_del_time(p, 30u);
    sf_set_fx_del_fb(p, 34u);
    sf_set_fx_reverb(p, 42u);
    sf_set_fx_drive(p, 15u);
    p->arp_meta = (SF_ARP_UPDN) | (1u << 2) | (0u << 4);
    sf_set_tilt_eq(p, 0);
    sf_set_ms_width_idx(p, 8);
    sf_set_punch_idx(p, 3);
    sf_set_f2_env(p, 0);
    sf_set_vel_sens(p, 50);
    sf_set_gate_shape(p, 0u);
    sf_set_gate_depth_idx(p, 11);
    sf_set_gate_smooth_idx(p, 3);
    sf_set_gate_rate(p, 1u);
}
static void bankx_default_chunk(uint32_t ci)
{
    uint32_t sub;
    if (ci >= 3u) return;
    mem_zero(&bankx_chunks[ci], (uint32_t)sizeof(sf_bankx_chunk_t));
    bankx_chunks[ci].magic = BANKX_MAGIC;
    for (sub = 0; sub < SF_BANK_X_CHUNK; sub++) {
        uint32_t i = ci * SF_BANK_X_CHUNK + sub;
        if (i >= SF_BANK_X_SLOTS) break;
        char lbl[16];
        uint32_t v = i + 1u;
        lbl[0] = 'U'; lbl[1] = 'S'; lbl[2] = 'E'; lbl[3] = 'R'; lbl[4] = ' ';
        lbl[5] = (char)('0' + (v / 100u) % 10u);
        lbl[6] = (char)('0' + (v / 10u) % 10u);
        lbl[7] = (char)('0' + v % 10u);
        lbl[8] = 0;
        make_init_patch(&bankx_chunks[ci].slots[sub], lbl);
    }
}

static void bankx_defaults(void)
{
    uint32_t ci;
    for (ci = 0; ci < 3u; ci++)
        bankx_default_chunk(ci);
}

static void expand_drum_bars(uint32_t old_len, uint32_t new_len)
{
    uint32_t t, s;
    uint32_t ol = old_len < 1u ? 1u : (old_len > SF_SEQ_STEPS ? SF_SEQ_STEPS : old_len);
    uint32_t nl = new_len < 1u ? 1u : (new_len > SF_SEQ_STEPS ? SF_SEQ_STEPS : new_len);
    if (nl <= ol) return;
    for (t = 0; t < SF_DRUM_VOICES; t++) {
        uint8_t has_existing = 0u;
        uint8_t has_new = 0u;
        for (s = 0; s < ol; s++) if (set.seq_pat[t][s]) { has_existing = 1u; break; }
        for (s = ol; s < nl; s++) if (set.seq_pat[t][s]) { has_new = 1u; break; }
        if (has_existing && !has_new) {
            for (s = ol; s < nl; s++) set.seq_pat[t][s] = set.seq_pat[t][s % ol];
        }
    }
}

static void apply_euclidean(uint32_t track, uint32_t pulses, uint32_t rot)
{
    uint32_t len = eff_drum_loop_len(set.seq_length);
    uint32_t s;
    if (track >= SF_DRUM_VOICES) return;
    if (len < 1u) len = 1u;
    if (len > SF_SEQ_STEPS) len = SF_SEQ_STEPS;
    if (pulses > len) pulses = len;
    set.euclid_pulses[track] = (uint8_t)pulses;
    set.euclid_rot[track] = (uint8_t)(rot % len);
    for (s = 0; s < SF_SEQ_STEPS; s++) set.seq_pat[track][s] = 0u;
    if (pulses == 0u) return;
    for (s = 0; s < len; s++) {
        uint32_t cur = (s * pulses) / len;
        if (s == 0u || cur != (((s - 1u) * pulses) / len)) {
            uint32_t pos = (s + set.euclid_rot[track]) % len;
            set.seq_pat[track][pos] = (s % 4u == 0u) ? 2u : 1u;
        }
    }
}

static void apply_drum_preset(uint8_t preset)
{
    static const uint16_t PAT_MASK[12][SF_DRUM_VOICES] = {
        /* 0 TECHNO */   {0x1111u, 0x1010u, 0x4444u, 0x0400u, 0x1000u, 0x0000u, 0x0000u, 0x8080u},
        /* 1 HOUSE */    {0x1111u, 0x4000u, 0x5555u, 0x4444u, 0x1010u, 0x0000u, 0x0000u, 0x0000u},
        /* 2 ELECTRO */  {0x0441u, 0x1010u, 0x5555u, 0x0000u, 0x0000u, 0x4000u, 0x0000u, 0x0808u},
        /* 3 BREAK */    {0x0409u, 0x1290u, 0x5555u, 0x4000u, 0x0000u, 0x0000u, 0x0000u, 0x0000u},
        /* 4 ACID */     {0x1111u, 0x1010u, 0xBBDBu, 0x4444u, 0x9000u, 0x4080u, 0x0000u, 0x0808u},
        /* 5 TRAP */     {0x4449u, 0x0100u, 0xF5F5u, 0x0404u, 0x0100u, 0x8000u, 0x0000u, 0x1010u},
        /* 6 DNB */      {0x0401u, 0x1010u, 0x5555u, 0x4040u, 0x0000u, 0x8080u, 0x5555u, 0x0200u},
        /* 7 DUBSTEP */  {0x0041u, 0x0100u, 0x5414u, 0x1010u, 0x0100u, 0x4000u, 0x0101u, 0x0808u},
        /* 8 SYNTHWAV */ {0x1111u, 0x1010u, 0x5555u, 0x4000u, 0x1010u, 0xA800u, 0x1111u, 0x0000u},
        /* 9 AFROBEAT */ {0x0441u, 0x1010u, 0x7777u, 0x0808u, 0x1000u, 0x4084u, 0x1111u, 0x1449u},
        /* 10 MINIMAL */ {0x1111u, 0x0000u, 0x4444u, 0x4000u, 0x1000u, 0x0080u, 0x1010u, 0x8A22u},
        /* 11 GARAGE */  {0x0409u, 0x1010u, 0x4D4Du, 0x0404u, 0x1010u, 0x4080u, 0x0000u, 0xA020u}
    };
    uint32_t t, s;
    set.drum_preset = preset % 13u;
    mem_zero(set.seq_pat, (uint32_t)sizeof(set.seq_pat));
    mem_zero(set.euclid_pulses, (uint32_t)sizeof(set.euclid_pulses));
    mem_zero(set.euclid_rot, (uint32_t)sizeof(set.euclid_rot));
    if (set.drum_preset == 12u) { sync_engine_cfg(); return; }
    for (t = 0; t < SF_DRUM_VOICES; t++) {
        uint16_t mask = PAT_MASK[set.drum_preset][t];
        for (s = 0; s < SF_SEQ_STEPS; s++) {
            uint32_t st = s & 15u;
            if ((mask >> st) & 1u) {
                uint8_t acc = 1u;
                if (t == 0u && (st == 0u || ((set.drum_preset == 1u || set.drum_preset == 4u) && st == 8u) ||
                                ((set.drum_preset == 2u || set.drum_preset == 3u || set.drum_preset == 6u || set.drum_preset == 11u) && st == 10u) ||
                                (set.drum_preset == 5u && st == 6u))) {
                    acc = 2u;
                } else if ((t == 1u || t == 4u) && (st == 4u || st == 8u || st == 12u)) {
                    acc = 2u;
                } else if (t == 3u && set.drum_preset == 1u) {
                    acc = 2u;
                }
                set.seq_pat[t][s] = acc;
            }
        }
    }
    for (t = 0; t < SF_DRUM_VOICES; t++) {
        uint8_t cnt = 0u;
        for (s = 0; s < 16u; s++) if (set.seq_pat[t][s]) cnt++;
        set.euclid_pulses[t] = cnt;
    }
    sync_engine_cfg();
}

static void default_drums(void)
{
    uint32_t t;
    static const uint8_t DEF_DEC[8] = {105u, 100u, 85u, 110u, 105u, 100u, 115u, 90u};
    static const uint8_t DEF_TON[8] = {55u, 62u, 68u, 70u, 65u, 55u, 64u, 60u};
    static const uint8_t DEF_LVL[8] = {96u, 88u, 74u, 70u, 82u, 78u, 66u, 72u};
    for (t = 0; t < SF_DRUM_VOICES; t++) {
        set.drum_tune[t] = 0;
        set.drum_decay[t] = DEF_DEC[t];
        set.drum_tone[t] = DEF_TON[t];
        set.drum_level[t] = DEF_LVL[t];
    }
    set.drum_mute = 0u;
    apply_drum_preset(12u);
}

static void settings_defaults(void)
{
    mem_zero(&set, (uint32_t)sizeof(set));
    set.magic = SET_MAGIC;
    set.bank = 0u; /* Bank A: Default */
    set.prog = 0u;
    set.octave = 0;
    set.palette = 1u; /* Abyssal Cyan */
    set.voice_mode = 0u; /* POLY */
    set.at_dest = 0u; /* CUTOFF */
    set.theme_seed = 0x53544631u;
    set.bpm = 122u;
    set.swing = 50u;
    set.seq_length = 16u;
    set.drum_kit = 0u;
    set.synth_vol = 78u;
    set.arp_vol = 100u;
    set.drum_vol = 92u;
    set.duck_amt = 35u;
    set.duck_src = 0u;
    set.duck_rel_ms = 180u;
    set.prog_vol = 100u;
    live_mutes = 0u;
    set.drum_bus = 0u;
    set.midi_synth_ch = 1u;
    set.midi_drum_ch = 10u;
    set.bt_mode = 0u;
    set.audio_out_mode = 0u;
    set.scale = 0u;
    set.root = 0u;
    set.chord_mode = 0u;
    set.arp_mode = SF_ARP_UPDN;
    set.arp_rate = 5u; /* 1/16 */
    set.arp_octs = 1u;
    set.arp_gate = 72u;
    set.arp_density = 100u;
    set.arp_accent = 35u;
    set.rand_chaos = 55u;
    set.rand_style = SF_RAND_ALL;
    set.rec_quant = 1u;
    set.drum_loop_bars = 0u; /* Default 1 BAR (16) so 16-step drums repeat cleanly under 2-4 bar synth loops */
    set.drum_bar_lock = 0u;
    set.drum_auto_fill = 0u;
    set.rec_count_in = 0u;
    set.metro_mode = 0u;
    set.prog_style = 0u;
    set.prog_bars = 8u;
    set.prog_voicing = 2u;
    set.prog_mode = 1u;
    prog_active = 0u;
    cur_patch_gain_db = 0;
    seed_recent_presets();
    default_drums();
}

int starfish_ble_off(void)
{
    return (set.ble_off || set.bt_mode == 3u) ? 1 : 0;
}

static void load_all_from_store(int allow_ble_start)
{
    uint32_t i;
    static const uint32_t bx_objs[3] = {OBJ_BANKX0, OBJ_BANKX1, OBJ_BANKX2};
    for (i = 0; i < 3u; i++) {
        if (plat_store_load(bx_objs[i], &bankx_chunks[i], (uint32_t)sizeof(bankx_chunks[i])) != (int)sizeof(bankx_chunks[i]) ||
            bankx_chunks[i].magic != BANKX_MAGIC) {
            bankx_default_chunk(i);
        }
    }
    if (plat_store_load(OBJ_SETTINGS, &set, (uint32_t)sizeof(set)) != (int)sizeof(set) || set.magic != SET_MAGIC) {
        settings_defaults();
        load_preset(0u, 0u);
    } else {
        uint8_t valid_rp = 0u;
        if (set.bank >= 10u) set.bank = 0u;
        set.prog = (uint8_t)(set.prog % bank_len(set.bank));
        set.octave = (int8_t)clamp(set.octave, -2, 2);
        if (set.palette > 7u) set.palette = 1u;
        if (set.voice_mode > 2u) set.voice_mode = 0u;
        if (set.at_dest > 5u) set.at_dest = 0u;
        if (set.theme_seed == 0u) set.theme_seed = 0x53544631u;
        if (set.bpm < 1u || set.bpm > 380u) set.bpm = 122u;
        if (set.swing < 50u || set.swing > 75u) set.swing = 50u;
        if (set.seq_length < 1u || set.seq_length > SF_SYNTH_MAX_STEPS) set.seq_length = 16u;
        if (set.drum_kit >= SF_DRUM_KITS) set.drum_kit = 0u;
        if (set.synth_vol > 100u) set.synth_vol = 78u;
        if (set.arp_vol > 100u) set.arp_vol = 100u;
        if (set.drum_vol > 100u) set.drum_vol = 92u;
        if (set.duck_amt > 100u) set.duck_amt = 35u;
        if (set.duck_src >= SF_DRUM_VOICES) set.duck_src = 0u;
        if (set.duck_rel_ms < 60u || set.duck_rel_ms > 480u) set.duck_rel_ms = 180u;
        if (set.prog_vol > 100u) set.prog_vol = 100u;
        live_mutes = 0u;
        if (set.drum_bus >= SF_NBUS) set.drum_bus = 0u;
        if (set.midi_synth_ch > 16u) set.midi_synth_ch = 1u;
        if (set.midi_drum_ch > 16u) set.midi_drum_ch = 10u;
        if (set.bt_mode > 3u) set.bt_mode = 0u;
        set.ble_off = (set.bt_mode == 3u) ? 1u : 0u;
        if (set.audio_out_mode > 2u) set.audio_out_mode = 0u;
        if (set.scale >= SF_NSCALE) set.scale = 0u;
        if (set.root >= 12u) set.root = 0u;
        if (set.chord_mode >= SF_NCHORD) set.chord_mode = 0u;
        if (set.arp_mode >= SF_NARP_MODE) set.arp_mode = SF_ARP_UPDN;
        if (set.arp_rate >= SF_NARP_RATE) set.arp_rate = 5u;
        if (set.arp_octs < 1u || set.arp_octs > 3u) set.arp_octs = 1u;
        if (set.arp_gate < 20u || set.arp_gate > 95u) set.arp_gate = 72u;
        if (set.arp_density < 10u || set.arp_density > 100u) set.arp_density = 100u;
        if (set.arp_accent > 100u) set.arp_accent = 35u;
        if (set.rand_chaos < 20u || set.rand_chaos > 100u) set.rand_chaos = 55u;
        if (set.rand_style >= SF_NRAND_STYLE) set.rand_style = 0u;
        if (set.drum_preset > 12u) set.drum_preset = 12u;
        if (set.drum_loop_bars > 4u) set.drum_loop_bars = 0u;
        if (set.drum_bar_lock > 1u) set.drum_bar_lock = 0u;
        if (set.drum_auto_fill > 3u) set.drum_auto_fill = 0u;
        if (set.rec_count_in > 2u) set.rec_count_in = 0u;
        if (set.metro_mode > 2u) set.metro_mode = 0u;
        if (set.prog_style > 16u) set.prog_style = 0u;
        if (set.prog_bars < 4u || set.prog_bars > 16u) set.prog_bars = 8u;
        if (set.prog_voicing > 3u) set.prog_voicing = 2u;
        if (set.prog_mode > 2u) set.prog_mode = 1u;
        set.rec_quant = set.rec_quant ? 1u : 0u;
        for (i = 0; i < 6u; i++) {
            if (set.recent_presets[i][0] < 10u && set.recent_presets[i][1] < bank_len(set.recent_presets[i][0])) {
                if (set.recent_presets[i][0] != 0u || set.recent_presets[i][1] != 0u) valid_rp = 1u;
            }
        }
        if (!valid_rp) seed_recent_presets();
        for (i = 0; i < 6u; i++) {
            if (set.recent_presets[i][0] >= 10u) set.recent_presets[i][0] = 0u;
            set.recent_presets[i][1] = (uint8_t)(set.recent_presets[i][1] % bank_len(set.recent_presets[i][0]));
        }
        for (i = 0; i < SF_DRUM_VOICES; i++) {
            if (set.drum_tune[i] < -12 || set.drum_tune[i] > 12) set.drum_tune[i] = 0;
            if (set.drum_decay[i] < 25u || set.drum_decay[i] > 200u) set.drum_decay[i] = 100u;
            if (set.drum_tone[i] > 100u) set.drum_tone[i] = 60u;
            if (set.drum_level[i] > 100u) set.drum_level[i] = 80u;
        }
        for (i = 0; i < (uint32_t)(SF_ROM_COUNT + SF_BANK_X_SLOTS); i++) {
            set.preset_gain_db[i] = (int8_t)clamp((int32_t)set.preset_gain_db[i], -12, 12);
        }
        cur_patch_gain_db = (set.bank == 9u) ? set.preset_gain_db[SF_ROM_COUNT + (set.prog % SF_BANK_X_SLOTS)] : 0;
        mem_copy(&patch_baseline, &set.patch, (uint32_t)sizeof(sf_preset_t));
        patch_compare_ab = 0u;
        arp_active = sf_arp_on(&set.patch);
        arp_auto_by_latch = (!arp_active && set.arp_latch) ? 1u : 0u;
        if (arp_active || set.arp_latch) { arp_active = 1u; prog_active = 0u; }
        /* Never call ble_start() inside app_init(): radio IRQs lock top RAM before audio/USB/timer5 init */
        if (allow_ble_start)
            plat_ble_enable(set.ble_off ? 0 : 1);
        else if (set.ble_off)
            plat_ble_enable(0);
        sync_engine_cfg();
    }
    target_bankx_slot = bankx_next_free();
    set_dirty = 0u;
    drum_store_dirty = 0u;
    unsaved_random = 0u;
}

static void save_settings_to_store(void)
{
    if (backup_hold) return;
    set.magic = SET_MAGIC;
    if (plat_store_save(OBJ_SETTINGS, &set, (uint32_t)sizeof(set)) == 0) {
        set_dirty = 0u;
        drum_store_dirty = 0u;
    }
}


static uint8_t quantize_note(int32_t note)
{
    static const uint16_t MASKS[SF_NSCALE] = {
        0x0FFFu, 0x0AB5u, 0x0AD5u, 0x0CE5u, 0x0CEAu, 0x0AA9u,
        0x05ADu, 0x0B55u, 0x0AA5u, 0x056Du, 0x0295u, 0x04A9u
    };
    uint16_t m = MASKS[set.scale % SF_NSCALE];
    int32_t n = clamp(note, 12, 119);
    int32_t d, best = n, best_d = 99;
    if (set.scale == 0u) return (uint8_t)n;
    for (d = -6; d <= 6; d++) {
        int32_t cand = n + d;
        int32_t pc = ((cand - (int32_t)set.root) % 12 + 12) % 12;
        if ((m >> (uint32_t)pc) & 1u) {
            int32_t ad = d < 0 ? -d : d;
            if (ad < best_d) { best_d = ad; best = cand; }
        }
    }
    return (uint8_t)clamp(best, 12, 119);
}

static uint32_t chord_intervals(int8_t out[4])
{
    out[0] = 0;
    if (set.chord_mode == SF_CHORD_OCT) { out[1] = 12; return 2u; }
    if (set.chord_mode == SF_CHORD_5TH) { out[1] = 7; out[2] = 12; return 3u; }
    if (set.chord_mode == SF_CHORD_MIN7) { out[1] = 3; out[2] = 7; out[3] = 10; return 4u; }
    if (set.chord_mode == SF_CHORD_MAJ7) { out[1] = 4; out[2] = 7; out[3] = 11; return 4u; }
    return 1u;
}

static void randomize_patch(void)
{
    static const char *const ADJ[8] = {"STAR", "NEON", "COSMIC", "VELVET", "SOLAR", "PRISM", "DEEP", "TIDAL"};
    static const char *const NOUN[8] = {"DRIFT", "WAVE", "PULSE", "BLOOM", "SPARK", "CLOUD", "ECHO", "CHORD"};
    uint32_t r = xorshift32();
    uint32_t chaos = set.rand_chaos;
    sf_preset_t p;
    uint32_t st = set.rand_style % SF_NRAND_STYLE;
    char nm[16];
    mem_zero(&p, (uint32_t)sizeof(p));
    text_copy(nm, ADJ[r & 7u], 15u);
    text_cat(nm, " ");
    text_cat(nm, NOUN[(r >> 3) & 7u]);
    text_copy(p.name, nm, 16u);
    p.cat = (uint8_t)(st == SF_RAND_PAD ? 2u : st == SF_RAND_BASS ? 1u : st == SF_RAND_PLUCK ? 3u : 0u);
    p.osc_meta = (uint8_t)(OSC_ORDER[(xorshift32() % SF_NOSC)] | ((xorshift32() % 3u) << 4));
    p.pw = (uint8_t)(20u + (xorshift32() % 90u));
    p.osc2_semi = (st == SF_RAND_BASS) ? (int8_t)((xorshift32() & 1u) ? -12 : 0) : (int8_t)((xorshift32() % 3u) * 7 - 7);
    p.osc2_detune = (uint8_t)(6u + (xorshift32() % (12u + chaos / 3u)));
    sf_set_osc_bal(&p, (uint8_t)(25u + (xorshift32() % 55u)));
    sf_set_sub_vol(&p, (uint8_t)(st == SF_RAND_BASS ? 75u : (20u + (xorshift32() % 55u))));
    p.unison_poly = (uint8_t)((st == SF_RAND_BASS ? 2u : (xorshift32() % 3u)) | (7u << 3));
    sf_set_spread(&p, (uint8_t)(30u + (xorshift32() % 65u)));
    sf_set_uni_pan(&p, (uint8_t)(40u + (xorshift32() % 60u)));
    p.f1_cut = (uint8_t)(38u + (xorshift32() % 68u));
    p.f1_res = (uint8_t)(10u + (xorshift32() % (25u + chaos / 3u)));
    p.f2_cut = (uint8_t)(75u + (xorshift32() % 50u));
    p.f2_res = (uint8_t)(8u + (xorshift32() % 28u));
    p.f1_env_s = (int8_t)(18 + (int32_t)(xorshift32() % 65u));
    sf_set_f_bal(&p, 50u);
    sf_set_f_keyfollow(&p, 35u);
    p.f2_type_route = (uint8_t)((xorshift32() % 3u) | (0u << 2) | ((xorshift32() % 3u) << 4) | (SF_SAT_SOFT << 6));
    if (st == SF_RAND_PAD) { p.a_atk = 35u + (xorshift32() % 45u); p.a_rel = 60u + (xorshift32() % 45u); }
    else if (st == SF_RAND_PLUCK || st == SF_RAND_ARP) { p.a_atk = 2u; p.a_dec = 35u + (xorshift32() % 35u); p.a_sus = 15u + (xorshift32() % 25u); p.a_rel = 25u + (xorshift32() % 30u); }
    else { p.a_atk = 2u + (xorshift32() % 14u); p.a_dec = 50u + (xorshift32() % 50u); p.a_sus = 65u + (xorshift32() % 45u); p.a_rel = 28u + (xorshift32() % 40u); }
    p.f_atk = p.a_atk;
    p.f_dec = (uint8_t)(30u + (xorshift32() % 65u));
    p.f_sus = (uint8_t)(20u + (xorshift32() % 60u));
    p.f_rel = p.a_rel;
    p.lfo1_rate = (uint8_t)(12u + (xorshift32() % 48u));
    sf_set_lfo1_depth(&p, (uint8_t)(8u + (xorshift32() % (16u + chaos / 4u))));
    p.lfo1_meta = (uint8_t)(xorshift32() % 5u);
    p.lfo2_rate = (uint8_t)(8u + (xorshift32() % 24u));
    sf_set_lfo2_depth(&p, (uint8_t)(8u + (xorshift32() % 25u)));
    p.lfo2_meta = (uint8_t)(SF_LFO_PAN | (1u << 4));
    sf_set_swarm_depth(&p, (uint8_t)(14u + (xorshift32() % 32u)));
    sf_set_swarm_rate(&p, 10u);
    sf_set_fx_shimmer(&p, (uint8_t)(st == SF_RAND_PAD ? (28u + (xorshift32() % 42u)) : (xorshift32() % 38u)));
    sf_set_fx_cloud(&p, (uint8_t)(16u + (xorshift32() % 52u)));
    sf_set_fx_space(&p, (uint8_t)(xorshift32() % SF_NSPACE));
    sf_set_fx_del_mix(&p, (uint8_t)(18u + (xorshift32() % 38u)));
    sf_set_fx_del_time(&p, 28u);
    sf_set_fx_del_fb(&p, 36u);
    sf_set_fx_reverb(&p, (uint8_t)(28u + (xorshift32() % 52u)));
    sf_set_fx_drive(&p, (uint8_t)(xorshift32() % 30u));
    p.arp_meta = (uint8_t)((SF_ARP_UPDN) | (1u << 2) | ((st == SF_RAND_ARP ? 1u : 0u) << 7));
    sf_set_tilt_eq(&p, (int32_t)(xorshift32() % 5u) - 2);
    sf_set_ms_width_idx(&p, st == SF_RAND_BASS ? 6 : (st == SF_RAND_PAD ? 11 : 8 + (int32_t)(xorshift32() % 3u)));
    sf_set_punch_idx(&p, (st == SF_RAND_BASS || st == SF_RAND_PLUCK) ? 8 : (st == SF_RAND_PAD ? 1 : 4));
    sf_set_f2_env(&p, ((int32_t)(xorshift32() % 5u) - 2) * 10);
    sf_set_vel_sens(&p, 40 + (int32_t)(xorshift32() % 5u) * 5);
    sf_set_gate_shape(&p, 0u);
    sf_set_gate_depth_idx(&p, 11);
    sf_set_gate_smooth_idx(&p, 3);
    sf_set_gate_rate(&p, 1u);
    mem_copy(&set.patch, &p, (uint32_t)sizeof(p));
    cur_patch_gain_db = 0;
    rand_count++;
    if (!unsaved_random) {
        rand_origin_bank = (uint8_t)(set.bank % 10u);
        rand_origin_prog = (uint8_t)(set.prog % bank_len(rand_origin_bank));
    }
    unsaved_random = 1u;
    set_dirty = 1u;
    sync_patch_cfg();
}

static void save_to_bankx_slot(uint32_t slot)
{
    uint32_t ci = slot / SF_BANK_X_CHUNK;
    uint32_t sub = slot % SF_BANK_X_CHUNK;
    static const uint32_t bx_objs[3] = {OBJ_BANKX0, OBJ_BANKX1, OBJ_BANKX2};
    if (slot >= SF_BANK_X_SLOTS || backup_hold) return;
    bankx_chunks[ci].magic = BANKX_MAGIC;
    bankx_chunks[ci].used[sub] = 1u;
    mem_copy(&bankx_chunks[ci].slots[sub], &set.patch, (uint32_t)sizeof(sf_preset_t));
    plat_store_save(bx_objs[ci], &bankx_chunks[ci], (uint32_t)sizeof(sf_bankx_chunk_t));
    set.preset_gain_db[SF_ROM_COUNT + slot] = cur_patch_gain_db;
    set.bank = 9u;
    set.prog = (uint8_t)slot;
    unsaved_random = 0u;
    target_bankx_slot = bankx_next_free();
    save_settings_to_store();
}

static void save_to_current_slot(void)
{
    if (set.bank == 9u) save_to_bankx_slot(set.prog);
}

static void revert_to_factory(uint8_t init_mode)
{
    if (init_mode) {
        arp_clear_holds(1u, 1u);
        sf_dsp_all_notes_off();
        sf_dsp_gate_reset();
        make_init_patch(&set.patch, "STARFISH INIT");
        cur_patch_gain_db = 0;
        if (set.bank == 9u) set.preset_gain_db[SF_ROM_COUNT + (set.prog % SF_BANK_X_SLOTS)] = 0;
        set.arp_mode = SF_ARP_UPDN;
        set.arp_rate = 5u;
        set.arp_octs = 1u;
        unsaved_random = 0u;
        set_dirty = 1u;
        sync_engine_cfg();
        save_settings_to_store();
    } else if (set.bank == 9u) {
        uint32_t ci = set.prog / SF_BANK_X_CHUNK;
        uint32_t sub = set.prog % SF_BANK_X_CHUNK;
        static const uint32_t bx_objs[3] = {OBJ_BANKX0, OBJ_BANKX1, OBJ_BANKX2};
        char lbl[16];
        uint32_t v = set.prog + 1u;
        lbl[0] = 'U'; lbl[1] = 'S'; lbl[2] = 'E'; lbl[3] = 'R'; lbl[4] = ' ';
        lbl[5] = (char)('0' + (v / 100u) % 10u);
        lbl[6] = (char)('0' + (v / 10u) % 10u);
        lbl[7] = (char)('0' + v % 10u);
        lbl[8] = 0;
        bankx_chunks[ci].used[sub] = 0u;
        make_init_patch(&bankx_chunks[ci].slots[sub], lbl);
        plat_store_save(bx_objs[ci], &bankx_chunks[ci], (uint32_t)sizeof(sf_bankx_chunk_t));
        set.preset_gain_db[SF_ROM_COUNT + set.prog] = 0;
        load_preset(9u, set.prog);
        save_settings_to_store();
    } else {
        /* ROM Banks A..I are strictly read-only; reload untouched ROM factory preset */
        load_preset(set.bank, set.prog);
    }
}

static void send_midi_note_on(uint8_t note, uint8_t vel)
{
    uint8_t ch = set.midi_synth_ch > 0u ? (uint8_t)((set.midi_synth_ch - 1u) & 0x0Fu) : 0u;
    plat_midi_send(0x09u | ((uint32_t)(0x90u | ch) << 8) | ((uint32_t)note << 16) | ((uint32_t)vel << 24), TO_USB | TO_BLE);
}

static void send_midi_note_off(uint8_t note)
{
    uint8_t ch = set.midi_synth_ch > 0u ? (uint8_t)((set.midi_synth_ch - 1u) & 0x0Fu) : 0u;
    plat_midi_send(0x08u | ((uint32_t)(0x80u | ch) << 8) | ((uint32_t)note << 16), TO_USB | TO_BLE);
}

static void arp_order_add(uint16_t tok)
{
    uint32_t i;
    for (i = 0; i < arp_order_cnt; i++) {
        if (arp_order_buf[i] == tok) return;
    }
    if (arp_order_cnt < 24u)
        arp_order_buf[arp_order_cnt++] = tok;
}

static void arp_order_remove(uint16_t tok)
{
    uint32_t i, j;
    for (i = 0; i < arp_order_cnt; i++) {
        if (arp_order_buf[i] == tok) {
            for (j = i + 1u; j < arp_order_cnt; j++)
                arp_order_buf[j - 1u] = arp_order_buf[j];
            arp_order_cnt--;
            return;
        }
    }
}

static uint8_t gm_note_to_drum(uint8_t note)
{
    if (note == 35u || note == 36u) return 0u; /* BD */
    if (note == 38u || note == 40u) return 1u; /* SD */
    if (note == 42u || note == 44u) return 2u; /* CH */
    if (note == 46u) return 3u;                /* OH */
    if (note == 39u) return 4u;                /* CP */
    if (note == 41u || note == 43u || note == 45u || note == 47u || note == 48u || note == 50u) return 5u; /* TM */
    if (note == 49u || note == 51u || note == 52u || note == 55u || note == 57u || note == 59u) return 6u; /* RD */
    if (note == 37u || note == 56u) return 7u; /* RS */
    if (note >= 53u && note < 61u) return (uint8_t)(note - 53u);
    return (uint8_t)(note & 7u);
}

typedef struct {
    uint8_t section;
    uint8_t art;
    uint8_t is_min;
    uint8_t note_cnt;
    uint8_t notes[6];
    char chord_name[14];
    char roman[8];
} sf_prog_bar_t;

static uint8_t prog_section_for_bar(uint32_t bar_idx, uint32_t total_bars)
{
    if (total_bars <= 4u) {
        if (bar_idx == 0u) return PROG_SEC_INTRO;
        if (bar_idx >= total_bars - 1u) return PROG_SEC_END;
        return PROG_SEC_CHORUS;
    }
    if (total_bars <= 8u) {
        if (bar_idx == 0u) return PROG_SEC_INTRO;
        if (bar_idx <= 2u) return PROG_SEC_VERSE;
        if (bar_idx == 3u) return PROG_SEC_BRIDGE;
        if (bar_idx <= total_bars - 2u) return PROG_SEC_CHORUS;
        return PROG_SEC_END;
    }
    if (bar_idx <= 1u) return PROG_SEC_INTRO;
    if (bar_idx <= 5u) return PROG_SEC_VERSE;
    if (bar_idx <= 7u) return PROG_SEC_BRIDGE;
    if (bar_idx >= total_bars - 1u) return PROG_SEC_END;
    if (total_bars >= 12u && bar_idx == total_bars - 4u) return PROG_SEC_BREAK;
    return PROG_SEC_CHORUS;
}

static uint8_t prog_scale_notes(uint8_t scale, uint8_t prefer_min, uint8_t out[7])
{
    static const uint8_t SCALES[11][7] = {
        {0u, 2u, 4u, 5u, 7u, 9u, 11u}, /* 1 MAJOR */
        {0u, 2u, 3u, 5u, 7u, 8u, 10u}, /* 2 NAT MINOR */
        {0u, 2u, 3u, 5u, 7u, 8u, 11u}, /* 3 HARM MIN */
        {0u, 2u, 3u, 5u, 7u, 9u, 11u}, /* 4 MEL MIN */
        {0u, 2u, 3u, 5u, 7u, 9u, 10u}, /* 5 DORIAN */
        {0u, 1u, 3u, 5u, 7u, 8u, 10u}, /* 6 PHRYGIAN */
        {0u, 2u, 4u, 6u, 7u, 9u, 11u}, /* 7 LYDIAN */
        {0u, 2u, 4u, 5u, 7u, 9u, 10u}, /* 8 MIXOLYDIAN */
        {0u, 1u, 3u, 5u, 6u, 8u, 10u}, /* 9 LOCRIAN */
        {0u, 2u, 4u, 7u, 9u, 0u,  0u}, /* 10 MAJ PENT (5) */
        {0u, 3u, 5u, 7u, 10u, 0u, 0u}  /* 11 MIN PENT (5) */
    };
    uint32_t i;
    uint8_t eff = (scale == 0u) ? (prefer_min ? 2u : 1u) : scale;
    uint8_t idx = (eff >= 1u && eff <= 11u) ? (uint8_t)(eff - 1u) : 1u;
    uint8_t n = (eff >= 10u) ? 5u : 7u;
    for (i = 0u; i < n; i++) out[i] = SCALES[idx][i];
    return n;
}

static int32_t prog_diatonic_note(const uint8_t sc[7], uint8_t sc_len, int32_t root_midi, int32_t deg_idx)
{
    int32_t n = (int32_t)sc_len;
    int32_t oct = (deg_idx >= 0) ? (deg_idx / n) : ((deg_idx - n + 1) / n);
    int32_t w = deg_idx - oct * n;
    return root_midi + (int32_t)sc[w] + oct * 12;
}

static void resolve_prog_bar(uint8_t style_idx, uint32_t bar_idx, uint32_t total_bars,
                             uint8_t root_pc, uint8_t scale, uint8_t voicing,
                             int8_t transpose, sf_prog_bar_t *out)
{
    static const char *const ROM_UP[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    static const char *const ROM_LO[7] = {"i", "ii", "iii", "iv", "v", "vi", "vii"};
    static const char *const EXT_STR[5] = {"", "7", "9", "sus2", "sus4"};
    uint8_t st = style_idx > 16u ? 16u : style_idx;
    const sf_prog_style_t *def = &PROG_STYLES[st];
    uint32_t tot = total_bars < 4u ? 4u : (total_bars > 16u ? 16u : total_bars);
    uint32_t safe_bar = bar_idx % tot;
    uint8_t sec = prog_section_for_bar(safe_bar, tot);
    uint8_t sc[7], sc_len;
    uint32_t slow2 = (tot >= 8u) ? 1u : 0u;
    uint32_t sub_bar = slow2 ? ((safe_bar >> 1) & 3u) : (safe_bar & 3u);
    uint32_t repeat_bar = slow2 ? (safe_bar & 1u) : 0u;
    uint32_t cycle_idx = slow2 ? (safe_bar >> 3) : (safe_bar >> 2);
    uint32_t i, j;
    uint8_t use_turn, deg, ext, raw_cnt = 3u;
    int32_t raw[6], voiced[6], base_root, croot, n3, n5;
    uint8_t third_s, fifth_s, is_min, is_dim, is_aug, art, is_minimal = 0u, v_cnt = 0u;

    mem_zero(out, (uint32_t)sizeof(*out));
    out->section = sec;
    if (st == 0u) {
        out->art = PROG_ART_PAD;
        text_copy(out->chord_name, "OFF", sizeof(out->chord_name));
        text_copy(out->roman, "--", sizeof(out->roman));
        return;
    }

    sc_len = prog_scale_notes(scale, def->prefer_min, sc);
    use_turn = ((cycle_idx & 1u) && sub_bar >= 2u) || sec == PROG_SEC_BRIDGE || sec == PROG_SEC_END;
    deg = use_turn ? def->turn[sub_bar] : def->deg[sub_bar];
    ext = def->ext[sub_bar];
    if (repeat_bar) {
        if (ext == PROG_EXT_SUS4) ext = PROG_EXT_NONE;
        else if ((sec == PROG_SEC_CHORUS || sec == PROG_SEC_BRIDGE) && ext == PROG_EXT_NONE && sub_bar == 3u) ext = PROG_EXT_7;
    }

    base_root = 48 + (int32_t)(root_pc % 12u) + (int32_t)transpose;
    croot = prog_diatonic_note(sc, sc_len, base_root, (int32_t)deg);
    n3 = prog_diatonic_note(sc, sc_len, base_root, (int32_t)deg + (ext == PROG_EXT_SUS2 ? 1 : ext == PROG_EXT_SUS4 ? 3 : 2));
    n5 = prog_diatonic_note(sc, sc_len, base_root, (int32_t)deg + 4);
    raw[0] = croot;
    raw[1] = n3;
    raw[2] = n5;
    if (ext == PROG_EXT_7) {
        raw[raw_cnt++] = prog_diatonic_note(sc, sc_len, base_root, (int32_t)deg + 6);
    } else if (ext == PROG_EXT_9) {
        raw[raw_cnt++] = prog_diatonic_note(sc, sc_len, base_root, (int32_t)deg + 8);
    }

    for (i = 0u; i + 1u < raw_cnt; i++) {
        for (j = i + 1u; j < raw_cnt; j++) {
            if (raw[j] < raw[i]) { int32_t t = raw[i]; raw[i] = raw[j]; raw[j] = t; }
        }
    }

    third_s = (uint8_t)(((n3 - croot) % 12 + 12) % 12);
    fifth_s = (uint8_t)(((n5 - croot) % 12 + 12) % 12);
    is_min = (third_s == 3u) ? 1u : 0u;
    is_dim = (is_min && fifth_s == 6u) ? 1u : 0u;
    is_aug = (third_s == 4u && fifth_s == 8u) ? 1u : 0u;

    text_copy(out->roman, (is_min || is_dim) ? ROM_LO[deg % 7u] : ROM_UP[deg % 7u], sizeof(out->roman));
    text_cat(out->roman, EXT_STR[ext % 5u]);

    art = def->def_art;
    if (sec == PROG_SEC_INTRO) {
        if (tot >= 8u && safe_bar == 0u) { art = PROG_ART_MINIMAL; is_minimal = 1u; }
        else art = PROG_ART_PAD;
    } else if (sec == PROG_SEC_VERSE) {
        art = def->def_art;
    } else if (sec == PROG_SEC_BRIDGE) {
        art = def->alt_art;
    } else if (sec == PROG_SEC_BREAK) {
        art = PROG_ART_MINIMAL;
        is_minimal = 1u;
    } else if (sec == PROG_SEC_CHORUS) {
        art = def->alt_art;
    } else if (sec == PROG_SEC_END) {
        art = (tot >= 8u && safe_bar == tot - 1u) ? PROG_ART_PAD : def->def_art;
    }
    out->art = art;
    out->is_min = is_minimal;

    if (is_minimal) {
        text_copy(out->chord_name, "DRUMS / MIN", sizeof(out->chord_name));
    } else {
        uint8_t rpc = (uint8_t)((croot % 12 + 12) % 12);
        text_copy(out->chord_name, NOTE12[rpc], sizeof(out->chord_name));
        if (ext == PROG_EXT_SUS2) text_cat(out->chord_name, "sus2");
        else if (ext == PROG_EXT_SUS4) text_cat(out->chord_name, "sus4");
        else {
            if (is_dim) text_cat(out->chord_name, "dim");
            else if (is_aug) text_cat(out->chord_name, "aug");
            else if (is_min) text_cat(out->chord_name, "m");
            if (ext == PROG_EXT_7) text_cat(out->chord_name, (third_s == 4u && !is_dim) ? "maj7" : "7");
            else if (ext == PROG_EXT_9) text_cat(out->chord_name, is_min ? "9" : "add9");
        }
    }

    if ((voicing & 3u) == 0u) { /* CLOSE */
        for (i = 0u; i < raw_cnt; i++) voiced[v_cnt++] = clamp(raw[i], 36, 84);
    } else if ((voicing & 3u) == 1u) { /* OPEN 5TH */
        voiced[v_cnt++] = clamp(raw[0] - 12, 36, 88);
        voiced[v_cnt++] = clamp(raw[2], 36, 88);
        voiced[v_cnt++] = clamp(raw[1] + 12, 36, 88);
        if (raw_cnt >= 4u) voiced[v_cnt++] = clamp(raw[3] + 12, 36, 88);
    } else if ((voicing & 3u) == 3u) { /* OCT BASS */
        voiced[v_cnt++] = clamp(raw[0] - 12, 32, 84);
        for (i = 0u; i < raw_cnt && v_cnt < 5u; i++) voiced[v_cnt++] = clamp(raw[i], 32, 84);
    } else { /* VOICE LD: invariant 1-oct window preserves common tones & 1-2st steps */
        int32_t lo_win = clamp(base_root + 9, 53, 64);
        for (i = 0u; i < raw_cnt; i++) {
            int32_t v = raw[i];
            while (v < lo_win) v += 12;
            while (v >= lo_win + 12) v -= 12;
            v = clamp(v, 48, 84);
            {
                uint8_t dup = 0u;
                for (j = 0u; j < v_cnt; j++) if (voiced[j] == v) { dup = 1u; break; }
                if (!dup) voiced[v_cnt++] = v;
            }
        }
        for (i = 0u; i + 1u < v_cnt; i++) {
            for (j = i + 1u; j < v_cnt; j++) {
                if (voiced[j] < voiced[i]) { int32_t t = voiced[i]; voiced[i] = voiced[j]; voiced[j] = t; }
            }
        }
    }
    out->note_cnt = v_cnt;
    for (i = 0u; i < v_cnt; i++) out->notes[i] = (uint8_t)voiced[i];
}

static void prog_release_notes(void)
{
    uint32_t i;
    uint8_t rel[6], cnt;
    uint32_t f = plat_lock();
    cnt = prog_held_cnt;
    for (i = 0u; i < cnt && i < 6u; i++) rel[i] = prog_held_notes[i];
    prog_held_cnt = 0u;
    prog_held_rem_steps = 0u;
    prog_free_rem_us = 0u;
    plat_unlock(f);
    for (i = 0u; i < cnt && i < 6u; i++) {
        sf_dsp_note_off(rel[i]);
        send_midi_note_off(rel[i]);
    }
}

static void disarm_prog_for_arp(void)
{
    if (prog_active) {
        prog_active = 0u;
        prog_release_notes();
    }
}

static void arp_clear_holds(uint8_t turn_off_arp, uint8_t turn_off_latch)
{
    uint32_t i;
    int8_t cn;
    uint32_t f = plat_lock();
    if (turn_off_arp) arp_active = 0u;
    if (turn_off_latch) {
        set.arp_latch = 0u;
        arp_auto_by_latch = 0u;
    } else if (turn_off_arp) {
        arp_auto_by_latch = 0u;
    }
    for (i = 0u; i < NKEYS; i++) {
        if (turn_off_arp) arp_held[i] = 0u;
        if (turn_off_latch) arp_latch_buf[i] = 0u;
    }
    for (i = 0u; i < 4u; i++) {
        if (turn_off_arp) arp_midi_mask[i] = 0u;
        if (turn_off_latch) arp_midi_latch_mask[i] = 0u;
    }
    if (turn_off_arp) {
        arp_order_cnt = 0u;
    } else if (turn_off_latch) {
        uint8_t nw = 0u;
        for (i = 0u; i < arp_order_cnt; i++) {
            uint16_t tok = arp_order_buf[i];
            if ((tok & 0xFF00u) == 0x0100u) {
                uint8_t pk = (uint8_t)(tok & 0xFFu);
                if (pk < NKEYS && arp_held[pk]) arp_order_buf[nw++] = tok;
            } else if ((tok & 0xFF00u) == 0x0200u) {
                uint8_t mn = (uint8_t)(tok & 127u);
                if ((arp_midi_mask[mn >> 5] >> (mn & 31u)) & 1u) arp_order_buf[nw++] = tok;
            }
        }
        arp_order_cnt = nw;
    }
    if (turn_off_arp || turn_off_latch) {
        arp_pos = 0u;
        arp_tick_us = 0u;
        arp_grid_step = 0u;
        arp_sync_armed = 0u;
        arp_walk_idx = 0u;
        arp_rot_ms = 0u;
        arp_rot_offset = 0u;
        if (turn_off_arp) arp_led_reset_req = 1u;
    }
    cn = arp_cur_note;
    if (turn_off_arp || turn_off_latch) arp_cur_note = -1;
    plat_unlock(f);
    if ((turn_off_arp || turn_off_latch) && cn >= 0) {
        sf_dsp_note_off((uint8_t)cn);
        send_midi_note_off((uint8_t)cn);
    }
}

static void disarm_arp_for_prog(void)
{
    if (!arp_active && !set.arp_latch && arp_cur_note < 0) return;
    arp_clear_holds(1u, 1u);
}

static void prog_recount_held(void)
{
    uint32_t k, cnt = 0u;
    for (k = 0u; k < NKEYS; k++) if (prog_panel_held[k]) cnt++;
    for (k = 0u; k < 4u; k++) {
        uint32_t m = prog_midi_mask[k];
        while (m) { m &= (m - 1u); cnt++; }
    }
    prog_trig_key_cnt = (uint8_t)(cnt > 255u ? 255u : cnt);
}

static void prog_apply_pad_notes(const uint8_t *notes, uint8_t cnt, uint8_t vel, uint16_t gate_steps, uint32_t step_us)
{
    uint8_t to_off[6], to_off_cnt = 0u;
    uint8_t to_on[6], to_on_cnt = 0u;
    uint32_t i, j, f;

    f = plat_lock();
    for (i = 0u; i < prog_held_cnt && i < 6u; i++) {
        uint8_t hn = prog_held_notes[i], keep = 0u;
        for (j = 0u; j < cnt && j < 6u; j++) {
            if (notes[j] == hn) { keep = 1u; break; }
        }
        if (!keep) to_off[to_off_cnt++] = hn;
    }
    for (i = 0u; i < cnt && i < 6u; i++) {
        uint8_t nn = notes[i], had = 0u;
        for (j = 0u; j < prog_held_cnt && j < 6u; j++) {
            if (prog_held_notes[j] == nn) { had = 1u; break; }
        }
        if (!had) to_on[to_on_cnt++] = nn;
    }
    prog_held_cnt = cnt > 6u ? 6u : cnt;
    for (i = 0u; i < prog_held_cnt; i++) prog_held_notes[i] = notes[i];
    prog_held_rem_steps = gate_steps;
    prog_free_rem_us = (uint32_t)gate_steps * step_us;
    plat_unlock(f);

    for (i = 0u; i < to_off_cnt; i++) {
        sf_dsp_note_off(to_off[i]);
        send_midi_note_off(to_off[i]);
    }
    for (i = 0u; i < to_on_cnt; i++) {
        sf_dsp_prog_note_on(to_on[i], vel);
        send_midi_note_on(to_on[i], vel);
    }
}

static void prog_trigger_step(uint32_t bar_idx, uint32_t step_in_bar, uint32_t step_us)
{
    sf_prog_bar_t bar;
    uint8_t trig_notes[6], trig_cnt = 0u, gate_steps = 0u, vel = 90u;
    uint8_t gate_on, eff_art, add_strum = 0u;
    uint32_t i;

    if (!prog_active || set.prog_style == 0u) return;
    if (set.prog_mode == 0u && prog_trig_key_cnt == 0u) return;

    prog_cur_bar = (uint8_t)(bar_idx % (set.prog_bars < 4u ? 4u : (set.prog_bars > 16u ? 16u : set.prog_bars)));
    prog_cur_step = (uint8_t)(step_in_bar & 15u);

    if (set.prog_mode == 1u && prog_trig_key_cnt > 0u) {
        if (prog_held_cnt > 0u) prog_release_notes();
        return;
    }

    resolve_prog_bar(set.prog_style, prog_cur_bar, set.prog_bars, set.root, set.scale, set.prog_voicing, prog_transpose, &bar);
    if (bar.note_cnt == 0u) return;

    gate_on = (sf_gate_shape(&set.patch) > 0u && sf_gate_depth(&set.patch) >= 20u) ? 1u : 0u;
    eff_art = (gate_on && !bar.is_min) ? PROG_ART_PAD : bar.art;

    if (bar.is_min) {
        if (step_in_bar == 0u && prog_held_cnt > 0u) prog_release_notes();
        if (bar.section == PROG_SEC_BREAK && step_in_bar == 12u) {
            trig_notes[trig_cnt++] = bar.notes[0];
            if (bar.note_cnt > 1u) trig_notes[trig_cnt++] = bar.notes[bar.note_cnt - 1u];
            gate_steps = 3u; vel = 68u;
        } else if (bar.section != PROG_SEC_BREAK && step_in_bar == 0u) {
            trig_notes[trig_cnt++] = bar.notes[0];
            if (bar.note_cnt > 1u) trig_notes[trig_cnt++] = bar.notes[1];
            gate_steps = 6u; vel = 62u;
        }
    } else if (eff_art == PROG_ART_PAD) {
        if (step_in_bar == 0u) {
            for (i = 0u; i < bar.note_cnt; i++) trig_notes[trig_cnt++] = bar.notes[i];
            gate_steps = 17u;
            vel = (bar.section == PROG_SEC_CHORUS) ? 88u : 82u;
        }
    } else if (eff_art == PROG_ART_STAB) {
        if (step_in_bar == 0u || step_in_bar == 6u || step_in_bar == 8u || step_in_bar == 14u) {
            for (i = 0u; i < bar.note_cnt; i++) trig_notes[trig_cnt++] = bar.notes[i];
            gate_steps = 2u;
            vel = (step_in_bar == 0u || step_in_bar == 8u) ? 92u : 78u;
        }
    } else if (eff_art == PROG_ART_OFFBEAT) {
        if (step_in_bar == 2u || step_in_bar == 6u || step_in_bar == 10u || step_in_bar == 14u) {
            for (i = 0u; i < bar.note_cnt; i++) trig_notes[trig_cnt++] = bar.notes[i];
            gate_steps = 2u; vel = 88u;
        }
    } else if (eff_art == PROG_ART_STRUM) {
        if ((step_in_bar & 1u) == 0u) {
            uint32_t sidx = step_in_bar >> 1;
            if (sidx < bar.note_cnt) {
                trig_notes[trig_cnt++] = bar.notes[sidx];
                gate_steps = (uint8_t)(15u - step_in_bar);
                vel = (uint8_t)(78u + sidx * 4u);
                if (step_in_bar > 0u) add_strum = 1u;
            }
        }
    } else if (eff_art == PROG_ART_RIFF) {
        if ((step_in_bar & 1u) == 0u) {
            uint8_t nnote;
            if ((step_in_bar & 3u) == 0u) {
                nnote = bar.notes[0];
                vel = (step_in_bar == 0u || step_in_bar == 8u) ? 92u : 84u;
            } else if (step_in_bar == 14u && bar.note_cnt > 1u) {
                nnote = bar.notes[1];
                vel = 76u;
            } else {
                nnote = bar.notes[bar.note_cnt - 1u];
                vel = 78u;
            }
            trig_notes[trig_cnt++] = nnote;
            gate_steps = 2u;
        }
    }

    if (trig_cnt == 0u) return;
    if (set.prog_mode == 2u && trig_cnt > 4u) trig_cnt = 4u;

    if (eff_art == PROG_ART_PAD && !bar.is_min) {
        prog_apply_pad_notes(trig_notes, trig_cnt, vel, gate_steps, step_us);
        return;
    }
    if (add_strum) {
        uint32_t f = plat_lock();
        for (i = 0u; i < trig_cnt && prog_held_cnt < 6u; i++) {
            prog_held_notes[prog_held_cnt++] = trig_notes[i];
        }
        prog_held_rem_steps = gate_steps;
        prog_free_rem_us = (uint32_t)gate_steps * step_us;
        plat_unlock(f);
        for (i = 0u; i < trig_cnt; i++) {
            sf_dsp_prog_note_on(trig_notes[i], vel);
            send_midi_note_on(trig_notes[i], vel);
        }
        return;
    }

    prog_release_notes();
    {
        uint32_t f = plat_lock();
        prog_held_cnt = trig_cnt;
        for (i = 0u; i < trig_cnt; i++) prog_held_notes[i] = trig_notes[i];
        prog_held_rem_steps = gate_steps;
        prog_free_rem_us = (uint32_t)gate_steps * step_us;
        plat_unlock(f);
    }
    for (i = 0u; i < trig_cnt; i++) {
        sf_dsp_prog_note_on(trig_notes[i], vel);
        send_midi_note_on(trig_notes[i], vel);
    }
}

static void midi_in(uint32_t pkt, int port)
{
    uint8_t st = (uint8_t)(pkt >> 8);
    uint8_t d1 = (uint8_t)(pkt >> 16);
    uint8_t d2 = (uint8_t)(pkt >> 24);
    uint8_t type = st & 0xF0u;
    uint8_t ch = (uint8_t)((st & 0x0Fu) + 1u);
    uint8_t is_drum_ch = (set.midi_drum_ch > 0u && ch == set.midi_drum_ch) ? 1u : 0u;
    uint8_t is_synth_ch = (set.midi_synth_ch == 0u || ch == set.midi_synth_ch) ? 1u : 0u;
    (void)port;

    if (is_drum_ch) {
        if (type == 0x90u && d2 > 0u) {
            uint8_t dv = gm_note_to_drum(d1);
            sf_dsp_trigger_drum(dv, d2);
            if (rec_armed && seq_playing) {
                uint32_t dlen = eff_drum_loop_len(set.seq_length);
                set.seq_pat[dv][seq_step % dlen] = (d2 > 115u) ? 2u : 1u;
                mark_drum_mix_dirty(plat_ms());
                sync_engine_cfg();
            }
        }
        return;
    }

    if (!is_synth_ch)
        return;

    if (type == 0x90u && d2 > 0u) {
        uint8_t q = quantize_note((int32_t)d1);
        uint32_t w = (uint32_t)(d1 & 127u) >> 5;
        uint32_t bbit = 1u << (uint32_t)(d1 & 31u);
        uint8_t suppress_raw = 0u;
        uint8_t arp_routed = (arp_active && !(live_mutes & 2u)) ? 1u : 0u;
        uint8_t prog_routed = (!arp_routed && prog_active && !(live_mutes & 4u) && set.prog_style > 0u) ? 1u : 0u;
        if (arp_routed) {
            uint32_t f = plat_lock();
            arp_midi_mask[w] |= bbit;
            if (set.arp_latch) arp_midi_latch_mask[w] |= bbit;
            arp_order_add((uint16_t)(0x0200u | (d1 & 127u)));
            plat_unlock(f);
        }

        if (prog_routed) {
            uint8_t was_empty = (prog_trig_key_cnt == 0u) ? 1u : 0u;
            prog_midi_mask[w] |= bbit;
            prog_recount_held();
            if (set.prog_mode == 0u) {
                uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : set.bpm);
                uint32_t step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
                prog_transpose = (int8_t)clamp((int32_t)d1 - (60 + (int32_t)(set.root % 12u)), -12, 12);
                if (was_empty && !seq_playing) {
                    prog_free_step = 0u;
                    prog_free_step_us = 0u;
                    prog_trigger_step(0u, 0u, step_us);
                }
                suppress_raw = 1u;
            } else if (set.prog_mode == 1u && was_empty) {
                prog_release_notes();
            }
        }

        if (!arp_routed && !suppress_raw) {
            int8_t ivs[4];
            uint32_t cnt = chord_intervals(ivs), i;
            uint8_t in_n = (uint8_t)(d1 & 127u);
            uint8_t prev_off_notes[4], prev_off_cnt = 0u, rec_notes[4], rec_cnt = 0u;
            uint8_t rec_n = (uint8_t)(cnt > 4u ? 4u : cnt);
            for (i = 0; i < rec_n; i++) {
                rec_notes[i] = (uint8_t)clamp((int32_t)q + ivs[i], 12, 119);
            }
            rec_cnt = rec_n;
            {
                int32_t match = -1, empty = -1;
                uint32_t lf2 = plat_lock();
                for (i = 0u; i < 32u; i++) {
                    if (midi_live_slots[i].active) {
                        if (midi_live_slots[i].in_note == in_n && match < 0) match = (int32_t)i;
                    } else if (empty < 0) {
                        empty = (int32_t)i;
                    }
                }
                if (match >= 0) {
                    uint8_t k2;
                    prev_off_cnt = midi_live_slots[match].cnt;
                    for (k2 = 0u; k2 < prev_off_cnt && k2 < 4u; k2++) prev_off_notes[k2] = midi_live_slots[match].notes[k2];
                    midi_live_slots[match].cnt = rec_cnt;
                    for (k2 = 0u; k2 < rec_cnt; k2++) midi_live_slots[match].notes[k2] = rec_notes[k2];
                } else if (empty >= 0 && rec_cnt > 0u) {
                    uint8_t k2;
                    midi_live_slots[empty].active = 1u;
                    midi_live_slots[empty].in_note = in_n;
                    midi_live_slots[empty].cnt = rec_cnt;
                    for (k2 = 0u; k2 < rec_cnt; k2++) midi_live_slots[empty].notes[k2] = rec_notes[k2];
                    if (midi_live_cnt < 255u) midi_live_cnt++;
                }
                plat_unlock(lf2);
            }
            for (i = 0u; i < prev_off_cnt; i++) sf_dsp_note_off(prev_off_notes[i]);
            if (rec_armed && !count_in_active) {
                uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
                uint32_t base_step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
                uint32_t len = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
                uint32_t lf = plat_lock();
                if (!seq_playing) {
                    seq_step = 0u;
                    seq_total_steps = 0u;
                    tick_acc_us = 0u;
                    loop_cycle_us = 0u;
                    seq_playing = 1u;
                    eng.seq_playing = 1u;
                }
                {
                    uint32_t sw = set.swing < 50u ? 50u : (set.swing > 75u ? 75u : set.swing);
                    uint32_t step_us = ((seq_step & 1u) == 0u) ? (base_step_us * sw) / 50u : (base_step_us * (100u - sw)) / 50u;
                    uint32_t q_step = (tick_acc_us * 2u >= step_us) ? ((seq_step + 1u) % len) : seq_step;
                    uint64_t total_us64 = (uint64_t)base_step_us * (uint64_t)len;
                    uint32_t total_us = total_us64 > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)total_us64;
                    uint32_t off_us = loop_cycle_us < total_us ? loop_cycle_us : (total_us > 1000u ? total_us - 1000u : 0u);
                    for (i = 0; i < cnt && synth_loop_cnt < SYNTH_LOOP_MAX; i++) {
                        uint8_t nn = (uint8_t)clamp((int32_t)q + ivs[i], 12, 119);
                        sf_loop_ev_t *ev = &synth_loop[synth_loop_cnt++];
                        ev->step = (uint16_t)q_step;
                        ev->note = nn;
                        ev->vel = d2;
                        ev->len_steps = 2u;
                        ev->off_us = off_us;
                        ev->dur_us = base_step_us * 2u;
                        ev->holdoff_ms = 220u;
                        ev->rec_start_ms = rec_tick_ms;
                        ev->quant = set.rec_quant ? 1u : 0u;
                        if (!ev->quant) loop_has_unquant = 1u;
                        loop_holdoff_ticks = 225u;
                        ev->active_src = 2u;
                        ev->active_key = in_n;
                    }
                }
                plat_unlock(lf);
            }
            for (i = 0; i < rec_cnt; i++) {
                sf_dsp_note_on(rec_notes[i], d2);
            }
        }
    } else if (type == 0x80u || (type == 0x90u && d2 == 0u)) {
        uint8_t rel_notes[4], rel_cnt = 0u;
        uint8_t in_n = (uint8_t)(d1 & 127u);
        uint32_t i;
        uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
        uint32_t base_step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
        uint32_t len = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
        uint64_t max_dur64 = (uint64_t)base_step_us * (uint64_t)len;
        uint32_t max_dur = max_dur64 > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)max_dur64;
        uint32_t w = (uint32_t)in_n >> 5;
        uint32_t bbit = 1u << (uint32_t)(in_n & 31u);
        uint32_t f = plat_lock();
        if ((arp_midi_mask[w] & bbit) != 0u) {
            arp_midi_mask[w] &= ~bbit;
            if (!set.arp_latch)
                arp_order_remove((uint16_t)(0x0200u | in_n));
        }
        for (i = 0; i < synth_loop_cnt; i++) {
            if (synth_loop[i].active_src == 2u && synth_loop[i].active_key == in_n) {
                uint32_t held_ms = rec_tick_ms - synth_loop[i].rec_start_ms;
                uint32_t dur_us = held_ms * 1000u;
                uint32_t min_d = base_step_us / 2u;
                if (dur_us < min_d) dur_us = min_d;
                if (dur_us > max_dur) dur_us = max_dur;
                synth_loop[i].dur_us = dur_us;
                synth_loop[i].len_steps = (uint16_t)clamp((int32_t)((dur_us + base_step_us / 2u) / base_step_us), 1, (int32_t)len);
                synth_loop[i].active_src = 0u;
                synth_loop[i].active_key = 0xFFu;
            }
        }
        for (i = 0u; i < 32u; i++) {
            if (midi_live_slots[i].active && midi_live_slots[i].in_note == in_n) {
                uint8_t k2;
                rel_cnt = midi_live_slots[i].cnt;
                for (k2 = 0u; k2 < rel_cnt && k2 < 4u; k2++) rel_notes[k2] = midi_live_slots[i].notes[k2];
                midi_live_slots[i].active = 0u;
                midi_live_slots[i].cnt = 0u;
                if (midi_live_cnt > 0u) midi_live_cnt--;
                break;
            }
        }
        plat_unlock(f);
        prog_midi_mask[w] &= ~bbit;
        prog_recount_held();
        if (prog_active && set.prog_style > 0u && set.prog_mode == 0u && prog_trig_key_cnt == 0u) {
            prog_release_notes();
        }
        for (i = 0; i < rel_cnt; i++) sf_dsp_note_off(rel_notes[i]);
    } else if (type == 0xA0u) {
        sf_dsp_aftertouch(quantize_note((int32_t)d1), d2);
    } else if (type == 0xD0u) {
        sf_dsp_channel_aftertouch(d1 & 127u);
    } else if (type == 0xB0u) {
        if (d1 == 1u) { sf_dsp_set_mod_wheel(d2 & 127u); }
        else if (d1 == 74u) { set.patch.f1_cut = d2 & 127u; set_dirty = 1u; sync_patch_cfg(); }
        else if (d1 == 71u) { set.patch.f1_res = d2 & 127u; set_dirty = 1u; sync_patch_cfg(); }
        else if (d1 == 7u) { set.synth_vol = (uint8_t)(((uint32_t)(d2 & 127u) * 100u) / 127u); sync_patch_cfg(); }
        else if (d1 == 121u) { sf_dsp_set_pitch_bend(0); sf_dsp_set_mod_wheel(0u); }
        else if (d1 == 120u || d1 == 123u) app_panic();
    } else if (type == 0xC0u) {
        load_preset(set.bank, d1);
    } else if (type == 0xE0u) {
        int32_t raw14 = ((int32_t)(d2 & 127u) << 7) | (int32_t)(d1 & 127u);
        sf_dsp_set_pitch_bend((int16_t)(raw14 - 8192));
    }
}

static void stop_loop_playback(void)
{
    uint32_t i;
    uint8_t notes[SF_MAX_VOICES];
    uint8_t cnt = 0u;
    uint32_t f = plat_lock();
    for (i = 0; i < SF_MAX_VOICES; i++) {
        if (loop_play_active[i]) {
            notes[cnt++] = loop_play_note[i];
            loop_play_active[i] = 0u;
            loop_play_rem_us[i] = 0u;
        }
    }
    plat_unlock(f);
    for (i = 0; i < cnt; i++) sf_dsp_note_off(notes[i]);
    prog_release_notes();
}

static void loop_trigger_note(uint8_t nn, uint8_t vel, uint32_t dur_us)
{
    uint32_t i;
    int32_t pick = -1;
    uint32_t min_rem = 0xFFFFFFFFu;
    uint8_t prev_off = 0u;
    uint8_t prev_n = 0u;
    for (i = 0; i < SF_MAX_VOICES; i++) {
        if (loop_play_active[i] && loop_play_note[i] == nn) {
            pick = (int32_t)i;
            prev_off = 1u;
            prev_n = nn;
            break;
        }
    }
    if (pick < 0) {
        for (i = 0; i < SF_MAX_VOICES; i++) {
            if (!loop_play_active[i]) { pick = (int32_t)i; break; }
            if (loop_play_rem_us[i] < min_rem) { min_rem = loop_play_rem_us[i]; pick = (int32_t)i; }
        }
        if (pick >= 0 && loop_play_active[pick]) {
            prev_off = 1u;
            prev_n = loop_play_note[pick];
        }
    }
    if (prev_off) sf_dsp_note_off(prev_n);
    if (pick >= 0) {
        loop_play_active[pick] = 1u;
        loop_play_note[pick] = nn;
        loop_play_rem_us[pick] = dur_us < 20000u ? 20000u : dur_us;
    }
    sf_dsp_note_on(nn, vel);
}

void app_init(void)
{
    uint32_t i;
    for (i = 0; i < SF_MAX_VOICES; i++) { loop_play_active[i] = 0u; loop_play_note[i] = 0u; loop_play_rem_us[i] = 0u; }
    for (i = 0; i < SYNTH_LOOP_MAX; i++) { synth_loop[i].active_src = 0u; synth_loop[i].active_key = 0xFFu; }
    sf_dsp_init(&eng);
    plat_usb_audio_full(1);
    load_all_from_store(0);
}

void app_splash(void)
{
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        plat_midi_send(pkt, (TO_USB | TO_BLE) & ~plat_midi_in_from());
        midi_in(pkt, port);
    }
    PLAT_FAR(sf_dsp_render)(lr, n, master_q12);
}

void app_panic(void)
{
    uint32_t k;
    uint32_t f = plat_lock();
    for (k = 0u; k < NKEYS; k++) {
        prog_panel_held[k] = 0u;
        arp_held[k] = 0u;
        arp_latch_buf[k] = 0u;
    }
    for (k = 0u; k < 4u; k++) {
        prog_midi_mask[k] = 0u;
        arp_midi_mask[k] = 0u;
        arp_midi_latch_mask[k] = 0u;
    }
    for (k = 0u; k < 32u; k++) {
        midi_live_slots[k].active = 0u;
        midi_live_slots[k].cnt = 0u;
    }
    midi_live_cnt = 0u;
    int8_t off_arp = arp_cur_note;
    panel_held_mask = 0u;
    arp_order_cnt = 0u;
    arp_cur_note = -1;
    prog_trig_key_cnt = 0u;
    plat_unlock(f);
    if (off_arp >= 0) send_midi_note_off((uint8_t)off_arp);
    seq_fill_mask = 0u;
    eng.fx_riser_on = 0u;
    eng.fx_wash_on = 0u;
    sync_engine_cfg();
    stop_loop_playback();
    sf_dsp_panic();
}

void app_tick(void)
{
    uint32_t len = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
    uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
    uint32_t base_step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
    uint32_t i;
    rec_tick_ms++;
    if (loop_holdoff_ticks > 0u) {
        loop_holdoff_ticks--;
        for (i = 0; i < synth_loop_cnt; i++) {
            if (synth_loop[i].holdoff_ms > 0u) synth_loop[i].holdoff_ms--;
        }
    }
    if (count_in_active) {
        uint32_t beat_us = (uint32_t)(60000000ULL / (uint64_t)bpm_v);
        count_in_acc_us += 1000u;
        if (count_in_acc_us >= beat_us) {
            count_in_acc_us -= beat_us;
            if (count_in_beat < 4u) {
                count_in_beat++;
                sf_dsp_click(0u);
            } else {
                count_in_active = 0u;
                count_in_beat = 0u;
                seq_step = (uint16_t)(1u % len);
                seq_total_steps = 1u;
                tick_acc_us = 0u;
                loop_cycle_us = 0u;
                seq_playing = 1u;
                eng.seq_playing = 1u;
                auto_fill_step15 = 0u;
                auto_fill_tick_us = 0u;
                sf_dsp_gate_sync(0u);
                if (set.metro_mode >= 1u) sf_dsp_click(1u);
                {
                    uint32_t d;
                    for (d = 0; d < SF_DRUM_VOICES; d++) {
                        if (seq_fill_mask) {
                            if ((seq_fill_mask >> d) & 1u) {
                                sf_dsp_trigger_drum((uint8_t)d, 76u);
                            } else if (!((set.drum_mute >> d) & 1u) && set.seq_pat[d][0]) {
                                sf_dsp_trigger_drum((uint8_t)d, set.seq_pat[d][0] > 1u ? 124u : 100u);
                            }
                            continue;
                        }
                        if ((set.drum_mute >> d) & 1u) continue;
                        if (set.seq_pat[d][0]) sf_dsp_trigger_drum((uint8_t)d, set.seq_pat[d][0] > 1u ? 124u : 100u);
                    }
                    if (!arp_active && prog_active && set.prog_style > 0u) {
                        prog_trigger_step(0u, 0u, base_step_us);
                    }
                }
            }
        }
    } else if (seq_playing) {
        uint32_t sw = set.swing < 50u ? 50u : (set.swing > 75u ? 75u : set.swing);
        uint32_t step_us = ((seq_step & 1u) == 0u)
            ? (uint32_t)(((uint64_t)base_step_us * (uint64_t)sw) / 50ULL)
            : (uint32_t)(((uint64_t)base_step_us * (uint64_t)(100u - sw)) / 50ULL);
        uint32_t prev_cyc = loop_cycle_us;
        loop_cycle_us += 1000u;

        for (i = 0; i < SF_MAX_VOICES; i++) {
            if (loop_play_active[i]) {
                if (loop_play_rem_us[i] <= 1000u) {
                    uint8_t off_n = loop_play_note[i];
                    loop_play_active[i] = 0u;
                    loop_play_rem_us[i] = 0u;
                    sf_dsp_note_off(off_n);
                } else {
                    loop_play_rem_us[i] -= 1000u;
                }
            }
        }

        if (loop_has_unquant) {
            for (i = 0; i < synth_loop_cnt; i++) {
                if (!synth_loop[i].quant && synth_loop[i].holdoff_ms == 0u) {
                    uint32_t o = synth_loop[i].off_us;
                    if (o >= prev_cyc && o < loop_cycle_us) {
                        loop_trigger_note(synth_loop[i].note, synth_loop[i].vel, synth_loop[i].dur_us);
                    }
                }
            }
        }

        tick_acc_us += 1000u;
        if (tick_acc_us >= step_us) {
            uint32_t d;
            uint32_t dlen = eff_drum_loop_len(len);
            uint32_t dstep = (uint32_t)seq_step % dlen;
            uint32_t cur_tstep = seq_total_steps;
            tick_acc_us -= step_us;
            seq_total_steps++;

            if ((cur_tstep & 1u) == 0u) sf_dsp_gate_sync(cur_tstep);
            if ((cur_tstep & 3u) == 0u && (set.metro_mode == 2u || (set.metro_mode == 1u && rec_armed))) {
                sf_dsp_click(((cur_tstep & 15u) == 0u) ? 1u : 0u);
            }

            if (prog_held_cnt > 0u) {
                if (prog_held_rem_steps > 1u) prog_held_rem_steps--;
                else prog_release_notes();
            }

            if (seq_fill_mask) {
                uint32_t fphase = (uint32_t)(seq_fill_sub & 15u);
                uint8_t rvel = (uint8_t)(76u + (fphase * 48u) / 15u);
                auto_fill_step15 = 0u;
                for (d = 0; d < SF_DRUM_VOICES; d++) {
                    if ((seq_fill_mask >> d) & 1u) {
                        if (d > 0u || (fphase & 1u) == 0u) sf_dsp_trigger_drum((uint8_t)d, rvel);
                    } else if (!((set.drum_mute >> d) & 1u)) {
                        uint8_t hit = set.seq_pat[d][dstep];
                        if (hit) sf_dsp_trigger_drum((uint8_t)d, hit > 1u ? 124u : 100u);
                    }
                }
                seq_fill_sub++;
                seq_fill_tick_us = 0u;
            } else {
                uint8_t af_active = 0u;
                uint32_t d_bar_step = dstep & 15u;
                if (set.drum_auto_fill > 0u && d_bar_step >= 12u) {
                    uint32_t eff_bars = (dlen + 15u) / 16u;
                    if (eff_bars < 1u) eff_bars = 1u;
                    if (set.drum_auto_fill == 1u) {
                        af_active = (eff_bars >= 2u) ? (((dstep / 16u) == (eff_bars - 1u)) ? 1u : 0u)
                                                     : ((((cur_tstep >> 4) & 3u) == 3u) ? 1u : 0u);
                    } else if (set.drum_auto_fill == 2u) {
                        af_active = (((cur_tstep >> 4) & 3u) == 3u) ? 1u : 0u;
                    } else {
                        af_active = (((cur_tstep >> 4) & 7u) == 7u) ? 1u : 0u;
                    }
                }
                for (d = 0; d < SF_DRUM_VOICES; d++) {
                    if ((set.drum_mute >> d) & 1u) continue;
                    if (af_active) {
                        if (d == 0u && d_bar_step >= 14u) continue;
                        if (d_bar_step == 15u && (d == 1u || d == 2u || d == 3u || d == 5u)) continue;
                    }
                    uint8_t hit = set.seq_pat[d][dstep];
                    if (hit) sf_dsp_trigger_drum((uint8_t)d, hit > 1u ? 124u : 100u);
                }
                if (af_active) {
                    if (d_bar_step == 12u) {
                        if (!((set.drum_mute >> 1u) & 1u)) sf_dsp_trigger_drum(1u, 84u);
                        if (!((set.drum_mute >> 5u) & 1u)) sf_dsp_trigger_drum(5u, 78u);
                    } else if (d_bar_step == 13u) {
                        if (!((set.drum_mute >> 5u) & 1u)) sf_dsp_trigger_drum(5u, 90u);
                        if (!((set.drum_mute >> 2u) & 1u)) sf_dsp_trigger_drum(2u, 72u);
                    } else if (d_bar_step == 14u) {
                        if (!((set.drum_mute >> 1u) & 1u)) sf_dsp_trigger_drum(1u, 104u);
                        if (!((set.drum_mute >> 5u) & 1u)) sf_dsp_trigger_drum(5u, 98u);
                    } else {
                        if (!((set.drum_mute >> 1u) & 1u)) sf_dsp_trigger_drum(1u, 120u);
                        if (!((set.drum_mute >> 5u) & 1u)) sf_dsp_trigger_drum(5u, 114u);
                        if (!((set.drum_mute >> 3u) & 1u)) sf_dsp_trigger_drum(3u, 88u);
                    }
                    auto_fill_step15 = (d_bar_step == 15u) ? 1u : 0u;
                } else {
                    auto_fill_step15 = 0u;
                }
                auto_fill_tick_us = 0u;
                seq_fill_tick_us = 0u;
            }

            for (i = 0; i < synth_loop_cnt; i++) {
                if (synth_loop[i].quant && synth_loop[i].holdoff_ms == 0u && synth_loop[i].step == (uint16_t)seq_step) {
                    uint32_t dur = (uint32_t)synth_loop[i].len_steps * base_step_us;
                    if (dur < 20000u) dur = base_step_us;
                    loop_trigger_note(synth_loop[i].note, synth_loop[i].vel, dur);
                }
            }
            seq_step = (uint16_t)((seq_step + 1u) % len);
            if (seq_step == 0u) loop_cycle_us = tick_acc_us;

            if (!arp_active && prog_active && set.prog_style > 0u) {
                uint32_t ptot = (uint32_t)(set.prog_bars < 4u ? 4u : (set.prog_bars > 16u ? 16u : set.prog_bars));
                uint32_t pbar = (cur_tstep >> 4) % ptot;
                uint32_t pstep = cur_tstep & 15u;
                prog_trigger_step(pbar, pstep, base_step_us);
            }
        } else if (seq_fill_mask) {
            /* Mid-step 1/32 drum fill ratchet trigger (handles both playing and standalone fill holds cleanly) */
            seq_fill_tick_us += 1000u;
            uint32_t half_us = base_step_us >> 1;
            if (half_us >= 15000u && seq_fill_tick_us >= half_us && (seq_fill_tick_us - 1000u) < half_us) {
                uint32_t d;
                uint32_t fphase = (uint32_t)(seq_fill_sub & 15u);
                uint8_t rvel = (uint8_t)clamp(60 + (int32_t)((fphase * 44u) / 15u), 58, 120);
                for (d = 1u; d < SF_DRUM_VOICES; d++) {
                    if ((seq_fill_mask >> d) & 1u) sf_dsp_trigger_drum((uint8_t)d, rvel);
                }
            }
        } else if (auto_fill_step15) {
            /* Mid-step 1/32 turnaround ratchet on step 15 when AUTO FILL triggers */
            auto_fill_tick_us += 1000u;
            uint32_t half_us = base_step_us >> 1;
            if (half_us >= 15000u && auto_fill_tick_us >= half_us && (auto_fill_tick_us - 1000u) < half_us) {
                if (!((set.drum_mute >> 1u) & 1u)) sf_dsp_trigger_drum(1u, 86u);
                if (!((set.drum_mute >> 5u) & 1u)) sf_dsp_trigger_drum(5u, 80u);
            }
        }
    } else if (seq_fill_mask) {
        /* Standalone SEQ+BLK fill when transport is stopped: tight 1/32 BPM-synced roll */
        uint32_t fill_32_us = base_step_us >> 1;
        if (fill_32_us < 12000u) fill_32_us = 12000u;
        seq_fill_tick_us += 1000u;
        if (seq_fill_tick_us >= fill_32_us) {
            uint32_t d;
            uint32_t fphase = (uint32_t)(seq_fill_sub & 15u);
            uint8_t rvel = (uint8_t)(72u + (fphase * 50u) / 15u);
            seq_fill_tick_us -= fill_32_us;
            for (d = 0u; d < SF_DRUM_VOICES; d++) {
                if (((seq_fill_mask >> d) & 1u) && (d > 0u || (fphase & 1u) == 0u)) {
                    sf_dsp_trigger_drum((uint8_t)d, rvel);
                }
            }
            seq_fill_sub++;
        }
    }

    if (!seq_playing) {
        /* Free-run Progression playback in KEY TRIG when sequencer stopped */
        if (!arp_active && prog_active && set.prog_style > 0u && set.prog_mode == 0u && prog_trig_key_cnt > 0u) {
            if (prog_held_cnt > 0u) {
                if (prog_free_rem_us <= 1000u) prog_release_notes();
                else prog_free_rem_us -= 1000u;
            }
            prog_free_step_us += 1000u;
            if (prog_free_step_us >= base_step_us) {
                uint32_t ptot = (uint32_t)(set.prog_bars < 4u ? 4u : (set.prog_bars > 16u ? 16u : set.prog_bars));
                uint32_t pbar, pstep;
                prog_free_step_us -= base_step_us;
                prog_free_step++;
                pbar = (prog_free_step >> 4) % ptot;
                pstep = prog_free_step & 15u;
                prog_trigger_step(pbar, pstep, base_step_us);
            }
        } else {
            prog_free_step_us = 0u;
            prog_free_step = 0u;
        }
    }

    if (seq_playing && !arp_prev_seq_play) {
        arp_grid_step = (uint32_t)seq_step;
        arp_tick_us = tick_acc_us;
        arp_sync_armed = 0u;
    }
    arp_prev_seq_play = seq_playing;
    if (arp_active) {
        static const uint32_t RATE_DIV[SF_NARP_RATE] = {
            60000000u, 40000000u, 30000000u, 45000000u, 20000000u,
            15000000u, 22500000u, 10000000u, 7500000u, 5000000u
        };
        static const uint8_t BEAT_DIV[SF_NARP_RATE] = {
            4u, 3u, 2u, 4u, 3u, 4u, 4u, 6u, 8u, 12u
        };
        uint8_t r_idx = (uint8_t)(set.arp_rate % SF_NARP_RATE);
        uint32_t rate_us = RATE_DIV[r_idx] / bpm_v;
        uint32_t sw = set.swing < 50u ? 50u : (set.swing > 75u ? 75u : set.swing);
        uint32_t octs = set.arp_octs < 1u ? 1u : (set.arp_octs > 3u ? 3u : set.arp_octs);
        uint32_t k;
        uint8_t any_arp = 0u;
        for (k = 0; k < NKEYS; k++) {
            if (arp_held[k] || (set.arp_latch && arp_latch_buf[k])) { any_arp = 1u; break; }
        }
        if (!any_arp) {
            for (k = 0; k < 4u; k++) {
                if (arp_midi_mask[k] || (set.arp_latch && arp_midi_latch_mask[k])) { any_arp = 1u; break; }
            }
        }
        if (arp_cur_note >= 0) {
            arp_gate_us += 1000u;
            uint64_t g_lim64 = ((uint64_t)rate_us * (uint64_t)set.arp_gate) / 100ULL;
            if (!any_arp || (live_mutes & 2u) || (uint64_t)arp_gate_us >= g_lim64) {
                uint8_t off_n = (uint8_t)arp_cur_note;
                arp_cur_note = -1;
                sf_dsp_note_off(off_n);
                send_midi_note_off(off_n);
            }
        }
        if (!any_arp) {
            arp_tick_us = 0u;
            arp_pos = 0u;
            arp_grid_step = 0u;
            arp_sync_armed = 0u;
            arp_walk_idx = 0u;
            arp_rot_ms = 0u;
            arp_rot_offset = 0u;
        } else {
            uint8_t is_rot = (set.arp_mode >= SF_ARP_ROT_S) ? 1u : 0u;
            uint8_t synced_now = 0u;
            uint32_t cur_arp_us;
            if (is_rot) {
                uint32_t rot_period_ms = (set.arp_mode == SF_ARP_ROT_S) ? 2400u : (set.arp_mode == SF_ARP_ROT_M) ? 750u : 220u;
                arp_rot_ms++;
                if (arp_rot_ms >= rot_period_ms) {
                    arp_rot_ms = 0u;
                    arp_rot_offset++;
                }
            } else {
                arp_rot_ms = 0u;
                arp_rot_offset = 0u;
            }
            if (seq_playing && (!arp_sync_armed || r_idx != arp_prev_rate)) {
                arp_prev_rate = r_idx;
                arp_sync_armed = 1u;
                synced_now = 1u;
                if (r_idx == 5u) {
                    arp_grid_step = (uint32_t)seq_step;
                    arp_tick_us = tick_acc_us;
                } else {
                    uint32_t base_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
                    uint32_t bar_s = (uint32_t)seq_step & 15u;
                    uint32_t cur_step_us = ((bar_s & 1u) == 0u)
                        ? (uint32_t)(((uint64_t)base_us * (uint64_t)sw) / 50ULL)
                        : (uint32_t)(((uint64_t)base_us * (uint64_t)(100u - sw)) / 50ULL);
                    uint32_t step_frac_us = (cur_step_us > 0u) ? (uint32_t)(((uint64_t)tick_acc_us * (uint64_t)base_us) / (uint64_t)cur_step_us) : 0u;
                    if (step_frac_us > base_us) step_frac_us = base_us;
                    uint32_t unswung_bar_us = bar_s * base_us + step_frac_us;
                    arp_grid_step = rate_us > 0u ? (unswung_bar_us / rate_us) : 0u;
                    arp_tick_us = rate_us > 0u ? (unswung_bar_us % rate_us) : 0u;
                }
            } else if (!seq_playing) {
                arp_prev_rate = r_idx;
            }
            if (!synced_now) {
                arp_tick_us += 1000u;
                if (seq_playing && r_idx != 3u && r_idx != 5u && r_idx != 6u &&
                    ((uint32_t)seq_step & 15u) == 0u && tick_acc_us < 1000u && arp_tick_us < 4000u) {
                    arp_tick_us = tick_acc_us;
                }
            }
            cur_arp_us = (r_idx == 5u)
                ? (((arp_grid_step & 1u) == 0u)
                    ? (uint32_t)(((uint64_t)rate_us * (uint64_t)sw) / 50ULL)
                    : (uint32_t)(((uint64_t)rate_us * (uint64_t)(100u - sw)) / 50ULL))
                : rate_us;
            if (cur_arp_us < 1000u) cur_arp_us = 1000u;
            if (arp_tick_us >= cur_arp_us) {
                uint8_t notes_sorted[40], notes_ord[40];
                uint32_t n_notes = 0u, n_ord = 0u;
                uint32_t rot_n, rot_total, total, idx = 0u;
                uint32_t grid_idx = arp_grid_step;
                uint8_t is_downbeat = ((grid_idx % (uint32_t)BEAT_DIV[r_idx]) == 0u) ? 1u : 0u;
                uint8_t dens = set.arp_density < 10u ? 100u : (set.arp_density > 100u ? 100u : set.arp_density);
                uint8_t acc = set.arp_accent > 100u ? 35u : set.arp_accent;
                uint8_t base_n, pick_oct;

                for (k = 0; k < NKEYS && n_notes < 40u; k++) {
                    if (arp_held[k] || (set.arp_latch && arp_latch_buf[k]))
                        notes_sorted[n_notes++] = (uint8_t)clamp(53 + (int32_t)k + (int32_t)set.octave * 12, 12, 119);
                }
                for (k = 0; k < 4u && n_notes < 40u; k++) {
                    uint32_t m = arp_midi_mask[k] | (set.arp_latch ? arp_midi_latch_mask[k] : 0u);
                    while (m && n_notes < 40u) {
                        uint32_t bit = 0u;
                        uint32_t t = m;
                        while ((t & 1u) == 0u) { t >>= 1; bit++; }
                        m &= ~(1u << bit);
                        notes_sorted[n_notes++] = (uint8_t)clamp((int32_t)((k << 5) + bit), 12, 119);
                    }
                }
                for (k = 0; k + 1u < n_notes; k++) {
                    uint32_t m;
                    for (m = k + 1u; m < n_notes; m++) {
                        if (notes_sorted[m] < notes_sorted[k]) {
                            uint8_t tmp = notes_sorted[k]; notes_sorted[k] = notes_sorted[m]; notes_sorted[m] = tmp;
                        }
                    }
                }
                if (set.arp_mode == SF_ARP_ORDER) {
                    for (k = 0; k < arp_order_cnt && n_ord < 40u; k++) {
                        uint16_t tok = arp_order_buf[k];
                        if ((tok & 0xFF00u) == 0x0100u) {
                            uint8_t pk = (uint8_t)(tok & 0xFFu);
                            if (pk < NKEYS && (arp_held[pk] || set.arp_latch))
                                notes_ord[n_ord++] = (uint8_t)clamp(53 + (int32_t)pk + (int32_t)set.octave * 12, 12, 119);
                        } else if ((tok & 0xFF00u) == 0x0200u) {
                            uint8_t mn = (uint8_t)(tok & 127u);
                            uint32_t w = mn >> 5, bbit = 1u << (mn & 31u);
                            if ((arp_midi_mask[w] & bbit) || set.arp_latch)
                                notes_ord[n_ord++] = (uint8_t)clamp((int32_t)mn, 12, 119);
                        }
                    }
                }
                if (n_notes == 0u) {
                    arp_tick_us = 0u;
                } else {
                    rot_n = (is_rot && n_notes > SF_MAX_VOICES) ? SF_MAX_VOICES : n_notes;
                    rot_total = rot_n * octs;
                    if (is_rot && rot_total > 0u) arp_rot_offset %= (uint8_t)rot_total;
                    total = is_rot ? rot_total : (n_notes * octs);
                    arp_tick_us -= cur_arp_us;
                    arp_gate_us = 0u;
                    if (arp_cur_note >= 0) {
                        uint8_t off_n = (uint8_t)arp_cur_note;
                        arp_cur_note = -1;
                        sf_dsp_note_off(off_n);
                        send_midi_note_off(off_n);
                    }
                    if (set.arp_mode == SF_ARP_RND) {
                        idx = xorshift32() % total;
                    } else if (set.arp_mode == SF_ARP_RND_WALK) {
                        int32_t step = (xorshift32() & 1u) ? 1 : -1;
                        int32_t nw = (int32_t)arp_walk_idx + step;
                        if (nw < 0) nw = (int32_t)total - 1;
                        if (nw >= (int32_t)total) nw = 0;
                        arp_walk_idx = (uint8_t)nw;
                        idx = (uint32_t)nw;
                    } else if (set.arp_mode == SF_ARP_DN) {
                        idx = (total - 1u) - (arp_pos % total);
                    } else if (set.arp_mode == SF_ARP_UPDN && total > 1u) {
                        uint32_t cyc = (total - 1u) * 2u;
                        uint32_t p = arp_pos % cyc;
                        idx = p < total ? p : cyc - p;
                    } else if (is_rot) {
                        idx = (arp_pos + (uint32_t)arp_rot_offset) % total;
                    } else {
                        idx = arp_pos % total;
                    }
                    arp_pos = (uint8_t)((arp_pos + 1u) % (total * 2u));
                    arp_grid_step = (r_idx == 5u && seq_playing) ? (uint32_t)seq_step : (arp_grid_step + 1u);
                    if (!(live_mutes & 2u) && (dens >= 100u || (is_downbeat && dens >= 25u) || ((xorshift32() % 100u) < dens))) {
                        uint8_t vel;
                        if (set.arp_mode == SF_ARP_ORDER && n_ord > 0u) {
                            uint32_t ot = n_ord * octs;
                            uint32_t oidx = idx % ot;
                            base_n = notes_ord[oidx % n_ord];
                            pick_oct = (uint8_t)(oidx / n_ord);
                        } else {
                            uint32_t pool_len = is_rot ? rot_n : n_notes;
                            base_n = notes_sorted[idx % pool_len];
                            pick_oct = (uint8_t)(idx / pool_len);
                        }
                        if (acc == 0u) vel = 106u;
                        else if (is_downbeat) vel = (uint8_t)(90u + ((uint32_t)acc * 37u) / 100u);
                        else vel = (uint8_t)(96u - ((uint32_t)acc * 36u) / 100u);
                        uint8_t nn = quantize_note((int32_t)base_n + (int32_t)pick_oct * 12);
                        sf_dsp_arp_note_on(nn, vel);
                        send_midi_note_on(nn, vel);
                        arp_cur_note = (int8_t)nn;
                        arp_trig_seq++;
                    }
                }
            }
        }
    } else {
        arp_sync_armed = 0u;
        arp_rot_ms = 0u;
        arp_rot_offset = 0u;
        if (arp_cur_note >= 0) {
            uint8_t off_n = (uint8_t)arp_cur_note;
            arp_cur_note = -1;
            sf_dsp_note_off(off_n);
            send_midi_note_off(off_n);
        }
    }
    {
        static uint16_t idle_gate_ticks;
        uint8_t kill_stuck = 0u;
        uint32_t wf = plat_lock();
        if (!panel_held_mask && !midi_live_cnt && !seq_playing && !count_in_active &&
            prog_held_cnt == 0u && arp_cur_note < 0 && !arp_active) {
            if (sf_dsp_any_gated()) {
                if (idle_gate_ticks < 20u) idle_gate_ticks++;
                if (idle_gate_ticks >= 20u) {
                    idle_gate_ticks = 0u;
                    kill_stuck = 1u;
                }
            } else {
                idle_gate_ticks = 0u;
            }
        } else {
            idle_gate_ticks = 0u;
        }
        plat_unlock(wf);
        if (kill_stuck) sf_dsp_all_notes_off();
    }
}

static struct {
    uint8_t page;
    uint8_t sub[14];
    uint8_t prev_rec_page;
    uint8_t prev_rec_sub;
    uint8_t sel_drum;
    uint8_t sel_step;
    uint8_t mute_held;
    uint8_t mute_latched;
    uint8_t mute_used;
    uint32_t drum_clr_start;
    int8_t drum_clr_track;
    uint8_t drum_clr_done;
    uint32_t save_hold_start;
    uint8_t save_did_long;
    uint8_t home_combo_used;
    uint32_t rec_hold_start;
    uint8_t rec_did_long;
    uint8_t arp_combo_used;
    uint32_t arp_hold_start;
    uint8_t arp_did_long;
    uint32_t arp_step_led_until;
    uint32_t arp_last_trig_seq;
    uint32_t seq_hold_start;
    uint8_t seq_did_long;
    uint8_t seq_entered_on_down;
    uint8_t disco_mode;
    uint32_t last_activity_ms;
    uint32_t boot_start;
    uint32_t boot_until;
    uint8_t boot_act;
    uint8_t boot_jingle;
    uint8_t boot_weather;
    char boot_preset_name[16];
    uint8_t redraw;
    uint32_t prev_btn;
    uint32_t prev_keys;
    uint32_t last_menu_ms;
    uint32_t last_draw_ms;
    uint8_t last_env_seg; /* 0=none,1=A,2=D,3=S,4=R */
    uint32_t last_env_until;
    uint32_t save_flash_until;
    char save_banner[24];

    /* Overlays & Confirmation Modals */
    uint8_t hud_kind;
    uint32_t hud_until;
    char hud_title[28];
    char hud_sub[36];
    char hud_prev[20];
    char hud_next[20];
    char hud_code[12];
    uint16_t hud_accent;
    uint8_t hud_knob;
    int32_t hud_val_pct;

    uint8_t conf_type;
    uint8_t conf_dest_slot;   /* 0=bankX, 1=current slot */
    uint8_t conf_reset_init;  /* 0=factory, 1=init */
    uint8_t conf_clear_target;/* 0=SYNTH LOOP, 1=DRUM PATS, 2=BOTH */
    uint8_t conf_bx_slot;

    /* Starfish Top-Right Animation & Physics */
    uint32_t star_note_seq;
    uint32_t star_drum_seq;
    float star_bounce;
    float star_swivel;
    float star_swivel_targ;
    float star_dance_x;
    float star_dance_xtarg;
    float star_spin_cur;
    float star_spin_targ;
    int8_t star_step_dir;
    int8_t star_stick_side;
    uint8_t star_last_drum;
    uint32_t star_happy_until;
    uint32_t star_drum_until;
    uint32_t star_next_blink;
    uint32_t star_pulse_cnt;
    uint32_t star_tblink_until;
    float star_prev_rms;
    uint8_t star_beat_prev;
    uint32_t env_sus_start_ms;
    uint8_t env_prev_st;
    uint8_t env_prev_is_f;

    /* Host / Touch / Midi Test Diagnostics */
    int32_t last_vel;
    int32_t last_prs;
    int32_t last_turns5;
    uint8_t k3_turns;
    uint32_t about_until;
    uint32_t last_oct_ms;
    uint8_t last_oct_btn;
    int8_t last_oct_prev;
    uint8_t held_chord_cnt[NKEYS];
    uint8_t held_notes[NKEYS][4];
} ui;
static void show_hud_badge(uint32_t now, const char *title, const char *sub, uint16_t accent, uint32_t ms)
{
    ui.hud_kind = HUD_BADGE;
    ui.hud_until = now + ms;
    text_copy(ui.hud_title, title, sizeof(ui.hud_title));
    text_copy(ui.hud_sub, sub, sizeof(ui.hud_sub));
    ui.hud_accent = accent;
    ui.redraw = 1u;
}

static void show_hud_param(uint32_t now, uint8_t knob, const char *lbl, const char *val, int32_t pct, uint16_t accent)
{
    ui.hud_kind = HUD_PARAM;
    ui.hud_until = now + 900u;
    ui.hud_knob = knob;
    text_copy(ui.hud_title, lbl, sizeof(ui.hud_title));
    text_copy(ui.hud_sub, val, sizeof(ui.hud_sub));
    ui.hud_val_pct = clamp(pct, 0, 100);
    ui.hud_accent = accent;
    ui.redraw = 1u;
}

static void show_hud_bank(uint32_t now, uint8_t bank)
{
    char bnum[12];
    ui.hud_kind = HUD_BANK;
    ui.hud_until = now + 1250u;
    ui.hud_code[0] = 'B'; ui.hud_code[1] = 'A'; ui.hud_code[2] = 'N'; ui.hud_code[3] = 'K';
    ui.hud_code[4] = ' '; ui.hud_code[5] = BANK_CHAR[bank % 10u]; ui.hud_code[6] = 0;
    if (bank == 9u) {
        int_text((int32_t)bankx_used_count(), bnum);
        text_copy(ui.hud_sub, "USER PRESETS ", sizeof(ui.hud_sub));
        text_cat(ui.hud_sub, bnum);
        text_cat(ui.hud_sub, "/128 SAVED");
    } else {
        text_copy(ui.hud_sub, BANK_SUBS[bank % 10u], sizeof(ui.hud_sub));
    }
    ui.hud_accent = COL_CYAN;
    ui.redraw = 1u;
}

static void show_hud_preset(uint32_t now)
{
    uint32_t blen = bank_len(set.bank);
    uint8_t prev_i = (uint8_t)((set.prog + blen - 1u) % blen);
    uint8_t next_i = (uint8_t)((set.prog + 1u) % blen);
    const sf_preset_t *pp = get_preset_ptr(set.bank, prev_i);
    const sf_preset_t *np = get_preset_ptr(set.bank, next_i);
    char bnum[8];
    uint32_t pv = (uint32_t)set.prog + 1u;
    ui.hud_kind = HUD_PRESET;
    ui.hud_until = now + 1050u;
    if (set.bank == 9u) slot3_text(set.prog, ui.hud_code);
    else {
        ui.hud_code[0] = BANK_CHAR[set.bank % 10u];
        ui.hud_code[1] = (char)('0' + (pv / 100u) % 10u);
        ui.hud_code[2] = (char)('0' + (pv / 10u) % 10u);
        ui.hud_code[3] = (char)('0' + pv % 10u);
        ui.hud_code[4] = 0;
    }
    text_copy(ui.hud_title, set.patch.name, sizeof(ui.hud_title));
    text_copy(ui.hud_prev, pp->name, sizeof(ui.hud_prev));
    text_copy(ui.hud_next, np->name, sizeof(ui.hud_next));
    text_copy(ui.hud_sub, CAT_NAMES[sf_cat(&set.patch) % 10u], sizeof(ui.hud_sub));
    text_cat(ui.hud_sub, " | ");
    text_cat(ui.hud_sub, OSC_NAMES[sf_osc_mode(&set.patch) % SF_NOSC]);
    text_cat(ui.hud_sub, " | ");
    text_cat(ui.hud_sub, ROUTE_NAMES[sf_f_route(&set.patch) % 3u]);
    if (set.bank == 9u) {
        int_text((int32_t)bankx_used_count(), bnum);
        text_copy(ui.hud_code + 5, bnum, 6u);
    }
    ui.hud_accent = COL_CYAN;
    ui.redraw = 1u;
}

static void show_hud_drumkit(uint32_t now)
{
    uint8_t prev_k = (uint8_t)((set.drum_kit + SF_DRUM_KITS - 1u) % SF_DRUM_KITS);
    uint8_t next_k = (uint8_t)((set.drum_kit + 1u) % SF_DRUM_KITS);
    char bnum[8];
    ui.hud_kind = HUD_DRUMKIT;
    ui.hud_until = now + 1150u;
    text_copy(ui.hud_code, "KIT ", sizeof(ui.hud_code));
    int_text((int32_t)set.drum_kit + 1, bnum);
    text_cat(ui.hud_code, bnum);
    text_cat(ui.hud_code, "/12");
    text_copy(ui.hud_title, KIT_NAMES[set.drum_kit % SF_DRUM_KITS], sizeof(ui.hud_title));
    text_copy(ui.hud_sub, KIT_SUBS[set.drum_kit % SF_DRUM_KITS], sizeof(ui.hud_sub));
    text_copy(ui.hud_prev, KIT_NAMES[prev_k], sizeof(ui.hud_prev));
    text_copy(ui.hud_next, KIT_NAMES[next_k], sizeof(ui.hud_next));
    ui.hud_accent = COL_GREEN;
    ui.redraw = 1u;
}

static void release_all_keys(void)
{
    uint32_t k, i;
    for (k = 0; k < NKEYS; k++) {
        for (i = 0; i < ui.held_chord_cnt[k]; i++) {
            uint8_t nn = ui.held_notes[k][i];
            sf_dsp_note_off(nn);
            send_midi_note_off(nn);
        }
        ui.held_chord_cnt[k] = 0u;
        arp_held[k] = 0u;
        prog_panel_held[k] = 0u;
    }
    panel_held_mask = 0u;
    prog_recount_held();
    prog_release_notes();
    if (arp_cur_note >= 0) {
        uint8_t off_n = (uint8_t)arp_cur_note;
        arp_cur_note = -1;
        sf_dsp_note_off(off_n);
        send_midi_note_off(off_n);
    }
    sf_dsp_all_notes_off();
}

static void mem_capture(uint32_t now)
{
    uint32_t i;
    mem_copy(&mem_snap.patch, &set.patch, (uint32_t)sizeof(sf_preset_t));
    mem_snap.cur_patch_gain_db = cur_patch_gain_db;
    mem_snap.bpm = set.bpm;
    mem_snap.swing = set.swing;
    mem_snap.root = set.root;
    mem_snap.scale = set.scale;
    mem_snap.chord_mode = set.chord_mode;
    mem_snap.voice_mode = set.voice_mode;
    mem_snap.at_dest = set.at_dest;
    mem_snap.synth_vol = set.synth_vol;
    mem_snap.prog_vol = set.prog_vol;
    mem_snap.arp_vol = set.arp_vol;
    mem_snap.drum_vol = set.drum_vol;
    mem_snap.duck_amt = set.duck_amt;
    mem_snap.duck_src = set.duck_src;
    mem_snap.duck_rel_ms = set.duck_rel_ms;
    mem_snap.drum_kit = set.drum_kit;
    mem_snap.drum_bus = set.drum_bus;
    mem_snap.drum_mute = set.drum_mute;
    for (i = 0u; i < SF_DRUM_VOICES; i++) {
        mem_snap.drum_tune[i] = set.drum_tune[i];
        mem_snap.drum_decay[i] = set.drum_decay[i];
        mem_snap.drum_tone[i] = set.drum_tone[i];
        mem_snap.drum_level[i] = set.drum_level[i];
    }
    mem_snap.arp_active = arp_active;
    mem_snap.arp_mode = set.arp_mode;
    mem_snap.arp_rate = set.arp_rate;
    mem_snap.arp_octs = set.arp_octs;
    mem_snap.arp_latch = set.arp_latch;
    mem_snap.arp_gate = set.arp_gate;
    mem_snap.arp_density = set.arp_density;
    mem_snap.arp_accent = set.arp_accent;
    mem_snap.prog_active = prog_active;
    mem_snap.prog_style = set.prog_style;
    mem_snap.prog_bars = set.prog_bars;
    mem_snap.prog_voicing = set.prog_voicing;
    mem_snap.prog_mode = set.prog_mode;
    mem_snap.valid = 1u;
    ui.save_flash_until = now + 900u;
    text_copy(ui.save_banner, "MEMORISED", sizeof(ui.save_banner));
    show_hud_badge(now, "MEMORISED", "HOME+SAVE AGAIN TO RECALL", COL_PURPLE, 1250u);
    ui.redraw = 1u;
}

static void mem_recall(uint32_t now)
{
    uint32_t i;
    uint8_t keep_running_latch = (arp_active && set.arp_latch) ? 1u : 0u;
    if (!mem_snap.valid) return;
    if (!keep_running_latch) {
        release_all_keys();
    }
    mem_copy(&set.patch, &mem_snap.patch, (uint32_t)sizeof(sf_preset_t));
    cur_patch_gain_db = mem_snap.cur_patch_gain_db;
    if (set.bank == 9u) set.preset_gain_db[SF_ROM_COUNT + (set.prog % SF_BANK_X_SLOTS)] = cur_patch_gain_db;
    set.bpm = mem_snap.bpm;
    set.swing = mem_snap.swing;
    set.root = mem_snap.root;
    set.scale = mem_snap.scale;
    set.chord_mode = mem_snap.chord_mode;
    set.voice_mode = mem_snap.voice_mode;
    set.at_dest = mem_snap.at_dest;
    set.synth_vol = mem_snap.synth_vol;
    set.prog_vol = mem_snap.prog_vol;
    set.arp_vol = mem_snap.arp_vol;
    set.drum_vol = mem_snap.drum_vol;
    set.duck_amt = mem_snap.duck_amt;
    set.duck_src = mem_snap.duck_src;
    set.duck_rel_ms = mem_snap.duck_rel_ms;
    set.drum_kit = mem_snap.drum_kit;
    set.drum_bus = mem_snap.drum_bus;
    set.drum_mute = mem_snap.drum_mute;
    for (i = 0u; i < SF_DRUM_VOICES; i++) {
        set.drum_tune[i] = mem_snap.drum_tune[i];
        set.drum_decay[i] = mem_snap.drum_decay[i];
        set.drum_tone[i] = mem_snap.drum_tone[i];
        set.drum_level[i] = mem_snap.drum_level[i];
    }
    if (keep_running_latch) {
        arp_active = 1u;
        set.arp_latch = 1u;
        set.arp_mode = mem_snap.arp_mode;
        set.arp_rate = mem_snap.arp_rate;
        set.arp_octs = mem_snap.arp_octs;
        set.arp_gate = mem_snap.arp_gate;
        set.arp_density = mem_snap.arp_density;
        set.arp_accent = mem_snap.arp_accent;
        prog_active = 0u;
    } else {
        int8_t off_arp = arp_cur_note;
        uint32_t lf = plat_lock();
        for (i = 0u; i < NKEYS; i++) arp_latch_buf[i] = 0u;
        for (i = 0u; i < 4u; i++) arp_midi_latch_mask[i] = 0u;
        arp_order_cnt = 0u;
        arp_cur_note = -1;
        plat_unlock(lf);
        if (off_arp >= 0) send_midi_note_off((uint8_t)off_arp);
        arp_active = mem_snap.arp_active;
        set.arp_mode = mem_snap.arp_mode;
        set.arp_rate = mem_snap.arp_rate;
        set.arp_octs = mem_snap.arp_octs;
        set.arp_latch = mem_snap.arp_latch;
        set.arp_gate = mem_snap.arp_gate;
        set.arp_density = mem_snap.arp_density;
        set.arp_accent = mem_snap.arp_accent;
        prog_active = mem_snap.prog_active;
        set.prog_style = mem_snap.prog_style;
        set.prog_bars = mem_snap.prog_bars;
        set.prog_voicing = mem_snap.prog_voicing;
        set.prog_mode = mem_snap.prog_mode;
        arp_auto_by_latch = (!arp_active && set.arp_latch) ? 1u : 0u;
        if (arp_active || set.arp_latch) {
            arp_active = 1u;
            prog_active = 0u;
        }
    }
    mem_snap.valid = 0u;
    set_dirty = 1u;
    mark_drum_mix_dirty(now);
    sync_engine_cfg();
    ui.save_flash_until = now + 900u;
    text_copy(ui.save_banner, "RECALLED", sizeof(ui.save_banner));
    show_hud_badge(now, "RECALLED", "PARAMETERS RESTORED", COL_GREEN, 1050u);
    ui.redraw = 1u;
}

static void trigger_about_easter_egg(uint32_t now)
{
    release_all_keys();
    sf_dsp_start_easter_egg();
    ui.about_until = now + 6500u;
    ui.hud_until = 0u;
    ui.star_spin_targ += FM_TWO_PI * 2.0f;
    ui.star_happy_until = now + 1800u;
    ui.redraw = 1u;
}

static void handle_octave_delta(uint32_t now, int32_t d)
{
    int32_t next_oct = clamp((int32_t)set.octave + d, -2, 2);
    char sbuf[12];
    if (next_oct != (int32_t)set.octave) {
        release_all_keys();
        set.octave = (int8_t)next_oct;
        set_dirty = 1u;
    }
    sbuf[0] = 'O'; sbuf[1] = 'C'; sbuf[2] = 'T'; sbuf[3] = ' ';
    if (set.octave >= 0) { sbuf[4] = '+'; sbuf[5] = (char)('0' + set.octave); sbuf[6] = 0; }
    else { sbuf[4] = '-'; sbuf[5] = (char)('0' - set.octave); sbuf[6] = 0; }
    show_hud_badge(now, sbuf, arp_active ? "ARP & KEYBED OCT" : "KEYBED TRANSPOSE", COL_AMBER, 800u);
}

static void execute_pending_nav(uint32_t now)
{
    if (pending_nav_dir == 1u) {
        uint32_t blen = bank_len(set.bank);
        uint8_t next_p = (uint8_t)(((int32_t)set.prog + pending_nav_delta + (int32_t)blen * 4) % (int32_t)blen);
        release_all_keys();
        load_preset(set.bank, next_p);
        show_hud_preset(now);
    } else if (pending_nav_dir == 2u) {
        uint8_t next_b = next_nav_bank(set.bank, pending_nav_delta);
        uint32_t blen = bank_len(next_b);
        uint8_t tp = set.prog < blen ? set.prog : (uint8_t)(blen - 1u);
        release_all_keys();
        load_preset(next_b, tp);
        show_hud_bank(now, next_b);
    }
    pending_nav_dir = 0u;
}

static void open_confirm(uint32_t now, uint8_t type)
{
    uint8_t prev_page = ui.page;
    ui.conf_type = type;
    if (type == CONF_SAVE) {
        ui.page = PAGE_SAVE;
        ui.conf_dest_slot = 0u;
        ui.conf_bx_slot = (set.bank == 9u && !unsaved_random) ? set.prog : target_bankx_slot;
    } else if (type == CONF_RESET) {
        ui.page = PAGE_RESET;
        ui.conf_reset_init = 0u;
    } else if (type == CONF_RAND_LEAVE) {
        ui.page = PAGE_RAND_ASK;
        ui.conf_bx_slot = target_bankx_slot;
    } else if (type == CONF_CLEAR_LOOP) {
        ui.conf_clear_target = (prev_page == PAGE_SEQ) ? 1u : 0u;
        ui.page = PAGE_SAVE;
    }
    ui.last_menu_ms = now;
    ui.redraw = 1u;
}

static void execute_confirm_action(uint32_t now)
{
    uint8_t ctype = ui.conf_type;
    char sbuf[16];
    ui.conf_type = CONF_NONE;
    ui.page = PAGE_HOME;
    ui.sub[PAGE_HOME] = 0u;

    if (ctype == CONF_SAVE) {
        uint8_t is_same_bx = (set.bank == 9u && !unsaved_random && ui.conf_bx_slot == set.prog) ? 1u : 0u;
        save_to_bankx_slot(ui.conf_bx_slot);
        slot3_text(set.prog, sbuf);
        text_copy(ui.save_banner, is_same_bx ? "PATCH SAVED" : "SAVED TO BANK X", sizeof(ui.save_banner));
        show_hud_badge(now, ui.save_banner, sbuf, COL_GREEN, 1350u);
        ui.save_flash_until = now + 1350u;
    } else if (ctype == CONF_RESET) {
        revert_to_factory(ui.conf_reset_init);
        if (ui.conf_reset_init) {
            text_copy(ui.save_banner, "STARFISH INIT", sizeof(ui.save_banner));
            show_hud_badge(now, "STARFISH INIT", "CLEAN TEMPLATE", COL_AMBER, 1300u);
        } else {
            text_copy(ui.save_banner, set.bank == 9u ? "SLOT CLEARED" : "FACTORY RESET", sizeof(ui.save_banner));
            show_hud_badge(now, ui.save_banner, set.patch.name, COL_CYAN, 1300u);
        }
        ui.save_flash_until = now + 1300u;
    } else if (ctype == CONF_RAND_LEAVE) {
        save_to_bankx_slot(ui.conf_bx_slot);
        slot3_text(ui.conf_bx_slot, sbuf);
        text_copy(ui.save_banner, "SAVED ", sizeof(ui.save_banner));
        text_cat(ui.save_banner, sbuf);
        ui.save_flash_until = now + 950u;
        set.bank = (uint8_t)(rand_origin_bank % 10u);
        set.prog = (uint8_t)(rand_origin_prog % bank_len(set.bank));
        execute_pending_nav(now);
    } else if (ctype == CONF_CLEAR_LOOP) {
        uint8_t tgt = ui.conf_clear_target % 3u;
        if (tgt == 0u || tgt == 2u) {
            uint32_t f = plat_lock();
            synth_loop_cnt = 0u;
            loop_holdoff_ticks = 0u;
            loop_has_unquant = 0u;
            rec_armed = 0u;
            count_in_active = 0u;
            plat_unlock(f);
            stop_loop_playback();
        }
        if (tgt == 1u || tgt == 2u) {
            apply_drum_preset(12u);
            mark_drum_mix_dirty(now);
            ui.page = (tgt == 1u) ? PAGE_SEQ : PAGE_HOME;
        }
        if (tgt == 0u) show_hud_badge(now, "SYNTH CLEARED", "SYNTH LOOP EMPTY", COL_AMBER, 1050u);
        else if (tgt == 1u) show_hud_badge(now, "DRUMS CLEARED", "ALL PATTERNS EMPTY", COL_AMBER, 1050u);
        else show_hud_badge(now, "ALL CLEARED", "SYNTH & DRUMS EMPTY", COL_AMBER, 1050u);
    }
    ui.redraw = 1u;
}

static void fmt_hz_0_127(uint8_t v, char *out)
{
    float norm = (float)v * (1.0f / 127.0f);
    uint32_t hz = (uint32_t)clamp((int32_t)(40.0f * fm_exp2f(norm * 8.287712f) + 0.5f), 40, 12500);
    int_text((int32_t)hz, out);
    text_cat(out, "Hz");
}

static void fmt_sec_0_127(uint8_t v, uint32_t max_ms, char *out)
{
    uint32_t ms = 4u + ((uint32_t)v * (max_ms - 4u)) / 127u;
    if (ms < 1000u) {
        int_text((int32_t)ms, out);
        text_cat(out, "ms");
    } else {
        uint32_t d = ms / 100u;
        int_text((int32_t)(d / 10u), out);
        text_cat(out, ".");
        char dec[4] = {(char)('0' + d % 10u), 's', 0, 0};
        text_cat(out, dec);
    }
}

static void fmt_dec1(uint32_t tenths, const char *suf, char *out)
{
    char dec[6];
    int_text((int32_t)(tenths / 10u), out);
    dec[0] = '.';
    dec[1] = (char)('0' + tenths % 10u);
    dec[2] = 0;
    text_cat(out, dec);
    if (suf) text_cat(out, suf);
}

static void knob_label_val(uint8_t k, char lbl[16], char val[16], int32_t *pct)
{
    const sf_preset_t *p = &set.patch;
    uint8_t sub = ui.sub[ui.page];
    lbl[0] = 0; val[0] = 0; *pct = 0;

    if (ui.page == PAGE_FX) {
        if (sub == 2u) {
            if (k == 0u) { uint8_t gs = sf_gate_shape(p); text_copy(lbl, "SHAPE", 16u); text_copy(val, GATE_SHAPE_SHORT[gs % 12u], 16u); *pct = ((int32_t)(gs % 12u) * 100) / 11; }
            else if (k == 1u) { uint8_t gd = sf_gate_depth(p); text_copy(lbl, "DEPTH", 16u); int_text(gd, val); text_cat(val, "%"); *pct = gd; }
            else if (k == 2u) { uint8_t sm = sf_gate_smooth(p); text_copy(lbl, "SMOOTH", 16u); int_text(sm, val); text_cat(val, "%"); *pct = sm; }
            else { uint8_t gr = sf_gate_rate(p); text_copy(lbl, "RATE", 16u); text_copy(val, GATE_RATE_NAMES[gr & 3u], 16u); *pct = ((int32_t)(gr & 3u) * 100) / 3; }
        } else if (sub == 1u) {
            uint8_t dmx = sf_fx_del_mix(p);
            if (k == 0u) { text_copy(lbl, "DELAY MIX", 16u); int_text(dmx, val); text_cat(val, "%"); *pct = dmx; }
            else if (k == 1u) { uint8_t fb = sf_fx_del_fb(p); text_copy(lbl, "DELAY FB", 16u); int_text(fb, val); text_cat(val, "%"); *pct = ((int32_t)fb * 100) / 95; }
            else if (k == 2u) {
                static const char *const SPACE_NAMES[SF_NSPACE] = {"PLATE", "HALL", "COSMOS", "ARENA", "FREEZE"};
                uint8_t sp = sf_fx_space(p) % SF_NSPACE;
                text_copy(lbl, "SPACE", 16u);
                text_copy(val, SPACE_NAMES[sp], 16u);
                *pct = ((int32_t)sp * 100) / 4;
            }
            else { uint8_t st = sf_sat_mode(p); text_copy(lbl, "SATURATION", 16u); text_copy(val, SAT_NAMES[st], 16u); *pct = (int32_t)st * 33; }
        } else {
            uint8_t sh = sf_fx_shimmer(p), cl = sf_fx_cloud(p), dt = sf_fx_del_time(p), rv = sf_fx_reverb(p);
            if (k == 0u) { text_copy(lbl, "SHIMMER", 16u); int_text(sh, val); text_cat(val, "%"); *pct = sh; }
            else if (k == 1u) { text_copy(lbl, "CLOUD", 16u); int_text(cl, val); text_cat(val, "%"); *pct = cl; }
            else if (k == 2u) {
                text_copy(lbl, "DELAY", 16u);
                if (dt > 100u) {
                    uint8_t si = (uint8_t)((dt - 101u) % 6u);
                    text_copy(val, DLY_SYNC_NAMES[si], 16u);
                    *pct = 75 + (int32_t)si * 5;
                } else {
                    fmt_dec1((uint32_t)dt / 10u, "s", val);
                    *pct = ((int32_t)dt * 75) / 100;
                }
            }
            else { text_copy(lbl, "REVERB", 16u); int_text(rv, val); text_cat(val, "%"); *pct = rv; }
        }
    } else if (ui.page == PAGE_ENV) {
        if (sub == 1u) {
            if (k == 0u) { text_copy(lbl, "FLT ATTACK", 16u); fmt_sec_0_127(p->f_atk, 2000u, val); *pct = ((int32_t)p->f_atk * 100) / 127; }
            else if (k == 1u) { text_copy(lbl, "FLT DECAY", 16u); fmt_sec_0_127(p->f_dec, 2500u, val); *pct = ((int32_t)p->f_dec * 100) / 127; }
            else if (k == 2u) { text_copy(lbl, "FLT SUSTAIN", 16u); int_text(((int32_t)p->f_sus * 100) / 127, val); text_cat(val, "%"); *pct = ((int32_t)p->f_sus * 100) / 127; }
            else { text_copy(lbl, "FLT RELEASE", 16u); fmt_sec_0_127(p->f_rel, 2500u, val); *pct = ((int32_t)p->f_rel * 100) / 127; }
        } else {
            if (k == 0u) { text_copy(lbl, "ATTACK", 16u); fmt_sec_0_127(p->a_atk, 2000u, val); *pct = ((int32_t)p->a_atk * 100) / 127; }
            else if (k == 1u) { text_copy(lbl, "DECAY", 16u); fmt_sec_0_127(p->a_dec, 3000u, val); *pct = ((int32_t)p->a_dec * 100) / 127; }
            else if (k == 2u) { text_copy(lbl, "SUSTAIN", 16u); int_text(((int32_t)p->a_sus * 100) / 127, val); text_cat(val, "%"); *pct = ((int32_t)p->a_sus * 100) / 127; }
            else { text_copy(lbl, "RELEASE", 16u); fmt_sec_0_127(p->a_rel, 3000u, val); *pct = ((int32_t)p->a_rel * 100) / 127; }
        }
    } else if (ui.page == PAGE_SEL) {
        if (sub == 1u) {
            if (k == 0u) { text_copy(lbl, "FLT ENV AMT", 16u); int_text(p->f1_env_s, val); text_cat(val, "%"); *pct = (p->f1_env_s + 100) / 2; }
            else if (k == 1u) { uint8_t kf = sf_f_keyfollow(p); text_copy(lbl, "KEYFOLLOW", 16u); int_text(kf, val); text_cat(val, "%"); *pct = kf; }
            else if (k == 2u) { int8_t f2e = sf_f2_env(p); text_copy(lbl, "F2 ENV", 16u); int_text(f2e, val); text_cat(val, "%"); *pct = (f2e + 100) / 2; }
            else { uint8_t vs = sf_vel_sens(p); text_copy(lbl, "VEL SENS", 16u); int_text(vs, val); text_cat(val, "%"); *pct = vs; }
        } else {
            uint8_t f1t = sf_f1_type(p), f2t = sf_f2_type(p), rt = sf_f_route(p);
            if (k == 0u) { text_copy(lbl, "FILTER 1", 16u); text_copy(val, FLT_NAMES[f1t], 16u); *pct = (int32_t)f1t * 33; }
            else if (k == 1u) { text_copy(lbl, "ROUTING", 16u); text_copy(val, ROUTE_NAMES[rt % 3u], 16u); *pct = (int32_t)(rt % 3u) * 50; }
            else if (k == 2u) { text_copy(lbl, "FILTER 2", 16u); text_copy(val, FLT_NAMES[f2t], 16u); *pct = (int32_t)f2t * 33; }
            else { uint8_t fb = sf_f_bal(p); text_copy(lbl, "FLT BALANCE", 16u); int_text(fb, val); text_cat(val, "%"); *pct = fb; }
        }
    } else if (ui.page == PAGE_LFO) {
        if (sub == 2u) {
            if (k == 0u) { uint8_t swd = sf_swarm_depth(p); text_copy(lbl, "SWARM", 16u); int_text(swd, val); text_cat(val, "%"); *pct = swd; }
            else if (k == 1u) { uint8_t sr = sf_swarm_rate(p); text_copy(lbl, "SWARM RATE", 16u); fmt_dec1((uint32_t)sr / 2u, "Hz", val); *pct = ((int32_t)sr * 100) / 80; }
            else if (k == 2u) { uint8_t gl = sf_glide(p); text_copy(lbl, "GLIDE", 16u); int_text(gl, val); *pct = ((int32_t)gl * 100) / 85; }
            else {
                int32_t cents = ((int32_t)p->osc2_detune * 78) / 100;
                text_copy(lbl, "OSC2 DETUNE", 16u);
                val[0] = '+';
                int_text(cents, val + 1);
                text_cat(val, "c");
                *pct = ((int32_t)p->osc2_detune * 100) / 127;
            }
        } else if (sub == 1u) {
            if (k == 0u) { text_copy(lbl, "RATE", 16u); fmt_dec1(1u + ((uint32_t)p->lfo2_rate * 199u) / 127u, "Hz", val); *pct = ((int32_t)p->lfo2_rate * 100) / 127; }
            else if (k == 1u) { uint8_t l2d = sf_lfo2_depth(p); text_copy(lbl, "DEPTH", 16u); int_text(l2d, val); text_cat(val, "%"); *pct = l2d; }
            else if (k == 2u) { uint8_t d = sf_lfo2_dest(p); text_copy(lbl, "DESTINATION", 16u); text_copy(val, LFO_NAMES[d % SF_NLFO_DEST], 16u); *pct = ((int32_t)(d % SF_NLFO_DEST) * 100) / (int32_t)(SF_NLFO_DEST - 1u); }
            else { uint8_t s = sf_lfo2_shape(p); text_copy(lbl, "SHAPE", 16u); text_copy(val, LFO_SHAPES[s], 16u); *pct = (int32_t)s * 33; }
        } else {
            if (k == 0u) { text_copy(lbl, "RATE", 16u); fmt_dec1(1u + ((uint32_t)p->lfo1_rate * 199u) / 127u, "Hz", val); *pct = ((int32_t)p->lfo1_rate * 100) / 127; }
            else if (k == 1u) { uint8_t l1d = sf_lfo1_depth(p); text_copy(lbl, "DEPTH", 16u); int_text(l1d, val); text_cat(val, "%"); *pct = l1d; }
            else if (k == 2u) { uint8_t d = sf_lfo1_dest(p); text_copy(lbl, "DESTINATION", 16u); text_copy(val, LFO_NAMES[d % SF_NLFO_DEST], 16u); *pct = ((int32_t)(d % SF_NLFO_DEST) * 100) / (int32_t)(SF_NLFO_DEST - 1u); }
            else { uint8_t s = sf_lfo1_shape(p); text_copy(lbl, "SHAPE", 16u); text_copy(val, LFO_SHAPES[s], 16u); *pct = (int32_t)s * 33; }
        }
    } else if (ui.page == PAGE_EDIT) {
        if (sub == 2u) {
            if (k == 0u) { uint8_t sy = sf_osc_sync(p); text_copy(lbl, "SYNC", 16u); text_copy(val, sy ? "ON" : "OFF", 16u); *pct = sy ? 100 : 0; }
            else if (k == 1u) { uint8_t fm = sf_fm_amt(p); text_copy(lbl, "FM AMT", 16u); int_text(fm, val); text_cat(val, "%"); *pct = fm; }
            else if (k == 2u) { uint8_t up = sf_uni_pan(p); text_copy(lbl, "UNI PAN", 16u); int_text(up, val); text_cat(val, "%"); *pct = up; }
            else { uint8_t dr = sf_fx_drive(p); text_copy(lbl, "DRIVE", 16u); int_text(dr, val); text_cat(val, "%"); *pct = dr; }
        } else if (sub == 1u) {
            if (k == 0u) { uint8_t sv = sf_sub_vol(p); text_copy(lbl, "SUB LEVEL", 16u); int_text(sv, val); text_cat(val, "%"); *pct = sv; }
            else if (k == 1u) { uint8_t sw = sf_sub_wave(p) % 3u; text_copy(lbl, "SUB WAVE", 16u); text_copy(val, SUB_NAMES[sw], 16u); *pct = (int32_t)sw * 50; }
            else if (k == 2u) { uint8_t nv = sf_noise_vol(p); text_copy(lbl, "NOISE", 16u); int_text(nv, val); text_cat(val, "%"); *pct = nv; }
            else { uint8_t rv = sf_ring_vol(p); text_copy(lbl, "RING MOD", 16u); int_text(rv, val); text_cat(val, "%"); *pct = rv; }
        } else {
            uint8_t om = sf_osc_mode(p);
            if (k == 0u) { uint8_t ob = sf_osc_bal(p); text_copy(lbl, "OSC BAL", 16u); int_text(ob, val); text_cat(val, "%"); *pct = ob; }
            else if (k == 1u) { text_copy(lbl, "OSC2 PITCH", 16u); if (p->osc2_semi >= 0) text_copy(val, "+", 16u); int_text(p->osc2_semi, val + (p->osc2_semi >= 0 ? 1 : 0)); text_cat(val, "st"); *pct = ((int32_t)p->osc2_semi + 24) * 100 / 48; }
            else if (k == 2u) {
                if (om == SF_OSC_PULSE || om == SF_OSC_WT) {
                    text_copy(lbl, om == SF_OSC_WT ? "WT POS" : "PULSE W", 16u);
                    int_text(((int32_t)p->pw * 100) / 127, val); text_cat(val, "%");
                    *pct = ((int32_t)p->pw * 100) / 127;
                } else {
                    uint8_t sp = sf_spread(p);
                    text_copy(lbl, "SPREAD", 16u); int_text(sp, val); text_cat(val, "%"); *pct = sp;
                }
            } else {
                uint8_t u = clamp((int32_t)sf_unison(p), 1, 5);
                text_copy(lbl, "UNISON", 16u); int_text(u, val); text_cat(val, "V"); *pct = ((int32_t)u - 1) * 25;
            }
        }
    } else if (ui.page == PAGE_ARP) {
        if (sub == 2u) {
            if (k == 0u) { uint8_t ps = set.prog_style > 16u ? 0u : set.prog_style; text_copy(lbl, "STYLE", 16u); text_copy(val, PROG_STYLES[ps].short_name, 16u); *pct = ((int32_t)ps * 100) / 16; }
            else if (k == 1u) { uint8_t pb = clamp((int32_t)set.prog_bars, 4, 16); text_copy(lbl, "BARS", 16u); int_text(pb, val); text_cat(val, " BAR"); *pct = ((int32_t)pb - 4) * 100 / 12; }
            else if (k == 2u) { uint8_t pv = set.prog_voicing & 3u; text_copy(lbl, "VOICING", 16u); text_copy(val, PROG_VOICING_NAMES[pv], 16u); *pct = ((int32_t)pv * 100) / 3; }
            else { uint8_t pm = set.prog_mode % 3u; text_copy(lbl, "MODE", 16u); text_copy(val, PROG_MODE_NAMES[pm], 16u); *pct = (int32_t)pm * 50; }
        } else if (sub == 1u) {
            if (k == 0u) { text_copy(lbl, "OCTAVES", 16u); int_text(set.arp_octs, val); text_cat(val, " OCT"); *pct = ((int32_t)set.arp_octs - 1) * 50; }
            else if (k == 1u) { text_copy(lbl, "DENSITY", 16u); int_text(set.arp_density, val); text_cat(val, "%"); *pct = ((int32_t)set.arp_density - 10) * 100 / 90; }
            else if (k == 2u) { text_copy(lbl, "GATE", 16u); int_text(set.arp_gate, val); text_cat(val, "%"); *pct = ((int32_t)set.arp_gate - 20) * 100 / 75; }
            else { text_copy(lbl, "ACCENT", 16u); int_text(set.arp_accent, val); text_cat(val, "%"); *pct = (int32_t)set.arp_accent; }
        } else {
            if (k == 0u) { text_copy(lbl, "ARP", 16u); text_copy(val, arp_active ? "ON" : "OFF", 16u); *pct = arp_active ? 100 : 0; }
            else if (k == 1u) { text_copy(lbl, "LATCH", 16u); text_copy(val, set.arp_latch ? "ON" : "OFF", 16u); *pct = set.arp_latch ? 100 : 0; }
            else if (k == 2u) { text_copy(lbl, "PATTERN", 16u); text_copy(val, ARP_MODE_NAMES[set.arp_mode % SF_NARP_MODE], 16u); *pct = ((int32_t)(set.arp_mode % SF_NARP_MODE) * 100) / (int32_t)(SF_NARP_MODE - 1u); }
            else { text_copy(lbl, "RATE", 16u); text_copy(val, ARP_RATE_NAMES[set.arp_rate % SF_NARP_RATE], 16u); *pct = ((int32_t)(set.arp_rate % SF_NARP_RATE) * 100) / (int32_t)(SF_NARP_RATE - 1u); }
        }
    } else if (ui.page == PAGE_SEQ) {
        uint8_t tr = ui.sel_drum % SF_DRUM_VOICES;
        uint32_t dlen = eff_drum_loop_len(set.seq_length);
        if (sub == 1u) {
            uint8_t ep = set.euclid_pulses[tr], er = set.euclid_rot[tr];
            char lbuf[8];
            if (k == 0u) { text_copy(lbl, "EUC HITS", 16u); int_text(ep, val); text_cat(val, "/"); int_text((int32_t)dlen, lbuf); text_cat(val, lbuf); *pct = ((int32_t)ep * 100) / (int32_t)dlen; }
            else if (k == 1u) { text_copy(lbl, "ROTATE", 16u); text_copy(val, "+", 16u); int_text(er, val + 1); *pct = dlen > 1u ? ((int32_t)er * 100) / ((int32_t)dlen - 1) : 0; }
            else if (k == 2u) { text_copy(lbl, "SWING", 16u); int_text(set.swing, val); text_cat(val, "%"); *pct = ((int32_t)set.swing - 50) * 4; }
            else { uint8_t dp = set.drum_preset % 13u; text_copy(lbl, "PATTERN", 16u); text_copy(val, DRUM_PAT_NAMES[dp], 16u); *pct = dp < 12u ? ((int32_t)dp * 100) / 11 : 0; }
        } else if (sub == 2u) {
            uint8_t af = set.drum_auto_fill & 3u;
            if (k == 0u) { uint8_t bar = ui.sel_step / 16u + 1u; uint8_t maxb = (uint8_t)((dlen + 15u) / 16u); text_copy(lbl, "VIEW BAR", 16u); text_copy(val, "BAR ", 16u); int_text(bar, val + 4); *pct = maxb > 1u ? ((int32_t)bar - 1) * 100 / ((int32_t)maxb - 1) : 0; }
            else if (k == 1u) { text_copy(lbl, "DRM LOOP", 16u); text_copy(val, DRUM_LOOP_NAMES[set.drum_loop_bars % 5u], 16u); *pct = (int32_t)(set.drum_loop_bars % 5u) * 25; }
            else if (k == 2u) { text_copy(lbl, "BAR VIEW", 16u); text_copy(val, set.drum_bar_lock ? "PINNED" : "FOLLOW", 16u); *pct = set.drum_bar_lock ? 100 : 0; }
            else { text_copy(lbl, "AUTO FILL", 16u); text_copy(val, AUTO_FILL_NAMES[af], 16u); *pct = (int32_t)af * 33; }
        } else if (sub == 3u) {
            if (k == 0u) { text_copy(lbl, "DUCK AMT", 16u); int_text(set.duck_amt, val); text_cat(val, "%"); *pct = set.duck_amt; }
            else if (k == 1u) { uint8_t ds = set.duck_src % SF_DRUM_VOICES; text_copy(lbl, "DUCK SRC", 16u); text_copy(val, DRUM_NAMES[ds], 16u); *pct = ((int32_t)ds * 100) / (int32_t)(SF_DRUM_VOICES - 1u); }
            else if (k == 2u) { uint16_t dr = (uint16_t)clamp((int32_t)set.duck_rel_ms, 60, 480); text_copy(lbl, "DUCK REL", 16u); int_text((int32_t)dr, val); text_cat(val, "ms"); *pct = ((int32_t)dr - 60) * 100 / 420; }
            else { uint8_t bi = set.drum_bus % SF_NBUS; text_copy(lbl, "DRM BUS", 16u); text_copy(val, BUS_NAMES[bi], 16u); *pct = ((int32_t)bi * 100) / (int32_t)(SF_NBUS - 1u); }
        } else {
            if (k == 0u) { text_copy(lbl, "TUNE", 16u); int8_t tn = set.drum_tune[tr]; if (tn >= 0) text_copy(val, "+", 16u); int_text(tn, val + (tn >= 0 ? 1 : 0)); text_cat(val, "st"); *pct = ((int32_t)tn + 12) * 100 / 24; }
            else if (k == 1u) { text_copy(lbl, "DECAY", 16u); int_text(set.drum_decay[tr], val); text_cat(val, "%"); *pct = ((int32_t)set.drum_decay[tr] - 25) * 100 / 175; }
            else if (k == 2u) { text_copy(lbl, "TONE", 16u); int_text(set.drum_tone[tr], val); text_cat(val, "%"); *pct = set.drum_tone[tr]; }
            else { text_copy(lbl, "LEVEL", 16u); int_text(set.drum_level[tr], val); text_cat(val, "%"); *pct = set.drum_level[tr]; }
        }
    } else if (ui.page == PAGE_REC) {
        uint8_t bars = (uint8_t)((set.seq_length + 15u) / 16u);
        uint8_t ci = set.rec_count_in % 3u;
        uint8_t mm = set.metro_mode % 3u;
        if (k == 0u) { text_copy(lbl, "REC BARS", 16u); int_text(bars, val); text_cat(val, " BAR"); *pct = bars > 1u ? ((int32_t)bars - 1) * 100 / 15 : 0; }
        else if (k == 1u) { text_copy(lbl, "REC SYNC", 16u); text_copy(val, set.rec_quant ? "QUANT" : "FREE", 16u); *pct = set.rec_quant ? 100 : 0; }
        else if (k == 2u) { text_copy(lbl, "COUNT-IN", 16u); text_copy(val, COUNT_IN_NAMES[ci], 16u); *pct = (int32_t)ci * 50; }
        else { text_copy(lbl, "METRO", 16u); text_copy(val, METRO_NAMES[mm], 16u); *pct = (int32_t)mm * 50; }
    } else if (ui.page == PAGE_GLO) {
        if (sub == 3u) {
            if (k == 0u) { text_copy(lbl, "SYNTH CH", 16u); if (set.midi_synth_ch == 0u) text_copy(val, "OMNI", 16u); else int_text(set.midi_synth_ch, val); *pct = ((int32_t)set.midi_synth_ch * 100) / 16; }
            else if (k == 1u) { text_copy(lbl, "DRUM CH", 16u); if (set.midi_drum_ch == 0u) text_copy(val, "OFF", 16u); else int_text(set.midi_drum_ch, val); *pct = ((int32_t)set.midi_drum_ch * 100) / 16; }
            else if (k == 2u) { text_copy(lbl, "BT MIDI", 16u); text_copy(val, BT_MODE_NAMES[set.bt_mode % 4u], 16u); *pct = ((int32_t)(set.bt_mode % 4u) * 100) / 3; }
            else { text_copy(lbl, "OUT LEVEL", 16u); text_copy(val, OUT_MODE_NAMES[set.audio_out_mode % 3u], 16u); *pct = ((int32_t)(set.audio_out_mode % 3u) * 100) / 2; }
        } else if (sub == 2u) {
            if (k == 0u) { text_copy(lbl, "STYLE", 16u); text_copy(val, RAND_NAMES[set.rand_style % SF_NRAND_STYLE], 16u); *pct = ((int32_t)set.rand_style * 100) / 7; }
            else if (k == 1u) { text_copy(lbl, "RANDOMIZE", 16u); if (rand_count) { text_copy(val, "GEN #", 16u); int_text((int32_t)rand_count, val + 5); } else text_copy(val, "TURN!", 16u); *pct = (int32_t)(rand_count & 15u) * 6; }
            else if (k == 2u) { text_copy(lbl, "CHAOS", 16u); int_text(set.rand_chaos, val); text_cat(val, "%"); *pct = ((int32_t)set.rand_chaos - 20) * 100 / 80; }
            else { text_copy(lbl, "BANK X", 16u); slot3_text(target_bankx_slot, val); if (bankx_is_used(target_bankx_slot)) text_cat(val, "*"); *pct = ((int32_t)target_bankx_slot * 100) / 127; }
        } else if (sub == 1u) {
            if (k == 0u) { text_copy(lbl, "THEME", 16u); text_copy(val, THEME_NAMES[set.palette % 8u], 16u); *pct = ((int32_t)(set.palette % 8u) * 100) / 7; }
            else if (k == 1u) { text_copy(lbl, "VOICE MODE", 16u); text_copy(val, VOICE_MODE_NAMES[set.voice_mode % 3u], 16u); *pct = ((int32_t)(set.voice_mode % 3u) * 100) / 2; }
            else if (k == 2u) { uint8_t pv = sf_polyphony(p); text_copy(lbl, "POLY", 16u); int_text(pv, val); text_cat(val, "V"); *pct = ((int32_t)pv - 1) * 100 / 7; }
            else { text_copy(lbl, "AT DEST", 16u); text_copy(val, AT_DEST_NAMES[set.at_dest % 6u], 16u); *pct = ((int32_t)(set.at_dest % 6u) * 100) / 5; }
        } else {
            if (k == 0u) { text_copy(lbl, "ROOT", 16u); text_copy(val, NOTE12[set.root % 12u], 16u); *pct = ((int32_t)set.root * 100) / 11; }
            else if (k == 1u) { text_copy(lbl, "SCALE", 16u); text_copy(val, SCALE_NAMES[set.scale % SF_NSCALE], 16u); *pct = ((int32_t)set.scale * 100) / 11; }
            else if (k == 2u) { text_copy(lbl, "CHORD", 16u); text_copy(val, CHORD_NAMES[set.chord_mode % SF_NCHORD], 16u); *pct = ((int32_t)set.chord_mode * 25); }
            else { text_copy(lbl, "TEMPO", 16u); int_text(set.bpm, val); text_cat(val, " BPM"); *pct = ((int32_t)set.bpm - 1) * 100 / 379; }
        }
    } else if (ui.page == PAGE_HOME && sub == 2u) {
        if (k == 0u) { text_copy(lbl, "SYNTH LVL", 16u); int_text(set.synth_vol, val); text_cat(val, "%"); *pct = set.synth_vol; }
        else if (k == 1u) { text_copy(lbl, "PROG LVL", 16u); int_text(set.prog_vol, val); text_cat(val, "%"); *pct = set.prog_vol; }
        else if (k == 2u) { text_copy(lbl, "ARP LVL", 16u); int_text(set.arp_vol, val); text_cat(val, "%"); *pct = set.arp_vol; }
        else { text_copy(lbl, "DRM LVL", 16u); int_text(set.drum_vol, val); text_cat(val, "%"); *pct = set.drum_vol; }
    } else if (ui.page == PAGE_HOME && sub == 1u) {
        if (k == 0u) {
            text_copy(lbl, "PATCH GAIN", 16u);
            if (cur_patch_gain_db > 0) { val[0] = '+'; int_text(cur_patch_gain_db, val + 1); }
            else int_text(cur_patch_gain_db, val);
            text_cat(val, "dB");
            *pct = ((int32_t)cur_patch_gain_db + 12) * 100 / 24;
        }
        else if (k == 1u) {
            int8_t tv = sf_tilt_eq(p);
            text_copy(lbl, "TILT EQ", 16u);
            if (tv > 0) { val[0] = '+'; int_text(tv, val + 1); }
            else if (tv < 0) int_text(tv, val);
            else text_copy(val, "FLAT", 16u);
            *pct = ((int32_t)tv + 7) * 100 / 14;
        }
        else if (k == 2u) {
            uint16_t mw = sf_ms_width_pct(p);
            text_copy(lbl, "M/S WIDTH", 16u);
            int_text(mw, val);
            text_cat(val, "%");
            *pct = (int32_t)(mw / 2u);
        }
        else {
            uint8_t pn = sf_punch_pct(p);
            text_copy(lbl, "PUNCH", 16u);
            int_text(pn, val);
            text_cat(val, "%");
            *pct = (int32_t)pn;
        }
    } else {
        if (k == 0u) { text_copy(lbl, "CUTOFF 1", 16u); fmt_hz_0_127(p->f1_cut, val); *pct = ((int32_t)p->f1_cut * 100) / 127; }
        else if (k == 1u) { text_copy(lbl, "RESO 1", 16u); fmt_dec1(5u + ((uint32_t)p->f1_res * 175u) / 127u, "", val); *pct = ((int32_t)p->f1_res * 100) / 127; }
        else if (k == 2u) { text_copy(lbl, "CUTOFF 2", 16u); fmt_hz_0_127(p->f2_cut, val); *pct = ((int32_t)p->f2_cut * 100) / 127; }
        else { text_copy(lbl, "RESO 2", 16u); fmt_dec1(5u + ((uint32_t)p->f2_res * 175u) / 127u, "", val); *pct = ((int32_t)p->f2_res * 100) / 127; }
    }
}

static void handle_knob(uint32_t now, uint8_t k, int32_t d)
{
    sf_preset_t *p = &set.patch;
    uint8_t sub = ui.sub[ui.page];
    char lbl[16], val[16];
    int32_t pct = 0;

    if (k == 2u) ui.k3_turns = (uint8_t)(ui.k3_turns + d);

    if (ui.conf_type == CONF_SAVE || ui.conf_type == CONF_RAND_LEAVE) {
        ui.conf_bx_slot = (uint8_t)(((int32_t)ui.conf_bx_slot + d + (int32_t)SF_BANK_X_SLOTS * 4) % (int32_t)SF_BANK_X_SLOTS);
        if (ui.conf_type == CONF_SAVE) ui.conf_dest_slot = 0u;
        target_bankx_slot = ui.conf_bx_slot;
        ui.redraw = 1u;
        return;
    }
    if (ui.conf_type == CONF_CLEAR_LOOP) {
        ui.conf_clear_target = (uint8_t)(((int32_t)ui.conf_clear_target + d + 6) % 3);
        ui.redraw = 1u;
        return;
    }

    if ((plat_buttons() >> B_REC) & 1u) {
        ui.rec_hold_start = 0u;
        ui.rec_did_long = 1u;
        if (k == 0u) {
            uint32_t old_eff = eff_drum_loop_len(set.seq_length);
            uint8_t b = (uint8_t)clamp(((int32_t)set.seq_length + 15) / 16 + (d > 0 ? 1 : -1), 1, 16);
            set.seq_length = (uint16_t)(b * 16u);
            if (set.drum_loop_bars >= 4u) expand_drum_bars(old_eff, eff_drum_loop_len(set.seq_length));
            int_text(b, val); text_cat(val, " BAR");
            text_copy(lbl, "REC BARS", 16u);
            pct = b > 1u ? ((int32_t)b - 1) * 100 / 15 : 0;
        } else if (k == 1u) {
            set.rec_quant = set.rec_quant ? 0u : 1u;
            text_copy(lbl, "REC SYNC", 16u);
            text_copy(val, set.rec_quant ? "QUANT" : "FREE", 16u);
            pct = set.rec_quant ? 100 : 0;
        } else if (k == 2u) {
            set.rec_count_in = (uint8_t)(((int32_t)set.rec_count_in + (d > 0 ? 1 : 2)) % 3);
            text_copy(lbl, "COUNT-IN", 16u);
            text_copy(val, COUNT_IN_NAMES[set.rec_count_in % 3u], 16u);
            pct = (int32_t)(set.rec_count_in % 3u) * 50;
        } else {
            set.metro_mode = (uint8_t)(((int32_t)set.metro_mode + (d > 0 ? 1 : 2)) % 3);
            text_copy(lbl, "METRO", 16u);
            text_copy(val, METRO_NAMES[set.metro_mode % 3u], 16u);
            pct = (int32_t)(set.metro_mode % 3u) * 50;
        }
        mark_drum_mix_dirty(now);
        sync_engine_cfg();
        show_hud_param(now, (uint8_t)(k + 1u), lbl, val, pct, COL_RED);
        return;
    }

    if (ui.page == PAGE_FX) {
        if (sub == 2u) {
            if (k == 0u) {
                uint8_t gs = (uint8_t)(((int32_t)sf_gate_shape(p) + (d > 0 ? 1 : 11)) % 12);
                sf_set_gate_shape(p, gs);
            } else if (k == 1u) {
                sf_set_gate_depth_idx(p, (int32_t)sf_gate_depth_idx(p) + (d > 0 ? 1 : -1));
            } else if (k == 2u) {
                sf_set_gate_smooth_idx(p, (int32_t)sf_gate_smooth_idx(p) + (d > 0 ? 1 : -1));
            } else {
                uint8_t gr = (uint8_t)(((int32_t)sf_gate_rate(p) + (d > 0 ? 1 : 3)) & 3);
                sf_set_gate_rate(p, gr);
            }
        } else if (sub == 1u) {
            if (k == 0u) sf_set_fx_del_mix(p, (uint8_t)clamp((int32_t)sf_fx_del_mix(p) + d * 4, 0, 100));
            else if (k == 1u) sf_set_fx_del_fb(p, (uint8_t)clamp((int32_t)sf_fx_del_fb(p) + d * 4, 0, 95));
            else if (k == 2u) {
                uint8_t nsp = (uint8_t)(((uint32_t)sf_fx_space(p) + (d > 0 ? 1u : (SF_NSPACE - 1u))) % SF_NSPACE);
                sf_set_fx_space(p, nsp);
            }
            else { uint8_t s = (uint8_t)((sf_sat_mode(p) + (d > 0 ? 1u : 3u)) & 3u); p->f2_type_route = (p->f2_type_route & 0x3Fu) | (s << 6); }
        } else {
            if (k == 0u) sf_set_fx_shimmer(p, (uint8_t)clamp((int32_t)sf_fx_shimmer(p) + d * 4, 0, 100));
            else if (k == 1u) sf_set_fx_cloud(p, (uint8_t)clamp((int32_t)sf_fx_cloud(p) + d * 4, 0, 100));
            else if (k == 2u) {
                int32_t cur = (int32_t)sf_fx_del_time(p);
                uint8_t ndt = (uint8_t)((cur > 100 || (cur >= 98 && d > 0))
                    ? clamp(cur + (d > 0 ? 1 : -1), 5, 106)
                    : clamp(cur + d * 3, 5, 106));
                sf_set_fx_del_time(p, ndt);
            }
            else sf_set_fx_reverb(p, (uint8_t)clamp((int32_t)sf_fx_reverb(p) + d * 4, 0, 100));
        }
    } else if (ui.page == PAGE_ENV) {
        ui.last_env_seg = (uint8_t)(k + 1u);
        ui.last_env_until = now + 1400u;
        if (sub == 1u) {
            if (k == 0u) p->f_atk = (uint8_t)clamp((int32_t)p->f_atk + d * 4, 0, 127);
            else if (k == 1u) p->f_dec = (uint8_t)clamp((int32_t)p->f_dec + d * 4, 0, 127);
            else if (k == 2u) p->f_sus = (uint8_t)clamp((int32_t)p->f_sus + d * 4, 0, 127);
            else p->f_rel = (uint8_t)clamp((int32_t)p->f_rel + d * 4, 0, 127);
        } else {
            if (k == 0u) p->a_atk = (uint8_t)clamp((int32_t)p->a_atk + d * 4, 0, 127);
            else if (k == 1u) p->a_dec = (uint8_t)clamp((int32_t)p->a_dec + d * 4, 0, 127);
            else if (k == 2u) p->a_sus = (uint8_t)clamp((int32_t)p->a_sus + d * 4, 0, 127);
            else p->a_rel = (uint8_t)clamp((int32_t)p->a_rel + d * 4, 0, 127);
        }
    } else if (ui.page == PAGE_SEL) {
        if (sub == 1u) {
            if (k == 0u) p->f1_env_s = (int8_t)clamp((int32_t)p->f1_env_s + d * 5, -100, 100);
            else if (k == 1u) sf_set_f_keyfollow(p, (uint8_t)clamp((int32_t)sf_f_keyfollow(p) + d * 4, 0, 100));
            else if (k == 2u) sf_set_f2_env(p, (int32_t)sf_f2_env(p) + d * 10);
            else sf_set_vel_sens(p, (int32_t)sf_vel_sens(p) + d * 5);
        } else {
            if (k == 0u) { uint8_t ft = (uint8_t)((sf_f1_type(p) + (d > 0 ? 1u : 3u)) & 3u); p->f2_type_route = (p->f2_type_route & ~3u) | ft; }
            else if (k == 1u) { uint8_t rt = (uint8_t)(((int32_t)sf_f_route(p) + (d > 0 ? 1 : 2)) % 3); p->f2_type_route = (p->f2_type_route & ~0x30u) | (rt << 4); }
            else if (k == 2u) { uint8_t ft = (uint8_t)((sf_f2_type(p) + (d > 0 ? 1u : 3u)) & 3u); p->f2_type_route = (p->f2_type_route & ~0x0Cu) | (ft << 2); }
            else sf_set_f_bal(p, (uint8_t)clamp((int32_t)sf_f_bal(p) + d * 4, 0, 100));
        }
    } else if (ui.page == PAGE_LFO) {
        if (sub == 2u) {
            if (k == 0u) sf_set_swarm_depth(p, (uint8_t)clamp((int32_t)sf_swarm_depth(p) + d * 4, 0, 100));
            else if (k == 1u) sf_set_swarm_rate(p, (uint8_t)clamp((int32_t)sf_swarm_rate(p) + d * 2, 1, 80));
            else if (k == 2u) sf_set_glide(p, (uint8_t)clamp((int32_t)sf_glide(p) + d * 3, 0, 85));
            else p->osc2_detune = (uint8_t)clamp((int32_t)p->osc2_detune + d * 3, 0, 127);
        } else if (sub == 1u) {
            if (k == 0u) p->lfo2_rate = (uint8_t)clamp((int32_t)p->lfo2_rate + d * 3, 0, 127);
            else if (k == 1u) sf_set_lfo2_depth(p, (uint8_t)clamp((int32_t)sf_lfo2_depth(p) + d * 4, 0, 100));
            else if (k == 2u) { uint8_t dd = (uint8_t)(((int32_t)sf_lfo2_dest(p) + d + (int32_t)SF_NLFO_DEST) % (int32_t)SF_NLFO_DEST); p->lfo2_meta = (p->lfo2_meta & ~0x0Fu) | dd; }
            else { uint8_t sh = (uint8_t)((sf_lfo2_shape(p) + (d > 0 ? 1u : 3u)) & 3u); p->lfo2_meta = (p->lfo2_meta & ~0x30u) | (sh << 4); }
        } else {
            if (k == 0u) p->lfo1_rate = (uint8_t)clamp((int32_t)p->lfo1_rate + d * 3, 0, 127);
            else if (k == 1u) sf_set_lfo1_depth(p, (uint8_t)clamp((int32_t)sf_lfo1_depth(p) + d * 4, 0, 100));
            else if (k == 2u) { uint8_t dd = (uint8_t)(((int32_t)sf_lfo1_dest(p) + d + (int32_t)SF_NLFO_DEST) % (int32_t)SF_NLFO_DEST); p->lfo1_meta = (p->lfo1_meta & ~0x0Fu) | dd; }
            else { uint8_t sh = (uint8_t)((sf_lfo1_shape(p) + (d > 0 ? 1u : 3u)) & 3u); p->lfo1_meta = (p->lfo1_meta & ~0x30u) | (sh << 4); }
        }
    } else if (ui.page == PAGE_EDIT) {
        if (sub == 2u) {
            if (k == 0u) p->osc_meta ^= 0x08u;
            else if (k == 1u) sf_set_fm_amt(p, (uint8_t)clamp((int32_t)sf_fm_amt(p) + d * 4, 0, 100));
            else if (k == 2u) sf_set_uni_pan(p, (uint8_t)clamp((int32_t)sf_uni_pan(p) + d * 4, 0, 100));
            else sf_set_fx_drive(p, (uint8_t)clamp((int32_t)sf_fx_drive(p) + d * 4, 0, 100));
        } else if (sub == 1u) {
            if (k == 0u) sf_set_sub_vol(p, (uint8_t)clamp((int32_t)sf_sub_vol(p) + d * 4, 0, 100));
            else if (k == 1u) { uint8_t sw = (uint8_t)(((int32_t)sf_sub_wave(p) + d + 3) % 3); p->osc_meta = (p->osc_meta & ~0x30u) | (sw << 4); }
            else if (k == 2u) sf_set_noise_vol(p, (uint8_t)clamp((int32_t)sf_noise_vol(p) + d * 4, 0, 100));
            else sf_set_ring_vol(p, (uint8_t)clamp((int32_t)sf_ring_vol(p) + d * 4, 0, 100));
        } else {
            uint8_t om = sf_osc_mode(p);
            if (k == 0u) sf_set_osc_bal(p, (uint8_t)clamp((int32_t)sf_osc_bal(p) + d * 4, 0, 100));
            else if (k == 1u) p->osc2_semi = (int8_t)clamp((int32_t)p->osc2_semi + d, -24, 24);
            else if (k == 2u) {
                if (om == SF_OSC_PULSE || om == SF_OSC_WT) p->pw = (uint8_t)clamp((int32_t)p->pw + d * 4, 6, 121);
                else sf_set_spread(p, (uint8_t)clamp((int32_t)sf_spread(p) + d * 4, 0, 100));
            } else {
                uint8_t u = (uint8_t)clamp((int32_t)sf_unison(p) + (d > 0 ? 1 : -1), 1, 5);
                p->unison_poly = (p->unison_poly & ~7u) | (u - 1u);
            }
        }
    } else if (ui.page == PAGE_ARP) {
        if (sub == 2u) {
            if (k == 0u) {
                set.prog_style = (uint8_t)(((int32_t)set.prog_style + (d > 0 ? 1 : 16)) % 17);
                prog_active = (set.prog_style > 0u) ? 1u : 0u;
                if (prog_active) disarm_arp_for_prog();
                else prog_release_notes();
            } else if (k == 1u) {
                set.prog_bars = (uint8_t)clamp((int32_t)set.prog_bars + (d > 0 ? 1 : -1), 4, 16);
            } else if (k == 2u) {
                set.prog_voicing = (uint8_t)(((int32_t)set.prog_voicing + (d > 0 ? 1 : 3)) & 3);
            } else {
                set.prog_mode = (uint8_t)(((int32_t)set.prog_mode + (d > 0 ? 1 : 2)) % 3);
                prog_release_notes();
            }
        } else if (sub == 1u) {
            if (k == 0u) set.arp_octs = (uint8_t)clamp((int32_t)set.arp_octs + (d > 0 ? 1 : -1), 1, 3);
            else if (k == 1u) set.arp_density = (uint8_t)clamp((int32_t)set.arp_density + d * 5, 10, 100);
            else if (k == 2u) set.arp_gate = (uint8_t)clamp((int32_t)set.arp_gate + d * 5, 20, 95);
            else set.arp_accent = (uint8_t)clamp((int32_t)set.arp_accent + d * 5, 0, 100);
        } else {
            if (k == 0u) {
                if (d > 0) { arp_active = 1u; arp_auto_by_latch = 0u; disarm_prog_for_arp(); }
                else arp_clear_holds(1u, 1u);
            } else if (k == 1u) {
                if (d > 0) {
                    if (!set.arp_latch) {
                        arp_auto_by_latch = arp_active ? 0u : 1u;
                        set.arp_latch = 1u;
                        arp_active = 1u;
                        disarm_prog_for_arp();
                    }
                } else if (set.arp_latch) {
                    arp_clear_holds((arp_auto_by_latch || !arp_active) ? 1u : 0u, 1u);
                }
            } else if (k == 2u) {
                set.arp_mode = (uint8_t)(((int32_t)set.arp_mode + d + (int32_t)SF_NARP_MODE * 2) % (int32_t)SF_NARP_MODE);
            } else {
                set.arp_rate = (uint8_t)(((int32_t)set.arp_rate + d + (int32_t)SF_NARP_RATE * 2) % (int32_t)SF_NARP_RATE);
            }
        }
    } else if (ui.page == PAGE_SEQ) {
        uint8_t tr = ui.sel_drum % SF_DRUM_VOICES;
        uint32_t dlen = eff_drum_loop_len(set.seq_length);
        if (sub == 1u) {
            if (k == 0u) apply_euclidean(tr, (uint32_t)clamp((int32_t)set.euclid_pulses[tr] + (d > 0 ? 1 : -1), 0, (int32_t)dlen), set.euclid_rot[tr]);
            else if (k == 1u) apply_euclidean(tr, set.euclid_pulses[tr], (uint32_t)(((int32_t)set.euclid_rot[tr] + d + (int32_t)dlen) % (int32_t)dlen));
            else if (k == 2u) set.swing = (uint8_t)clamp((int32_t)set.swing + d, 50, 75);
            else {
                uint8_t np = (set.drum_preset >= 12u) ? (d > 0 ? 0u : 11u) : (uint8_t)(((int32_t)set.drum_preset + (d > 0 ? 1 : 11)) % 12);
                apply_drum_preset(np);
            }
        } else if (sub == 2u) {
            if (k == 0u) { uint8_t bars = (uint8_t)((dlen + 15u) / 16u); uint8_t nb = (uint8_t)(((int32_t)(ui.sel_step / 16u) + (d > 0 ? 1 : -1) + (int32_t)bars) % (int32_t)bars); ui.sel_step = (uint8_t)(nb * 16u); }
            else if (k == 1u) {
                uint32_t old_dlen = dlen;
                set.drum_loop_bars = (uint8_t)(((int32_t)set.drum_loop_bars + (d > 0 ? 1 : 4)) % 5);
                expand_drum_bars(old_dlen, eff_drum_loop_len(set.seq_length));
            } else if (k == 2u) {
                set.drum_bar_lock = set.drum_bar_lock ? 0u : 1u;
            } else {
                set.drum_auto_fill = (uint8_t)(((int32_t)set.drum_auto_fill + (d > 0 ? 1 : 3)) & 3);
            }
        } else if (sub == 3u) {
            if (k == 0u) set.duck_amt = (uint8_t)clamp((int32_t)set.duck_amt + d * 4, 0, 100);
            else if (k == 1u) set.duck_src = (uint8_t)(((int32_t)set.duck_src + d + (int32_t)SF_DRUM_VOICES) % (int32_t)SF_DRUM_VOICES);
            else if (k == 2u) set.duck_rel_ms = (uint16_t)clamp((int32_t)set.duck_rel_ms + d * 20, 60, 480);
            else set.drum_bus = (uint8_t)(((int32_t)set.drum_bus + d + (int32_t)SF_NBUS) % (int32_t)SF_NBUS);
        } else {
            if (k == 0u) set.drum_tune[tr] = (int8_t)clamp((int32_t)set.drum_tune[tr] + d, -12, 12);
            else if (k == 1u) set.drum_decay[tr] = (uint8_t)clamp((int32_t)set.drum_decay[tr] + d * 5, 25, 200);
            else if (k == 2u) set.drum_tone[tr] = (uint8_t)clamp((int32_t)set.drum_tone[tr] + d * 4, 0, 100);
            else set.drum_level[tr] = (uint8_t)clamp((int32_t)set.drum_level[tr] + d * 4, 0, 100);
        }
        mark_drum_mix_dirty(now);
    } else if (ui.page == PAGE_REC) {
        if (k == 0u) {
            uint32_t old_eff = eff_drum_loop_len(set.seq_length);
            uint8_t b = (uint8_t)clamp(((int32_t)set.seq_length + 15) / 16 + (d > 0 ? 1 : -1), 1, 16);
            set.seq_length = (uint16_t)(b * 16u);
            if (set.drum_loop_bars >= 4u) expand_drum_bars(old_eff, eff_drum_loop_len(set.seq_length));
        } else if (k == 1u) {
            set.rec_quant = set.rec_quant ? 0u : 1u;
        } else if (k == 2u) {
            set.rec_count_in = (uint8_t)(((int32_t)set.rec_count_in + (d > 0 ? 1 : 2)) % 3);
        } else {
            set.metro_mode = (uint8_t)(((int32_t)set.metro_mode + (d > 0 ? 1 : 2)) % 3);
        }
        mark_drum_mix_dirty(now);
    } else if (ui.page == PAGE_GLO) {
        if (sub == 3u) {
            if (k == 0u) set.midi_synth_ch = (uint8_t)(((int32_t)set.midi_synth_ch + d + 34) % 17);
            else if (k == 1u) set.midi_drum_ch = (uint8_t)(((int32_t)set.midi_drum_ch + d + 34) % 17);
            else if (k == 2u) {
                set.bt_mode = (uint8_t)(((int32_t)set.bt_mode + d + 8) % 4);
                set.ble_off = (set.bt_mode == 3u) ? 1u : 0u;
                plat_ble_enable(set.ble_off ? 0 : 1);
            } else {
                set.audio_out_mode = (uint8_t)(((int32_t)set.audio_out_mode + d + 6) % 3);
            }
        } else if (sub == 2u) {
            if (k == 0u) set.rand_style = (uint8_t)(((int32_t)set.rand_style + d + (int32_t)SF_NRAND_STYLE) % (int32_t)SF_NRAND_STYLE);
            else if (k == 1u) randomize_patch();
            else if (k == 2u) set.rand_chaos = (uint8_t)clamp((int32_t)set.rand_chaos + d * 5, 20, 100);
            else target_bankx_slot = (uint8_t)(((int32_t)target_bankx_slot + d + (int32_t)SF_BANK_X_SLOTS) % (int32_t)SF_BANK_X_SLOTS);
        } else if (sub == 1u) {
            if (k == 0u) {
                set.palette = (uint8_t)(((int32_t)set.palette + (d > 0 ? 1 : 7)) % 8);
                if (set.palette == 7u) set.theme_seed = xorshift32() | 1u;
                mark_drum_mix_dirty(now);
            }
            else if (k == 1u) {
                set.voice_mode = (uint8_t)(((int32_t)set.voice_mode + (d > 0 ? 1 : 2)) % 3);
                sf_dsp_all_notes_off();
                mark_drum_mix_dirty(now);
            }
            else if (k == 2u) { uint8_t pv = (uint8_t)clamp((int32_t)sf_polyphony(p) + (d > 0 ? 1 : -1), 1, 8); p->unison_poly = (p->unison_poly & ~0x38u) | ((pv - 1u) << 3); }
            else { set.at_dest = (uint8_t)(((int32_t)set.at_dest + (d > 0 ? 1 : 5)) % 6); }
        } else {
            if (k == 0u) set.root = (uint8_t)(((int32_t)set.root + d + 12) % 12);
            else if (k == 1u) set.scale = (uint8_t)(((int32_t)set.scale + d + (int32_t)SF_NSCALE) % (int32_t)SF_NSCALE);
            else if (k == 2u) set.chord_mode = (uint8_t)(((int32_t)set.chord_mode + d + (int32_t)SF_NCHORD) % (int32_t)SF_NCHORD);
            else { int32_t step = (d == 1 || d == -1) ? d : (d * 2); set.bpm = (uint16_t)clamp((int32_t)set.bpm + step, 1, 380); mark_drum_mix_dirty(now); }
        }
    } else if (ui.page == PAGE_HOME && sub == 2u) {
        if (k == 0u) set.synth_vol = (uint8_t)clamp((int32_t)set.synth_vol + d * 4, 0, 100);
        else if (k == 1u) set.prog_vol = (uint8_t)clamp((int32_t)set.prog_vol + d * 4, 0, 100);
        else if (k == 2u) set.arp_vol = (uint8_t)clamp((int32_t)set.arp_vol + d * 4, 0, 100);
        else set.drum_vol = (uint8_t)clamp((int32_t)set.drum_vol + d * 4, 0, 100);
    } else if (ui.page == PAGE_HOME && sub == 1u) {
        if (k == 0u) {
            cur_patch_gain_db = (int8_t)clamp((int32_t)cur_patch_gain_db + d, -12, 12);
            if (set.bank == 9u) {
                set.preset_gain_db[SF_ROM_COUNT + (set.prog % SF_BANK_X_SLOTS)] = cur_patch_gain_db;
                mark_drum_mix_dirty(now);
            } else {
                set_dirty = 1u;
            }
        }
        else if (k == 1u) sf_set_tilt_eq(p, (int32_t)sf_tilt_eq(p) + (d > 0 ? 1 : -1));
        else if (k == 2u) sf_set_ms_width_idx(p, (int32_t)sf_ms_width_idx(p) + (d > 0 ? 1 : -1));
        else sf_set_punch_idx(p, (int32_t)sf_punch_idx(p) + (d > 0 ? 1 : -1));
    } else {
        if (k == 0u) p->f1_cut = (uint8_t)clamp((int32_t)p->f1_cut + d * 3, 0, 127);
        else if (k == 1u) p->f1_res = (uint8_t)clamp((int32_t)p->f1_res + d * 4, 0, 127);
        else if (k == 2u) p->f2_cut = (uint8_t)clamp((int32_t)p->f2_cut + d * 3, 0, 127);
        else p->f2_res = (uint8_t)clamp((int32_t)p->f2_res + d * 4, 0, 127);
    }

    if ((ui.page == PAGE_HOME && sub == 0u) ||
        (ui.page == PAGE_HOME && sub == 1u && k > 0u) ||
        ui.page == PAGE_FX || ui.page == PAGE_SEL ||
        ui.page == PAGE_ENV || ui.page == PAGE_LFO || ui.page == PAGE_EDIT ||
        (ui.page == PAGE_GLO && sub == 1u && k == 2u)) {
        set_dirty = 1u;
    } else if ((ui.page == PAGE_HOME && sub == 2u) || ui.page == PAGE_ARP || ui.page == PAGE_GLO || ui.page == PAGE_REC) {
        mark_drum_mix_dirty(now);
    }
    if ((ui.page == PAGE_HOME && (sub == 0u || sub == 1u)) ||
        ui.page == PAGE_FX || ui.page == PAGE_SEL ||
        ui.page == PAGE_ENV || ui.page == PAGE_LFO || ui.page == PAGE_EDIT) {
        sync_patch_cfg();
    } else {
        sync_engine_cfg();
    }
    knob_label_val(k, lbl, val, &pct);
    show_hud_param(now, (uint8_t)(k + 1u), lbl, val, pct, (k < 2u) ? theme_accent() : COL_AMBER);
}

static void cycle_page_btn(uint32_t now, uint8_t target, const char *t, const char *s, uint16_t acc)
{
    ui.mute_held = 0u;
    ui.mute_latched = 0u;
    if (ui.page != target) {
        ui.page = target;
        ui.sub[target] = 0u;
        show_hud_badge(now, t, s, acc, 800u);
    } else if ((uint8_t)(ui.sub[target] + 1u) < PAGE_SUBS[target]) {
        ui.sub[target]++;
        show_hud_badge(now, t, s, acc, 800u);
    } else {
        ui.page = PAGE_HOME;
        ui.sub[PAGE_HOME] = 0u;
        show_hud_badge(now, "PATCH PERF (1/3)", "MAIN HOME PAGE", COL_CYAN, 700u);
    }
    ui.redraw = 1u;
}

static void reconcile_released_keys(uint32_t keys)
{
    uint32_t k, i;
    uint8_t touched_prog = 0u;
    for (k = 0u; k < NKEYS; k++) {
        if ((keys >> k) & 1u) continue;
        if (ui.held_chord_cnt[k] > 0u) {
            for (i = 0u; i < ui.held_chord_cnt[k]; i++) {
                uint8_t nn = ui.held_notes[k][i];
                sf_dsp_note_off(nn);
                send_midi_note_off(nn);
            }
            ui.held_chord_cnt[k] = 0u;
            panel_held_mask &= ~(1u << k);
        }
        if (arp_held[k]) {
            arp_held[k] = 0u;
            if (!set.arp_latch) arp_order_remove((uint16_t)(0x0100u | k));
        }
        if (prog_panel_held[k]) {
            prog_panel_held[k] = 0u;
            touched_prog = 1u;
        }
    }
    if (touched_prog) {
        prog_recount_held();
        if (prog_active && set.prog_style > 0u && set.prog_mode == 0u && prog_trig_key_cnt == 0u) {
            prog_release_notes();
        }
    }
}

static void input(uint32_t now)
{
    uint32_t b = plat_buttons();
    uint32_t down = b & ~ui.prev_btn;
    uint32_t up = ~b & ui.prev_btn;
    uint32_t keys;
    uint32_t kdown, kup;
    int32_t d;
    uint32_t k, i;
    static const uint8_t BLK[11] = PLAT_BLACK_KEYS;
    static const uint8_t WHT[16] = PLAT_WHITE_KEYS;

#ifdef APP_TOUCH
    touch_poll();
    keys = touch_keys();
#else
    keys = plat_keys();
#endif
    kdown = keys & ~ui.prev_keys;
    kup = ~keys & ui.prev_keys;

    /* Any button, key, or encoder cancels boot splash or About App screen cleanly */
    if (now < ui.boot_until && (down || kdown)) {
        ui.boot_until = now;
        sf_dsp_stop_jingle();
        ui.redraw = 1u;
    }
    if (now < ui.about_until && (down || kdown)) {
        ui.about_until = 0u;
        sf_dsp_stop_jingle();
        ui.redraw = 1u;
        if (!kdown) { reconcile_released_keys(keys); ui.prev_btn = b; ui.prev_keys = keys; return; }
    }

    if (down || kdown) { ui.last_menu_ms = now; ui.last_activity_ms = now; }

    /* 1. Encoders */
    if ((d = plat_enc(EN_SELECT)) != 0) {
        if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); }
        if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); }
        ui.last_menu_ms = now; ui.last_activity_ms = now;
        if ((b >> B_REC) & 1u) {
            char vbuf[16];
            uint32_t old_eff = eff_drum_loop_len(set.seq_length);
            uint8_t nb = (uint8_t)clamp(((int32_t)set.seq_length + 15) / 16 + (d > 0 ? 1 : -1), 1, 16);
            ui.rec_hold_start = 0u;
            ui.rec_did_long = 1u;
            set.seq_length = (uint16_t)(nb * 16u);
            if (set.drum_loop_bars >= 4u) expand_drum_bars(old_eff, eff_drum_loop_len(set.seq_length));
            mark_drum_mix_dirty(now);
            sync_engine_cfg();
            int_text(nb, vbuf);
            text_cat(vbuf, " BAR");
            show_hud_param(now, 0u, "REC BARS", vbuf, nb > 1u ? ((int32_t)nb - 1) * 100 / 15 : 0, COL_RED);
        } else if (ui.conf_type == CONF_SAVE || ui.conf_type == CONF_RAND_LEAVE) {
            ui.conf_bx_slot = (uint8_t)(((int32_t)ui.conf_bx_slot + d + (int32_t)SF_BANK_X_SLOTS * 4) % (int32_t)SF_BANK_X_SLOTS);
            if (ui.conf_type == CONF_SAVE) ui.conf_dest_slot = 0u;
            target_bankx_slot = ui.conf_bx_slot;
            ui.redraw = 1u;
        } else if (ui.conf_type == CONF_CLEAR_LOOP) {
            ui.conf_clear_target = (uint8_t)(((int32_t)ui.conf_clear_target + d + 6) % 3);
            ui.redraw = 1u;
        } else if (ui.conf_type != CONF_NONE) {
        } else if (ui.page == PAGE_BLE) {
            btdev_choose(btdev_pick() + d);
            ui.redraw = 1u;
        } else if (ui.page == PAGE_SEQ) {
            ui.sel_drum = (uint8_t)(((int32_t)ui.sel_drum + d + 16) % 8);
            sf_dsp_trigger_drum(ui.sel_drum, 108u);
            show_hud_param(now, 0u, "DRUM VOICE", DRUM_NAMES[ui.sel_drum], ((int32_t)ui.sel_drum * 100) / 7, COL_CYAN);
        } else if (unsaved_random) {
            pending_nav_dir = 1u; pending_nav_delta = (int8_t)d;
            open_confirm(now, CONF_RAND_LEAVE);
        } else {
            uint32_t blen = bank_len(set.bank);
            uint8_t next_p = (uint8_t)(((int32_t)set.prog + d + (int32_t)blen * 4) % (int32_t)blen);
            release_all_keys();
            load_preset(set.bank, next_p);
            show_hud_preset(now);
        }
    }

    if ((d = plat_enc(EN_PRESET)) != 0) {
        if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); }
        if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); }
        ui.last_menu_ms = now; ui.last_activity_ms = now;
        if (ui.conf_type == CONF_SAVE || ui.conf_type == CONF_RAND_LEAVE) {
            ui.conf_bx_slot = (uint8_t)(((int32_t)ui.conf_bx_slot + d + (int32_t)SF_BANK_X_SLOTS * 4) % (int32_t)SF_BANK_X_SLOTS);
            if (ui.conf_type == CONF_SAVE) ui.conf_dest_slot = 0u;
            target_bankx_slot = ui.conf_bx_slot;
            ui.redraw = 1u;
        } else if (ui.conf_type == CONF_CLEAR_LOOP) {
            ui.conf_clear_target = (uint8_t)(((int32_t)ui.conf_clear_target + d + 6) % 3);
            ui.redraw = 1u;
        } else if (ui.conf_type != CONF_NONE) {
        } else if (ui.page == PAGE_SEQ) {
            set.drum_kit = (uint8_t)(((int32_t)set.drum_kit + d + (int32_t)SF_DRUM_KITS * 2) % (int32_t)SF_DRUM_KITS);
            mark_drum_mix_dirty(now);
            sync_engine_cfg();
            sf_dsp_trigger_drum(ui.sel_drum, 106u);
            show_hud_drumkit(now);
        } else if (unsaved_random) {
            pending_nav_dir = 2u; pending_nav_delta = (int8_t)d;
            open_confirm(now, CONF_RAND_LEAVE);
        } else {
            uint8_t next_b = next_nav_bank(set.bank, d);
            uint32_t blen = bank_len(next_b);
            uint8_t tp = set.prog < blen ? set.prog : (uint8_t)(blen - 1u);
            release_all_keys();
            load_preset(next_b, tp);
            show_hud_bank(now, next_b);
        }
    }

    if ((d = plat_enc(EN_ALGO)) != 0) {
        if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); }
        if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); }
        ui.last_menu_ms = now; ui.last_activity_ms = now;
        if (ui.page == PAGE_SEQ) {
            set.drum_bus = (uint8_t)(((int32_t)set.drum_bus + d + (int32_t)SF_NBUS * 2) % (int32_t)SF_NBUS);
            mark_drum_mix_dirty(now);
            sync_engine_cfg();
            show_hud_badge(now, BUS_NAMES[set.drum_bus], "DRUM BUS DSP MODE", COL_AMBER, 1050u);
        } else {
            uint8_t cur_o = sf_osc_mode(&set.patch), oi = 0u, next_o;
            for (i = 0; i < SF_NOSC; i++) if (OSC_ORDER[i] == cur_o) { oi = (uint8_t)i; break; }
            oi = (uint8_t)(((int32_t)oi + d + (int32_t)SF_NOSC * 2) % (int32_t)SF_NOSC);
            next_o = OSC_ORDER[oi];
            set.patch.osc_meta = (set.patch.osc_meta & ~0x0Fu) | (next_o & 7u) | ((next_o == SF_OSC_SYNC ? 1u : 0u) << 3);
            set_dirty = 1u;
            sync_patch_cfg();
            show_hud_badge(now, OSC_NAMES[next_o % SF_NOSC], "SYNTH / OSC ENGINE", COL_AMBER, 950u);
        }
    }

    if ((d = plat_enc(EN_K1)) != 0) { if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); } if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); } ui.last_menu_ms = now; ui.last_activity_ms = now; handle_knob(now, 0u, d); }
    if ((d = plat_enc(EN_K2)) != 0) { if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); } if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); } ui.last_menu_ms = now; ui.last_activity_ms = now; handle_knob(now, 1u, d); }
    if ((d = plat_enc(EN_K3)) != 0) { if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); } if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); } ui.last_menu_ms = now; ui.last_activity_ms = now; handle_knob(now, 2u, d); }
    if ((d = plat_enc(EN_K4)) != 0) { if (now < ui.boot_until) { ui.boot_until = now; sf_dsp_stop_jingle(); } if (now < ui.about_until) { ui.about_until = 0u; sf_dsp_stop_jingle(); } ui.last_menu_ms = now; ui.last_activity_ms = now; handle_knob(now, 3u, d); }

    /* 2. Buttons while modal confirmation is active */
    if (ui.conf_type != CONF_NONE) {
        if ((down >> B_OCTUP) & 1u) {
            execute_confirm_action(now);
            reconcile_released_keys(keys);
            ui.prev_btn = b; ui.prev_keys = keys; return;
        }
        if ((down >> B_OCTDN) & 1u) {
            ui.conf_type = CONF_NONE;
            ui.page = PAGE_HOME;
            show_hud_badge(now, "CANCELLED", "NO CHANGES MADE", COL_LABEL, 800u);
            reconcile_released_keys(keys);
            ui.prev_btn = b; ui.prev_keys = keys; return;
        }
        if ((down >> B_SEL) & 1u) {
            if (ui.conf_type == CONF_RAND_LEAVE) {
                ui.conf_type = CONF_NONE;
                ui.page = PAGE_HOME;
                execute_pending_nav(now);
            } else if (ui.conf_type == CONF_RESET) {
                ui.conf_reset_init = ui.conf_reset_init ? 0u : 1u;
                ui.redraw = 1u;
            } else if (ui.conf_type == CONF_CLEAR_LOOP) {
                ui.conf_clear_target = (uint8_t)((ui.conf_clear_target + 1u) % 3u);
                ui.redraw = 1u;
            } else if (ui.conf_type == CONF_SAVE && set.bank == 9u && !unsaved_random) {
                ui.conf_bx_slot = set.prog;
                target_bankx_slot = ui.conf_bx_slot;
                ui.redraw = 1u;
            }
            reconcile_released_keys(keys);
            ui.prev_btn = b; ui.prev_keys = keys; return;
        }
        if ((down >> B_SAVE) & 1u && ui.conf_type == CONF_SAVE) {
            execute_confirm_action(now);
            reconcile_released_keys(keys);
            ui.prev_btn = b; ui.prev_keys = keys; return;
        }
        if (down & ~((1u << B_SAVE) | (1u << B_REC))) {
            ui.conf_type = CONF_NONE;
            ui.page = PAGE_HOME;
            ui.redraw = 1u;
        }
    }

    /* 3. Combos: HOME+SAVE (Mem Lock), ARP+OCT (Latch), HOME+SEL (A/B Compare), GLO+ARP (Disco), OCT-+OCT+ (Cosmic), GLO+HOME (BLE) */
    if ((((b >> B_HOME) & 1u) && ((down >> B_SAVE) & 1u)) || (((b >> B_SAVE) & 1u) && ((down >> B_HOME) & 1u))) {
        ui.home_combo_used = 1u;
        ui.save_did_long = 1u;
        ui.save_hold_start = 0u;
        if (mem_snap.valid) mem_recall(now);
        else mem_capture(now);
        down &= ~((1u << B_HOME) | (1u << B_SAVE));
    }
    if ((b >> B_ARP) & 1u) {
        if ((down >> B_OCTUP) & 1u || (down >> B_OCTDN) & 1u) {
            ui.arp_combo_used = 1u;
            ui.arp_hold_start = 0u;
            if (set.arp_latch) {
                arp_clear_holds(arp_auto_by_latch ? 1u : 0u, 1u);
            } else {
                arp_auto_by_latch = arp_active ? 0u : 1u;
                set.arp_latch = 1u;
                arp_active = 1u;
                disarm_prog_for_arp();
            }
            sync_engine_cfg();
            show_hud_badge(now, set.arp_latch ? "LATCH ON" : "LATCH OFF", set.arp_latch ? "ARP NOTES HELD" : "FREEZE RELEASED", COL_AMBER, 1050u);
            down &= ~((1u << B_OCTUP) | (1u << B_OCTDN));
        }
    }
    if ((((b >> B_HOME) & 1u) && ((down >> B_SEL) & 1u)) || (((b >> B_SEL) & 1u) && ((down >> B_HOME) & 1u))) {
        sf_preset_t tmp;
        ui.home_combo_used = 1u;
        mem_copy(&tmp, &set.patch, (uint32_t)sizeof(sf_preset_t));
        mem_copy(&set.patch, &patch_baseline, (uint32_t)sizeof(sf_preset_t));
        mem_copy(&patch_baseline, &tmp, (uint32_t)sizeof(sf_preset_t));
        patch_compare_ab = patch_compare_ab ? 0u : 1u;
        set_dirty = patch_compare_ab ? 0u : 1u;
        sync_patch_cfg();
        show_hud_badge(now, patch_compare_ab ? "A/B: ORIGINAL" : "A/B: EDITED", set.patch.name, COL_AMBER, 1000u);
        down &= ~((1u << B_HOME) | (1u << B_SEL));
    }
    if ((((b >> B_GLO) & 1u) && ((down >> B_ARP) & 1u)) || (((b >> B_ARP) & 1u) && ((down >> B_GLO) & 1u))) {
        ui.disco_mode = ui.disco_mode ? 0u : 1u;
        ui.arp_combo_used = 1u;
        ui.arp_hold_start = 0u;
        show_hud_badge(now, ui.disco_mode ? "DISCO STARFISH!" : "DISCO OFF", ui.disco_mode ? "PARTY PALETTE ON" : "BACK TO NORMAL", COL_PURPLE, 1100u);
        down &= ~((1u << B_GLO) | (1u << B_ARP));
    }
    if ((((b >> B_OCTDN) & 1u) && ((down >> B_OCTUP) & 1u)) || (((b >> B_OCTUP) & 1u) && ((down >> B_OCTDN) & 1u))) {
        if (ui.last_oct_btn != 0u && (now - ui.last_oct_ms) <= 260u) {
            set.octave = ui.last_oct_prev;
        }
        ui.last_oct_btn = 0u;
        trigger_about_easter_egg(now);
        down &= ~((1u << B_OCTDN) | (1u << B_OCTUP));
    } else if (((down >> B_OCTDN) & 1u) && ui.last_oct_btn == 2u && (now - ui.last_oct_ms) <= 260u) {
        set.octave = ui.last_oct_prev;
        ui.last_oct_btn = 0u;
        trigger_about_easter_egg(now);
        down &= ~(1u << B_OCTDN);
    } else if (((down >> B_OCTUP) & 1u) && ui.last_oct_btn == 1u && (now - ui.last_oct_ms) <= 260u) {
        set.octave = ui.last_oct_prev;
        ui.last_oct_btn = 0u;
        trigger_about_easter_egg(now);
        down &= ~(1u << B_OCTUP);
    }

    if ((down >> B_FX) & 1u) {
        uint8_t nx = (ui.page != PAGE_FX) ? 0u : (ui.sub[PAGE_FX] + 1u);
        cycle_page_btn(now, PAGE_FX,
                       nx == 2u ? "TRANCE GATE (3/3)" : (nx == 1u ? "DLY & SAT (2/3)" : "FX RACK (1/3)"),
                       "",
                       nx == 2u ? RGB(232, 121, 249) : COL_CYAN);
    }
    if ((down >> B_ENV) & 1u) cycle_page_btn(now, PAGE_ENV, ui.page == PAGE_ENV && ui.sub[PAGE_ENV] == 0u ? "FILTER ENV (2/2)" : "AMP ENV (1/2)", "", COL_AMBER);
    if ((down >> B_LFO) & 1u) {
        uint8_t nx = (ui.page != PAGE_LFO) ? 0u : (ui.sub[PAGE_LFO] + 1u);
        cycle_page_btn(now, PAGE_LFO, nx == 2u ? "SWARM & DET (3/3)" : (nx == 1u ? "LFO 2 MATRIX (2/3)" : "LFO 1 MATRIX (1/3)"), "", COL_GREEN);
    }
    if ((down >> B_EDIT) & 1u) {
        uint8_t nx = (ui.page != PAGE_EDIT) ? 0u : (ui.sub[PAGE_EDIT] + 1u);
        cycle_page_btn(now, PAGE_EDIT, nx == 2u ? "SYNC & DRV (3/3)" : (nx == 1u ? "SUB & NOI (2/3)" : "OSC & UNI (1/3)"), "", theme_accent());
    }
    if ((down >> B_GLO) & 1u) {
        if ((b >> B_HOME) & 1u) {
            ui.home_combo_used = 1u;
            ui.page = PAGE_BLE;
            ui.redraw = 1u;
        } else {
            uint8_t nx = (ui.page != PAGE_GLO) ? 0u : (ui.sub[PAGE_GLO] + 1u);
            cycle_page_btn(now, PAGE_GLO,
                           nx == 3u ? "MIDI & BT I/O (4/4)" : (nx == 2u ? "RANDOM (3/4)" : (nx == 1u ? "UI & VOICE (2/4)" : "SCALE & TEMPO (1/4)")),
                           "", nx == 3u ? COL_CYAN : (nx == 2u ? COL_AMBER : theme_accent()));
        }
    }
    if ((down >> B_SEL) & 1u) {
        if (ui.page == PAGE_SEQ) {
            ui.sub[PAGE_SEQ] = (uint8_t)((ui.sub[PAGE_SEQ] + 1u) % 4u);
            show_hud_badge(now, ui.sub[PAGE_SEQ] == 0u ? "DRUM VOX (1/4)" : (ui.sub[PAGE_SEQ] == 1u ? "EUCLID & GRV (2/4)" : (ui.sub[PAGE_SEQ] == 2u ? "DRUM LOOP (3/4)" : "SIDECHAIN (4/4)")), "", COL_GREEN, 750u);
        } else {
            uint8_t nx = (ui.page != PAGE_SEL) ? 0u : (ui.sub[PAGE_SEL] + 1u);
            cycle_page_btn(now, PAGE_SEL, nx == 1u ? "FILTER MOD (2/2)" : "FILTER ARCH (1/2)", "", nx == 1u ? COL_AMBER : COL_CYAN);
        }
    }
    if ((down >> B_HOME) & 1u) {
        ui.mute_held = 0u; ui.mute_latched = 0u;
        if ((b >> B_GLO) & 1u) {
            ui.home_combo_used = 1u;
            ui.page = PAGE_BLE; ui.redraw = 1u;
        } else {
            ui.home_combo_used = 0u;
        }
    }
    if ((up >> B_HOME) & 1u) {
        if (!ui.home_combo_used) {
            if (ui.page == PAGE_HOME) {
                ui.sub[PAGE_HOME] = (uint8_t)((ui.sub[PAGE_HOME] + 1u) % 3u);
                show_hud_badge(now,
                               ui.sub[PAGE_HOME] == 2u ? "GLOBAL MIX (3/3)" : (ui.sub[PAGE_HOME] == 1u ? "PATCH STAGE (2/3)" : "PATCH PERF (1/3)"),
                               "",
                               ui.sub[PAGE_HOME] == 2u ? COL_AMBER : (ui.sub[PAGE_HOME] == 1u ? COL_GREEN : COL_CYAN),
                               700u);
            } else {
                ui.page = PAGE_HOME; ui.sub[PAGE_HOME] = 0u;
                show_hud_badge(now, "PATCH PERF (1/3)", "", COL_CYAN, 700u);
            }
        }
        ui.home_combo_used = 0u;
    }
    if ((down >> B_SEQ) & 1u) {
        ui.seq_hold_start = now;
        ui.seq_did_long = 0u;
        seq_perf_used = 0u;
        if (ui.page != PAGE_SEQ) {
            ui.seq_entered_on_down = 1u;
            ui.page = PAGE_SEQ; ui.sub[PAGE_SEQ] = 0u;
            show_hud_badge(now, "DRUM VOX (1/4)", "HOLD SEQ+BLK OR EXIT", COL_GREEN, 850u);
        } else {
            ui.seq_entered_on_down = 0u;
        }
    }
    if (((b >> B_SEQ) & 1u) && ui.seq_hold_start && !ui.seq_did_long && !seq_perf_used) {
        if ((now - ui.seq_hold_start) >= 500u) {
            ui.seq_did_long = 1u;
            ui.seq_hold_start = 0u;
            ui.mute_held = 0u; ui.mute_latched = 0u;
            ui.page = PAGE_HOME; ui.sub[PAGE_HOME] = 0u;
            show_hud_badge(now, "SYNTH MODE", "EXITED DRUMS", COL_CYAN, 800u);
        }
    }
    if ((up >> B_SEQ) & 1u) {
        if (seq_fill_mask || eng.fx_riser_on || eng.fx_wash_on) {
            seq_fill_mask = 0u;
            seq_fill_tick_us = 0u;
            seq_fill_sub = 0u;
            eng.fx_riser_on = 0u;
            eng.fx_wash_on = 0u;
            sync_engine_cfg();
        }
        if (!seq_perf_used && !ui.seq_did_long && !ui.seq_entered_on_down && ui.page == PAGE_SEQ) {
            if ((uint8_t)(ui.sub[PAGE_SEQ] + 1u) < PAGE_SUBS[PAGE_SEQ]) {
                ui.sub[PAGE_SEQ]++;
                show_hud_badge(now, ui.sub[PAGE_SEQ] == 1u ? "EUCLID & GRV (2/4)" : (ui.sub[PAGE_SEQ] == 2u ? "DRUM LOOP (3/4)" : "SIDECHAIN (4/4)"), "", COL_GREEN, 800u);
            } else {
                ui.mute_held = 0u; ui.mute_latched = 0u;
                ui.page = PAGE_HOME; ui.sub[PAGE_HOME] = 0u;
                show_hud_badge(now, "SYNTH MODE", "", COL_CYAN, 750u);
            }
        }
        ui.seq_hold_start = 0u;
        ui.seq_entered_on_down = 0u;
        seq_perf_used = 0u;
    }
    if ((down >> B_PLAY) & 1u) {
        uint8_t was_playing;
        uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
        uint32_t base_step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
        uint32_t len = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
        uint32_t f = plat_lock();
        was_playing = seq_playing;
        count_in_active = 0u;
        count_in_beat = 0u;
        if (seq_playing) {
            seq_playing = 0u;
            eng.seq_playing = 0u;
            auto_fill_step15 = 0u;
            auto_fill_tick_us = 0u;
        } else {
            seq_step = (uint16_t)(1u % len);
            seq_total_steps = 1u;
            tick_acc_us = 0u;
            loop_cycle_us = 0u;
            auto_fill_step15 = 0u;
            auto_fill_tick_us = 0u;
            seq_playing = 1u;
            eng.seq_playing = 1u;
        }
        plat_unlock(f);
        if (was_playing) {
            stop_loop_playback();
            prog_release_notes();
        } else {
            uint32_t d;
            sf_dsp_gate_sync(0u);
            if (set.metro_mode == 2u || (set.metro_mode == 1u && rec_armed)) sf_dsp_click(1u);
            for (d = 0; d < SF_DRUM_VOICES; d++) {
                if ((set.drum_mute >> d) & 1u) continue;
                if (set.seq_pat[d][0]) sf_dsp_trigger_drum((uint8_t)d, set.seq_pat[d][0] > 1u ? 124u : 100u);
            }
            for (i = 0; i < synth_loop_cnt; i++) {
                if (synth_loop[i].quant && synth_loop[i].holdoff_ms == 0u && synth_loop[i].step == 0u) {
                    uint32_t dur = (uint32_t)synth_loop[i].len_steps * base_step_us;
                    if (dur < 20000u) dur = base_step_us;
                    loop_trigger_note(synth_loop[i].note, synth_loop[i].vel, dur);
                }
            }
            if (!arp_active && prog_active && set.prog_style > 0u) {
                prog_trigger_step(0u, 0u, base_step_us);
            }
        }
        ui.redraw = 1u;
    }
    if ((down >> B_OCTDN) & 1u) {
        ui.last_oct_prev = set.octave;
        ui.last_oct_ms = now;
        ui.last_oct_btn = 1u;
        handle_octave_delta(now, -1);
    }
    if ((down >> B_OCTUP) & 1u) {
        ui.last_oct_prev = set.octave;
        ui.last_oct_ms = now;
        ui.last_oct_btn = 2u;
        handle_octave_delta(now, 1);
    }

    /* ARP button: short press cycles 1/3 -> 2/3 -> 3/3 -> Home; hold 420ms toggles ARP+LATCH or PROGRESSIONS */
    if ((down >> B_ARP) & 1u) {
        ui.arp_hold_start = now;
        ui.arp_did_long = 0u;
        ui.arp_combo_used = 0u;
    }
    if (((b >> B_ARP) & 1u) && ui.arp_hold_start && !ui.arp_did_long && !ui.arp_combo_used) {
        if ((now - ui.arp_hold_start) >= 420u) {
            ui.arp_did_long = 1u;
            ui.arp_hold_start = 0u;
            if (ui.page == PAGE_ARP && ui.sub[PAGE_ARP] == 2u) {
                prog_active = prog_active ? 0u : 1u;
                if (prog_active) {
                    disarm_arp_for_prog();
                    if (set.prog_style == 0u) set.prog_style = 1u;
                    show_hud_badge(now, "PROGRESSIONS ON", PROG_STYLES[set.prog_style].name, COL_CYAN, 1050u);
                } else {
                    prog_release_notes();
                    show_hud_badge(now, "PROGRESSIONS OFF", "BYPASSED", COL_LABEL, 900u);
                }
            } else if (!arp_active) {
                arp_auto_by_latch = 1u;
                arp_active = 1u;
                set.arp_latch = 1u;
                disarm_prog_for_arp();
                show_hud_badge(now, "ARP + LATCH ON", "HOLD KEYS TO FREEZE", COL_AMBER, 1050u);
            } else {
                arp_clear_holds(1u, 1u);
                show_hud_badge(now, "ARP + LATCH OFF", "FREE PLAY MODE", COL_CYAN, 900u);
            }
            mark_drum_mix_dirty(now);
            sync_engine_cfg();
        }
    }
    if ((up >> B_ARP) & 1u) {
        if (!ui.arp_did_long && !ui.arp_combo_used) {
            uint8_t nx = (ui.page != PAGE_ARP) ? 0u : (ui.sub[PAGE_ARP] + 1u);
            cycle_page_btn(now, PAGE_ARP,
                           nx == 2u ? "PROGRESSIONS (3/3)" : (nx == 1u ? "ARP GROOVE (2/3)" : "ARP SETUP (1/3)"),
                           nx == 2u ? "16 EDM SETS · HOLD:ON/OFF" : (nx == 1u ? "OCT · DENS · GATE · ACC" : "K1:ARP · K2:LATCH · HOLD:ON/OFF"),
                           nx == 2u ? COL_CYAN : COL_GREEN);
        }
        ui.arp_hold_start = 0u;
        ui.arp_did_long = 0u;
    }

    if ((down >> B_REC) & 1u) {
        ui.rec_hold_start = now;
        ui.rec_did_long = 0u;
    }
    if (((b >> B_REC) & 1u) && ui.rec_hold_start && !ui.rec_did_long) {
        if ((now - ui.rec_hold_start) >= 1500u) {
            ui.rec_did_long = 1u;
            ui.rec_hold_start = 0u;
            rec_armed = 0u;
            count_in_active = 0u;
            open_confirm(now, CONF_CLEAR_LOOP);
        } else {
            ui.redraw = 1u;
        }
    }
    if ((up >> B_REC) & 1u) {
        if (!ui.rec_did_long) {
            if (rec_armed || count_in_active) {
                uint8_t was_ci = count_in_active ? 1u : 0u;
                rec_armed = 0u;
                count_in_active = 0u;
                count_in_beat = 0u;
                if (ui.page == PAGE_REC) {
                    uint8_t ret = (ui.prev_rec_page < 14u && ui.prev_rec_page != PAGE_REC) ? ui.prev_rec_page : PAGE_HOME;
                    ui.page = ret;
                    ui.sub[ret] = (ui.prev_rec_sub < PAGE_SUBS[ret]) ? ui.prev_rec_sub : 0u;
                }
                show_hud_badge(now, was_ci ? "COUNT-IN CANCELLED" : "REC OFF", "RECORDING STOPPED", COL_LABEL, 900u);
            } else {
                uint8_t in_seq = (ui.page == PAGE_SEQ) ? 1u : 0u;
                uint8_t has_drums = 0u, d, has_content, do_ci = 0u;
                uint32_t s;
                for (d = 0u; d < SF_DRUM_VOICES && !has_drums; d++) {
                    for (s = 0u; s < SF_SEQ_STEPS; s++) {
                        if (set.seq_pat[d][s]) { has_drums = 1u; break; }
                    }
                }
                has_content = (synth_loop_cnt > 0u || has_drums) ? 1u : 0u;
                if (!in_seq && ui.page != PAGE_REC) {
                    ui.prev_rec_page = ui.page;
                    ui.prev_rec_sub = ui.sub[ui.page];
                    ui.page = PAGE_REC;
                    ui.sub[PAGE_REC] = 0u;
                }
                if (set.rec_count_in == 0u) do_ci = (!has_content && !seq_playing) ? 1u : 0u;
                else if (set.rec_count_in == 1u) do_ci = (!seq_playing) ? 1u : 0u;
                rec_armed = 1u;
                if (do_ci) {
                    uint32_t f = plat_lock();
                    count_in_beat = 1u;
                    count_in_acc_us = 0u;
                    count_in_active = 1u;
                    plat_unlock(f);
                    sf_dsp_click(1u);
                    show_hud_badge(now, "COUNT-IN 1/4", "START ON BAR 1", COL_AMBER, 1000u);
                } else {
                    if (!seq_playing) {
                        uint32_t f = plat_lock();
                        seq_step = 0u; seq_total_steps = 0u; tick_acc_us = 0u; loop_cycle_us = 0u;
                        auto_fill_step15 = 0u; auto_fill_tick_us = 0u;
                        seq_playing = 1u; eng.seq_playing = 1u;
                        plat_unlock(f);
                    }
                    show_hud_badge(now, in_seq ? "DRUM OVERDUB" : "REC LOOPER ARMED",
                                   in_seq ? "TAP BLK PADS TO RECORD" : "PLAY KEYS OR MIDI TO REC", COL_RED, 950u);
                }
            }
            ui.redraw = 1u;
        }
        ui.rec_hold_start = 0u;
    }

    if ((down >> B_SAVE) & 1u) {
        if (ui.page == PAGE_BLE) {
            int ev = btdev_save();
            show_hud_badge(now, btdev_word(ev), btdev_name(), COL_CYAN, 1100u);
            ui.save_hold_start = 0u;
        } else {
            ui.save_hold_start = now;
            ui.save_did_long = 0u;
        }
    }
    if (((b >> B_SAVE) & 1u) && ui.save_hold_start && !ui.save_did_long) {
        if ((now - ui.save_hold_start) >= 1500u) {
            ui.save_did_long = 1u;
            ui.save_hold_start = 0u;
            open_confirm(now, CONF_RESET);
        } else {
            ui.redraw = 1u;
        }
    }
    if ((up >> B_SAVE) & 1u) {
        if (!ui.save_did_long && ui.page != PAGE_BLE) {
            open_confirm(now, CONF_SAVE);
        }
        ui.save_hold_start = 0u;
    }

    /* 4. Keybed presses & aftertouch (SEQ+BLK fills/riser/wash + Synth/Progressions) */
    for (k = 0; k < NKEYS; k++) {
        uint8_t v = 100u;
        if ((b >> B_SEQ) & 1u) {
            int pbi = -1;
            for (i = 0; i < 10u; i++) if (BLK[i] == k) { pbi = (int)i; break; }
            if (pbi >= 0) {
                if ((kdown >> k) & 1u) {
                    seq_perf_used = 1u;
                    ui.seq_hold_start = 0u;
                    if (pbi < 8) {
                        seq_fill_mask |= (uint8_t)(1u << (uint32_t)pbi);
                        show_hud_badge(now, DRUM_NAMES[pbi], "1/32 DRUM FILL!", COL_AMBER, 550u);
                    } else if (pbi == 8) {
                        eng.fx_riser_on = 1u;
                        sync_engine_cfg();
                        show_hud_badge(now, "FX RISER ON", "NOISE + PITCH SWEEP", COL_CYAN, 650u);
                    } else {
                        eng.fx_wash_on = 1u;
                        sync_engine_cfg();
                        show_hud_badge(now, "WASH BUILD ON", "HPF + REVERB SWELL", RGB(232, 121, 249), 650u);
                    }
                    ui.redraw = 1u;
                    continue;
                }
                if ((kup >> k) & 1u) {
                    if (pbi < 8) {
                        seq_fill_mask &= (uint8_t)(~(1u << (uint32_t)pbi));
                    } else if (pbi == 8) {
                        eng.fx_riser_on = 0u;
                        sync_engine_cfg();
                    } else {
                        eng.fx_wash_on = 0u;
                        sync_engine_cfg();
                    }
                    ui.redraw = 1u;
                    continue;
                }
            }
            if ((kdown >> k) & 1u) { seq_perf_used = 1u; ui.seq_hold_start = 0u; }
            continue;
        }
        if ((b >> B_HOME) & 1u) {
            static const char *const MUTE_LABELS[4] = {"SYNTH MUTE", "ARP MUTE", "PROG MUTE", "DRUMS MUTE"};
            int mbi = -1;
            for (i = 0; i < 4u; i++) if (BLK[i] == k) { mbi = (int)i; break; }
            if (mbi >= 0) {
                if ((kdown >> k) & 1u) {
                    ui.home_combo_used = 1u;
                    live_mutes ^= (uint8_t)(1u << (uint32_t)mbi);
                    sync_engine_cfg();
                    show_hud_badge(now, MUTE_LABELS[mbi], ((live_mutes >> mbi) & 1u) ? "MUTED" : "ACTIVE",
                                   ((live_mutes >> mbi) & 1u) ? COL_RED : COL_GREEN, 950u);
                    ui.redraw = 1u;
                    continue;
                }
                if (!((kup >> k) & 1u)) continue;
                if (ui.held_chord_cnt[k] == 0u && !arp_held[k] && !prog_panel_held[k]) continue;
            }
        }
        if ((kdown >> k) & 1u) {
#ifdef APP_TOUCH
            v = touch_sensed(k) ? touch_vel(k) : touch_vel_contact(k);
            if (!v) v = 100u;
#endif
            ui.last_vel = (int32_t)v;
            if (ui.page == PAGE_SEQ) {
                if (k == BLK[10]) {
                    if (ui.mute_latched) {
                        ui.mute_latched = 0u; ui.mute_held = 0u; ui.mute_used = 0u;
                        show_hud_badge(now, "MUTE OFF", "DRUM VOICE MODE", COL_LABEL, 650u);
                    } else {
                        ui.mute_held = 1u; ui.mute_used = 0u;
                        show_hud_badge(now, "MUTE ARMED", "TAP BLK 1-8 TO MUTE", COL_RED, 1100u);
                    }
                } else {
                    int bi = -1, wi = -1;
                    for (i = 0; i < 8u; i++) if (BLK[i] == k) { bi = (int)i; break; }
                    for (i = 0; i < 16u; i++) if (WHT[i] == k) { wi = (int)i; break; }
                    if (bi >= 0) {
                        if (ui.mute_held || ui.mute_latched) {
                            ui.mute_used = 1u;
                            set.drum_mute ^= (1u << (uint32_t)bi);
                            mark_drum_mix_dirty(now); sync_engine_cfg();
                            show_hud_badge(now, DRUM_NAMES[bi], ((set.drum_mute >> bi) & 1u) ? "MUTED" : "UNMUTED", ((set.drum_mute >> bi) & 1u) ? COL_RED : COL_GREEN, 900u);
                            ui.drum_clr_start = now; ui.drum_clr_track = (int8_t)bi; ui.drum_clr_done = 0u;
                        } else {
                            ui.sel_drum = (uint8_t)bi;
                            sf_dsp_trigger_drum((uint8_t)bi, v);
                            if (rec_armed && seq_playing) {
                                uint32_t dlen = eff_drum_loop_len(set.seq_length);
                                set.seq_pat[bi][seq_step % dlen] = (v > 115u) ? 2u : 1u;
                                mark_drum_mix_dirty(now); sync_engine_cfg();
                            }
                            ui.redraw = 1u;
                        }
                    } else if (wi >= 0) {
                        uint32_t dlen = eff_drum_loop_len(set.seq_length);
                        uint32_t play_dstep = (uint32_t)seq_step % dlen;
                        uint8_t abar = (seq_playing && !rec_armed && !set.drum_bar_lock) ? (uint8_t)(play_dstep / 16u) : (uint8_t)(ui.sel_step / 16u);
                        if ((uint32_t)abar * 16u >= dlen) abar = (uint8_t)((dlen - 1u) / 16u);
                        uint8_t abs_s = (uint8_t)(abar * 16u + (uint8_t)wi);
                        if ((uint32_t)abs_s >= dlen && abs_s < SF_SEQ_STEPS) {
                            uint8_t nb = (uint8_t)(abs_s / 16u);
                            if (set.drum_loop_bars < 4u && nb > set.drum_loop_bars) set.drum_loop_bars = nb;
                            if (abs_s >= set.seq_length) set.seq_length = (uint16_t)(abs_s + 1u);
                        }
                        set.seq_pat[ui.sel_drum][abs_s] = set.seq_pat[ui.sel_drum][abs_s] ? 0u : 1u;
                        ui.sel_step = abs_s;
                        mark_drum_mix_dirty(now); sync_engine_cfg();
                        if (set.seq_pat[ui.sel_drum][abs_s] && !seq_playing) sf_dsp_trigger_drum(ui.sel_drum, 102u);
                        ui.redraw = 1u;
                    }
                }
            } else {
                uint8_t q = quantize_note((int32_t)(53u + k) + (int32_t)set.octave * 12);
                uint8_t suppress_raw = 0u;
                uint8_t arp_routed = (arp_active && !(live_mutes & 2u)) ? 1u : 0u;
                uint8_t prog_routed = (!arp_routed && prog_active && !(live_mutes & 4u) && set.prog_style > 0u) ? 1u : 0u;
                if (arp_routed) {
                    arp_held[k] = 1u;
                    if (set.arp_latch) arp_latch_buf[k] = 1u;
                    arp_order_add((uint16_t)(0x0100u | k));
                }
                if (prog_routed) {
                    uint8_t was_empty = (prog_trig_key_cnt == 0u) ? 1u : 0u;
                    prog_panel_held[k] = 1u;
                    prog_recount_held();
                    if (set.prog_mode == 0u) {
                        uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
                        uint32_t step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
                        prog_transpose = (int8_t)clamp(53 + (int32_t)k + (int32_t)set.octave * 12 - (60 + (int32_t)(set.root % 12u)), -12, 12);
                        if (was_empty) {
                            if (!seq_playing) {
                                prog_free_step = 0u;
                                prog_free_step_us = 0u;
                                sf_dsp_gate_sync(0u);
                                prog_trigger_step(0u, 0u, step_us);
                            } else {
                                uint32_t ptot = (uint32_t)(set.prog_bars < 4u ? 4u : (set.prog_bars > 16u ? 16u : set.prog_bars));
                                uint32_t cur_tstep = seq_total_steps > 0u ? (seq_total_steps - 1u) : 0u;
                                uint32_t pbar = (cur_tstep >> 4) % ptot;
                                uint32_t pstep = cur_tstep & 15u;
                                sf_prog_bar_t bchk;
                                resolve_prog_bar(set.prog_style, pbar, set.prog_bars, set.root, set.scale, set.prog_voicing, prog_transpose, &bchk);
                                if (!bchk.is_min && (bchk.art == PROG_ART_PAD || (sf_gate_shape(&set.patch) > 0u && sf_gate_depth(&set.patch) >= 20u))) {
                                    prog_trigger_step(pbar, 0u, step_us);
                                    if (pstep > 0u) {
                                        uint32_t fl = plat_lock();
                                        prog_held_rem_steps = (uint16_t)(17u - pstep);
                                        plat_unlock(fl);
                                    }
                                }
                            }
                        }
                        suppress_raw = 1u;
                    } else if (set.prog_mode == 1u && was_empty) {
                        prog_release_notes();
                    }
                }
                if (!arp_routed && !suppress_raw) {
                    int8_t ivs[4];
                    uint32_t cnt = chord_intervals(ivs);
                    if (rec_armed && !count_in_active) {
                        uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
                        uint32_t base_step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
                        uint32_t len = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
                        uint32_t f = plat_lock();
                        if (!seq_playing) {
                            seq_step = 0u;
                            seq_total_steps = 0u;
                            tick_acc_us = 0u;
                            loop_cycle_us = 0u;
                            seq_playing = 1u;
                            eng.seq_playing = 1u;
                        }
                        {
                            uint32_t sw = set.swing < 50u ? 50u : (set.swing > 75u ? 75u : set.swing);
                            uint32_t step_us = ((seq_step & 1u) == 0u)
                                ? (uint32_t)(((uint64_t)base_step_us * (uint64_t)sw) / 50ULL)
                                : (uint32_t)(((uint64_t)base_step_us * (uint64_t)(100u - sw)) / 50ULL);
                            uint32_t q_step = (tick_acc_us * 2u >= step_us) ? ((seq_step + 1u) % len) : seq_step;
                            uint64_t total_us64 = (uint64_t)base_step_us * (uint64_t)len;
                            uint32_t total_us = total_us64 > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)total_us64;
                            uint32_t off_us = loop_cycle_us < total_us ? loop_cycle_us : (total_us > 1000u ? total_us - 1000u : 0u);
                            for (i = 0; i < cnt && synth_loop_cnt < SYNTH_LOOP_MAX; i++) {
                                uint8_t nn = (uint8_t)clamp((int32_t)q + ivs[i], 12, 119);
                                sf_loop_ev_t *ev = &synth_loop[synth_loop_cnt++];
                                ev->step = (uint16_t)q_step;
                                ev->note = nn;
                                ev->vel = v;
                                ev->len_steps = 2u;
                                ev->off_us = off_us;
                                ev->dur_us = base_step_us * 2u;
                                ev->holdoff_ms = 220u;
                                ev->rec_start_ms = rec_tick_ms;
                                ev->quant = set.rec_quant ? 1u : 0u;
                                if (!ev->quant) loop_has_unquant = 1u;
                                loop_holdoff_ticks = 225u;
                                ev->active_src = 1u;
                                ev->active_key = (uint8_t)k;
                            }
                        }
                        plat_unlock(f);
                    }
                    ui.held_chord_cnt[k] = (uint8_t)cnt;
                    if (cnt > 0u) panel_held_mask |= (1u << k);
                    for (i = 0; i < cnt; i++) {
                        uint8_t nn = (uint8_t)clamp((int32_t)q + ivs[i], 12, 119);
                        ui.held_notes[k][i] = nn;
                        sf_dsp_note_on(nn, v);
                        send_midi_note_on(nn, v);
                    }
                }
            }
        }
        if ((kup >> k) & 1u) {
            if (ui.page == PAGE_SEQ) {
                int bi = -1;
                for (i = 0; i < 8u; i++) if (BLK[i] == k) { bi = (int)i; break; }
                if (bi >= 0 && ui.drum_clr_track == bi) { ui.drum_clr_start = 0u; ui.drum_clr_track = -1; }
                if (k == BLK[10]) {
                    ui.drum_clr_start = 0u; ui.drum_clr_track = -1;
                    if (ui.mute_used) { ui.mute_held = 0u; ui.mute_latched = 0u; ui.mute_used = 0u; }
                    else if (ui.mute_held) { ui.mute_latched = 1u; show_hud_badge(now, "MUTE LATCHED", "", COL_RED, 1300u); }
                }
                arp_held[k] = 0u;
                prog_panel_held[k] = 0u;
                prog_recount_held();
                if (prog_active && set.prog_style > 0u && set.prog_mode == 0u && prog_trig_key_cnt == 0u) {
                    prog_release_notes();
                }
                if (!set.arp_latch) arp_order_remove((uint16_t)(0x0100u | k));
                for (i = 0; i < ui.held_chord_cnt[k]; i++) {
                    uint8_t nn = ui.held_notes[k][i];
                    sf_dsp_note_off(nn);
                    send_midi_note_off(nn);
                }
                ui.held_chord_cnt[k] = 0u;
                panel_held_mask &= ~(1u << k);
            } else {
                uint32_t bpm_v = (uint32_t)(set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm));
                uint32_t base_step_us = (uint32_t)(15000000ULL / (uint64_t)bpm_v);
                uint32_t len = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
                uint64_t max_dur64 = (uint64_t)base_step_us * (uint64_t)len;
                uint32_t max_dur = max_dur64 > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)max_dur64;
                uint32_t f = plat_lock();
                for (i = 0; i < synth_loop_cnt; i++) {
                    if (synth_loop[i].active_src == 1u && synth_loop[i].active_key == (uint8_t)k) {
                        uint32_t held_ms = rec_tick_ms - synth_loop[i].rec_start_ms;
                        uint32_t dur_us = held_ms * 1000u;
                        uint32_t min_d = base_step_us / 2u;
                        if (dur_us < min_d) dur_us = min_d;
                        if (dur_us > max_dur) dur_us = max_dur;
                        synth_loop[i].dur_us = dur_us;
                        synth_loop[i].len_steps = (uint16_t)clamp((int32_t)((dur_us + base_step_us / 2u) / base_step_us), 1, (int32_t)len);
                        synth_loop[i].active_src = 0u;
                        synth_loop[i].active_key = 0xFFu;
                    }
                }
                plat_unlock(f);
                arp_held[k] = 0u;
                prog_panel_held[k] = 0u;
                prog_recount_held();
                if (prog_active && set.prog_style > 0u && set.prog_mode == 0u && prog_trig_key_cnt == 0u) {
                    prog_release_notes();
                }
                if (!set.arp_latch) arp_order_remove((uint16_t)(0x0100u | k));
                for (i = 0; i < ui.held_chord_cnt[k]; i++) {
                    uint8_t nn = ui.held_notes[k][i];
                    sf_dsp_note_off(nn);
                    send_midi_note_off(nn);
                }
                ui.held_chord_cnt[k] = 0u;
                panel_held_mask &= ~(1u << k);
            }
        }
#ifdef APP_TOUCH
        if (((keys >> k) & 1u) && touch_sensed(k) && ui.page != PAGE_SEQ && (!arp_active || (live_mutes & 2u))) {
            uint8_t prs = touch_pressure(k);
            if (prs > 0u) {
                ui.last_prs = (int32_t)prs;
                for (i = 0; i < ui.held_chord_cnt[k]; i++) sf_dsp_aftertouch(ui.held_notes[k][i], prs);
            }
        }
#endif
    }

    if (ui.page == PAGE_SEQ && ui.drum_clr_track >= 0 && ui.drum_clr_start && !ui.drum_clr_done) {
        if ((now - ui.drum_clr_start) >= 1500u) {
            uint8_t tr = (uint8_t)ui.drum_clr_track;
            ui.drum_clr_done = 1u; ui.drum_clr_start = 0u; ui.drum_clr_track = -1;
            for (i = 0; i < SF_SEQ_STEPS; i++) set.seq_pat[tr][i] = 0u;
            set.euclid_pulses[tr] = 0u; set.euclid_rot[tr] = 0u;
            mark_drum_mix_dirty(now); sync_engine_cfg();
            show_hud_badge(now, DRUM_NAMES[tr], "TRACK CLEARED!", COL_AMBER, 1150u);
        } else {
            ui.redraw = 1u;
        }
    }

    /* 12-second menu auto-return on non-HOME, non-SEQ pages */
    if (ui.page != PAGE_HOME && ui.page != PAGE_SEQ && ui.page != PAGE_REC && ui.conf_type == CONF_NONE && !rec_armed) {
        if ((now - ui.last_menu_ms) >= 12000u) {
            ui.page = PAGE_HOME; ui.sub[PAGE_HOME] = 0u; ui.redraw = 1u;
        }
    }

    reconcile_released_keys(keys);
    ui.prev_btn = b;
    ui.prev_keys = keys;
}
/* ---------------- Smooth 2D Vector Primitives & Starfish Mascot Renderers ---------------- */

static uint16_t blend565(uint16_t a, uint16_t b, uint32_t alpha255)
{
    uint32_t ia = 255u - alpha255;
    uint32_t ar = a >> 11, ag = (a >> 5) & 63u, ab = a & 31u;
    uint32_t br = b >> 11, bg = (b >> 5) & 63u, bb = b & 31u;
    uint32_t rr = (ar * ia + br * alpha255) / 255u;
    uint32_t rg = (ag * ia + bg * alpha255) / 255u;
    uint32_t rb = (ab * ia + bb * alpha255) / 255u;
    return (uint16_t)((rr << 11) | (rg << 5) | rb);
}

static void fill_circle(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t dy;
    if (r <= 0) { cv_pset(cx, cy, c); return; }
    for (dy = -r; dy <= r; dy++) {
        int32_t y = cy + dy;
        int32_t sy = y + cv_oy;
        if (sy < cv_y0 || sy >= cv_y1) continue;
        int32_t dx = (int32_t)fm_sqrtf((float)(r * r - dy * dy) + 0.25f);
        cv_rect(cx - dx, y, dx * 2 + 1, 1, c);
    }
}

static void fill_ellipse(int32_t cx, int32_t cy, int32_t rx, int32_t ry, uint16_t c)
{
    int32_t dy;
    float iry2;
    if (rx <= 0 || ry <= 0) return;
    iry2 = 1.0f / (float)(ry * ry);
    for (dy = -ry; dy <= ry; dy++) {
        int32_t y = cy + dy;
        int32_t sy = y + cv_oy;
        if (sy < cv_y0 || sy >= cv_y1) continue;
        float frac = 1.0f - (float)(dy * dy) * iry2;
        int32_t dx = frac > 0.0f ? (int32_t)((float)rx * fm_sqrtf(frac) + 0.3f) : 0;
        cv_rect(cx - dx, y, dx * 2 + 1, 1, c);
    }
}

static void stroke_circle(int32_t cx, int32_t cy, int32_t r, int32_t thick, uint16_t c)
{
    int32_t dy, ro = r + thick / 2, ri = r - thick / 2;
    if (ri < 0) ri = 0;
    for (dy = -ro; dy <= ro; dy++) {
        int32_t y = cy + dy;
        int32_t sy = y + cv_oy;
        if (sy < cv_y0 || sy >= cv_y1) continue;
        int32_t xo = (int32_t)fm_sqrtf((float)(ro * ro - dy * dy) + 0.25f);
        if (dy < -ri || dy > ri) {
            cv_rect(cx - xo, y, xo * 2 + 1, 1, c);
        } else {
            int32_t xi = (int32_t)fm_sqrtf((float)(ri * ri - dy * dy));
            cv_rect(cx - xo, y, xo - xi + 1, 1, c);
            cv_rect(cx + xi, y, xo - xi + 1, 1, c);
        }
    }
}

static void fill_round_rect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t dy;
    if (w <= 0 || h <= 0) return;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    if (r <= 1) { cv_rect(x, y, w, h, c); return; }
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (dy = 0; dy < r; dy++) {
        int32_t d = r - 1 - dy;
        int32_t dx = (int32_t)fm_sqrtf((float)(r * r - d * d) + 0.25f);
        int32_t x0 = x + r - dx;
        int32_t span = w - 2 * (r - dx);
        cv_rect(x0, y + dy, span, 1, c);
        cv_rect(x0, y + h - 1 - dy, span, 1, c);
    }
}

static void draw_rect_outline(int32_t x, int32_t y, int32_t w, int32_t h, int32_t t, uint16_t c)
{
    cv_rect(x, y, w, t, c);
    cv_rect(x, y + h - t, w, t, c);
    cv_rect(x, y, t, h, c);
    cv_rect(x + w - t, y, t, h, c);
}

static void draw_thick_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t r, uint16_t c)
{
    if (r <= 0) { cv_line(x0, y0, x1, y1, c); return; }
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int32_t dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int32_t err = dx + dy, guard = 600;
    while (guard--) {
        int32_t e2 = 2 * err;
        fill_circle(x0, y0, r, c);
        if (x0 == x1 && y0 == y1) break;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

static void fill_tri(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint16_t c)
{
    int32_t t, y;
    if (y0 > y1) { t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }
    if (y0 > y2) { t = x0; x0 = x2; x2 = t; t = y0; y0 = y2; y2 = t; }
    if (y1 > y2) { t = x1; x1 = x2; x2 = t; t = y1; y1 = y2; y2 = t; }
    if (y0 == y2) return;
    for (y = y0; y <= y2; y++) {
        int32_t sy = y + cv_oy;
        if (sy < cv_y0 || sy >= cv_y1) continue;
        int32_t xa = x0 + ((x2 - x0) * (y - y0)) / (y2 - y0);
        int32_t xb;
        if (y < y1) xb = (y1 == y0) ? x0 : x0 + ((x1 - x0) * (y - y0)) / (y1 - y0);
        else xb = (y2 == y1) ? x1 : x1 + ((x2 - x1) * (y - y1)) / (y2 - y1);
        if (xa > xb) { t = xa; xa = xb; xb = t; }
        cv_rect(xa, y, xb - xa + 1, 1, c);
    }
}

enum {
    STAR_OPT_GLASSES = 1u << 0,
    STAR_OPT_HELMET  = 1u << 1,
    STAR_OPT_CAPTAIN = 1u << 2,
    STAR_OPT_SKATE   = 1u << 3,
    STAR_OPT_CHEF    = 1u << 4,
    STAR_OPT_DRUMMER = 1u << 5
};

static void draw_organic_star_pal(float cx, float cy, float radius, float angle_rad,
                                  float sx, float sy, const sf_star_pal_t *pal,
                                  uint32_t opts, uint8_t happy, uint8_t blinking,
                                  uint8_t double_hit, int8_t stick_side, uint8_t drum_hit,
                                  uint8_t eye_mood)
{
    /* Exact 10-cubic-Bezier silhouette from Fm1BasePanel.tsx drawMiniStarfish (60,60 center, R=50) */
    static const int8_t STAR_BEZ[10][6] = {
        {  7, -50,  10, -30,  15, -25},
        { 21, -19,  43, -24,  47, -17},
        { 51, -10,  33,   2,  31,   9},
        { 29,  17,  44,  34,  38,  40},
        { 31,  47,  15,  34,   7,  33},
        { -1,  32, -11,  47, -19,  44},
        {-27,  40, -20,  20, -23,  12},
        {-26,   5, -47,  -1, -46, -10},
        {-44, -18, -22, -17, -16, -23},
        {-10, -29,  -7, -50,   0, -50}
    };
    enum { NSEG = 10, STEPS = 5, NPTS = NSEG * STEPS };
    int16_t px[NPTS], py[NPTS];
    int32_t i, s, k, miny = 999, maxy = -999, y;
    float sc = radius * (1.0f / 50.0f);
    float ca = fm_cosf(angle_rad), sa = fm_sinf(angle_rad);
    uint16_t outline_c = blend565(pal->body, C_WHITE, 115u);
    float p0x = 0.0f, p0y = -50.0f;

    k = 0;
    for (i = 0; i < NSEG; i++) {
        float c1x = (float)STAR_BEZ[i][0], c1y = (float)STAR_BEZ[i][1];
        float c2x = (float)STAR_BEZ[i][2], c2y = (float)STAR_BEZ[i][3];
        float p3x = (float)STAR_BEZ[i][4], p3y = (float)STAR_BEZ[i][5];
        for (s = 0; s < STEPS; s++) {
            float t = (float)s * (1.0f / (float)STEPS);
            float u = 1.0f - t;
            float u2 = u * u, t2 = t * t;
            float b0 = u2 * u;
            float b1 = 3.0f * u2 * t;
            float b2 = 3.0f * u * t2;
            float b3 = t2 * t;
            float bx = (b0 * p0x + b1 * c1x + b2 * c2x + b3 * p3x) * sc * sx;
            float by = (b0 * p0y + b1 * c1y + b2 * c2y + b3 * p3y) * sc * sy;
            float rx = bx * ca - by * sa;
            float ry = bx * sa + by * ca;
            px[k] = (int16_t)(cx + rx + 0.5f);
            py[k] = (int16_t)(cy + ry + 0.5f);
            if (py[k] < miny) miny = py[k];
            if (py[k] > maxy) maxy = py[k];
            k++;
        }
        p0x = p3x; p0y = p3y;
    }

    /* Clip scanline range strictly to the active framebuffer strip */
    int32_t vy0 = miny < (cv_y0 - cv_oy) ? (cv_y0 - cv_oy) : miny;
    int32_t vy1 = maxy >= (cv_y1 - cv_oy) ? (cv_y1 - cv_oy - 1) : maxy;
    for (y = vy0; y <= vy1; y++) {
        int16_t nodes[16];
        int32_t n = 0, j = NPTS - 1, c;
        for (i = 0; i < NPTS; i++) {
            int32_t yi = py[i], yj = py[j];
            if ((yi < y && yj >= y) || (yj < y && yi >= y)) {
                if (n < 16)
                    nodes[n++] = (int16_t)(px[i] + ((y - yi) * (px[j] - px[i])) / (yj - yi));
            }
            j = i;
        }
        for (i = 0; i < n - 1; i++) {
            for (c = i + 1; c < n; c++) {
                if (nodes[c] < nodes[i]) { int16_t tmp = nodes[i]; nodes[i] = nodes[c]; nodes[c] = tmp; }
            }
        }
        for (i = 0; i + 1 < n; i += 2) {
            int32_t x0 = nodes[i], x1 = nodes[i + 1];
            if (x1 >= x0) cv_rect(x0, y, x1 - x0 + 1, 1, pal->body);
        }
    }

    /* Soft highlight rim along organic Bezier perimeter */
    for (i = 0; i < NPTS; i++) {
        int32_t ni = (i + 1) % NPTS;
        cv_line(px[i], py[i], px[ni], py[ni], outline_c);
    }

    #define SX_PT(u, v) ((int32_t)(cx + ((u) * radius * sx) * ca - ((v) * radius * sy) * sa + 0.5f))
    #define SY_PT(u, v) ((int32_t)(cy + ((u) * radius * sx) * sa + ((v) * radius * sy) * ca + 0.5f))

    /* Belly highlight (60,63,r=19 in 50-unit norm) & rosy cheeks (+-14/50, +7/50) */
    fill_circle(SX_PT(0.0f, 0.06f), SY_PT(0.0f, 0.06f), (int32_t)(radius * 0.38f), blend565(pal->body, pal->belly, 115u));
    fill_ellipse(SX_PT(-0.28f, 0.14f), SY_PT(-0.28f, 0.14f), (int32_t)(radius * 0.09f) + 1, (int32_t)(radius * 0.056f) + 1, pal->cheek);
    fill_ellipse(SX_PT(0.28f, 0.14f), SY_PT(0.28f, 0.14f), (int32_t)(radius * 0.09f) + 1, (int32_t)(radius * 0.056f) + 1, pal->cheek);

    /* Eyes or Sunglasses (matches 51.5,57.5 & 68.5,57.5 in 50-unit norm -> +-0.17, -0.05) */
    if (opts & STAR_OPT_GLASSES) {
        int32_t lx = SX_PT(-0.18f, -0.05f), ly = SY_PT(-0.18f, -0.05f);
        int32_t rx = SX_PT(0.18f, -0.05f), ry = SY_PT(0.18f, -0.05f);
        int32_t gw = (int32_t)(radius * 0.24f), gh = (int32_t)(radius * 0.16f);
        fill_round_rect(lx - gw / 2, ly - gh / 2, gw, gh, 2, RGB(11, 17, 28));
        fill_round_rect(rx - gw / 2, ry - gh / 2, gw, gh, 2, RGB(11, 17, 28));
        draw_rect_outline(lx - gw / 2, ly - gh / 2, gw, gh, 1, C_WHITE);
        draw_rect_outline(rx - gw / 2, ry - gh / 2, gw, gh, 1, C_WHITE);
        cv_line(lx + gw / 2, ly, rx - gw / 2, ry, C_WHITE);
        cv_line(lx - gw / 4, ly + 1, lx + 1, ly - gh / 3, C_WHITE);
        cv_line(rx - gw / 4, ry + 1, rx + 1, ry - gh / 3, C_WHITE);
    } else if (blinking) {
        int32_t ex1 = SX_PT(-0.17f, -0.04f), ey1 = SY_PT(-0.17f, -0.04f);
        int32_t ex2 = SX_PT(0.17f, -0.04f), ey2 = SY_PT(0.17f, -0.04f);
        int32_t d = (int32_t)(radius * 0.09f) + 1;
        cv_line(ex1 - d, ey1, ex1 + d, ey1, RGB(15, 19, 28));
        cv_line(ex2 - d, ey2, ex2 + d, ey2, RGB(15, 19, 28));
    } else if (eye_mood == 2u) {
        /* Squinted intense eyes on Drive / Saturation peak */
        int32_t ex1 = SX_PT(-0.17f, -0.05f), ey1 = SY_PT(-0.17f, -0.05f);
        int32_t ex2 = SX_PT(0.17f, -0.05f), ey2 = SY_PT(0.17f, -0.05f);
        int32_t d = (int32_t)(radius * 0.11f) + 1;
        cv_line(ex1 - d, ey1 - 1, ex1 + d, ey1 + 1, RGB(15, 19, 28));
        cv_line(ex1 - d, ey1 + 1, ex1 + d, ey1 + 1, RGB(15, 19, 28));
        cv_line(ex2 - d, ey2 + 1, ex2 + d, ey2 - 1, RGB(15, 19, 28));
        cv_line(ex2 - d, ey2 + 1, ex2 + d, ey2 + 1, RGB(15, 19, 28));
        cv_pset(ex1, ey1, COL_AMBER);
        cv_pset(ex2, ey2, COL_AMBER);
    } else if (eye_mood == 1u) {
        /* Widened expressive eyes on Filter Resonance peak */
        int32_t ex1 = SX_PT(-0.17f, -0.05f), ey1 = SY_PT(-0.17f, -0.05f);
        int32_t ex2 = SX_PT(0.17f, -0.05f), ey2 = SY_PT(0.17f, -0.05f);
        int32_t wr = radius >= 18.0f ? (int32_t)(radius * 0.14f) + 1 : 2;
        int32_t pr = wr > 1 ? wr - 1 : 1;
        fill_circle(ex1, ey1, wr, C_WHITE);
        fill_circle(ex2, ey2, wr, C_WHITE);
        fill_circle(ex1, ey1, pr, RGB(15, 19, 28));
        fill_circle(ex2, ey2, pr, RGB(15, 19, 28));
        cv_pset(ex1 + 1, ey1 - 1, C_WHITE);
        cv_pset(ex2 + 1, ey2 - 1, C_WHITE);
    } else if (happy) {
        int32_t ex1 = SX_PT(-0.17f, -0.05f), ey1 = SY_PT(-0.17f, -0.05f);
        int32_t ex2 = SX_PT(0.17f, -0.05f), ey2 = SY_PT(0.17f, -0.05f);
        int32_t d = (int32_t)(radius * 0.09f) + 1;
        cv_line(ex1 - d, ey1 + 1, ex1, ey1 - d / 2 - 1, RGB(15, 19, 28));
        cv_line(ex1, ey1 - d / 2 - 1, ex1 + d, ey1 + 1, RGB(15, 19, 28));
        cv_line(ex2 - d, ey2 + 1, ex2, ey2 - d / 2 - 1, RGB(15, 19, 28));
        cv_line(ex2, ey2 - d / 2 - 1, ex2 + d, ey2 + 1, RGB(15, 19, 28));
    } else {
        int32_t er = radius >= 18.0f ? (int32_t)(radius * 0.088f) : 1;
        int32_t ex1 = SX_PT(-0.17f, -0.05f), ey1 = SY_PT(-0.17f, -0.05f);
        int32_t ex2 = SX_PT(0.17f, -0.05f), ey2 = SY_PT(0.17f, -0.05f);
        fill_circle(ex1, ey1, er, RGB(15, 19, 28));
        fill_circle(ex2, ey2, er, RGB(15, 19, 28));
        cv_pset(ex1 + 1, ey1 - 1, C_WHITE);
        cv_pset(ex2 + 1, ey2 - 1, C_WHITE);
    }

    /* Cute smile (54,66 -> 60,72/75 -> 66,66 in 50-unit norm) */
    {
        int32_t mx = SX_PT(0.0f, 0.12f), my = SY_PT(0.0f, 0.12f);
        int32_t mw = (int32_t)(radius * 0.12f) + 1;
        if (happy || radius >= 18.0f) {
            fill_tri(mx - mw, my, mx + mw, my, mx, my + mw / 2 + 1, RGB(15, 19, 28));
        } else {
            cv_line(mx - mw, my, mx, my + 1, RGB(15, 19, 28));
            cv_line(mx, my + 1, mx + mw, my, RGB(15, 19, 28));
        }
    }

    /* Scene Headgear & Drummer Boy Props */
    if (opts & STAR_OPT_HELMET) {
        int32_t hr = (int32_t)(radius * 0.65f);
        stroke_circle((int32_t)cx, (int32_t)cy, hr, 2, RGB(103, 232, 249));
        cv_line((int32_t)cx - hr / 2, (int32_t)cy - hr / 2, (int32_t)cx - hr / 4, (int32_t)cy - hr * 2 / 3, C_WHITE);
    }
    if (opts & STAR_OPT_CAPTAIN) {
        int32_t hx = SX_PT(0.0f, -0.58f), hy = SY_PT(0.0f, -0.58f);
        fill_round_rect(hx - 11, hy - 5, 22, 8, 3, C_WHITE);
        cv_rect(hx - 11, hy + 1, 22, 3, RGB(15, 23, 42));
        fill_circle(hx, hy - 1, 2, COL_AMBER);
    }
    if (opts & STAR_OPT_SKATE) {
        int32_t hx = SX_PT(0.0f, -0.52f), hy = SY_PT(0.0f, -0.52f);
        fill_ellipse(hx, hy, 10, 6, RGB(245, 158, 11));
        fill_round_rect(hx - 13, hy + 1, 14, 4, 2, RGB(14, 165, 233));
    }
    if (opts & STAR_OPT_CHEF) {
        int32_t hx = SX_PT(0.0f, -0.62f), hy = SY_PT(0.0f, -0.62f);
        fill_circle(hx - 6, hy - 4, 6, C_WHITE);
        fill_circle(hx, hy - 7, 7, C_WHITE);
        fill_circle(hx + 6, hy - 4, 6, C_WHITE);
        cv_rect(hx - 9, hy - 2, 18, 6, C_WHITE);
        cv_rect(hx - 9, hy + 2, 18, 2, RGB(203, 213, 225));
    }
    if (opts & STAR_OPT_DRUMMER) {
        int32_t hx = SX_PT(0.0f, -0.60f), hy = SY_PT(0.0f, -0.60f);
        fill_ellipse(hx, hy, 5, 3, RGB(14, 165, 233));
        fill_round_rect(hx, hy, 7, 2, 1, COL_AMBER);
        {
            uint8_t l_dn = drum_hit && (double_hit || stick_side == 1);
            uint8_t r_dn = drum_hit && (double_hit || stick_side == -1);
            int32_t lx0 = (int32_t)cx - 9, ly0 = (int32_t)cy;
            int32_t lx1 = (int32_t)cx - (l_dn ? 3 : 8), ly1 = (int32_t)cy + (l_dn ? 11 : 6);
            int32_t rx0 = (int32_t)cx + 9, ry0 = (int32_t)cy;
            int32_t rx1 = (int32_t)cx + (r_dn ? 3 : 8), ry1 = (int32_t)cy + (r_dn ? 11 : 6);
            cv_line(lx0, ly0, lx1, ly1, RGB(253, 230, 138));
            fill_circle(lx1, ly1, 1, C_WHITE);
            cv_line(rx0, ry0, rx1, ry1, RGB(253, 230, 138));
            fill_circle(rx1, ry1, 1, C_WHITE);
        }
    }
    #undef SX_PT
    #undef SY_PT
}

static void draw_organic_star(float cx, float cy, float radius, float angle_rad,
                              float sx, float sy, uint8_t pal_idx,
                              uint32_t opts, uint8_t happy, uint8_t blinking,
                              uint8_t double_hit, int8_t stick_side, uint8_t drum_hit,
                              uint8_t eye_mood)
{
    draw_organic_star_pal(cx, cy, radius, angle_rad, sx, sy, &STAR_PALS[pal_idx % 6u],
                          opts, happy, blinking, double_hit, stick_side, drum_hit, eye_mood);
}

static void draw_boot_splash(uint32_t now)
{
    uint32_t el = now - ui.boot_start;
    float t = (float)el * 0.001f;
    uint32_t prog_w = (el * 200u) / BOOT_SPLASH_MS;
    uint8_t act = ui.boot_act % 6u;
    uint8_t jidx = ui.boot_jingle % 6u;
    char foot2[36];
    int32_t i;

    if (prog_w > 200u) prog_w = 200u;

    /* 1. Animated 6-Scene Backdrop (y: 0..185) */
    if (act == 0u) {
        /* BEACH CHILLIN' */
        cv_rect(0, 0, 240, 48, RGB(14, 23, 42));
        cv_rect(0, 48, 240, 48, RGB(30, 41, 59));
        fill_circle(185, 78, 22, RGB(251, 146, 60));
        cv_rect(0, 96, 240, 42, RGB(2, 132, 199));
        cv_rect(24, 108, 48, 2, RGB(125, 211, 252));
        cv_rect(140, 118, 62, 2, RGB(125, 211, 252));
        fill_ellipse(120, 178, 150, 44, RGB(253, 230, 138));
        draw_thick_line(64, 152, 54, 174, 1, RGB(146, 64, 14));
        draw_thick_line(154, 152, 164, 174, 1, RGB(146, 64, 14));
        fill_round_rect(60, 128, 92, 14, 4, RGB(244, 63, 94));
        cv_rect(72, 128, 10, 14, C_WHITE);
        cv_rect(98, 128, 10, 14, C_WHITE);
        cv_rect(124, 128, 10, 14, C_WHITE);
        float bob = fm_sinf(t * 3.2f) * 2.5f;
        draw_organic_star(102.0f, 107.0f + bob, 27.0f, -0.32f, 1.0f, 1.0f, 0u, STAR_OPT_GLASSES, 1u, 0u, 0u, 1, 0u, 0u);
        fill_round_rect(144, 110, 17, 22, 3, COL_CYAN);
        cv_rect(145, 112, 15, 5, COL_AMBER);
        draw_thick_line(149, 112, 144, 98, 1, RGB(253, 224, 71));
        draw_thick_line(144, 98, 126, (int32_t)(98.0f + bob * 0.5f), 1, RGB(253, 224, 71));
        fill_tri(154, 102, 168, 106, 159, 94, RGB(236, 72, 153));
    } else if (act == 1u) {
        /* MOON EXPLORER */
        cv_rect(0, 0, 240, 186, RGB(5, 8, 20));
        for (i = 0; i < 18; i++) {
            int32_t sx = ((i * 53 + 17) % 220) + 10;
            int32_t sy = ((i * 37 + 11) % 112) + 8;
            cv_rect(sx, sy, (i % 3 == 0) ? 2 : 1, (i % 3 == 0) ? 2 : 1, RGB(226, 232, 240));
        }
        fill_circle(44, 42, 16, RGB(14, 165, 233));
        fill_circle(40, 39, 6, COL_GREEN);
        fill_circle(50, 47, 4, COL_GREEN);
        fill_ellipse(120, 198, 160, 62, RGB(71, 85, 105));
        fill_ellipse(66, 158, 18, 6, RGB(51, 65, 85));
        fill_ellipse(174, 164, 14, 5, RGB(51, 65, 85));
        int32_t fw = (int32_t)(fm_sinf(t * 5.2f) * 3.0f);
        draw_thick_line(156, 152, 156, 72, 1, RGB(226, 232, 240));
        cv_rect(157, 74 + fw / 2, 46, 22, COL_CYAN);
        cv_text(163, 78 + fw / 2, &FONT_S, "FM-1", COL_BG);
        draw_organic_star(94.0f, 114.0f + fm_sinf(t * 2.4f) * 5.0f, 29.0f, fm_sinf(t * 1.8f) * 0.14f, 1.0f, 1.0f, 1u, STAR_OPT_HELMET, 1u, 0u, 0u, 1, 0u, 0u);
    } else if (act == 2u) {
        /* SUB CAPTAIN */
        cv_rect(0, 0, 240, 93, RGB(4, 28, 50));
        cv_rect(0, 93, 240, 93, RGB(8, 47, 73));
        for (i = 0; i < 8; i++) {
            int32_t bx = 24 + i * 26;
            int32_t by = (176 - (int32_t)(t * (float)(32 + (i % 3) * 14)) - i * 29) % 175;
            if (by < 0) by += 175;
            stroke_circle(bx, by, 3 + (i % 3), 1, RGB(103, 232, 249));
        }
        fill_round_rect(36, 48, 168, 108, 48, RGB(245, 158, 11));
        fill_circle(120, 104, 42, RGB(15, 23, 42));
        stroke_circle(120, 104, 42, 6, RGB(253, 230, 138));
        draw_organic_star(120.0f, 105.0f + fm_sinf(t * 3.4f) * 2.5f, 26.0f, fm_sinf(t * 2.2f) * 0.12f, 1.0f, 1.0f, 2u, STAR_OPT_CAPTAIN, 1u, 0u, 0u, 1, 0u, 0u);
    } else if (act == 3u) {
        /* CAMPFIRE JAM */
        cv_rect(0, 0, 240, 146, RGB(7, 11, 25));
        cv_rect(0, 146, 240, 40, RGB(30, 41, 59));
        for (i = 0; i < 14; i++) cv_rect(((i * 47 + 19) % 210) + 14, ((i * 23 + 9) % 80) + 8, 2, 2, RGB(226, 232, 240));
        int32_t fl = (int32_t)(fm_sinf(t * 14.0f) * 4.0f);
        cv_rect(142, 146, 38, 7, RGB(120, 53, 15));
        cv_rect(146, 142, 30, 6, RGB(120, 53, 15));
        fill_tri(148, 144, 174, 144, 161, 102 + fl, COL_ORANGE);
        fill_tri(153, 144, 169, 144, 161, 118 - fl, COL_AMBER);
        draw_organic_star(82.0f, 116.0f + fm_sinf(t * 3.2f) * 2.0f, 27.0f, fm_sinf(t * 6.0f) * 0.08f, 1.0f, 1.0f, 3u, 0u, 1u, 0u, 0u, 1, 0u, 0u);
        fill_ellipse(92, 126, 14, 9, RGB(217, 119, 6));
        fill_circle(90, 126, 4, RGB(69, 26, 3));
        cv_rect(102, 123, 20, 4, RGB(146, 64, 14));
        {
            int32_t nr = ((int32_t)(t * 24.0f)) % 40;
            cv_text(114, 72 - nr / 2, &FONT_B, "#", COL_CYAN);
            cv_text(134, 82 - ((nr + 18) % 40) / 2, &FONT_B, "*", COL_AMBER);
        }
    } else if (act == 4u) {
        /* ROCKET SKATER */
        int32_t y;
        cv_rect(0, 0, 240, 186, RGB(9, 7, 26));
        for (y = 132; y <= 180; y += 12) cv_rect(0, y, 240, 1, RGB(22, 78, 99));
        for (i = -40; i <= 280; i += 34) cv_line(120 + ((i - 120) * 3) / 10, 132, i, 182, RGB(22, 78, 99));
        float jp = fm_fabsf(fm_sinf(t * 2.4f));
        float sy_pos = 104.0f - jp * 32.0f;
        fill_round_rect(86, (int32_t)(sy_pos + 31.0f), 68, 9, 4, COL_CYAN);
        cv_rect(104, (int32_t)(sy_pos + 32.0f), 32, 7, RGB(244, 63, 94));
        draw_organic_star(120.0f, sy_pos, 27.0f, fm_sinf(t * 4.8f) * 0.25f, 1.0f, 1.0f, 4u, STAR_OPT_SKATE, 1u, 0u, 0u, 1, 0u, 0u);
    } else {
        /* STARFISH CHEF */
        cv_rect(0, 0, 240, 148, RGB(17, 24, 39));
        cv_rect(0, 148, 240, 38, RGB(51, 65, 85));
        draw_organic_star(86.0f, 114.0f + fm_sinf(t * 3.8f) * 2.5f, 27.0f, fm_sinf(t * 2.8f) * 0.08f, 1.0f, 1.0f, 5u, STAR_OPT_CHEF, 1u, 0u, 0u, 1, 0u, 0u);
        int32_t pt = (int32_t)(fm_sinf(t * 5.6f) * 4.0f);
        cv_rect(112, 129 + pt, 28, 5, RGB(148, 163, 184));
        fill_round_rect(136, 125 + pt, 54, 14, 5, RGB(30, 41, 59));
        draw_rect_outline(136, 125 + pt, 54, 14, 1, RGB(203, 213, 225));
        int32_t h1 = (int32_t)(fm_fabsf(fm_sinf(t * 4.8f)) * 42.0f);
        int32_t h2 = (int32_t)(fm_fabsf(fm_cosf(t * 4.2f)) * 34.0f);
        cv_text(148, 108 - h1, &FONT_B, "#", COL_AMBER);
        cv_text(170, 106 - h2, &FONT_B, "*", COL_GREEN);
    }

    /* 2. Cute Animated Weather Overlay (4 random modes: SNOW / RAIN / SHINE / WIND) */
    {
        uint8_t w = ui.boot_weather & 3u;
        if (w == 0u) {
            /* SNOW: cute sky cloud + drifting snowflakes + frost sparkles */
            fill_circle(204, 22, 8, RGB(226, 232, 240));
            fill_circle(214, 19, 10, RGB(248, 250, 252));
            fill_circle(224, 22, 7, RGB(226, 232, 240));
            for (i = 0; i < 16; i++) {
                int32_t fx = ((i * 41 + 13) + (int32_t)(fm_sinf(t * 1.9f + (float)i) * 9.0f)) % 236;
                int32_t fy = ((i * 29) + (int32_t)(t * (22.0f + (float)(i % 3) * 8.0f))) % 180;
                if (fx < 2) fx += 236;
                if ((i & 3) == 0) {
                    cv_rect(fx - 2, fy, 5, 1, C_WHITE);
                    cv_rect(fx, fy - 2, 1, 5, C_WHITE);
                } else {
                    cv_rect(fx, fy, 2, 2, RGB(224, 242, 254));
                }
            }
        } else if (w == 1u) {
            /* RAIN: cute rain cloud + slanted raindrops + puddle ripples */
            fill_circle(202, 22, 9, RGB(100, 116, 139));
            fill_circle(213, 18, 11, RGB(148, 163, 184));
            fill_circle(224, 22, 8, RGB(100, 116, 139));
            for (i = 0; i < 16; i++) {
                int32_t rx = ((i * 37 + 15) - (int32_t)(t * 28.0f)) % 236;
                int32_t ry = ((i * 23) + (int32_t)(t * 115.0f)) % 176;
                if (rx < 4) rx += 232;
                cv_line(rx, ry, rx - 3, ry + 7, RGB(103, 232, 249));
            }
            for (i = 0; i < 3; i++) {
                int32_t px = 44 + i * 74;
                int32_t r = 4 + (((int32_t)(t * 16.0f) + i * 5) % 9);
                stroke_circle(px, 178, r, 1, RGB(56, 189, 248));
            }
        } else if (w == 2u) {
            /* SHINE: cheerful sun with animated beams + warm golden sparkles */
            int32_t sx = 212, sy = 24;
            fill_circle(sx, sy, 10, RGB(251, 191, 36));
            fill_circle(sx, sy, 7, RGB(253, 224, 71));
            for (i = 0; i < 8; i++) {
                float ang = (float)i * (FM_TWO_PI * 0.125f) + t * 0.85f;
                float r1 = 13.0f, r2 = (i & 1) ? 18.0f : 21.0f;
                int32_t x1 = sx + (int32_t)(fm_cosf(ang) * r1);
                int32_t y1 = sy + (int32_t)(fm_sinf(ang) * r1);
                int32_t x2 = sx + (int32_t)(fm_cosf(ang) * r2);
                int32_t y2 = sy + (int32_t)(fm_sinf(ang) * r2);
                cv_line(x1, y1, x2, y2, RGB(253, 224, 71));
            }
            for (i = 0; i < 5; i++) {
                int32_t gx = 28 + i * 44;
                int32_t gy = 26 + ((i * 31) % 72);
                if ((((int32_t)(t * 4.0f) + i) & 1) == 0) {
                    cv_rect(gx - 3, gy, 7, 1, RGB(254, 240, 138));
                    cv_rect(gx, gy - 3, 1, 7, RGB(254, 240, 138));
                }
            }
        } else {
            /* WIND: sweeping breeze curls + fluttering pastel leaves */
            for (i = 0; i < 3; i++) {
                int32_t wx = ((int32_t)(t * (85.0f + (float)i * 22.0f)) + i * 82) % 270 - 30;
                int32_t wy = 24 + i * 44;
                cv_line(wx, wy, wx + 28, wy - 2, RGB(165, 243, 252));
                stroke_circle(wx + 31, wy - 5, 4, 1, RGB(165, 243, 252));
            }
            for (i = 0; i < 7; i++) {
                int32_t lx = ((int32_t)(t * (68.0f + (float)(i % 3) * 18.0f)) + i * 37) % 246 - 6;
                int32_t ly = 22 + ((i * 29) % 130) + (int32_t)(fm_sinf(t * 4.2f + (float)i) * 8.0f);
                uint16_t lc = (i & 1) ? RGB(52, 211, 153) : RGB(251, 146, 60);
                fill_ellipse(lx, ly, 3, 2, lc);
            }
        }
    }

    /* 3. Top "STARFISH" Boot Banner & Footer Plate (y: 186..240) */
    fill_round_rect(64, 5, 112, 20, 6, RGB(9, 13, 22));
    draw_rect_outline(64, 5, 112, 20, 1, COL_CYAN_DIM);
    {
        int32_t bw = text_w(&FONT_S, "STARFISH");
        cv_text((240 - bw) / 2, 9, &FONT_S, "STARFISH", COL_TEXT_HI);
    }

    cv_rect(0, 186, 240, 54, RGB(9, 13, 22));
    cv_rect(0, 186, 240, 1, COL_CYAN_DIM);

    text_copy(foot2, "STARFISH | ", sizeof(foot2));
    text_cat(foot2, MASCOT_TITLES[act]);
    {
        int32_t tw = text_w(&FONT_S, foot2);
        cv_text((240 - tw) / 2, 191, &FONT_S, foot2, COL_CYAN);
    }
    text_copy(foot2, WEATHER_NAMES[ui.boot_weather & 3u], sizeof(foot2));
    text_cat(foot2, " | ");
    text_cat(foot2, JINGLE_NAMES[jidx]);
    text_cat(foot2, " | ");
    text_cat(foot2, ui.boot_preset_name[0] ? ui.boot_preset_name : set.patch.name);
    {
        int32_t tw = text_w(&FONT_XS, foot2);
        if (tw > 224) tw = 224;
        cv_text((240 - tw) / 2, 211, &FONT_XS, foot2, COL_LIGHT);
    }
    cv_rect(20, 230, 200, 4, COL_BAR_BG);
    if (prog_w > 0u) cv_rect(20, 230, (int32_t)prog_w, 4, theme_accent());
}
/* ---------------- Top-Right Dancing Starfish, Simulator Screens & Frame Loop ---------------- */

static float sf_beat_phase(uint32_t now, uint8_t *beat_idx_out)
{
    uint32_t bpm = set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm);
    if (seq_playing) {
        uint32_t base_us = (uint32_t)(15000000ULL / (uint64_t)bpm);
        uint32_t st = (uint32_t)seq_step;
        uint32_t frac_u = base_us ? (uint32_t)(((uint64_t)tick_acc_us * 256ULL) / (uint64_t)base_us) : 0u;
        if (frac_u > 255u) frac_u = 255u;
        if (beat_idx_out) *beat_idx_out = (uint8_t)((st >> 2) & 3u);
        return ((float)(st & 3u) + (float)frac_u * (1.0f / 256.0f)) * 0.25f;
    } else {
        float beats = (float)now * ((float)bpm / 60000.0f);
        int32_t bi = (int32_t)beats;
        if (beat_idx_out) *beat_idx_out = (uint8_t)(bi & 3);
        return beats - (float)bi;
    }
}

static void star_anim_tick(uint32_t now, float rms)
{
    uint32_t ns = vis.note_trig_seq;
    uint32_t ds = vis.drum_trig_seq;
    uint8_t cur_beat = 0u;
    (void)sf_beat_phase(now, &cur_beat);
    if (seq_playing && cur_beat != ui.star_beat_prev) {
        ui.star_beat_prev = cur_beat;
        if (ui.star_bounce < 0.62f) ui.star_bounce = 0.62f;
        ui.star_step_dir = (int8_t)(-((cur_beat & 1u) ? 1 : -1));
        ui.star_swivel_targ = (float)ui.star_step_dir * 0.16f;
    }
    if ((rms - ui.star_prev_rms) > 0.15f) {
        ui.star_tblink_until = now + 90u;
    }
    ui.star_prev_rms = ui.star_prev_rms * 0.65f + rms * 0.35f;

    if (ns != ui.star_note_seq) {
        ui.star_note_seq = ns;
        ui.last_activity_ms = now;
        ui.star_bounce = 1.0f;
        ui.star_step_dir = (int8_t)(-ui.star_step_dir);
        ui.star_swivel_targ = (float)ui.star_step_dir * 0.24f;
        ui.star_dance_xtarg = (float)ui.star_step_dir * 2.5f;
        ui.star_happy_until = now + 150u;
        ui.star_tblink_until = now + 75u;
        ui.star_pulse_cnt++;
        if ((ui.star_pulse_cnt % 8u) == 0u) ui.star_spin_targ += FM_TWO_PI;
    }
    if (ds != ui.star_drum_seq) {
        ui.star_drum_seq = ds;
        ui.last_activity_ms = now;
        ui.star_last_drum = vis.last_drum_idx;
        ui.star_stick_side = (int8_t)(-ui.star_stick_side);
        ui.star_drum_until = now + 180u;
        ui.star_bounce = ui.star_bounce > 0.85f ? ui.star_bounce : 0.85f;
        ui.star_step_dir = (int8_t)(-ui.star_step_dir);
        ui.star_swivel_targ = (float)ui.star_step_dir * 0.28f;
        ui.star_dance_xtarg = (float)ui.star_step_dir * 2.5f;
        ui.star_happy_until = now + 140u;
        if (vis.last_drum_idx == 0u || vis.last_drum_idx == 1u || vis.last_drum_idx == 4u)
            ui.star_tblink_until = now + 85u;
        ui.star_pulse_cnt++;
        if (vis.last_drum_idx == 4u || (ui.star_pulse_cnt % 8u) == 0u)
            ui.star_spin_targ += FM_TWO_PI;
    }

    ui.star_bounce *= 0.86f;
    if (ui.star_bounce < 0.005f) ui.star_bounce = 0.0f;
    ui.star_swivel_targ *= 0.88f;
    ui.star_dance_xtarg *= 0.88f;
    ui.star_swivel += (ui.star_swivel_targ - ui.star_swivel) * 0.26f;
    ui.star_dance_x += (ui.star_dance_xtarg - ui.star_dance_x) * 0.26f;
    ui.star_spin_cur += (ui.star_spin_targ - ui.star_spin_cur) * 0.26f;
    if (fm_fabsf(ui.star_spin_targ - ui.star_spin_cur) < 0.02f) {
        while (ui.star_spin_targ >= FM_TWO_PI) ui.star_spin_targ -= FM_TWO_PI;
        ui.star_spin_cur = ui.star_spin_targ;
    }
    if (now > ui.star_next_blink)
        ui.star_next_blink = now + 3200u + (xorshift32() % 1400u);
}

static void draw_mini_starfish(uint32_t now, float rms)
{
    float t = (float)now * 0.001f;
    uint8_t is_seq = (ui.page == PAGE_SEQ) ? 1u : 0u;
    uint8_t sleepy = (!seq_playing && !rec_armed && !count_in_active && (now - ui.last_activity_ms) >= 45000u) ? 1u : 0u;
    uint8_t beat_i = 0u;
    float bph = sf_beat_phase(now, &beat_i);
    float groove = ui.star_bounce;
    if (rms * 0.85f > groove) groove = rms * 0.85f;
    if (seq_playing && 0.30f > groove) groove = 0.30f;

    float idle_swivel = sleepy ? fm_sinf(t * 0.9f) * 0.04f : fm_sinf(bph * FM_TWO_PI) * 0.08f;
    float idle_bob = sleepy ? fm_sinf(t * 1.1f) * 0.6f : -fm_fabsf(fm_sinf(bph * FM_PI)) * 0.85f;
    float beat_hop = seq_playing ? -fm_expf(-bph * 4.5f) * 2.5f : 0.0f;
    float beat_tilt = seq_playing ? fm_sinf(bph * FM_PI) * ((beat_i & 1u) ? -0.11f : 0.11f) : 0.0f;
    float step_y = -groove * 2.6f + beat_hop;
    float rot = ui.star_spin_cur + ui.star_swivel + idle_swivel + beat_tilt;
    float pulse_sq = seq_playing ? fm_expf(-bph * 5.0f) * 0.07f : 0.0f;
    float sx = 1.0f + ui.star_bounce * 0.08f + rms * 0.05f + pulse_sq;
    float sy = 1.0f - ui.star_bounce * 0.05f - rms * 0.04f - pulse_sq * 0.7f;
    uint8_t blink = (sleepy || (now < ui.star_tblink_until) || (ui.star_next_blink > now && (ui.star_next_blink - now) < 120u)) ? 1u : 0u;
    uint8_t res_peak = (vis.mod_res1_pct >= 54u || set.patch.f1_res >= 72u || set.patch.f2_res >= 72u) ? 1u : 0u;
    uint8_t drv_val = sf_fx_drive(&set.patch);
    uint8_t drv_peak = (drv_val >= 54u || (drv_val >= 28u && rms >= 0.50f)) ? 1u : 0u;
    uint8_t eye_mood = drv_peak ? 2u : (res_peak ? 1u : 0u);
    uint8_t happy = (!sleepy && !blink && eye_mood == 0u && now < ui.star_happy_until) ? 1u : 0u;
    uint8_t drum_hit = (is_seq && now < ui.star_drum_until) ? 1u : 0u;
    uint8_t dbl = (ui.star_last_drum == 1u || ui.star_last_drum == 4u) ? 1u : 0u;
    sf_star_pal_t star_pal;
    if (ui.disco_mode) {
        star_pal = STAR_PALS[(now / 180u) % 6u];
    } else {
        active_theme_star_pal(now, &star_pal);
    }

    if (is_seq) {
        fill_ellipse(221, 28, 11, 4, drum_hit ? COL_AMBER : COL_SLATE_D);
        cv_rect(210, 28, 22, 4, RGB(15, 23, 42));
        fill_ellipse(221, 28, 9, 3, drum_hit ? RGB(254, 243, 199) : COL_CYAN);
        cv_line(210, 28, 210, 32, drum_hit ? COL_AMBER : COL_MUTED);
        cv_line(232, 28, 232, 32, drum_hit ? COL_AMBER : COL_MUTED);
        cv_line(210, 32, 232, 32, drum_hit ? COL_AMBER : COL_MUTED);
    }

    draw_organic_star_pal(221.0f + ui.star_dance_x,
                          (is_seq ? 14.0f : 17.0f) + idle_bob + step_y,
                          is_seq ? 11.5f : 12.8f,
                          rot, sx, sy, &star_pal,
                          is_seq ? STAR_OPT_DRUMMER : 0u,
                          happy, blink, dbl, ui.star_stick_side, drum_hit, eye_mood);
    if (sleepy) {
        int32_t zy = (int32_t)((now / 450u) % 6u);
        cv_text(204, 4 + (6 - zy), &FONT_T, "Z", COL_CYAN);
    }
}

static void draw_centered(int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    int32_t tw = text_w(f, s);
    int32_t x = (240 - tw) / 2;
    if (x < 4) x = 4;
    cv_text(x, y, f, s, c);
}

static void draw_upper_fit(int32_t x, int32_t y, int32_t max_w, const char *s, uint16_t c, uint8_t center)
{
    char up[36];
    const felucca_font_t *f = &FONT_M;
    int32_t tw, dy = 0;
    text_upper(up, s, sizeof(up));
    tw = text_w(f, up);
    if (tw > max_w) { f = &FONT_B; tw = text_w(f, up); dy = 4; }
    if (center) {
        int32_t cx = (240 - tw) / 2;
        if (cx < 4) cx = 4;
        cv_text(cx, y + dy, f, up, c);
    } else {
        cv_text(x, y + dy, f, up, c);
    }
}

static void draw_confirm_screen(uint32_t now, float rms)
{
    char sbuf[32], slotc[8];
    const char *banner = "MEMORY WRITE";
    const char *head = "SAVE PATCH?";
    uint16_t bcol = COL_GREEN;

    if (ui.conf_type == CONF_RAND_LEAVE) {
        banner = "UNSAVED RANDOM"; head = "SAVE BEFORE LEAVE?"; bcol = COL_ORANGE;
    } else if (ui.conf_type == CONF_CLEAR_LOOP) {
        static const char *const CL_HEAD[3] = {"CLEAR SYNTH LOOP?", "CLEAR DRUM PATS?", "CLEAR SYNTH+DRUMS?"};
        banner = "LOOP MEMORY"; head = CL_HEAD[ui.conf_clear_target % 3u]; bcol = COL_AMBER;
    } else if (ui.conf_type == CONF_RESET) {
        banner = "SLOT RESET";
        head = ui.conf_reset_init ? "LOAD INIT PATCH?" : "FACTORY RESET?";
        bcol = COL_AMBER;
    }

    cv_rect(0, 0, 240, 240, RGB(9, 13, 22));
    cv_rect(0, 0, 240, 34, COL_TOPBAR);
    cv_text(10, 10, &FONT_S, banner, bcol);
    draw_mini_starfish(now, rms);

    draw_centered(52, &FONT_B, head, COL_TEXT_HI);
    slot3_text(ui.conf_bx_slot, slotc);

    if (ui.conf_type == CONF_CLEAR_LOOP) {
        uint32_t d_hits = 0u, d, s;
        char dnb[8];
        for (d = 0u; d < SF_DRUM_VOICES; d++)
            for (s = 0u; s < SF_SEQ_STEPS; s++)
                if (set.seq_pat[d][s]) d_hits++;
        int_text((int32_t)synth_loop_cnt, sbuf);
        text_cat(sbuf, " SYNTH | ");
        int_text((int32_t)d_hits, dnb);
        text_cat(sbuf, dnb);
        text_cat(sbuf, " DRUMS");
        draw_centered(84, &FONT_S, sbuf, COL_CYAN);
        cv_rect(16, 116, 208, 24, COL_CELL);
        draw_centered(122, &FONT_XS, "SEL / KNOBS: PICK TARGET", COL_AMBER);
    } else if (ui.conf_type == CONF_RAND_LEAVE) {
        text_copy(sbuf, set.patch.name, sizeof(sbuf));
        text_cat(sbuf, " -> ");
        text_cat(sbuf, slotc);
        draw_centered(82, &FONT_S, sbuf, COL_CYAN);
        draw_centered(100, &FONT_XS, bankx_is_used(ui.conf_bx_slot) ? "OVERWRITES USED SLOT" : "EMPTY BANK X SLOT",
                      bankx_is_used(ui.conf_bx_slot) ? COL_ORANGE : COL_GREEN);
        cv_rect(16, 120, 208, 26, RGB(44, 22, 10));
        draw_rect_outline(16, 120, 208, 26, 1, COL_ORANGE);
        draw_centered(126, &FONT_XS, "SEL : DISCARD & LEAVE", RGB(253, 186, 116));
    } else if (ui.conf_type == CONF_SAVE) {
        const sf_preset_t *ex = bankx_slot_ptr(ui.conf_bx_slot);
        text_copy(sbuf, "BANK X | ", sizeof(sbuf));
        text_cat(sbuf, slotc);
        if (set.bank == 9u && !unsaved_random && ui.conf_bx_slot == set.prog) {
            text_cat(sbuf, " (CUR SLOT)");
        } else {
            text_cat(sbuf, bankx_is_used(ui.conf_bx_slot) ? " (" : " (EMPTY)");
            if (bankx_is_used(ui.conf_bx_slot)) { text_cat(sbuf, ex->name); text_cat(sbuf, ")"); }
        }
        draw_centered(84, &FONT_XS, sbuf, COL_CYAN);
        cv_rect(16, 116, 208, 24, COL_CELL);
        draw_centered(122, &FONT_XS, (set.bank != 9u && !unsaved_random)
                      ? "ROM LOCKED | PICK BANK X SLOT"
                      : (set.bank == 9u && !unsaved_random)
                      ? "KNOBS: SLOT | SEL: CUR SLOT"
                      : "KNOBS: PICK BANK X SLOT", COL_AMBER);
    } else {
        draw_centered(84, &FONT_S, set.patch.name, COL_CYAN);
        cv_rect(24, 116, 192, 22, COL_CELL);
        draw_centered(121, &FONT_XS, ui.conf_reset_init ? "SEL: STARFISH INIT" : (set.bank == 9u ? "SEL: CLEAR USER SLOT" : "SEL: FACTORY PRESET"), COL_LABEL);
    }

    /* OCT+ YES Button */
    cv_rect(16, 158, 208, 30, COL_GRN_DIM);
    draw_rect_outline(16, 158, 208, 30, 1, COL_GREEN);
    if (ui.conf_type == CONF_RAND_LEAVE) {
        text_copy(sbuf, "OCT+ : SAVE ", sizeof(sbuf));
        text_cat(sbuf, slotc);
        text_cat(sbuf, " & GO");
        draw_centered(166, &FONT_S, sbuf, COL_GREEN);
    } else {
        draw_centered(166, &FONT_S, ui.conf_type == CONF_SAVE ? "OCT+/SAVE : CONFIRM" : "OCT+ : YES CONFIRM", COL_GREEN);
    }

    /* OCT- CANCEL Button */
    cv_rect(16, 196, 208, 28, COL_RED_DIM);
    draw_rect_outline(16, 196, 208, 28, 1, COL_RED);
    draw_centered(203, &FONT_S, ui.conf_type == CONF_RAND_LEAVE ? "OCT- : CANCEL STAY" : "OCT- : CANCEL", COL_RED_TXT);
}

static void draw_about_screen(uint32_t now, float rms)
{
    cv_rect(0, 0, 240, 240, RGB(9, 13, 22));
    cv_rect(0, 0, 240, 34, COL_TOPBAR);
    cv_text(10, 10, &FONT_S, "ABOUT APP", COL_CYAN);
    cv_rect(0, 34, 240, 1, COL_CYAN_DIM);
    draw_mini_starfish(now, rms);

    draw_centered(48, &FONT_M, "STARFISH", COL_TEXT_HI);
    draw_centered(81, &FONT_XS, "FM-1 SYNTH & GROOVEBOX", COL_CYAN);

    cv_rect(12, 106, 216, 78, RGB(16, 22, 36));
    draw_rect_outline(12, 106, 216, 78, 1, COL_HAIRLINE);
    draw_centered(116, &FONT_XS, "8-VOICE VA | DUAL FILTERS", COL_TEXT_HI);
    draw_centered(133, &FONT_XS, "4-ICON FX RACK | 12 DRUM KITS", COL_LABEL);
    draw_centered(150, &FONT_XS, "288 ROM PRESETS | 128 BANK X", COL_LABEL);
    draw_centered(167, &FONT_XS, "FOR M-VAVE FM-1 | MPL-2.0", COL_GREEN);

    draw_centered(195, &FONT_XS, "SHIMMERY C MAJ9 BLOOM", COL_PURPLE);
    draw_centered(216, &FONT_XS, "PRESS ANY KEY OR BUTTON", COL_MUTED);
}

static void draw_hud_overlay(uint32_t now, float rms)
{
    uint32_t i;
    cv_rect(0, 0, 240, 240, COL_BG_HUD);

    if (ui.hud_kind == HUD_BANK) {
        draw_centered(20, &FONT_S, "PRESET BANK", COL_LABEL);
        draw_centered(72, &FONT_M, ui.hud_code, COL_CYAN);
        draw_centered(126, &FONT_S, ui.hud_sub, COL_TEXT_HI);
        for (i = 0; i < 10u; i++) {
            int32_t bx = 12 + (int32_t)i * 21;
            uint8_t is_sel = (i == set.bank) ? 1u : 0u;
            char bc[2] = {BANK_CHAR[i], 0};
            cv_rect(bx + 1, 178, 19, 30, is_sel ? COL_CYAN : COL_CELL);
            cv_text(bx + 6, 185, &FONT_S, bc, is_sel ? COL_BG : COL_LABEL);
        }
    } else if (ui.hud_kind == HUD_PRESET) {
        draw_centered(16, &FONT_M, ui.hud_code, COL_AMBER);
        if (ui.hud_prev[0]) draw_centered(58, &FONT_S, ui.hud_prev, COL_DIM);
        cv_rect(8, 84, 224, 46, COL_CYAN_DIM);
        draw_upper_fit(12, 95, 216, ui.hud_title, COL_TEXT_HI, 1u);
        if (ui.hud_next[0]) draw_centered(138, &FONT_S, ui.hud_next, COL_DIM);
        draw_centered(174, &FONT_XS, ui.hud_sub, COL_CYAN);
        {
            char fbuf[32], cnts[10];
            if (set.bank == 9u) {
                text_copy(fbuf, "BANK X | ", sizeof(fbuf));
                int_text((int32_t)bankx_used_count(), cnts);
                text_cat(fbuf, cnts);
                text_cat(fbuf, "/128 USER SAVED");
            } else {
                text_copy(fbuf, "BANK ", sizeof(fbuf));
                char bc[2] = {BANK_CHAR[set.bank % 10u], 0};
                text_cat(fbuf, bc);
                text_cat(fbuf, " | ");
                int_text((int32_t)bank_len(set.bank), cnts);
                text_cat(fbuf, cnts);
                text_cat(fbuf, " SOUNDS");
            }
            draw_centered(206, &FONT_XS, fbuf, COL_MUTED);
        }
    } else if (ui.hud_kind == HUD_DRUMKIT) {
        draw_centered(16, &FONT_M, ui.hud_code, COL_GREEN);
        draw_centered(58, &FONT_S, ui.hud_prev, COL_DIM);
        cv_rect(8, 84, 224, 46, COL_GRN_DIM);
        draw_upper_fit(12, 95, 216, ui.hud_title, COL_TEXT_HI, 1u);
        draw_centered(138, &FONT_S, ui.hud_next, COL_DIM);
        draw_centered(174, &FONT_XS, ui.hud_sub, COL_CYAN);
        draw_centered(206, &FONT_XS, "DRUM MACHINE | 8 VOICES", COL_MUTED);
    }
    draw_mini_starfish(now, rms);
}

static void draw_top_bar(uint32_t now, float rms)
{
    char code[8], bpm_s[8];
    const char *title = (ui.page == PAGE_SEQ) ? KIT_NAMES[set.drum_kit % SF_DRUM_KITS] : set.patch.name;
    const char *pill = 0;
    uint16_t pill_bg = COL_GREEN, pill_fg = COL_BG;

    cv_rect(0, 0, 240, 34, COL_TOPBAR);
    if (ui.page == PAGE_SEQ) {
        code[0] = 'K';
        int_text((int32_t)set.drum_kit + 1, code + 1);
    } else if (set.bank == 9u) {
        slot3_text(set.prog, code);
    } else {
        uint32_t pv = (uint32_t)set.prog + 1u;
        code[0] = BANK_CHAR[set.bank % 10u];
        code[1] = (char)('0' + (pv / 100u) % 10u);
        code[2] = (char)('0' + (pv / 10u) % 10u);
        code[3] = (char)('0' + pv % 10u);
        code[4] = 0;
    }

    cv_text(7, 10, &FONT_S, code, (ui.page == PAGE_SEQ) ? COL_GREEN : theme_accent());
    cv_text(44, 10, &FONT_S, title, COL_TEXT_HI);

    if ((ui.mute_held || ui.mute_latched) && ui.page == PAGE_SEQ) {
        pill = "MUTE"; pill_bg = COL_RED; pill_fg = C_WHITE;
    } else if (count_in_active) {
        pill = "CNT"; pill_bg = COL_AMBER; pill_fg = COL_BG;
    } else if (rec_armed) {
        pill = "REC"; pill_bg = COL_RED; pill_fg = C_WHITE;
    } else if (patch_compare_ab) {
        pill = "A/B"; pill_bg = COL_AMBER; pill_fg = COL_BG;
    } else if (live_mutes) {
        pill = "MUTE"; pill_bg = COL_RED; pill_fg = C_WHITE;
    } else if (arp_active) {
        pill = synth_loop_cnt ? "A+LP" : (set.arp_latch ? "HLD" : "ARP");
        pill_bg = set.arp_latch ? COL_AMBER : COL_GREEN;
    } else if (prog_active && set.prog_style > 0u) {
        pill = "PRG"; pill_bg = COL_CYAN;
    } else if (synth_loop_cnt > 0u) {
        pill = "LOOP"; pill_bg = COL_GREEN;
    }

    if (mem_snap.valid) {
        int32_t mx = pill ? 93 : 125;
        int32_t mw = pill ? 28 : 30;
        cv_rect(mx, 7, mw, 20, RGB(232, 121, 249));
        cv_text(mx + (mw - text_w(&FONT_XS, "MEM")) / 2, 11, &FONT_XS, "MEM", COL_BG);
    }

    if (pill) {
        cv_rect(125, 7, 30, 20, pill_bg);
        int32_t tw = text_w(&FONT_XS, pill);
        cv_text(140 - tw / 2, 11, &FONT_XS, pill, pill_fg);
    }

    int_text((int32_t)set.bpm, bpm_s);
    text_cat(bpm_s, " BPM");
    {
        int32_t bw = text_w(&FONT_T, bpm_s);
        cv_text(203 - bw, 12, &FONT_T, bpm_s, seq_playing ? COL_GREEN : COL_LABEL);
    }
    draw_mini_starfish(now, rms);
}

static void draw_page_strip(uint32_t now)
{
    uint8_t p = ui.page;
    uint8_t sub = ui.sub[p];
    uint8_t tot = PAGE_SUBS[p];
    uint16_t acc = theme_accent();
    char title[28];

    if (ui.save_hold_start && ((plat_buttons() >> B_SAVE) & 1u)) {
        uint32_t w = ((now - ui.save_hold_start) * 212u) / 1500u;
        if (w > 212u) w = 212u;
        cv_rect(8, 38, 224, 42, RGB(32, 26, 12));
        cv_text(14, 43, &FONT_S, "HOLD SAVE FOR RESET...", COL_AMBER);
        cv_rect(14, 66, 212, 7, COL_BAR_BG);
        if (w) cv_rect(14, 66, (int32_t)w, 7, COL_AMBER);
    } else if (ui.rec_hold_start && ((plat_buttons() >> B_REC) & 1u)) {
        uint32_t w = ((now - ui.rec_hold_start) * 212u) / 1500u;
        if (w > 212u) w = 212u;
        cv_rect(8, 38, 224, 42, COL_RED_DIM);
        cv_text(14, 43, &FONT_S, "HOLD REC TO CLR LOOP...", COL_RED_TXT);
        cv_rect(14, 66, 212, 7, COL_BAR_BG);
        if (w) cv_rect(14, 66, (int32_t)w, 7, COL_RED);
    } else if (count_in_active) {
        uint32_t cb = count_in_beat < 1u ? 1u : (count_in_beat > 4u ? 4u : count_in_beat);
        char cmsg[24];
        text_copy(cmsg, "COUNT-IN  ", sizeof(cmsg));
        cmsg[10] = (char)('0' + cb);
        cmsg[11] = '/';
        cmsg[12] = '4';
        cmsg[13] = 0;
        cv_rect(8, 38, 224, 42, COL_AMB_DIM);
        cv_rect(8, 38, 4, 42, COL_AMBER);
        cv_text(18, 44, &FONT_S, cmsg, COL_AMBER);
        cv_rect(18, 66, 204, 6, COL_BAR_BG);
        cv_rect(18, 66, (int32_t)((cb * 204u) / 4u), 6, COL_AMBER);
    } else if (ui.hud_kind == HUD_BADGE && now < ui.hud_until) {
        cv_rect(8, 38, 224, 42, RGB(17, 24, 38));
        cv_rect(8, 38, 4, 42, ui.hud_accent);
        draw_upper_fit(18, 47, 210, ui.hud_title, ui.hud_accent, 0u);
    } else {
        text_copy(title, sub == 2u ? "GLOBAL MIX (3/3)" : (sub == 1u ? "PATCH STAGE (2/3)" : "PATCH PERF (1/3)"), sizeof(title));
        if (p == PAGE_HOME && sub == 1u) acc = COL_GREEN;
        else if (p == PAGE_HOME && sub == 2u) acc = COL_AMBER;

        if (p == PAGE_FX) {
            text_copy(title, sub == 2u ? "TRANCE GATE (3/3)" : (sub == 1u ? "DLY & SAT (2/3)" : "FX RACK (1/3)"), sizeof(title));
            if (sub == 2u) acc = RGB(232, 121, 249);
        } else if (p == PAGE_SEL) {
            text_copy(title, sub ? "FILTER MOD (2/2)" : "FILTER ARCH (1/2)", sizeof(title));
            if (sub) acc = COL_AMBER;
        } else if (p == PAGE_ENV) {
            text_copy(title, sub ? "FILTER ENV (2/2)" : "AMP ENV (1/2)", sizeof(title));
            if (sub) acc = COL_AMBER;
        } else if (p == PAGE_LFO) {
            text_copy(title, sub == 2u ? "SWARM & DET (3/3)" : (sub == 1u ? "LFO 2 MATRIX (2/3)" : "LFO 1 MATRIX (1/3)"), sizeof(title));
            acc = (sub == 1u) ? COL_PURPLE : COL_GREEN;
        } else if (p == PAGE_EDIT) {
            text_copy(title, sub == 2u ? "SYNC & DRV (3/3)" : (sub == 1u ? "SUB & NOI (2/3)" : "OSC & UNI (1/3)"), sizeof(title));
        } else if (p == PAGE_ARP) {
            text_copy(title, sub == 2u ? "PROGRESSIONS (3/3)" : (sub == 1u ? "ARP GROOVE (2/3)" : "ARP SETUP (1/3)"), sizeof(title));
            acc = (sub == 2u) ? (prog_active ? COL_CYAN : COL_MUTED) : (set.arp_latch ? COL_AMBER : COL_GREEN);
        } else if (p == PAGE_GLO) {
            text_copy(title,
                      sub == 3u ? "MIDI & BT I/O (4/4)" : (sub == 2u ? "RANDOM (3/4)" : (sub == 1u ? "UI & VOICE (2/4)" : "SCALE & TEMPO (1/4)")),
                      sizeof(title));
            if (sub == 3u) acc = COL_CYAN;
            else if (sub == 2u) acc = COL_AMBER;
        } else if (p == PAGE_SEQ) {
            text_copy(title, sub == 3u ? "SIDECHAIN (4/4)" : (sub == 2u ? "DRUM LOOP (3/4)" : (sub == 1u ? "EUCLID & GRV (2/4)" : "DRUM VOX (1/4)")), sizeof(title));
            acc = (ui.mute_held || ui.mute_latched) ? COL_RED : (sub == 3u ? COL_AMBER : COL_GREEN);
        } else if (p == PAGE_REC) {
            text_copy(title, "REC LOOPER", sizeof(title));
            acc = COL_RED;
        } else if (p == PAGE_BLE) {
            btdev_title(title);
        }

        draw_upper_fit(10, 47, tot > 1u ? 190 : 220, title, COL_TEXT_HI, 0u);
        if (tot > 1u) {
            uint8_t dp;
            for (dp = 0; dp < tot; dp++) {
                int32_t lx = 228 - (int32_t)(tot - 1u - dp) * 10;
                fill_circle(lx, 59, (dp == sub) ? 3 : 2, (dp == sub) ? acc : COL_SLATE_D);
            }
        }
    }
    cv_rect(0, 84, 240, 1, COL_HAIRLINE);
}

static void draw_env_curve_view(uint32_t now)
{
    const sf_preset_t *pr = &set.patch;
    uint8_t is_f = (ui.sub[PAGE_ENV] == 1u) ? 1u : 0u;
    float wa_a = fm_sqrtf((float)(pr->a_atk + 1u) * (1.0f / 128.0f)) * 52.0f + 8.0f;
    float wd_a = fm_sqrtf((float)(pr->a_dec + 2u) * (1.0f / 128.0f)) * 66.0f + 14.0f;
    float wr_a = fm_sqrtf((float)(pr->a_rel + 2u) * (1.0f / 128.0f)) * 66.0f + 14.0f;
    float sum_a = wa_a + wd_a + wr_a;
    float sc_a = (sum_a + 38.0f > 220.0f) ? (182.0f / sum_a) : 1.0f;
    int32_t axA = 10 + (int32_t)(wa_a * sc_a);
    int32_t axD = axA + (int32_t)(wd_a * sc_a);
    int32_t axR = 230 - (int32_t)(wr_a * sc_a);
    float sus_a_f = fm_clampf((float)pr->a_sus * (1.0f / 127.0f), 0.05f, 1.0f);
    int32_t ayS = 156 - (int32_t)((float)(156 - 98) * sus_a_f);

    float wa_f = fm_sqrtf((float)(pr->f_atk + 1u) * (1.0f / 128.0f)) * 52.0f + 8.0f;
    float wd_f = fm_sqrtf((float)(pr->f_dec + 2u) * (1.0f / 128.0f)) * 66.0f + 14.0f;
    float wr_f = fm_sqrtf((float)(pr->f_rel + 2u) * (1.0f / 128.0f)) * 66.0f + 14.0f;
    float sum_f = wa_f + wd_f + wr_f;
    float sc_f = (sum_f + 38.0f > 220.0f) ? (182.0f / sum_f) : 1.0f;
    int32_t fxA = 10 + (int32_t)(wa_f * sc_f);
    int32_t fxD = fxA + (int32_t)(wd_f * sc_f);
    int32_t fxR = 230 - (int32_t)(wr_f * sc_f);
    float sus_f_f = fm_clampf((float)pr->f_sus * (1.0f / 127.0f), 0.05f, 1.0f);
    int32_t fyS = 156 - (int32_t)((float)(156 - 102) * sus_f_f);

    int32_t cA = is_f ? fxA : axA;
    int32_t cD = is_f ? fxD : axD;
    int32_t cR = is_f ? fxR : axR;
    int32_t yTop = is_f ? 102 : 98;
    int32_t yS = is_f ? fyS : ayS;
    float sus_f = is_f ? sus_f_f : sus_a_f;
    uint16_t nc = is_f ? COL_AMBER : COL_CYAN;

    uint8_t est = is_f ? vis.flt_st : vis.amp_st;
    float elvl = (float)(is_f ? vis.flt_env_pct : vis.amp_env_pct) * 0.01f;
    if (est != ui.env_prev_st || is_f != ui.env_prev_is_f) {
        if (est == 3u) ui.env_sus_start_ms = now;
        ui.env_prev_st = est;
        ui.env_prev_is_f = is_f;
    }

    char rbuf[16];
    static const char *const ST_TAG[5] = {"IDLE", "ATK", "DEC", "SUS", "REL"};
    cv_rect(10, 87, 86, 13, is_f ? COL_AMB_DIM : COL_CYAN_DIM);
    cv_text(13, 88, &FONT_XS, is_f ? "FILTER ADSR" : "AMP ADSR", nc);
    if (est > 0u && est < 5u) {
        cv_rect(100, 87, 30, 13, est == 4u ? COL_RED_DIM : theme_dim());
        cv_text(104, 88, &FONT_XS, ST_TAG[est], est == 4u ? COL_RED_TXT : C_WHITE);
    }
    if (is_f) { text_copy(rbuf, "ENV ", sizeof(rbuf)); int_text(pr->f1_env_s, rbuf + 4); text_cat(rbuf, "%"); }
    else { text_copy(rbuf, "REL ", sizeof(rbuf)); fmt_sec_0_127(pr->a_rel, 3000u, rbuf + 4); }
    cv_text(230 - text_w(&FONT_XS, rbuf), 88, &FONT_XS, rbuf, COL_MUTED);

    cv_rect(10, 127, 220, 1, COL_HAIRLINE);
    cv_rect(10, 156, 220, 1, COL_HAIRLINE);
    cv_rect(cA, 102, 1, 54, RGB(20, 27, 41));
    cv_rect(cD, 102, 1, 54, RGB(20, 27, 41));
    cv_rect(cR, 102, 1, 54, RGB(20, 27, 41));

    /* Opposite envelope faint + active envelope bold */
    if (is_f) {
        cv_line(10, 156, axA, 98, COL_CYAN_DIM); cv_line(axA, 98, axD, ayS, COL_CYAN_DIM);
        cv_line(axD, ayS, axR, ayS, COL_CYAN_DIM); cv_line(axR, ayS, 230, 156, COL_CYAN_DIM);
    } else {
        cv_line(10, 156, fxA, 102, COL_AMB_DIM); cv_line(fxA, 102, fxD, fyS, COL_AMB_DIM);
        cv_line(fxD, fyS, fxR, fyS, COL_AMB_DIM); cv_line(fxR, fyS, 230, 156, COL_AMB_DIM);
    }
    draw_thick_line(10, 156, cA, yTop, 1, est == 1u ? C_WHITE : nc);
    draw_thick_line(cA, yTop, cD, yS, 1, est == 2u ? C_WHITE : nc);
    draw_thick_line(cD, yS, cR, yS, 1, est == 3u ? C_WHITE : nc);
    draw_thick_line(cR, yS, 230, 156, 1, est == 4u ? C_WHITE : nc);

    int32_t px[4] = {cA, cD, (cD + cR) / 2, cR};
    int32_t py[4] = {yTop, yS, yS, yS};
    uint8_t hot = (now < ui.last_env_until) ? ui.last_env_seg : 0u;
    int32_t i;
    for (i = 0; i < 4; i++) {
        if (hot == (uint8_t)(i + 1)) {
            stroke_circle(px[i], py[i], 6, 1, C_WHITE);
            fill_circle(px[i], py[i], 3, C_WHITE);
        } else {
            fill_circle(px[i], py[i], 3, nc);
        }
    }

    /* Glowing live playhead dot traversing Attack -> Decay -> Sustain -> Release */
    if (est > 0u && est < 5u) {
        int32_t dot_x = 10, dot_y = 156;
        float span_y = (float)(156 - yTop);
        if (est == 1u) {
            float fr = fm_clampf(elvl, 0.0f, 1.0f);
            dot_x = 10 + (int32_t)(fr * (float)(cA - 10));
            dot_y = 156 - (int32_t)(fr * span_y);
        } else if (est == 2u) {
            float denom = 1.0f - sus_f;
            float fr = (denom > 0.04f) ? fm_clampf((1.0f - elvl) / denom, 0.0f, 1.0f) : 1.0f;
            dot_x = cA + (int32_t)(fr * (float)(cD - cA));
            dot_y = yTop + (int32_t)(fr * (float)(yS - yTop));
        } else if (est == 3u) {
            float fr = fm_clampf((float)(now - ui.env_sus_start_ms) * 0.0009f, 0.0f, 1.0f);
            dot_x = cD + (int32_t)(fr * (float)(cR - cD));
            dot_y = yS;
        } else {
            float base_s = sus_f > 0.15f ? sus_f : 0.35f;
            float fr = 1.0f - fm_clampf(elvl / base_s, 0.0f, 1.0f);
            dot_x = cR + (int32_t)(fr * (float)(230 - cR));
            dot_y = 156 - (int32_t)(fm_clampf(elvl, 0.0f, 1.0f) * span_y);
        }
        dot_y = clamp(dot_y, yTop - 2, 156);
        stroke_circle(dot_x, dot_y, 6, 1, nc);
        stroke_circle(dot_x, dot_y, 4, 1, theme_glow());
        fill_circle(dot_x, dot_y, 2, C_WHITE);
    }
}

static float svf_mag_eval(float r, float q, uint8_t ftype)
{
    float r2 = r * r;
    float k = 1.0f / q;
    float d2 = (1.0f - r2) * (1.0f - r2) + (k * r) * (k * r);
    float d = fm_sqrtf(d2 < 0.0001f ? 0.0001f : d2);
    if (ftype == SF_FLT_HP) return fm_clampf((r2 / d) * 0.66f, 0.0f, 1.32f);
    if (ftype == SF_FLT_BP) return fm_clampf(((r * (0.65f + 0.35f * k)) / d) * 0.70f, 0.0f, 1.32f);
    if (ftype == SF_FLT_NOTCH) return fm_clampf((fm_fabsf(1.0f - r2) / d) * 0.66f, 0.0f, 1.32f);
    return fm_clampf((1.0f / d) * 0.66f, 0.0f, 1.32f);
}

static void eval_dual_filter_pt(float x_norm, float c1_norm, float c2_norm,
                                float q1, float q2, uint8_t f1t, uint8_t f2t,
                                uint8_t rt, float f_bal,
                                float *out1, float *out2, float *out_comb)
{
    float r1 = fm_exp2f((x_norm - c1_norm) * 8.287712f);
    float r2 = fm_exp2f((x_norm - c2_norm) * 8.287712f);
    float m1 = svf_mag_eval(r1, q1, f1t);
    float m2 = svf_mag_eval(r2, q2, f2t);
    float comb;
    if (rt == SF_ROUTE_PAR) {
        comb = fm_clampf((m1 * (1.0f - f_bal * 0.6f) + m2 * (0.4f + f_bal * 0.6f)) * 0.85f, 0.0f, 1.32f);
    } else if (rt == SF_ROUTE_SPL) {
        comb = fm_clampf((m1 * (1.0f - f_bal * 0.45f) + m2 * (0.55f + f_bal * 0.45f)) * 0.68f, 0.0f, 1.32f);
    } else {
        if (f_bal <= 0.14f) comb = m1;
        else if (f_bal >= 0.86f) comb = m2;
        else {
            float ser = fm_clampf((m1 * m2) * 1.48f, 0.0f, 1.32f);
            comb = m1 * (1.0f - f_bal) + ser * f_bal;
        }
    }
    *out1 = m1;
    *out2 = m2;
    *out_comb = comb;
}

static void stroke_arc(int32_t cx, int32_t cy, float r, float a0, float a1, int32_t steps, uint16_t c)
{
    int32_t i, px = cx, py = cy;
    for (i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        float ang = a0 + (a1 - a0) * t;
        int32_t x = cx + (int32_t)(fm_cosf(ang) * r + (fm_cosf(ang) >= 0.0f ? 0.5f : -0.5f));
        int32_t y = cy + (int32_t)(fm_sinf(ang) * r + (fm_sinf(ang) >= 0.0f ? 0.5f : -0.5f));
        if (i > 0) cv_line(px, py, x, y, c);
        px = x;
        py = y;
    }
}

static void stroke_quad(float x0, float y0, float cx, float cy, float x1, float y1, int32_t steps, uint16_t c)
{
    int32_t i, px = (int32_t)x0, py = (int32_t)y0;
    for (i = 0; i <= steps; i++) {
        float t = (float)i / (float)steps;
        float u = 1.0f - t;
        float fx = u * u * x0 + 2.0f * u * t * cx + t * t * x1;
        float fy = u * u * y0 + 2.0f * u * t * cy + t * t * y1;
        int32_t x = (int32_t)(fx + 0.5f);
        int32_t y = (int32_t)(fy + 0.5f);
        if (i > 0) cv_line(px, py, x, y, c);
        px = x;
        py = y;
    }
}

static void draw_center_stage(uint32_t now, float rms)
{
    uint8_t p = ui.page;
    uint8_t sub = ui.sub[p];
    const sf_preset_t *pr = &set.patch;
    int32_t i;

    if (now < ui.save_flash_until) {
        cv_rect(12, 92, 216, 62, COL_GRN_DIM);
        draw_rect_outline(12, 92, 216, 62, 2, COL_GREEN);
        draw_centered(102, &FONT_B, ui.save_banner, COL_GREEN);
        draw_centered(128, &FONT_S, pr->name, COL_LIGHT);
        return;
    }

    if (p == PAGE_ENV) {
        draw_env_curve_view(now);
    } else if (p == PAGE_ARP) {
        if (sub == 2u) {
            static const uint16_t SECT_COLS[6] = {
                COL_GREEN, COL_CYAN, COL_PURPLE, COL_ORANGE, COL_AMBER, RGB(244, 114, 182)
            };
            uint32_t totalBars = set.prog_bars < 4u ? 4u : (set.prog_bars > 16u ? 16u : set.prog_bars);
            uint32_t curBar = (uint32_t)prog_cur_bar % totalBars;
            sf_prog_bar_t bar;
            resolve_prog_bar(set.prog_style, curBar, totalBars, set.root, set.scale, set.prog_voicing, prog_transpose, &bar);
            uint16_t sec_col = SECT_COLS[bar.section % 6u];
            uint16_t sec_dim = blend565(RGB(12, 17, 29), sec_col, 48u);
            char hbuf[28], b2[8];

            /* Header Strip: Section Pill + Mode Pill */
            cv_rect(10, 86, 128, 15, sec_dim);
            draw_rect_outline(10, 86, 128, 15, 1, blend565(COL_HAIRLINE, sec_col, 140u));
            text_copy(hbuf, "BAR ", sizeof(hbuf));
            b2[0] = (char)('0' + ((curBar + 1u) / 10u) % 10u);
            b2[1] = (char)('0' + (curBar + 1u) % 10u);
            b2[2] = '/';
            b2[3] = (char)('0' + (totalBars / 10u) % 10u);
            b2[4] = (char)('0' + totalBars % 10u);
            b2[5] = 0;
            text_cat(hbuf, b2);
            text_cat(hbuf, " ");
            text_cat(hbuf, SECT_NAMES[bar.section % 6u]);
            cv_text(13, 88, &FONT_XS, hbuf, sec_col);

            {
                const char *mtxt = "AUTO OVR";
                uint16_t mcol = COL_GREEN;
                if (!prog_active || set.prog_style == 0u) {
                    mtxt = arp_active ? "ARP: NO PROG" : "HOLD ARP:ON";
                    mcol = arp_active ? COL_AMBER : COL_MUTED;
                } else if (set.prog_mode == 1u && prog_trig_key_cnt > 0u) {
                    mtxt = "LIVE OVR!"; mcol = COL_ORANGE;
                } else if (set.prog_mode == 0u) {
                    mtxt = (prog_trig_key_cnt > 0u) ? "KEY HELD" : "KEY TRIG";
                    mcol = COL_PURPLE;
                } else if (set.prog_mode == 2u) {
                    mtxt = "LEAD TOP"; mcol = COL_CYAN;
                }
                cv_rect(142, 86, 88, 15, blend565(RGB(12, 17, 29), mcol, 44u));
                cv_text(186 - text_w(&FONT_XS, mtxt) / 2, 88, &FONT_XS, mtxt, mcol);
            }

            /* Left Hero Chord Card (x=10..136, y=103..143) */
            cv_rect(10, 103, 126, 40, RGB(12, 17, 29));
            draw_rect_outline(10, 103, 126, 40, 1, bar.is_min ? COL_SLATE_D : blend565(COL_HAIRLINE, sec_col, 140u));
            if (set.prog_style == 0u) {
                cv_text(15, 109, &FONT_S, "SELECT STYLE", COL_LABEL);
                cv_text(15, 127, &FONT_XS, "16 EDM/TRANCE SETS", COL_MUTED);
            } else {
                const felucca_font_t *cf = (bar.is_min || text_w(&FONT_B, bar.chord_name) > 80) ? &FONT_S : &FONT_B;
                uint8_t gated = (sf_gate_shape(&set.patch) > 0u && sf_gate_depth(&set.patch) >= 20u && !bar.is_min) ? 1u : 0u;
                const char *art_s = gated ? "GATED" : ART_NAMES[bar.art % 6u];
                char notes_s[24];
                int32_t ni;
                cv_text(15, bar.is_min ? 109 : 107, cf, bar.chord_name, bar.is_min ? COL_LABEL : COL_TEXT_HI);
                cv_text(132 - text_w(&FONT_XS, bar.roman), 106, &FONT_XS, bar.roman, sec_col);
                cv_text(132 - text_w(&FONT_T, art_s), 119, &FONT_T, art_s, gated ? COL_CYAN : COL_LABEL);
                notes_s[0] = 0;
                for (ni = 0; ni < (int32_t)bar.note_cnt && ni < 4; ni++) {
                    uint8_t mn = bar.notes[ni];
                    int32_t oct_n = ((int32_t)mn / 12) - 1;
                    char oc[4];
                    if (ni > 0) text_cat(notes_s, " ");
                    text_cat(notes_s, NOTE12[mn % 12u]);
                    int_text(oct_n, oc);
                    text_cat(notes_s, oc);
                }
                cv_text(15, 130, &FONT_XS, notes_s[0] ? notes_s : PROG_STYLES[set.prog_style % 17u].tag, COL_CYAN);
            }

            /* Right Rolling 4-Bar Strip (x=140..230, y=103..143) */
            cv_rect(140, 103, 90, 40, RGB(12, 17, 29));
            draw_rect_outline(140, 103, 90, 40, 1, COL_HAIRLINE);
            for (i = 0; i < 4; i++) {
                uint32_t bIdx = (curBar + (uint32_t)i) % totalBars;
                sf_prog_bar_t bRes;
                int32_t ry = 105 + i * 9;
                char idx_s[4];
                resolve_prog_bar(set.prog_style, bIdx, totalBars, set.root, set.scale, set.prog_voicing, prog_transpose, &bRes);
                if (i == 0) cv_rect(141, ry, 88, 9, sec_dim);
                idx_s[0] = (char)('0' + ((bIdx + 1u) / 10u) % 10u);
                idx_s[1] = (char)('0' + (bIdx + 1u) % 10u);
                idx_s[2] = 0;
                cv_text(143, ry + 1, &FONT_T, idx_s, i == 0 ? COL_TEXT_HI : COL_MUTED);
                cv_text(161, ry + 1, &FONT_T,
                        set.prog_style == 0u ? "--" : (bRes.is_min ? "MINIMAL" : bRes.chord_name),
                        i == 0 ? sec_col : (bRes.is_min ? COL_SLATE_D : COL_LABEL));
            }

            /* Bottom 4..16 Pip Bar Progression Map (y=148..158) */
            {
                int32_t pip_gap = 2;
                int32_t pip_w = (220 - ((int32_t)totalBars - 1) * pip_gap) / (int32_t)totalBars;
                int32_t bi;
                if (pip_w < 4) pip_w = 4;
                for (bi = 0; bi < (int32_t)totalBars; bi++) {
                    sf_prog_bar_t bRes;
                    int32_t px = 10 + bi * (pip_w + pip_gap);
                    uint8_t is_cur = ((uint32_t)bi == curBar) ? 1u : 0u;
                    resolve_prog_bar(set.prog_style, (uint32_t)bi, totalBars, set.root, set.scale, set.prog_voicing, prog_transpose, &bRes);
                    cv_rect(px, 148, pip_w, 9, is_cur ? sec_col : (bRes.is_min ? COL_CELL : COL_CYAN_DIM));
                    if (is_cur) {
                        int32_t sub_x = px + (((int32_t)prog_cur_step * (pip_w > 2 ? pip_w - 2 : 0)) / 15);
                        cv_rect(sub_x, 148, 2, 9, C_WHITE);
                    }
                }
            }
        } else {
            static const uint8_t PAT_H[SF_NARP_MODE][8] = {
                {6, 11, 16, 21, 26, 30, 34, 38},
                {38, 32, 26, 21, 16, 12, 8, 5},
                {8, 17, 26, 36, 30, 21, 14, 8},
                {23, 10, 34, 15, 30, 7, 27, 19},
                {12, 18, 14, 20, 26, 21, 28, 34},
                {16, 28, 10, 34, 22, 14, 30, 20},
                {8, 15, 22, 30, 36, 28, 20, 13},
                {8, 16, 24, 33, 38, 29, 20, 12},
                {10, 18, 26, 35, 38, 30, 22, 14}
            };
            uint8_t am = set.arp_mode % SF_NARP_MODE;
            const uint8_t *hs = PAT_H[am];
            uint32_t rot_shift = 0u;
            if (am >= SF_ARP_ROT_S) {
                uint32_t rp = (am == SF_ARP_ROT_S) ? 2400u : (am == SF_ARP_ROT_M) ? 750u : 220u;
                rot_shift = (now / rp) & 7u;
            }
            uint32_t bpm_v = set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm);
            uint32_t ms_16 = 15000u / bpm_v;
            if (ms_16 < 1u) ms_16 = 1u;
            uint32_t beat = seq_playing ? ((uint32_t)seq_step & 7u) : ((now / ms_16) & 7u);
            int32_t gw = 10 + ((int32_t)(set.arp_gate - 20u) * 8) / 75;
            char info[32], nb[6];
            cv_rect(10, 88, 66, 18, COL_GRN_DIM);
            cv_text(14, 91, &FONT_XS, set.arp_latch ? "LATCH" : (arp_active ? "ARP ON" : "ARP OFF"),
                    set.arp_latch ? COL_AMBER : (arp_active ? COL_GREEN : COL_MUTED));
            text_copy(info, ARP_MODE_NAMES[am], sizeof(info));
            text_cat(info, "|");
            text_cat(info, ARP_RATE_NAMES[set.arp_rate % SF_NARP_RATE]);
            text_cat(info, "|D");
            int_text(set.arp_density, nb);
            text_cat(info, nb);
            cv_text(82, 91, &FONT_XS, info, COL_LIGHT);
            for (i = 0; i < 8; i++) {
                int32_t bx = 14 + i * 27;
                uint8_t is_downbeat = ((i & 3) == 0) ? 1u : 0u;
                uint8_t dropped = (!is_downbeat && ((uint32_t)((i * 37 + 19) % 100) >= (uint32_t)set.arp_density)) ? 1u : 0u;
                int32_t acc_boost = is_downbeat ? ((int32_t)set.arp_accent * 7) / 100 : -(((int32_t)set.arp_accent * 4) / 100);
                int32_t bh = hs[((uint32_t)i + rot_shift) & 7u] + (int32_t)set.arp_octs * 2 + acc_boost;
                if (bh < 5) bh = 5;
                if (bh > 46) bh = 46;
                uint8_t is_b = (arp_active && (uint32_t)i == beat) ? 1u : 0u;
                uint16_t col = dropped ? COL_CELL : (is_b ? COL_AMBER : (arp_active ? (is_downbeat && set.arp_accent > 10u ? COL_GREEN : COL_CYAN) : COL_BAR_BG));
                cv_rect(bx, 154 - bh, gw, bh, col);
            }
        }
    } else if (p == PAGE_LFO) {
        float t = (float)now * 0.001f;
        uint8_t sh = (sub == 1u) ? sf_lfo2_shape(pr) : (sub == 2u ? 0u : sf_lfo1_shape(pr));
        uint8_t dp = (sub == 1u) ? sf_lfo2_depth(pr) : (sub == 2u ? sf_swarm_depth(pr) : sf_lfo1_depth(pr));
        uint8_t rt = (sub == 1u) ? pr->lfo2_rate : (sub == 2u ? sf_swarm_rate(pr) : pr->lfo1_rate);
        float amp = 24.0f * (0.20f + 0.80f * ((float)dp * 0.01f));
        float freq = 1.0f + ((float)rt * 0.03f);
        uint16_t col = (sub == 1u) ? COL_PURPLE : (sub == 2u ? COL_CYAN : COL_GREEN);
        int32_t prev_y = 124;
        cv_rect(10, 124, 220, 1, COL_HAIRLINE);
        for (i = 10; i < 230; i += 2) {
            float nx = (float)(i - 10) * (1.0f / 220.0f);
            float cyc = nx * 2.0f * freq + t * (0.5f + freq * 0.35f);
            float cyc01 = cyc - fm_floorf(cyc);
            float wv;
            if (sh == 3u) wv = cyc01 < 0.5f ? 1.0f : -1.0f;
            else if (sh == 2u) wv = 2.0f * cyc01 - 1.0f;
            else if (sh == 1u) wv = cyc01 < 0.25f ? cyc01 * 4.0f : (cyc01 < 0.75f ? 2.0f - cyc01 * 4.0f : cyc01 * 4.0f - 4.0f);
            else wv = fm_sin_turns(cyc);
            int32_t y = 124 - (int32_t)(wv * amp);
            if (i > 10) cv_line(i - 2, prev_y, i, y, col);
            prev_y = y;
        }
    } else if (p == PAGE_FX && sub == 2u) {
        uint8_t gs = sf_gate_shape(pr) % 12u;
        uint8_t is_gate_on = (gs > 0u) ? 1u : 0u;
        uint8_t gd_pct = sf_gate_depth(pr);
        uint8_t gs_pct = sf_gate_smooth(pr);
        uint8_t gr = sf_gate_rate(pr) & 3u;
        uint8_t play_step = vis.gate_step & 15u;
        float gd = (float)gd_pct * 0.01f;
        char glbl[24], grinfo[24], nb[8];
        uint16_t gate_mag = RGB(232, 121, 249);
        cv_rect(10, 86, 134, 16, is_gate_on ? blend565(RGB(12, 17, 29), gate_mag, 42u) : COL_CELL);
        text_copy(glbl, "GATE: ", sizeof(glbl));
        text_cat(glbl, GATE_SHAPE_SHORT[gs]);
        cv_text(14, 89, &FONT_XS, glbl, is_gate_on ? RGB(245, 208, 254) : COL_LABEL);
        text_copy(grinfo, GATE_RATE_NAMES[gr], sizeof(grinfo));
        text_cat(grinfo, " D");
        int_text(gd_pct, nb); text_cat(grinfo, nb);
        text_cat(grinfo, " S");
        int_text(gs_pct, nb); text_cat(grinfo, nb);
        cv_text(230 - text_w(&FONT_XS, grinfo), 89, &FONT_XS, grinfo, is_gate_on ? gate_mag : COL_MUTED);

        for (i = 0; i < 16; i++) {
            float step_v = (float)GATE_SHAPE_BARS[gs][i] * 0.01f;
            float eff = is_gate_on ? (1.0f - gd * (1.0f - step_v)) : 1.0f;
            int32_t bh = clamp((int32_t)(eff * 48.0f + 0.5f), 4, 48);
            int32_t bx = 10 + (i * 220) / 16;
            int32_t by = 156 - bh;
            uint8_t is_cur = (is_gate_on && (uint8_t)i == play_step) ? 1u : 0u;
            uint16_t bcol;
            if (is_cur) bcol = C_WHITE;
            else if (!is_gate_on) bcol = COL_SLATE_D;
            else if (GATE_SHAPE_BARS[gs][i] >= 70u) bcol = ((i & 3) == 0) ? gate_mag : COL_CYAN;
            else if (GATE_SHAPE_BARS[gs][i] >= 20u) bcol = COL_PURPLE;
            else bcol = COL_BAR_BG;
            cv_rect(bx, 108, 11, 48, RGB(17, 24, 38));
            cv_rect(bx, by, 11, bh, bcol);
            if (is_cur) cv_rect(bx, 158, 11, 2, COL_AMBER);
        }
    } else if (p == PAGE_FX) {
        /* 4 Horizontal Animated FX Icon Boxes for Shimmer / Cloud / Delay / Reverb / Space */
        static const char *const LBL_1[4] = {"SHM", "CLD", "DLY", "REV"};
        static const char *const LBL_2[4] = {"DMX", "DFB", "SPC", "SAT"};
        static const char *const SPACE_SHORT[SF_NSPACE] = {"PLT", "HAL", "CSM", "ARN", "FRZ"};
        static const char *const SAT_SHORT[4] = {"SFT", "TUB", "HRD", "OFF"};
        float t = (float)now * 0.001f;
        uint8_t sat = sf_sat_mode(pr) & 3u;
        uint8_t sp = sf_fx_space(pr) % SF_NSPACE;
        uint8_t dly_tm = sf_fx_del_time(pr);
        uint8_t dly_mx = sf_fx_del_mix(pr);
        float del_sec = (dly_tm >= 101u && dly_tm <= 106u)
            ? fm_clampf((60.0f / fm_clampf((float)set.bpm, 1.0f, 380.0f)) *
                (dly_tm == 101u ? 0.25f : dly_tm == 102u ? 0.333f :
                 dly_tm == 103u ? 0.5f : dly_tm == 104u ? 0.75f :
                 dly_tm == 105u ? 1.0f : 1.5f), 0.12f, 0.75f)
            : fm_clampf((float)dly_tm * 0.01f, 0.12f, 0.85f);

        for (i = 0; i < 4; i++) {
            int32_t bx = 11 + i * 56;
            int32_t by = 88;
            int32_t bw = 50;
            int32_t cx = bx + 25;
            int32_t cy = by + 20;
            uint16_t col = (i == 0) ? COL_CYAN : (i == 1) ? (sub ? COL_AMBER : COL_GREEN)
                         : (i == 2) ? (sub ? COL_GREEN : COL_AMBER) : COL_ORANGE;
            float norm = 0.0f;
            const char *lbl = sub ? LBL_2[i] : LBL_1[i];
            const char *sub_txt = 0;

            if (sub == 0u) {
                if (i == 0) norm = (float)sf_fx_shimmer(pr) * 0.01f;
                else if (i == 1) norm = (float)sf_fx_cloud(pr) * 0.01f;
                else if (i == 2) norm = (dly_tm > 100u) ? 0.85f : fm_clampf((float)dly_tm * 0.008f, 0.0f, 0.8f);
                else norm = (float)sf_fx_reverb(pr) * 0.01f;
            } else {
                if (i == 0) norm = (float)dly_mx * 0.01f;
                else if (i == 1) norm = (float)sf_fx_del_fb(pr) * (1.0f / 95.0f);
                else if (i == 2) {
                    norm = 0.2f + ((float)sp * 0.2f);
                    sub_txt = SPACE_SHORT[sp];
                } else {
                    norm = (sat == SF_SAT_OFF) ? 0.0f : (sat == SF_SAT_SOFT) ? 0.35f : (sat == SF_SAT_TUBE) ? 0.70f : 1.0f;
                    sub_txt = SAT_SHORT[sat];
                }
            }

            uint8_t active = (norm > 0.02f) ? 1u : 0u;
            uint16_t ink = active ? col : COL_DIM;
            uint16_t dim_ink = active ? blend565(COL_CELL, col, 90u) : COL_SLATE_D;

            cv_rect(bx, by, bw, 66, RGB(12, 17, 29));
            draw_rect_outline(bx, by, bw, 66, 1, active ? blend565(COL_HAIRLINE, col, 75u) : COL_HAIRLINE);

            if (sub == 0u) {
                if (i == 0) {
                    /* SHM: +12st Harmonic crystal rays + rising octave diamond */
                    int32_t ly = active ? (int32_t)((float)(((int32_t)(t * 4.5f)) % 6) * (0.4f + norm * 0.6f)) : 0;
                    cv_line(cx - 10, cy + 5, cx + 10, cy + 5, dim_ink);
                    cv_line(cx, cy + 7, cx, cy - 9, dim_ink);
                    cv_line(cx, cy - 2 - ly, cx + 4, cy + 2 - ly, ink);
                    cv_line(cx + 4, cy + 2 - ly, cx, cy + 6 - ly, ink);
                    cv_line(cx, cy + 6 - ly, cx - 4, cy + 2 - ly, ink);
                    cv_line(cx - 4, cy + 2 - ly, cx, cy - 2 - ly, ink);
                    if (active) {
                        cv_pset(cx - 7, cy - 4 - ((ly + 2) % 6), C_WHITE);
                        cv_pset(cx + 6, cy - 2 - ((ly + 4) % 6), C_WHITE);
                    }
                } else if (i == 1) {
                    /* CLD: Diffuse stereo cloud cluster + grain motes */
                    int32_t drift = active ? (int32_t)(fm_sinf(t * 1.25f) * (1.2f + norm * 2.2f)) : 0;
                    stroke_circle(cx - 5 + (drift / 2), cy + 1, 5, 1, dim_ink);
                    stroke_circle(cx + 5 - (drift / 2), cy + 1, 5, 1, dim_ink);
                    stroke_arc(cx, cy - 3, 6.5f, FM_PI * 0.9f, FM_PI * 2.1f, 8, ink);
                    if (active) {
                        cv_pset(cx - 8 + drift, cy - 7, C_WHITE);
                        cv_pset(cx + 7 - drift, cy - 5, C_WHITE);
                        cv_rect(cx - 1, cy + 6, 2, 1, ink);
                    }
                } else if (i == 2) {
                    /* DLY: Staggered comet echo trail diamonds */
                    float ping = (dly_mx > 2u || norm > 0.05f) ? (0.5f + 0.5f * fm_cosf((t / del_sec) * FM_PI)) : 0.0f;
                    int32_t k;
                    for (k = 0; k < 3; k++) {
                        int32_t ox = (k - 1) * 8;
                        int32_t dr = (k == 0) ? 5 : (k == 1) ? 4 : 3;
                        uint16_t dc = (k == 0) ? ink : (k == 1) ? (ping > 0.65f ? C_WHITE : ink) : (ping > 0.45f ? ink : dim_ink);
                        cv_line(cx + ox, cy - 1 - dr, cx + ox + dr, cy - 1, dc);
                        cv_line(cx + ox + dr, cy - 1, cx + ox, cy - 1 + dr, dc);
                        cv_line(cx + ox, cy - 1 + dr, cx + ox - dr, cy - 1, dc);
                        cv_line(cx + ox - dr, cy - 1, cx + ox, cy - 1 - dr, dc);
                    }
                } else {
                    /* REV: Magic aura orb + calm rising ember wisps */
                    int32_t b = active ? (int32_t)(0.5f + 0.5f * fm_sinf(t * 1.1f)) : 0;
                    stroke_circle(cx, cy, 9 + b, 1, dim_ink);
                    stroke_circle(cx, cy, 5, 1, ink);
                    if (active) {
                        int32_t rise = ((int32_t)(t * 5.0f)) & 7;
                        cv_pset(cx - 5, cy - 3 - (rise * 3) / 5, COL_AMBER);
                        cv_pset(cx + 4, cy - 1 - (((rise + 4) & 7) * 3) / 5, COL_CYAN);
                        cv_rect(cx - 1, cy - 1, 2, 2, C_WHITE);
                    }
                }
            } else {
                if (i == 0) {
                    /* DMX: Twin energy beam splitter */
                    int32_t wet_len = 4 + (int32_t)(norm * 16.0f);
                    int32_t px = (active && wet_len > 3) ? (((int32_t)(t * 16.0f)) % wet_len) : 0;
                    cv_line(cx - 11, cy - 5, cx + 5, cy - 5, COL_SLATE_D);
                    cv_rect(cx - 11, cy + 1, 22, 3, dim_ink);
                    cv_rect(cx - 11, cy + 1, wet_len, 3, ink);
                    if (active) cv_rect(cx - 11 + px, cy, 2, 4, C_WHITE);
                } else if (i == 1) {
                    /* DFB: Spiral portal vortex arcs with orbiting spark motes */
                    int32_t pips = active ? (1 + (int32_t)(norm * 2.0f)) : 0;
                    int32_t k;
                    stroke_arc(cx, cy - 1, 9.0f, 0.3f, FM_PI + 0.1f, 10, dim_ink);
                    stroke_arc(cx, cy - 1, 9.0f, FM_PI + 0.3f, FM_TWO_PI + 0.1f, 10, ink);
                    stroke_arc(cx, cy - 1, 4.5f, 0.8f, FM_PI * 1.9f, 8, ink);
                    for (k = 0; k < pips; k++) {
                        float ang = t * 1.7f - (float)k * 1.2f;
                        int32_t px = cx + (int32_t)(fm_cosf(ang) * 9.0f);
                        int32_t py = (cy - 1) + (int32_t)(fm_sinf(ang) * 9.0f);
                        fill_circle(px, py, k == 0 ? 2 : 1, k == 0 ? C_WHITE : ink);
                    }
                } else if (i == 2) {
                    /* SPC: 5 Space Era emblems */
                    if (sp == SF_SPACE_PLATE) {
                        int32_t r = (int32_t)(1.5f * fm_sinf(t * 2.2f));
                        draw_rect_outline(cx - 10, cy - 6, 20, 11, 1, dim_ink);
                        cv_line(cx - 7, cy - 1 + r, cx + 7, cy - 1 - r, ink);
                    } else if (sp == SF_SPACE_HALL) {
                        stroke_arc(cx, cy, 10.0f, FM_PI, FM_TWO_PI, 10, dim_ink);
                        cv_line(cx - 10, cy, cx - 10, cy + 7, dim_ink);
                        cv_line(cx + 10, cy, cx + 10, cy + 7, dim_ink);
                        stroke_arc(cx, cy + 1, 5.0f, FM_PI, FM_TWO_PI, 8, ink);
                    } else if (sp == SF_SPACE_COSMOS) {
                        float rot = t * 1.1f;
                        stroke_arc(cx, cy, 9.5f, 0.0f, FM_TWO_PI, 10, dim_ink);
                        stroke_circle(cx, cy, 4, 1, ink);
                        cv_rect(cx + (int32_t)(fm_cosf(rot) * 10.0f) - 1, cy + (int32_t)(fm_sinf(rot) * 4.0f) - 1, 2, 2, C_WHITE);
                    } else if (sp == SF_SPACE_ARENA) {
                        stroke_arc(cx - 6, cy, 10.0f, -0.8f, 0.8f, 8, dim_ink);
                        stroke_arc(cx - 6, cy, 6.0f, -0.8f, 0.8f, 8, ink);
                        fill_circle(cx - 6, cy, 2, C_WHITE);
                    } else {
                        cv_line(cx - 9, cy, cx + 9, cy, ink);
                        cv_line(cx, cy - 9, cx, cy + 9, ink);
                        cv_line(cx - 6, cy - 6, cx + 6, cy + 6, ink);
                        cv_line(cx - 6, cy + 6, cx + 6, cy - 6, ink);
                        cv_rect(cx - 1, cy - 1, 3, 3, C_WHITE);
                    }
                } else {
                    /* SAT: Stylized flame / ember core (OFF dot, SOFT flame, TUBE core, HARD flare) */
                    float sway = (sat != SF_SAT_OFF && active) ? fm_sinf(t * 2.6f) * 0.9f : 0.0f;
                    if (sat == SF_SAT_OFF) {
                        stroke_circle(cx, cy, 5, 1, COL_SLATE_D);
                        cv_rect(cx - 1, cy - 1, 2, 2, COL_DIM);
                    } else {
                        float h = (sat == SF_SAT_SOFT) ? 11.0f : (sat == SF_SAT_TUBE) ? 14.0f : 16.0f;
                        stroke_quad((float)cx, (float)(cy + 8), (float)(cx - 8), (float)(cy + 4), (float)cx + sway, (float)(cy + 8) - h, 8, ink);
                        stroke_quad((float)cx, (float)(cy + 8), (float)(cx + 8), (float)(cy + 4), (float)cx + sway, (float)(cy + 8) - h, 8, ink);
                        if (sat == SF_SAT_TUBE || sat == SF_SAT_HARD) {
                            fill_circle(cx + (int32_t)(sway * 0.5f), cy + 3, 2, C_WHITE);
                        }
                        if (sat == SF_SAT_HARD) {
                            cv_pset(cx - 6, cy - 2, COL_AMBER);
                            cv_pset(cx + 6, cy - 4, C_WHITE);
                        }
                    }
                }
            }

            {
                const char *txt = sub_txt ? sub_txt : lbl;
                int32_t tw = text_w(&FONT_T, txt);
                cv_text(cx - tw / 2, by + 40, &FONT_T, txt, active ? COL_TEXT_HI : COL_MUTED);
            }
            cv_rect(bx + 6, by + 56, bw - 12, 4, COL_CELL);
            {
                int32_t fw = (int32_t)((float)(bw - 12) * fm_clampf(norm, 0.0f, 1.0f) + 0.5f);
                if (fw > 0) cv_rect(bx + 6, by + 56, fw, 4, ink);
            }
        }
    } else if (p == PAGE_SEL) {
        char p1[16], p2[16];
        uint8_t f1t = sf_f1_type(pr), f2t = sf_f2_type(pr), rt = sf_f_route(pr);
        uint8_t mc1 = vis.mod_cut1;
        uint8_t mc2 = vis.mod_cut2;
        float c1_n = (float)mc1 * (1.0f / 127.0f);
        float c2_n = (float)mc2 * (1.0f / 127.0f);
        float q1_v = 0.65f + ((float)vis.mod_res1_pct * 0.01f) * 4.2f;
        float q2_v = 0.65f + ((float)pr->f2_res * (1.0f / 127.0f)) * 4.2f;
        float fb = (float)sf_f_bal(pr) * 0.01f;
        int32_t cx1 = 12 + ((int32_t)mc1 * 216) / 127;
        int32_t cx2 = 12 + ((int32_t)mc2 * 216) / 127;
        text_copy(p1, "F1:", sizeof(p1)); text_cat(p1, FLT_SHORT[f1t]);
        text_copy(p2, "F2:", sizeof(p2)); text_cat(p2, FLT_SHORT[f2t]);
        cv_rect(10, 87, 56, 15, theme_dim());
        cv_text(13, 88, &FONT_XS, p1, theme_accent());
        cv_text(69, 88, &FONT_XS, rt == SF_ROUTE_PAR ? "||" : (rt == SF_ROUTE_SPL ? "//" : "->"), COL_AMBER);
        cv_rect(83, 87, 56, 15, COL_AMB_DIM);
        cv_text(86, 88, &FONT_XS, p2, COL_AMBER);
        cv_text(228 - text_w(&FONT_XS, ROUTE_NAMES[rt]), 88, &FONT_XS, ROUTE_NAMES[rt], COL_LIGHT);

        cv_rect(12, 105, 216, 51, RGB(10, 15, 26));
        cv_rect(66, 106, 1, 49, RGB(19, 27, 42));
        cv_rect(120, 106, 1, 49, RGB(19, 27, 42));
        cv_rect(174, 106, 1, 49, RGB(19, 27, 42));
        cv_rect(12, 129, 216, 1, COL_HAIRLINE);
        cv_rect(12, 156, 216, 1, COL_SLATE_D);

        /* Live Dual-Filter Magnitude Response (F1 + F2 + Serial/Parallel/Split blend) */
        {
            int32_t prev1 = 155, prev2 = 155, prevc = 155;
            int32_t node1_y = 129, node2_y = 129;
            uint16_t fill_c = blend565(RGB(10, 15, 26), theme_accent(), 42u);
            for (i = 0; i <= 54; i++) {
                float xn = (float)i * (1.0f / 54.0f);
                float m1, m2, mc;
                int32_t x = 12 + i * 4;
                eval_dual_filter_pt(xn, c1_n, c2_n, q1_v, q2_v, f1t, f2t, rt, fb, &m1, &m2, &mc);
                int32_t y1 = clamp(155 - (int32_t)(m1 * 38.0f), 106, 155);
                int32_t y2 = clamp(155 - (int32_t)(m2 * 38.0f), 106, 155);
                int32_t yc = clamp(155 - (int32_t)(mc * 38.0f), 106, 155);
                if (155 - yc > 0) cv_rect(x, yc, 4, 155 - yc, fill_c);
                if (i > 0) {
                    cv_line(x - 4, prev2, x, y2, COL_AMB_DIM);
                    cv_line(x - 4, prev1, x, y1, theme_dim());
                    cv_line(x - 4, prevc, x, yc, yc < 122 ? COL_AMBER : theme_accent());
                    if (yc < 130) cv_line(x - 4, prevc + 1, x, yc + 1, theme_glow());
                }
                if ((x - cx1) >= -2 && (x - cx1) <= 2) node1_y = yc;
                if ((x - cx2) >= -2 && (x - cx2) <= 2) node2_y = yc;
                prev1 = y1; prev2 = y2; prevc = yc;
            }
            cv_rect(cx1, 106, 1, 50, theme_dim());
            cv_rect(cx2, 106, 1, 50, COL_AMB_DIM);
            fill_circle(cx2, node2_y, 2, COL_AMBER);
            fill_circle(cx1, node1_y, 3, C_WHITE);
        }
    } else if (p == PAGE_EDIT) {
        if (sub == 2u) {
            char line[32], nb[8];
            cv_rect(12, 92, 96, 24, RGB(34, 22, 12));
            cv_text(18, 97, &FONT_XS, sf_osc_sync(pr) ? "SYNC: ON" : "SYNC: OFF", sf_osc_sync(pr) ? COL_GREEN : COL_MUTED);
            text_copy(line, "FM MOD: ", sizeof(line)); int_text(sf_fm_amt(pr), nb); text_cat(line, nb); text_cat(line, "%");
            cv_text(120, 97, &FONT_XS, line, COL_AMBER);
            text_copy(line, "UNI PAN: ", sizeof(line)); int_text(sf_uni_pan(pr), nb); text_cat(line, nb);
            text_cat(line, "% | DRV: "); int_text(sf_fx_drive(pr), nb); text_cat(line, nb); text_cat(line, "%");
            cv_text(14, 134, &FONT_XS, line, COL_LIGHT);
        } else if (sub == 1u) {
            /* Sub + Noise + Ring Mod Interactive Waveform */
            uint8_t sw = sf_sub_wave(pr) % 3u;
            uint8_t rvol = sf_ring_vol(pr);
            float sub_a = (float)sf_sub_vol(pr) * 0.01f;
            float noi_a = (float)sf_noise_vol(pr) * 0.01f;
            float rng_a = (float)rvol * 0.01f;
            int32_t py = 128;
            char hdr[28], nb[8];
            text_copy(hdr, "SUB:", sizeof(hdr)); text_cat(hdr, SUB_NAMES[sw]);
            text_cat(hdr, " | RNG:"); int_text(rvol, nb); text_cat(hdr, nb); text_cat(hdr, "%");
            cv_text(12, 88, &FONT_XS, hdr, theme_accent());
            cv_rect(12, 128, 216, 1, COL_HAIRLINE);
            for (i = 0; i <= 72; i++) {
                float ph = ((float)i / 72.0f) * 2.0f;
                float cyc = ph - fm_floorf(ph);
                float w;
                if (sw == 0u) w = cyc < 0.5f ? 1.0f : -1.0f;
                else if (sw == 1u) w = fm_sin_turns(ph);
                else w = 2.0f * cyc - 1.0f;
                w *= sub_a;
                if (rng_a > 0.01f) w = w * (1.0f - 0.5f * rng_a) + fm_sin_turns(ph * 2.5f) * fm_sin_turns(ph * 1.0f) * rng_a;
                if (noi_a > 0.02f) {
                    float nz = ((float)(((i * 73 + (int32_t)(now / 40u)) & 31) - 16) / 16.0f);
                    w += nz * noi_a * 0.55f;
                }
                w = fm_clampf(w, -1.0f, 1.0f);
                int32_t x = 12 + i * 3;
                int32_t y = 128 - (int32_t)(w * 23.0f);
                if (i > 0) cv_line(x - 3, py, x, y, noi_a > 0.45f ? COL_AMBER : theme_accent());
                py = y;
            }
        } else {
            /* OSC & UNISON: Live Oscillator Waveform + Symmetric Unison Detune Spread */
            uint8_t om = sf_osc_mode(pr);
            uint8_t uni = (uint8_t)clamp((int32_t)sf_unison(pr), 1, 5);
            float bal = (float)sf_osc_bal(pr) * 0.01f;
            float pw_f = fm_clampf((float)pr->pw * (1.0f / 127.0f), 0.08f, 0.92f);
            float spr = (float)sf_spread(pr) * 0.01f;
            float det_ratio = 1.0f + ((float)pr->osc2_semi * 0.0416667f);
            float tph = (float)now * 0.0012f;
            int32_t py = 128;
            char oinfo[24], nb[8];
            text_copy(oinfo, OSC_NAMES[om % SF_NOSC], sizeof(oinfo));
            text_cat(oinfo, " ");
            if (pr->osc2_semi >= 0) text_cat(oinfo, "+");
            int_text(pr->osc2_semi, nb); text_cat(oinfo, nb); text_cat(oinfo, "st");
            cv_text(12, 88, &FONT_XS, oinfo, theme_accent());
            cv_rect(12, 128, 136, 1, COL_HAIRLINE);
            for (i = 0; i <= 45; i++) {
                float u = ((float)i / 45.0f) * 2.0f + tph * 0.25f;
                float u1 = u - fm_floorf(u);
                float u2s = u * fm_maxf(0.25f, det_ratio);
                float u2 = u2s - fm_floorf(u2s);
                float w1, w2 = 2.0f * u2 - 1.0f;
                if (om == SF_OSC_PULSE) w1 = (u1 < pw_f) ? 1.0f : -1.0f;
                else if (om == SF_OSC_TRI) w1 = u1 < 0.25f ? u1 * 4.0f : (u1 < 0.75f ? 2.0f - u1 * 4.0f : u1 * 4.0f - 4.0f);
                else if (om == SF_OSC_WT) w1 = fm_sin_turns(u) * (1.0f - pw_f * 0.45f) + fm_sin_turns(u * (2.0f + pw_f * 3.0f)) * pw_f * 0.65f;
                else if (om == SF_OSC_HYPERSAW) w1 = ((2.0f * u1 - 1.0f) * 0.65f) + (2.0f * ((u * (1.0f + spr * 0.08f)) - fm_floorf(u * (1.0f + spr * 0.08f))) - 1.0f) * 0.35f;
                else w1 = 2.0f * u1 - 1.0f;
                float mixw = fm_clampf(w1 * (1.0f - bal) + w2 * bal, -1.0f, 1.0f);
                int32_t x = 12 + i * 3;
                int32_t y = 128 - (int32_t)(mixw * 23.0f);
                if (i > 0) cv_line(x - 3, py, x, y, theme_accent());
                py = y;
            }
            /* Right side: Unison voices fanned symmetrically by detune spread */
            {
                char ustr[12];
                ustr[0] = 'U'; ustr[1] = 'N'; ustr[2] = 'I'; ustr[3] = ' '; ustr[4] = (char)('0' + uni); ustr[5] = 'V'; ustr[6] = 0;
                cv_text(162, 88, &FONT_XS, ustr, COL_LABEL);
                cv_rect(158, 104, 72, 48, COL_CELL);
                for (i = 0; i < (int32_t)uni; i++) {
                    float off = uni > 1u ? (((float)i / (float)(uni - 1u)) - 0.5f) * 2.0f : 0.0f;
                    int32_t vx = 194 + (int32_t)(off * (12.0f + spr * 18.0f));
                    int32_t vh = 38 - (int32_t)(fm_fabsf(off) * 14.0f);
                    cv_rect(vx - 3, 148 - vh, 6, vh, (i == (int32_t)(uni / 2u)) ? theme_accent() : COL_AMBER);
                }
            }
        }
    } else if (p == PAGE_SEQ) {
        uint32_t dlen = eff_drum_loop_len(set.seq_length);
        uint32_t play_dstep = (uint32_t)seq_step % dlen;
        uint8_t abar = (seq_playing && !rec_armed && !set.drum_bar_lock) ? (uint8_t)(play_dstep / 16u) : (ui.sel_step / 16u);
        uint8_t bars = (uint8_t)((dlen + 15u) / 16u);
        char bpill[10], snum[8];
        if (abar >= bars) abar = 0u;
        for (i = 0; i < 8; i++) {
            int32_t tx = 8 + i * 23;
            uint8_t mut = (set.drum_mute >> (uint32_t)i) & 1u;
            uint8_t sel = (i == (int32_t)ui.sel_drum) ? 1u : 0u;
            cv_rect(tx, 86, 21, 15, mut ? (sel ? COL_RED : COL_RED_DIM) : (sel ? COL_CYAN : COL_CELL));
            cv_text(tx + 3, 88, &FONT_XS, DRUM_NAMES[i], mut ? (sel ? C_WHITE : COL_RED_TXT) : (sel ? COL_BG : COL_LIGHT));
        }
        cv_rect(194, 86, 38, 10, COL_BAR_BG);
        bpill[0] = 'B'; bpill[1] = (char)('1' + abar); bpill[2] = '/'; bpill[3] = (char)('0' + bars); bpill[4] = 0;
        cv_text(201, 85, &FONT_T, bpill, COL_AMBER);
        for (i = 0; i < 4; i++) {
            uint8_t active_b = (i == (int32_t)abar) ? 1u : 0u;
            uint8_t en_b = (i < (int32_t)bars) ? 1u : 0u;
            uint16_t bc = active_b ? COL_GREEN : (en_b ? COL_CYAN_DIM : COL_CELL);
            cv_rect(194 + i * 10, 97, 8, 4, bc);
        }
        for (i = 0; i < 16; i++) {
            uint32_t abs_s = (uint32_t)abar * 16u + (uint32_t)i;
            uint8_t inl = abs_s < dlen ? 1u : 0u;
            uint8_t hit = inl ? set.seq_pat[ui.sel_drum][abs_s] : 0u;
            uint8_t is_ph = (seq_playing && play_dstep == abs_s) ? 1u : 0u;
            uint8_t is_cur = (ui.sel_step == abs_s) ? 1u : 0u;
            int32_t sx = 14 + (i & 7) * 27, sy = 106 + (i >> 3) * 27;
            uint16_t bg = !inl ? RGB(11, 15, 24) : (is_ph ? COL_GREEN : (hit > 1u ? COL_AMBER : (hit ? COL_CYAN : COL_CELL)));
            cv_rect(sx, sy, 24, 22, bg);
            if (is_cur) draw_rect_outline(sx - 1, sy - 1, 26, 24, 1, rec_armed ? COL_RED : C_WHITE);
            int_text((int32_t)abs_s + 1, snum);
            cv_text(sx + (24 - text_w(&FONT_XS, snum)) / 2, sy + 5, &FONT_XS, snum,
                    !inl ? COL_BAR_BG : ((is_ph || hit) ? COL_BG : COL_MUTED));
        }
    } else if (p == PAGE_GLO) {
        char l1[36], nb[8];
        if (sub == 3u) {
            int hp = plat_headphones();
            text_copy(l1, "SYNTH CH: ", sizeof(l1));
            if (set.midi_synth_ch == 0u) text_cat(l1, "OMNI");
            else { int_text(set.midi_synth_ch, nb); text_cat(l1, nb); }
            text_cat(l1, " | DRM: ");
            if (set.midi_drum_ch == 0u) text_cat(l1, "OFF");
            else { int_text(set.midi_drum_ch, nb); text_cat(l1, nb); }
            cv_text(12, 92, &FONT_XS, l1, COL_CYAN);
            cv_text(12, 112, &FONT_S, BT_MODE_DESC[set.bt_mode % 4u], set.ble_off ? COL_RED_TXT : COL_GREEN);
            text_copy(l1, hp == 1 ? "HP " : (hp == 0 ? "SPK " : "OUT "), sizeof(l1));
            text_cat(l1, OUT_MODE_NAMES[set.audio_out_mode % 3u]);
            text_cat(l1, " | USB:44K AUD+MID");
            cv_text(12, 136, &FONT_XS, l1, COL_AMBER);
        } else if (sub == 2u) {
            char sc[8]; slot3_text(target_bankx_slot, sc);
            cv_rect(10, 90, 220, 66, RGB(28, 24, 12));
            draw_rect_outline(10, 90, 220, 66, 1, COL_AMBER);
            text_copy(l1, RAND_NAMES[set.rand_style % SF_NRAND_STYLE], sizeof(l1));
            text_cat(l1, " | CHAOS "); int_text(set.rand_chaos, nb); text_cat(l1, nb); text_cat(l1, "%");
            cv_text(18, 96, &FONT_XS, l1, COL_AMBER);
            cv_text(18, 114, &FONT_XS, rand_count ? pr->name : "SAFE ANTI-SCREECH ENGINE", COL_GREEN);
            text_copy(l1, "K2:GEN | K4:", sizeof(l1)); text_cat(l1, sc);
            cv_text(18, 134, &FONT_XS, l1, COL_LABEL);
        } else if (sub == 1u) {
            static const uint16_t SWATCH[6] = {
                RGB(226, 232, 240), COL_CYAN, COL_GREEN, COL_AMBER, RGB(251, 113, 133), RGB(192, 132, 252)
            };
            cv_text(12, 85, &FONT_XS, "THEMATIC UI + STARFISH:", COL_LIGHT);
            for (i = 0; i < 8; i++) {
                int32_t col = i & 3;
                int32_t row = i >> 2;
                int32_t bx = 12 + col * 55;
                int32_t by = 96 + row * 24;
                uint8_t sel = (i == (int32_t)(set.palette % 8u)) ? 1u : 0u;
                uint16_t sw_c;
                if (i < 6) sw_c = SWATCH[i];
                else if (i == 6) sw_c = hsv_to_rgb565((float)((now * 45u / 1000u) % 360u), 0.86f, 0.96f);
                else {
                    float rs = 0.80f;
                    float rh = theme_hue_for(7u, set.theme_seed, now, &rs);
                    sw_c = hsv_to_rgb565(rh, rs, 0.96f);
                }
                cv_rect(bx, by, 51, 21, sel ? sw_c : COL_CELL);
                if (i == 6) {
                    /* Rainbow prism top bar hint */
                    cv_rect(bx, by, 17, 2, RGB(251, 113, 133));
                    cv_rect(bx + 17, by, 17, 2, COL_GREEN);
                    cv_rect(bx + 34, by, 17, 2, COL_CYAN);
                }
                if (sel) draw_rect_outline(bx - 1, by - 1, 53, 23, 1, C_WHITE);
                cv_text(bx + 9, by + 6, &FONT_XS, THEME_SHORT[i], sel ? COL_BG : sw_c);
            }
            text_copy(l1, "VCE:", sizeof(l1)); text_cat(l1, VOICE_MODE_NAMES[set.voice_mode % 3u]);
            text_cat(l1, " "); int_text((int32_t)sf_polyphony(pr), nb); text_cat(l1, nb); text_cat(l1, "V | AT:");
            text_cat(l1, AT_DEST_NAMES[set.at_dest % 6u]);
            cv_text(12, 147, &FONT_XS, l1, COL_LABEL);
        } else {
            text_copy(l1, "KEY: ", sizeof(l1)); text_cat(l1, NOTE12[set.root % 12u]);
            text_cat(l1, " "); text_cat(l1, SCALE_NAMES[set.scale % SF_NSCALE]);
            cv_text(12, 96, &FONT_S, l1, theme_accent());
            text_copy(l1, "CHORD: ", sizeof(l1)); text_cat(l1, CHORD_NAMES[set.chord_mode % SF_NCHORD]);
            text_cat(l1, " | "); int_text(set.bpm, nb); text_cat(l1, nb); text_cat(l1, " BPM");
            cv_text(12, 118, &FONT_S, l1, COL_AMBER);
            cv_text(12, 140, &FONT_XS, "HOLD GLO+HOME: BLE MIDI", COL_LIGHT);
        }
    } else if (p == PAGE_REC) {
        uint32_t slen = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
        uint32_t tot_bars = (slen + 15u) / 16u;
        uint32_t cur_bar = (seq_step / 16u) + 1u;
        uint32_t bpm_v = set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm);
        uint64_t base_us = 15000000ULL / (uint64_t)bpm_v;
        uint64_t tot_us = (uint64_t)slen * base_us;
        float prog = (seq_playing && tot_us > 0ULL) ? fm_clampf((float)loop_cycle_us / (float)tot_us, 0.0f, 1.0f) : 0.0f;
        int32_t pw = (int32_t)(prog * 204.0f);
        char sbuf[32], nb[8];
        uint16_t bcol = count_in_active ? COL_AMBER : (rec_armed ? COL_RED : COL_LABEL);
        const char *st_txt = count_in_active ? "COUNT-IN" : (rec_armed ? (seq_playing ? "RECORDING" : "ARMED") : "READY");
        cv_rect(10, 87, 220, 62, count_in_active ? COL_AMB_DIM : (rec_armed ? COL_RED_DIM : COL_CELL));
        draw_rect_outline(10, 87, 220, 62, 1, bcol);
        cv_text(18, 92, &FONT_S, st_txt, count_in_active ? COL_AMBER : (rec_armed ? COL_RED_TXT : COL_TEXT_HI));
        text_copy(sbuf, "BAR ", sizeof(sbuf));
        int_text((int32_t)cur_bar, nb); text_cat(sbuf, nb);
        text_cat(sbuf, "/");
        int_text((int32_t)tot_bars, nb); text_cat(sbuf, nb);
        cv_text(222 - text_w(&FONT_S, sbuf), 92, &FONT_S, sbuf, COL_TEXT_HI);
        cv_rect(18, 113, 204, 10, COL_BAR_BG);
        if (seq_playing && pw > 0) cv_rect(18, 113, pw, 10, rec_armed ? COL_RED : COL_CYAN);
        {
            uint32_t bi;
            for (bi = 1u; bi < tot_bars; bi++) {
                int32_t tx = 18 + (int32_t)((bi * 204u) / tot_bars);
                cv_rect(tx, 112, 1, 12, COL_BG);
            }
        }
        text_copy(sbuf, "NOTES:", sizeof(sbuf));
        int_text((int32_t)synth_loop_cnt, nb); text_cat(sbuf, nb);
        text_cat(sbuf, " | ");
        text_cat(sbuf, set.rec_quant ? "QNT" : "FREE");
        text_cat(sbuf, " | CI:");
        text_cat(sbuf, set.rec_count_in == 0u ? "AU" : (set.rec_count_in == 1u ? "1B" : "OF"));
        text_cat(sbuf, " | M:");
        text_cat(sbuf, METRO_NAMES[set.metro_mode % 3u]);
        cv_text(18, 130, &FONT_XS, sbuf, COL_LIGHT);
        cv_text(16, 152, &FONT_T, "PLAY KEYS | REC:STOP | HOLD:CLR", COL_MUTED);
    } else if (p == PAGE_BLE) {
        int cnt = btdev_count();
        char bhdr[32];
        text_copy(bhdr, "BT MIDI:", sizeof(bhdr));
        text_cat(bhdr, BT_MODE_NAMES[set.bt_mode % 4u]);
        cv_text(12, 87, &FONT_XS, bhdr, COL_CYAN);
        cv_text(154, 87, &FONT_XS, "SAVE:CONN", COL_AMBER);
        if (cnt == 0) {
            draw_centered(120, &FONT_XS, set.bt_mode == 2u ? "BLE MIDI TO/FROM PC/APP" : "SCANNING BLE MIDI KYBD...", COL_LABEL);
        } else {
            for (i = 0; i < cnt && i < 4; i++) {
                char nm[22]; int rssi = -80;
                int32_t ry = 102 + i * 14, bars, bi;
                btdev_found((int)i, nm, &rssi);
                uint8_t sel = (i == btdev_pick()) ? 1u : 0u;
                cv_rect(12, ry, 216, 13, sel ? theme_dim() : COL_CELL);
                cv_text(16, ry + 1, &FONT_XS, nm, sel ? COL_TEXT_HI : COL_LIGHT);
                bars = rssi > -60 ? 3 : (rssi > -76 ? 2 : 1);
                for (bi = 0; bi < 3; bi++) {
                    cv_rect(206 + bi * 5, ry + 8 - bi * 3, 3, 3 + bi * 3, bi < bars ? COL_GREEN : COL_BAR_BG);
                }
            }
        }
    } else if (p == PAGE_HOME && sub == 2u) {
        /* HOME 3/3: 4-CHANNEL MINI MIXER (SYNTH / PROG / ARP / DRUMS) + LIVE MUTE STATUS */
        char mb[24], nb[8];
        uint8_t m_syn = (live_mutes & 1u) ? 1u : 0u;
        uint8_t m_arp = (live_mutes & 2u) ? 1u : 0u;
        uint8_t m_prg = (live_mutes & 4u) ? 1u : 0u;
        uint8_t m_drm = (live_mutes & 8u) ? 1u : 0u;
        int32_t sw = (130 * (int32_t)set.synth_vol) / 100;
        int32_t pw = (130 * (int32_t)set.prog_vol) / 100;
        int32_t aw = (130 * (int32_t)set.arp_vol) / 100;
        int32_t dw = (130 * (int32_t)set.drum_vol) / 100;

        cv_text(12, 88, &FONT_XS, "SYNTH", m_syn ? COL_RED_TXT : COL_CYAN);
        cv_rect(64, 89, 130, 9, COL_CELL);
        if (sw > 0) cv_rect(64, 89, sw, 9, m_syn ? COL_RED_DIM : COL_CYAN);
        if (m_syn) cv_text(200, 88, &FONT_XS, "MUTE", COL_RED);
        else { int_text(set.synth_vol, nb); text_copy(mb, nb, sizeof(mb)); text_cat(mb, "%"); cv_text(200, 88, &FONT_XS, mb, COL_TEXT_HI); }

        cv_text(12, 106, &FONT_XS, "PROG", m_prg ? COL_RED_TXT : COL_AMBER);
        cv_rect(64, 107, 130, 9, COL_CELL);
        if (pw > 0) cv_rect(64, 107, pw, 9, m_prg ? COL_RED_DIM : COL_AMBER);
        if (m_prg) cv_text(200, 106, &FONT_XS, "MUTE", COL_RED);
        else { int_text(set.prog_vol, nb); text_copy(mb, nb, sizeof(mb)); text_cat(mb, "%"); cv_text(200, 106, &FONT_XS, mb, COL_TEXT_HI); }

        cv_text(12, 124, &FONT_XS, "ARP", m_arp ? COL_RED_TXT : COL_PURPLE);
        cv_rect(64, 125, 130, 9, COL_CELL);
        if (aw > 0) cv_rect(64, 125, aw, 9, m_arp ? COL_RED_DIM : COL_PURPLE);
        if (m_arp) cv_text(200, 124, &FONT_XS, "MUTE", COL_RED);
        else { int_text(set.arp_vol, nb); text_copy(mb, nb, sizeof(mb)); text_cat(mb, "%"); cv_text(200, 124, &FONT_XS, mb, COL_TEXT_HI); }

        cv_text(12, 142, &FONT_XS, "DRUMS", m_drm ? COL_RED_TXT : COL_GREEN);
        cv_rect(64, 143, 130, 9, COL_CELL);
        if (dw > 0) cv_rect(64, 143, dw, 9, m_drm ? COL_RED_DIM : COL_GREEN);
        if (m_drm) cv_text(200, 142, &FONT_XS, "MUTE", COL_RED);
        else { int_text(set.drum_vol, nb); text_copy(mb, nb, sizeof(mb)); text_cat(mb, "%"); cv_text(200, 142, &FONT_XS, mb, COL_TEXT_HI); }
    } else if (p == PAGE_HOME && sub == 1u) {
        /* HOME 2/3: AUTO-SAVED PER-PATCH GAIN + TILT EQ / M/S WIDTH / PUNCH */
        char mb[24], nb[8];
        int32_t g_norm = cur_patch_gain_db;
        int32_t center_x = 124;
        int32_t gw = (g_norm * 54) / 12;
        int8_t tv = sf_tilt_eq(pr);
        uint16_t mw = sf_ms_width_pct(pr);
        uint8_t pn = sf_punch_pct(pr);
        int32_t t_px = ((int32_t)tv * 28) / 7;
        int32_t msw = (58 * (int32_t)mw) / 200;
        int32_t pnw = (58 * (int32_t)pn) / 100;

        cv_text(12, 91, &FONT_XS, "GAIN", COL_GREEN);
        cv_rect(64, 92, 120, 10, COL_CELL);
        cv_rect(center_x, 90, 1, 14, COL_SLATE_D);
        if (gw > 0) cv_rect(center_x + 1, 92, gw, 10, COL_GREEN);
        else if (gw < 0) cv_rect(center_x + gw, 92, -gw, 10, COL_AMBER);
        if (cur_patch_gain_db > 0) { mb[0] = '+'; int_text(cur_patch_gain_db, mb + 1); }
        else int_text(cur_patch_gain_db, mb);
        text_cat(mb, "dB");
        cv_text(190, 91, &FONT_XS, mb, cur_patch_gain_db != 0 ? COL_GREEN : COL_TEXT_HI);

        cv_rect(12, 110, 68, 32, COL_CELL);
        cv_rect(86, 110, 68, 32, COL_CELL);
        cv_rect(160, 110, 68, 32, COL_CELL);

        cv_text(17, 113, &FONT_XS, "TILT", COL_ORANGE);
        if (tv > 0) { mb[0] = '+'; int_text(tv, mb + 1); }
        else if (tv < 0) int_text(tv, mb);
        else text_copy(mb, "0", sizeof(mb));
        cv_text(52, 113, &FONT_XS, mb, COL_TEXT_HI);
        cv_rect(17, 131, 58, 5, COL_BAR_BG);
        cv_rect(17 + 29, 130, 1, 7, COL_SLATE_D);
        if (t_px > 0) cv_rect(17 + 29, 131, t_px, 5, COL_ORANGE);
        else if (t_px < 0) cv_rect(17 + 29 + t_px, 131, -t_px, 5, COL_CYAN);

        cv_text(91, 113, &FONT_XS, "WIDE", COL_AMBER);
        int_text(mw, nb); text_copy(mb, nb, sizeof(mb)); text_cat(mb, "%");
        cv_text(118, 113, &FONT_XS, mb, COL_TEXT_HI);
        cv_rect(91, 131, 58, 5, COL_BAR_BG);
        cv_rect(91 + 29, 130, 1, 7, COL_SLATE_D);
        if (msw > 0) cv_rect(91, 131, msw, 5, COL_AMBER);

        cv_text(165, 113, &FONT_XS, "PNCH", COL_CYAN);
        int_text(pn, nb); text_copy(mb, nb, sizeof(mb)); text_cat(mb, "%");
        cv_text(192, 113, &FONT_XS, mb, COL_TEXT_HI);
        cv_rect(165, 131, 58, 5, COL_BAR_BG);
        if (pnw > 0) cv_rect(165, 131, pnw, 5, COL_CYAN);

        cv_text(12, 149, &FONT_XS, set.bank == 9u ? "BANK X:AUTO SAVE" : "ROM LOCKED | SAVE->BANK X", COL_MUTED);
    } else {
        /* HOME 1/3: Live 32-band Spectrum + Live Dual-Filter Response Curve + Oscilloscope + Playhead Strip */
        uint8_t mc1 = vis.mod_cut1;
        uint8_t mc2 = vis.mod_cut2;
        int32_t cx1 = 12 + ((int32_t)mc1 * 216) / 127;
        int32_t cx2 = 12 + ((int32_t)mc2 * 216) / 127;
        float tsec = (float)now * 0.003f;
        uint32_t slen = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
        uint32_t bars = (slen + 15u) / 16u;
        uint32_t bpm_v = set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm);
        uint64_t base_us = 15000000ULL / (uint64_t)bpm_v;
        uint64_t tot_us = (uint64_t)slen * base_us;
        float prog = (seq_playing && tot_us > 0ULL) ? fm_clampf((float)loop_cycle_us / (float)tot_us, 0.0f, 1.0f) : 0.0f;

        cv_rect(12, 88, cx1 > 20 ? cx1 - 12 : 8, 56, RGB(10, 22, 30));
        for (i = 0; i < 32; i++) {
            float bv = (float)vis.bands[i] * 0.01f;
            float shim = (0.06f + 0.04f * fm_sinf(tsec * 1.4f + (float)i * 0.45f)) * (1.0f - fm_minf(1.0f, rms * 1.6f));
            float mag = bv > shim ? bv : shim;
            int32_t bh = (int32_t)(mag * 50.0f);
            if (bh < 3) bh = 3;
            if (bh > 50) bh = 50;
            int32_t bx = 12 + (i * 216) / 32;
            uint16_t bc = bv > 0.65f ? COL_AMBER : (bx <= cx1 + 4 ? theme_band() : COL_BAR_BG);
            cv_rect(bx, 144 - bh, 5, bh, bc);
        }
        cv_rect(cx1 - 1, 88, 2, 56, theme_dim());
        cv_rect(cx2, 92, 1, 52, COL_AMB_DIM);
        {
            uint8_t f1t = sf_f1_type(pr), f2t = sf_f2_type(pr), rt = sf_f_route(pr);
            float c1_n = (float)mc1 * (1.0f / 127.0f);
            float c2_n = (float)mc2 * (1.0f / 127.0f);
            float q1_v = 0.65f + ((float)vis.mod_res1_pct * 0.01f) * 4.2f;
            float q2_v = 0.65f + ((float)pr->f2_res * (1.0f / 127.0f)) * 4.2f;
            float fb = (float)sf_f_bal(pr) * 0.01f;
            int32_t prev_fy = 143, node_y = 118;
            for (i = 0; i <= 54; i++) {
                float xn = (float)i * (1.0f / 54.0f);
                float m1, m2, mc;
                int32_t x = 12 + i * 4;
                eval_dual_filter_pt(xn, c1_n, c2_n, q1_v, q2_v, f1t, f2t, rt, fb, &m1, &m2, &mc);
                int32_t yc = clamp(143 - (int32_t)(mc * 39.0f), 89, 143);
                if (i > 0) cv_line(x - 4, prev_fy, x, yc, yc < 104 ? COL_AMBER : theme_accent());
                if ((x - cx1) >= -2 && (x - cx1) <= 2) node_y = yc;
                prev_fy = yc;
            }
            fill_circle(cx1, node_y, 2, C_WHITE);
        }
        int32_t prev_y = 115, prev_x = 12;
        uint16_t sc_col = rms > 0.02f ? theme_glow() : theme_accent();
        for (i = 0; i < 64; i++) {
            float raw = (float)vis.scope[i * 2] * (1.0f / 120.0f);
            if (rms < 0.01f) raw += fm_sinf(tsec * 1.6f + (float)i * 0.28f) * 0.045f;
            int32_t x = 12 + (i * 216) / 63;
            int32_t y = clamp(115 + (int32_t)(raw * 24.0f), 88, 144);
            if (i > 0) cv_line(prev_x, prev_y, x, y, sc_col);
            prev_x = x; prev_y = y;
        }

        /* Recording / Loop Playhead Progress Meter (y: 148..161) */
        {
            char plbl[12];
            uint32_t cur_bar = (seq_step / 16u) + 1u;
            uint32_t cur_beat = ((seq_step % 16u) / 4u) + 1u;
            uint16_t pcol = rec_armed ? COL_RED : (seq_playing ? theme_accent() : COL_SLATE_D);
            int32_t px = 62 + (int32_t)(prog * 166.0f);
            if (seq_playing || rec_armed) {
                plbl[0] = rec_armed ? 'R' : 'B';
                if (cur_bar >= 10u) {
                    int_text((int32_t)cur_bar, plbl + 1);
                    text_cat(plbl, ".");
                    {
                        char bch[2] = {(char)('0' + cur_beat), 0};
                        text_cat(plbl, bch);
                    }
                } else {
                    plbl[1] = (char)('0' + cur_bar);
                    plbl[2] = '.';
                    plbl[3] = (char)('0' + cur_beat);
                    plbl[4] = 0;
                }
            } else if (synth_loop_cnt > 0u) {
                text_copy(plbl, "LP ", sizeof(plbl));
                int_text((int32_t)synth_loop_cnt, plbl + 3);
            } else {
                int_text((int32_t)bars, plbl);
                text_cat(plbl, "BAR");
            }
            cv_text(10, 149, &FONT_XS, plbl, rec_armed ? COL_RED_TXT : (seq_playing ? COL_TEXT_HI : COL_MUTED));
            cv_rect(62, 150, 166, 9, COL_CELL);
            if (seq_playing && px > 62) cv_rect(62, 150, px - 62, 9, pcol);
            /* Beat & bar dividers across progress bar */
            {
                uint32_t bi;
                for (bi = 1u; bi < bars; bi++) {
                    int32_t tx = 62 + (int32_t)((bi * 166u) / bars);
                    cv_rect(tx, 149, 1, 11, COL_BG);
                }
            }
            if (seq_playing || rec_armed) cv_rect(px - 1, 148, 2, 13, C_WHITE);
        }
    }

    /* Compact live playhead indicator on non-HOME/non-SEQ/non-REC pages ONLY under REC mode */
    if (p != PAGE_HOME && p != PAGE_SEQ && p != PAGE_REC && rec_armed) {
        uint32_t slen = set.seq_length < 1u ? 1u : (set.seq_length > SF_SYNTH_MAX_STEPS ? SF_SYNTH_MAX_STEPS : set.seq_length);
        uint32_t bpm_v = set.bpm < 1u ? 1u : (set.bpm > 380u ? 380u : set.bpm);
        uint64_t base_us = 15000000ULL / (uint64_t)bpm_v;
        uint64_t tot_us = (uint64_t)slen * base_us;
        float prog = tot_us > 0ULL ? fm_clampf((float)loop_cycle_us / (float)tot_us, 0.0f, 1.0f) : 0.0f;
        int32_t pw = (int32_t)(prog * 220.0f);
        cv_rect(10, 160, 220, 3, COL_CELL);
        if (pw > 0) cv_rect(10, 160, pw, 3, COL_RED);
        cv_rect(10 + pw - 1, 159, 2, 5, C_WHITE);
    }
}

static void draw_bottom_dock(uint32_t now)
{
    uint8_t k;
    cv_rect(0, 164, 240, 1, COL_HAIRLINE);

    if (ui.hud_kind == HUD_PARAM && now < ui.hud_until) {
        int32_t lw = text_w(&FONT_S, ui.hud_title);
        int32_t avail = 216 - lw;
        const felucca_font_t *vf = &FONT_L;
        int32_t vy = 167;
        cv_rect(0, 165, 240, 75, COL_DOCK);
        cv_text(10, 174, &FONT_S, ui.hud_title, theme_glow());
        if (text_w(&FONT_L, ui.hud_sub) > avail) {
            if (text_w(&FONT_M, ui.hud_sub) <= avail) { vf = &FONT_M; vy = 171; }
            else if (text_w(&FONT_B, ui.hud_sub) <= avail) { vf = &FONT_B; vy = 175; }
            else if (text_w(&FONT_S, ui.hud_sub) <= avail) { vf = &FONT_S; vy = 175; }
            else { vf = &FONT_XS; vy = 177; }
        }
        cv_text(230 - text_w(vf, ui.hud_sub), vy, vf, ui.hud_sub, COL_TEXT_HI);
        cv_rect(10, 207, 220, 19, COL_BAR_BG);
        {
            int32_t fw = (220 * clamp(ui.hud_val_pct, 0, 100)) / 100;
            if (fw > 0) cv_rect(10, 207, fw, 19, ui.hud_accent);
        }
        draw_rect_outline(10, 207, 220, 19, 1, COL_HAIRLINE);
        return;
    }

    /* 2x2 Parameter Grid */
    cv_rect(120, 164, 1, 76, COL_HAIRLINE);
    cv_rect(0, 202, 240, 1, COL_HAIRLINE);
    for (k = 0; k < 4u; k++) {
        char lbl[16], val[16];
        int32_t pct = 0;
        int32_t cx = (k >= 2u) ? 120 : 0;
        int32_t cy = (k & 1u) ? 202 : 164;
        uint8_t unused;
        knob_label_val(k, lbl, val, &pct);
        unused = (lbl[0] == '-' && lbl[1] == '-' && lbl[2] == 0) ? 1u : 0u;
        cv_text(cx + 8, cy + 4, &FONT_XS, lbl, unused ? COL_SLATE_D : COL_LABEL);
        if (!unused) cv_text(cx + 112 - text_w(&FONT_S, val), cy + 16, &FONT_S, val, COL_TEXT_HI);
        else cv_text(cx + 112 - text_w(&FONT_XS, "--"), cy + 18, &FONT_XS, "--", COL_SLATE_D);
        cv_rect(cx + 8, cy + 33, 104, 3, COL_BAR_BG);
        if (!unused) {
            int32_t bw = (104 * clamp(pct, 0, 100)) / 100;
            if (bw > 0) cv_rect(cx + 8, cy + 33, bw, 3, (k < 2u) ? theme_accent() : COL_AMBER);
        }
    }
}

static void render_strip(uint32_t now, float rms, int32_t y_offset)
{
    cv_begin(240u, 120u, COL_BG);
    cv_oy = y_offset;
    cv_y0 = 0;
    cv_y1 = 120;

    if (now < ui.boot_until) {
        draw_boot_splash(now);
    } else if (now < ui.about_until) {
        draw_about_screen(now, rms);
    } else if (ui.conf_type != CONF_NONE) {
        draw_confirm_screen(now, rms);
    } else if ((ui.hud_kind == HUD_BANK || ui.hud_kind == HUD_PRESET || ui.hud_kind == HUD_DRUMKIT) && now < ui.hud_until) {
        draw_hud_overlay(now, rms);
    } else {
        if (y_offset == 0) {
            draw_top_bar(now, rms);
            draw_page_strip(now);
        }
        draw_center_stage(now, rms);
        if (y_offset != 0) {
            draw_bottom_dock(now);
        }
    }
    cv_oy = 0;
}

static void draw_screen(uint32_t now)
{
    float rms;
    sf_dsp_get_vis(&vis);
    rms = (float)vis.rms_pct * 0.01f;
    star_anim_tick(now, rms);

    render_strip(now, rms, 0);
    cv_blit(0u, 0u);
    render_strip(now, rms, -120);
    cv_blit(0u, 120u);
    lcd_sync();
}

static void update_leds(uint32_t now)
{
    uint32_t btn = 0u, dim_b = 0u, keys = 0u, dim_k = 0u, mid_k = 0u;
    uint32_t active_page_bit = 0u;
    static const uint8_t WHT[16] = PLAT_WHITE_KEYS;
    static const uint8_t BLK[11] = PLAT_BLACK_KEYS;

    if (now < ui.boot_until) {
        uint32_t beat = (now / 140u) % 10u;
        btn = (1u << beat);
        plat_lights(btn, 0u, 0u, 0u, 1);
        plat_lights_mid(0u, 0u);
        return;
    }

    if (ui.page == PAGE_FX) active_page_bit = (1u << B_FX);
    else if (ui.page == PAGE_SEL) active_page_bit = (1u << B_SEL);
    else if (ui.page == PAGE_ENV) active_page_bit = (1u << B_ENV);
    else if (ui.page == PAGE_LFO) active_page_bit = (1u << B_LFO);
    else if (ui.page == PAGE_EDIT) active_page_bit = (1u << B_EDIT);
    else if (ui.page == PAGE_GLO || ui.page == PAGE_BLE) active_page_bit = (1u << B_GLO);
    else if (ui.page == PAGE_HOME) active_page_bit = (1u << B_HOME);
    else if (ui.page == PAGE_SEQ) active_page_bit = (1u << B_SEQ);
    else if (ui.page == PAGE_ARP) active_page_bit = (1u << B_ARP);
    else if (ui.page == PAGE_REC) active_page_bit = (1u << B_REC);

    if (arp_led_reset_req || !arp_active) {
        arp_led_reset_req = 0u;
        ui.arp_last_trig_seq = arp_trig_seq;
        ui.arp_step_led_until = 0u;
    } else if (arp_trig_seq != ui.arp_last_trig_seq) {
        ui.arp_last_trig_seq = arp_trig_seq;
        ui.arp_step_led_until = now + 85u;
    }
    btn |= active_page_bit;
    if (arp_active && now < ui.arp_step_led_until) btn |= (1u << B_ARP);
    else if (arp_active && arp_order_cnt == 0u) btn |= (1u << B_ARP);
    else if (prog_active && set.prog_style > 0u && ui.page == PAGE_ARP && ui.sub[PAGE_ARP] == 2u) btn |= (1u << B_ARP);
    if (set_dirty || mem_snap.valid) btn |= (1u << B_SAVE);
    if (rec_armed || count_in_active) btn |= (1u << B_REC);
    if (seq_playing) btn |= LED_PLAY_GREEN;
    if (seq_perf_used || seq_fill_mask || eng.fx_riser_on || eng.fx_wash_on) btn |= (1u << B_SEQ);
    dim_b = ((1u << NB) - 1u) & ~btn;

    if (ui.page == PAGE_SEQ) {
        uint32_t dlen = eff_drum_loop_len(set.seq_length);
        uint32_t play_dstep = (uint32_t)seq_step % dlen;
        uint32_t abar = (seq_playing && !rec_armed && !set.drum_bar_lock) ? (play_dstep / 16u) : (ui.sel_step / 16u);
        if (abar * 16u >= dlen) abar = (dlen - 1u) / 16u;
        uint32_t i;
        keys |= (1u << BLK[ui.sel_drum]);
        if (ui.mute_held || ui.mute_latched) keys |= (1u << BLK[10]);
        for (i = 0; i < 8u; i++) if ((set.drum_mute >> i) & 1u) mid_k |= (1u << BLK[i]);
        for (i = 0; i < 16u; i++) {
            uint32_t s = abar * 16u + i;
            uint8_t active = (s < dlen && set.seq_pat[ui.sel_drum][s]) ? 1u : 0u;
            if (active) {
                keys |= (1u << WHT[i]);
            }
            if (seq_playing) {
                if (play_dstep == s) {
                    if (active) {
                        /* Momentary dip on lit step so running playhead reads clearly against 100% bright steps */
                        keys &= ~(1u << WHT[i]);
                        mid_k |= (1u << WHT[i]);
                    } else {
                        keys |= (1u << WHT[i]);
                    }
                }
            } else if (ui.sel_step == s) {
                if (active) {
                    if ((now / 220u) & 1u) {
                        keys &= ~(1u << WHT[i]);
                        mid_k |= (1u << WHT[i]);
                    }
                } else {
                    mid_k |= (1u << WHT[i]);
                }
            }
        }
    } else {
        uint32_t vi;
        int32_t base_midi = 53 + (int32_t)set.octave * 12;
        keys = ui.prev_keys;
        for (vi = 0u; vi < SF_MAX_VOICES; vi++) {
            if (loop_play_active[vi]) {
                int32_t k_idx = (int32_t)loop_play_note[vi] - base_midi;
                if (k_idx >= 0 && k_idx < (int32_t)NKEYS) {
                    keys |= (1u << (uint32_t)k_idx);
                } else {
                    while (k_idx < 0) k_idx += 12;
                    while (k_idx >= (int32_t)NKEYS) k_idx -= 12;
                    if (k_idx >= 0 && k_idx < (int32_t)NKEYS && !((keys >> (uint32_t)k_idx) & 1u))
                        mid_k |= (1u << (uint32_t)k_idx);
                }
            }
        }
    }
    if ((plat_buttons() >> B_SEQ) & 1u) {
        uint32_t k;
        for (k = 0u; k < 8u; k++) {
            if ((seq_fill_mask >> k) & 1u) { keys |= (1u << BLK[k]); mid_k &= ~(1u << BLK[k]); }
            else if (!((keys >> BLK[k]) & 1u)) mid_k |= (1u << BLK[k]);
        }
        if (eng.fx_riser_on) { keys |= (1u << BLK[8]); mid_k &= ~(1u << BLK[8]); }
        else if (!((keys >> BLK[8]) & 1u)) mid_k |= (1u << BLK[8]);
        if (eng.fx_wash_on) { keys |= (1u << BLK[9]); mid_k &= ~(1u << BLK[9]); }
        else if (!((keys >> BLK[9]) & 1u)) mid_k |= (1u << BLK[9]);
    } else if ((plat_buttons() >> B_HOME) & 1u) {
        uint32_t k;
        for (k = 0u; k < 4u; k++) {
            if ((live_mutes >> k) & 1u) { keys |= (1u << BLK[k]); mid_k &= ~(1u << BLK[k]); }
            else { keys &= ~(1u << BLK[k]); mid_k |= (1u << BLK[k]); }
        }
    }
    plat_lights(btn, keys, dim_b, dim_k, 1);
    plat_lights_mid(0u, mid_k);
}

void app_ui_init(void)
{
    uint32_t now = plat_ms();
    uint8_t rp_idx, jb, jp;
    const sf_preset_t *jpatch;
    mem_zero(&ui, (uint32_t)sizeof(ui));
    panel_held_mask = 0u;
    ui.boot_act = (uint8_t)((now + xorshift32()) % 6u);
    ui.boot_jingle = (uint8_t)((now + (xorshift32() >> 3)) % 6u);
    ui.boot_weather = (uint8_t)((now ^ (xorshift32() >> 7)) % 4u);
    rp_idx = (uint8_t)((now ^ (xorshift32() >> 5)) % 6u);
    jb = set.recent_presets[rp_idx][0] % 10u;
    jp = (uint8_t)(set.recent_presets[rp_idx][1] % bank_len(jb));
    jpatch = get_preset_ptr(jb, jp);
    text_copy(ui.boot_preset_name, jpatch->name, sizeof(ui.boot_preset_name));
    ui.boot_start = now;
    ui.boot_until = now + BOOT_SPLASH_MS;
    ui.star_step_dir = 1;
    ui.star_stick_side = 1;
    ui.star_next_blink = now + 2200u;
    ui.last_menu_ms = now;
    ui.last_activity_ms = now;
    ui.redraw = 1u;
    sf_dsp_start_jingle(ui.boot_jingle, jpatch);
#ifdef APP_TOUCH
    touch_on(1);
#endif
    draw_screen(now);
    update_leds(now);
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    btdev_page((ui.page == PAGE_BLE && !set.ble_off && set.bt_mode != 2u) ? 1 : 0);
    {
        int ev;
        while ((ev = btdev_event()) != BTDEV_NONE)
            show_hud_badge(now, btdev_word(ev), btdev_name(), COL_CYAN, 1100u);
    }
    input(now);
    if (drum_store_dirty && !backup_hold && !seq_playing && !rec_armed && !arp_active &&
        ui.conf_type == CONF_NONE && now >= ui.boot_until &&
        (now - drum_edit_ms) >= 1500u &&
        (sf_dsp_active_voices() == 0u || (now - drum_edit_ms) >= 4000u)) {
        set.magic = SET_MAGIC;
        if (plat_store_save(OBJ_SETTINGS, &set, (uint32_t)sizeof(set)) == 0)
            drum_store_dirty = 0u;
    }
    {
        uint32_t draw_int = (sf_dsp_active_voices() >= 4u && now >= ui.boot_until && now >= ui.hud_until && ui.conf_type == CONF_NONE) ? 55u : 33u;
        if (ui.redraw || (now - ui.last_draw_ms) >= draw_int) {
            ui.redraw = 0u;
            ui.last_draw_ms = now;
            draw_screen(now);
        }
    }
    update_leds(now);
}

void app_redraw(void)
{
    ui.redraw = 1u;
}

void app_input_only(void)
{
    input(plat_ms());
}

void app_say(const char *a, const char *b)
{
    (void)a;
    (void)b;
}

int app_backup_playing(void) { return seq_playing ? 1 : 0; }
void app_backup_flush(void) { if (set_dirty) save_settings_to_store(); }
void app_backup_hold(int on) { backup_hold = on ? 1u : 0u; }
void app_backup_restored(void) { load_all_from_store(1); ui.redraw = 1u; }

int app_expect(const char *what, int *got)
{
    if (!what || !got) return 0;
    uint32_t i;
    static const struct { const char *k; uint8_t id; } MAP[] = {
        {"bank", 0}, {"prog", 1}, {"octave", 2}, {"dirty", 3}, {"page", 4},
        {"playing", 5}, {"arp", 6}, {"note", 7}, {"vel", 8}, {"prs", 9},
        {"turns5", 10}, {"bpm", 11}, {"sub", 12}, {"drum_vol", 13}, {"drum_lvl0", 14},
        {"rec_quant", 15}, {"loop_cnt", 16}, {"palette", 17}, {"drum_loop_bars", 18},
        {"synth_vol", 19}, {"duck_amt", 20}, {"midi_synth_ch", 21}, {"midi_drum_ch", 22},
        {"voice_mode", 23}, {"at_dest", 24}, {"arp_vol", 25}, {"prog_vol", 26}, {"live_mutes", 27},
        {"duck_src", 28}, {"duck_rel", 29}
    };
    for (i = 0; i < sizeof(MAP) / sizeof(MAP[0]); i++) {
        const char *a = what, *b = MAP[i].k;
        while (*a && *a == *b) { a++; b++; }
        if (*a == 0 && *b == 0) {
            switch (MAP[i].id) {
            case 0: *got = (int)set.bank; return 1;
            case 1: *got = (int)set.prog; return 1;
            case 2: *got = (int)set.octave; return 1;
            case 3: *got = (int)set_dirty; return 1;
            case 4: *got = (int)ui.page; return 1;
            case 5: *got = (int)seq_playing; return 1;
            case 6: *got = (int)arp_active; return 1;
            case 7: *got = (int)sf_dsp_last_note(); return 1;
            case 8: *got = (int)ui.last_vel; return 1;
            case 9: *got = (int)ui.last_prs; return 1;
            case 10: *got = (int)ui.k3_turns; return 1;
            case 11: *got = (int)set.bpm; return 1;
            case 12: *got = (int)ui.sub[ui.page]; return 1;
            case 13: *got = (int)set.drum_vol; return 1;
            case 14: *got = (int)set.drum_level[0]; return 1;
            case 15: *got = (int)set.rec_quant; return 1;
            case 16: *got = (int)synth_loop_cnt; return 1;
            case 17: *got = (int)set.palette; return 1;
            case 18: *got = (int)set.drum_loop_bars; return 1;
            case 19: *got = (int)set.synth_vol; return 1;
            case 20: *got = (int)set.duck_amt; return 1;
            case 21: *got = (int)set.midi_synth_ch; return 1;
            case 22: *got = (int)set.midi_drum_ch; return 1;
            case 23: *got = (int)set.voice_mode; return 1;
            case 24: *got = (int)set.at_dest; return 1;
            case 25: *got = (int)set.arp_vol; return 1;
            case 26: *got = (int)set.prog_vol; return 1;
            case 27: *got = (int)live_mutes; return 1;
            case 28: *got = (int)set.duck_src; return 1;
            case 29: *got = (int)set.duck_rel_ms; return 1;
            }
        }
    }
    return 0;
}
