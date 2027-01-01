/*
 * md7_protocol.h — MD-7 inter-board protocol.  THE ONLY COPY.
 *
 * Included by all three firmwares through the `md7_protocol` ESP-IDF
 * component (sibling directory ../md7_protocol).  Never copy this file into
 * a project: that is exactly how the four divergent headers it replaced
 * (Board A's 113-command master, Board B's 35-command subset, Board C's
 * 93-command slave copy and a dead 46-command leftover) drifted apart.
 *
 * Boards
 *   A  lvgl_test                 UI + LVGL + mode logic (master)
 *   B  esp_stock_idf_foc         FOC motor control
 *   C  ml_synth_sampler_example  AMY audio engine
 *
 * Every command carries its direction in the comment: "Board A→B", "B→A",
 * "A→C", "C→A".  A command defined here may be sent by the named source and
 * must be understood by the named destination; anything else ignores it.
 *
 * Opcodes are 8-bit.  Before defining a new one, grep this file for the
 * value — two collisions slipped through the old per-board copies
 * (0x62 was both CMD_MIDI_CC and CMD_SD_MAKE_TEST, 0x5A was both
 * CMD_DJ_RATE and CMD_USB_HEADSET_REPORT) and only one was harmless.
 */
#pragma once

#include <stdint.h>

/* ── I²C Addresses ─────────────────────────────── */
#define I2C_ADDR_DISPLAY      0x08   /* Board A (master) */
#define I2C_ADDR_MOTOR        0x09   /* Board B */
#define I2C_ADDR_AUDIO        0x0A   /* Board C */
#define I2C_ADDR_AS5600       0x36   /* Magnetic encoder */

/* ── Board A → Board B Commands ────────────────── */
#define CMD_SET_MOTOR_ANGLE    0x10  /* + motor(1) + angle_hi(1) + angle_lo(1) */
#define CMD_READ_MOTOR_ANGLE   0x11  /* + motor(1) → angle_hi + angle_lo */
#define CMD_SET_MOTOR_MODE     0x12  /* + motor(1) + mode(1) */
#define CMD_SET_MOTOR_TORQUE   0x13  /* + motor(1) + torque(1) */
#define CMD_SET_MOTOR_DETENTS  0x14  /* + motor(1) + detents(2, big-endian) */
#define CMD_READ_BOTH_ANGLES   0x15  /* → m0_hi + m0_lo + m1_hi + m1_lo */
#define CMD_OCTAVE_SHIFT       0x16  /* Board B→A: + octave(1) [signed int8] */
#define CMD_MOTOR_STATUS       0x17  /* B→A: angles(4), octave, notches(2), signed velocity cdeg/s(4) */
#define CMD_CALIBRATE_ZERO      0x18  /* Board A→B: reset zero-point offset */
#define CMD_SNAP_TO_ZERO        0x19  /* + motor_mask(1): 0x01=M0, 0x02=M1, 0x03=both */
#define CMD_MANUAL_OVERRIDE     0x1A  /* B→A: + motor(1) — user grabbed knob, auto-positioning stopped */
#define CMD_LOOPER_CASCADE      0x1B  /* A→B: + enable(1) — enable/disable M0→M1 cascade */
#define CMD_LOOPER_CASCADE_ACK  0x1C  /* B→A: + enable(1) + ok(1) — cascade state confirmed */
#define CMD_MOTOR_ESTOP         0x1D  /* A→B: immediate latched stop, no payload */
#define CMD_SET_MOTOR_VELOCITY  0x1E  /* + motor(1) + signed centideg/s hi,lo */
#define CMD_DJ_SPIN            0x1F  /* A→B: + motor(1) + on(1) — Board B owns the
                                      * 33 1/3 RPM deck platter spin */
#define CMD_DIAG_MOTOR         0x20  /* A→B: + motor(1) — factory self-test →
                                      * B→A: motor(1)+field_status(1)+healthy(1)
                                      * +angle_cdeg(2)+velocity_cdeg_s(2) */
#define CMD_SET_MOTOR_LIMITS   0x22  /* A→B: + motor(1) + lo_cdeg(2 BE) + hi_cdeg(2 BE)
                                      *  Soft ends for a knob: outside [lo,hi] Board B
                                      *  springs the disc back, so the knob cannot be
                                      *  pushed past them.  lo == hi disables. */
#define CMD_DIAG_MOTOR_DRIVE   0x21  /* A→B: + motor(1) — per-phase winding/drive
                                      * response → B→A: motor(1)+ok_bits(1)+
                                      * resp1(2)+resp2(2)+resp3(2) mrad/s */
#define CMD_PING               0xFF  /* heartbeat ping → Board B replies with CMD_PONG */
#define CMD_PONG               0xFE  /* heartbeat pong → Board B → Board A reply */

/* ── Board A → Board C Commands ────────────────── */
#define CMD_NOTE_ON            0x30  /* + note(1) + velocity(1) */
#define CMD_NOTE_OFF           0x31  /* + note(1) + velocity(1) */
#define CMD_SELECT_PRESET      0x32  /* + preset(1) */
#define CMD_SET_PARAM          0x33  /* + param_id(1) + value(1) */
#define CMD_SET_BPM            0x34  /* + bpm_hi(1) + bpm_lo(1) */
#define CMD_PLAY_CHORD         0x35  /* + root(1) + quality(1) */
#define CMD_SET_OCTAVE         0x36  /* + octave(1) [signed] */
#define CMD_REQ_STATUS         0x37  /* → 7 bytes status */
#define CMD_LOOPER_CTL         0x38  /* + track(1) + action(1) */
#define CMD_SET_DRUM_PATTERN   0x39  /* + pattern(1) */
#define CMD_ALL_NOTES_OFF      0x3A  /* panic */
#define CMD_SET_MUTE           0x3B  /* + mute(1): 0=unmute, 1=mute local notes */
#define CMD_SET_SOUND_FX       0x3C  /* + sound_fx_lo(1) + sound_fx_hi(1) — select sound effect (0-257) */
#define CMD_KEYPRESS_BITS      0x3D  /* + bitmask_lo(1) + bitmask_hi(1) — 12-key bitmask (fire-and-forget) */
#define CMD_BTN_EVENT          0x3E  /* Board C→A: + btn_id(1) + state(1) */
#define CMD_SET_SPEAKER_VOL    0x3F  /* + vol_pct(1): speaker volume 0-100 */
#define CMD_SET_HP_VOL         0x40  /* + vol_pct(1): headphone volume 0-100 */

/* ── SD Card / Sampler File Ops ───────────────── */
#define CMD_SD_LIST              0x41  /* Board A→C: + [path_len(1)+path(N)] relative dir
                                        * (no payload = card root); dirs flagged 0x04.
                                        * Optional + start(2, LE) after the path (path_len
                                        * may be 0 for the root): the entry to list from,
                                        * 0 when absent. Board C replies with at most
                                        * MD7_SD_LIST_PAGE entries; Board A asks again
                                        * from start + count until it has `total`. */
#define CMD_SD_MAKE_TEST         0x8A  /* Board A→C: no payload — debug: create testdir +
                                        * small test WAVs on the SD card (browser tests) */
#define CMD_SD_LOAD              0x42  /* Board A→C: + bank(1)+preset_idx(1)+fname_len(1)+fname(N) */
#define CMD_SD_LIST_RESP         0x43  /* Board C→A: header frame count(1) [+ total(2, LE):
                                        * entries in the whole folder; absent from older
                                        * Board C firmware, meaning total = count], then
                                        * `count` entry frames flags(1)+name_len(1)+name(N) */
#define MD7_SD_LIST_PAGE         32    /* Most entries Board C sends per CMD_SD_LIST */
#define CMD_SD_LOAD_RESP         0x44  /* Board C→A: + bank(1)+result(1)+preset_cnt(1)+name_len(1)+name(N) */
#define CMD_SD_UNLOAD            0x63  /* Board A→C: + bank(1) — unload WAV bank (frees file + buffers) */
#define CMD_SD_LIST_PRESETS      0x45  /* Board A→C: + fname_len(1)+fname(N) — list SF2 presets */
#define CMD_SD_LIST_PRESETS_RESP 0x46  /* Board C→A: + total(1)+[file_idx(1)+name_len(1)+name(N)...] */
#define CMD_SET_SUSTAIN          0x47  /* Board A→C: + pedal(1): 0=off, 1=on */
/* Board C→A: + mounted(1) — the microSD socket's card-detect switch
 * (Board C IO8).  1 = a card is seated and mounted, 0 = no card.  Sent
 * when the switch changes, and once a second as a heartbeat so a Board A
 * that restarts catches up.  Board A reloads every SD-backed browser and
 * sample bank when the value changes. */
#define CMD_SD_STATUS            0x95

/* ── Drum & Sequencer Commands ────────────────── */
#define CMD_DRUM_NOTE          0x48  /* Board A→C: + drum_note(1) + velocity(1) */
#define CMD_SEQUENCER_RUN      0x49  /* Board A→C: + run(1): 0=stop, 1=play */
#define CMD_SEQUENCER_CLEAR    0x4A  /* Board A→C: clear all sequencer events */
#define CMD_BEAT_PULSE         0x4B  /* Board C→A: + step(1) + total_steps(1) — beat sync pulse */
#define CMD_DRUMS_ON           0x4C  /* Board A→C: restore drum voice allocation (no data) */
#define CMD_PITCH_BEND         0x4D  /* Board A→C: + bend_lo(1) + bend_hi(1) — 14-bit pitch bend, centre=8192 */
#define CMD_SET_PATTERN_LEN    0x4E  /* Board A→C: + len(1) — beat hook pattern length */
#define CMD_UART_TEST          0x50  /* Board A→B/C: + seq(2) + payload(N) — echo back as CMD_UART_TEST_ACK */
#define CMD_UART_TEST_ACK      0x51  /* Board B/C→A: + seq(2) + payload(N) — test echo reply */
#define CMD_HP_STATUS          0x52  /* Board C→A: + plugged(1): 1=HP plugged, 0=speaker */
#define CMD_SET_USB_AUDIO      0x53  /* Board A→C: + enabled(1), persist and reboot into USB role */
#define CMD_SET_USB_VOL        0x54  /* Board A→C: + vol_pct(1): USB speaker volume 0-100 */
#define CMD_DJ_LOAD            0x55  /* Board A→C: + deck(1)+fname_len(1)+fname(N) */
#define CMD_DJ_TRANSPORT       0x56  /* Board A→C: + deck(1)+playing(1) */
#define CMD_DJ_MIX             0x57  /* Board A→C: + param(1)+value(1), value 0-100 */
#define CMD_DJ_SCRUB           0x58  /* Board A→C: + deck(1)+signed_delta_cdeg(2) */
#define CMD_DJ_STATUS          0x59  /* A→C request; C→A active mask + frame progress */
#define CMD_DJ_RATE            0x5A  /* Board A→C: + deck(1)+signed_rate_permille(2)
                                      * explicit speed: 1000 = 33 1/3 RPM,
                                      * negative = reverse, 0 = stop (position
                                      * retained).  Platter-follow uses
                                      * CMD_DJ_SHAFT instead. */
#define CMD_DJ_POS             0x5B  /* Board A→C: + deck(1)+signed_delta_cdeg(4,
                                      * big-endian) — legacy platter travel
                                      * (pre-CMD_DJ_SHAFT); the audio position
                                      * is servoed onto the accumulated angle */

/* Board A→C: + deck(1).  Re-latch the disc→file mapping at the CURRENT frame
 * without touching the oscillator.
 *
 * Needed for background playback: the Turntable keeps streaming while the
 * user is in another mode, so the stream advances while the platter (and its
 * angle reports) does not.  Without a re-anchor the position servo would see
 * the whole background interval as error and yank the stream backwards on the
 * first report after returning to the page. */
#define CMD_DJ_REANCHOR        0x8E

/* Board A→C: + deck(1) + angle_cdeg(2 BE, 0..35999) + rate_ddeg_s(2 BE,
 * signed, 0.1 deg/s).
 *
 * Raw platter shaft telemetry: the M1 fields of Board B's
 * CMD_SHAFT_TELEMETRY, relayed unchanged (same units, still ABSOLUTE).
 *
 * Board A owns WHEN the platter is in control of the deck (Turntable page
 * active, browser/overlay closed, motor spun up), so it only relays while
 * that holds.  Board C owns WHAT the motion means: velocity smoothing,
 * deg/s → rate, the stop dwell/crawl, direction and the disc→file position
 * servo all live next to the stream they drive.  A missing frame costs one
 * 2 ms sample, never an offset. */
#define CMD_DJ_SHAFT           0x8F

/* ── MIDI / USB Out (Board A ⇄ C) ──────────────── */
#define CMD_MIDI_CC            0x62  /* + cc(1) + value(1) — CC to the hosts    */
#define CMD_MIDI_CFG           0x7C  /* + flags(1): bit0 BLE, bit1 USB + channel(1) */
#define CMD_MIDI_HID           0x7D  /* + kind(1) + dx(1,signed) + dy(1,signed) */
#define CMD_MIDI_STATUS_REQ    0x7E  /* A→C: request a status frame               */
#define CMD_MIDI_STATUS        0x7F  /* C→A: + ble(1)+usb(1)+adv(1)+conn(1)+
                                        mounted(1)+ch(1)+notes(2)               */
/* C→A: + source(1) + msg(1..3).  One MIDI message received from a host:
 * a channel message (note, CC, program change, bend…), system common or
 * real-time byte, already parsed and validated on Board C.  source: 0 = USB,
 * 1 = BLE.  Active Sensing is not forwarded, and SysEx stays on Board C
 * (it answers Device Inquiry itself).  Board A owns what each one does. */
#define CMD_MIDI_IN            0x8F
#define MIDI_IN_SRC_USB        0
#define MIDI_IN_SRC_BLE        1
/* The Power In port, whose MIDI Board A relays (CMD_RELAY_TO_C).  Never with
 * MIDI Clock, Start or Stop: they do not cross. */
#define MIDI_IN_SRC_POWER_IN   2
#define MIDI_IN_SRC_COUNT      3
#define CMD_MIDI_PC            0x90  /* A→C: + program(1) — Program Change to the hosts */

/* A→C: + program(1), 0-127 — send a MIDI Program Change to the hosts, so a
 * controller or DAW follows the patch Free Play has loaded. */
#define CMD_MIDI_PC            0x90

/* A→C: + lsb(1) + msb(1), 7 bits each (8192 = centre, as CMD_PITCH_BEND) —
 * send a MIDI Pitch Bend to the hosts.  Sent only for the unit's own bend
 * control, never for a bend that came in from a host, so a host that echoes
 * what it receives cannot start a loop. */
#define CMD_MIDI_BEND          0x94

/* ── Host tunnel (MD-7 SysEx) ──────────────────────
 * The editor's SysEx protocol (sound engine doc/sysex_implementation.md):
 * Board C owns the MIDI endpoints and the SD card; requests about Board A's
 * state go across these, without the F0…F7 framing.  Every byte of a body is
 * 7-bit.  A body must fit one frame (MD7_HOST_BODY_MAX), except notices
 * sent in pieces (CMD_HOST_RSP_PART). */
#define MD7_HOST_BODY_MAX      127

/* C→A: + source(1) + body: seq(1) + cmd(1) + payload(N).  source is
 * MIDI_IN_SRC_USB, _BLE or _POWER_IN.  Board C also sends HELLO (cmd 0x01,
 * no payload) on its own to learn Board A's version. */
#define CMD_HOST_REQ           0x91

/* A→C: + source(1) + body.  A reply: seq(1, copied) + cmd+0x40(1) +
 * status(1) + payload(N).  A notice: seq(1) = 0 + cmd(1, 0x70-0x7F) +
 * payload(N); source is ignored and it goes to the USB or Power In host that
 * last asked about it.  The reply to
 * Board C's HELLO carries status + Board A's version (major, minor, patch).
 * Board C answers the host NAK busy if a reply takes over 200 ms. */
#define CMD_HOST_RSP           0x92

/* ── Parameters over the tunnel (MD-7 SysEx §5) ────
 * Bodies are <seq> <cmd> <payload>, as CMD_HOST_REQ/RSP carry them.  s14 is
 * value + 8192 in two 7-bit bytes, low first.  Board A owns every value.
 *   GET      page, id           -> status, page, id, s14
 *   SET      page, id, s14      -> status, page, id, s14 applied (clamped)
 *   DUMP     page, first id     -> status, page, count, count x (id, s14),
 *                                  next id (MD7_HOST_DUMP_DONE when done)
 *   CHANGED  notice: page, id, s14 */
#define MD7_HOST_PARAM_GET     0x10
#define MD7_HOST_PARAM_SET     0x11
#define MD7_HOST_PARAM_DUMP    0x12
#define MD7_HOST_PARAM_CHANGED 0x70
#define MD7_HOST_DUMP_DONE     0x7F

/* Board A -> C only, sent with the reply to Board C's HELLO: a CMD_HOST_RSP
 * of source(1) + seq 0 + MD7_HOST_CAPS + caps_lo(1) + caps_hi(1), 7 bits
 * each, holding the HELLO capability bits that depend on Board A's build.
 * Board C keeps it to itself.  Older Board C firmware ignores it (seq 0 and a
 * command below the notices). */
#define MD7_HOST_CAPS          0x01
#define MD7_HOST_CAP_PARAMS    0x04
#define MD7_HOST_CAP_SCREEN_STATE 0x08
#define MD7_HOST_CAP_SCREEN_TILES 0x10
#define MD7_HOST_CAP_PAGES_2_3 0x20   /* the MIDI and volume pages */

/* ── Screen mirror over the tunnel (MD-7 SysEx §7) ──
 *   SUBSCRIBE  flags (MD7_SCREEN_*; 0 stops) -> status.  Turning tiles on,
 *              or asking again with tiles on, sends one whole frame.
 *   STATE      notice: mode, page, row (0x7F = none), blob of UTF-8 text
 *   TILE       notice: u14 frame, u14 x, y, width, height, format, blob, crc
 * Board C also sends SUBSCRIBE itself, with seq 0 and flags 0 and wanting no
 * reply, when the USB host has gone quiet for 3 s (spec §4), so Board A
 * stops streaming to nobody.  Notices longer than one frame cross as
 * CMD_HOST_RSP_PART. */
#define MD7_HOST_SCREEN_SUBSCRIBE 0x18
/* MODE_SET: mode (as in STATE) -> status, mode.  Switches after the reply, as
 * releasing Fn does.  not-found for a mode the Fn menu doesn't list, busy
 * while the menu, a card sync, calibration or diagnostics is running. */
#define MD7_HOST_MODE_SET      0x19
#define MD7_HOST_SCREEN_STATE  0x71
#define MD7_HOST_SCREEN_TILE   0x72
#define MD7_SCREEN_STATE       0x01   /* SUBSCRIBE flags */
#define MD7_SCREEN_TILES       0x02
#define MD7_SCREEN_DRAW        0x04   /* objects instead of pixels: TILEs of
                                         * FMT_DRAW; wins over TILES */
#define MD7_SCREEN_NO_ROW      0x7F
#define MD7_SCREEN_FMT_RAW     0      /* RGB565 little-endian, row by row     */
#define MD7_SCREEN_FMT_PALETTE 1      /* draft format, not sent               */
#define MD7_SCREEN_FMT_RUNS    2      /* palette + runs with long-run escape  */
#define MD7_SCREEN_FMT_DRAW    3      /* objects (md7_display screen_draw.h)  */

/* A→C: one piece of a notice body too long for one CMD_HOST_RSP:
 * + flags(1) + up to MD7_HOST_PART_MAX body bytes, all 7-bit.  flags: bit 0
 * first piece, bit 1 last piece, bits 2-6 a counter that goes up by one per
 * piece across all messages, so Board C notices a lost piece and drops that
 * message.  The pieces joined are a body as CMD_HOST_RSP carries it (seq 0 +
 * cmd + payload), for the USB host, at most MD7_HOST_LONG_BODY_MAX bytes. */
#define CMD_HOST_RSP_PART      0x98
#define MD7_HOST_PART_FIRST    0x01
#define MD7_HOST_PART_LAST     0x02
#define MD7_HOST_PART_COUNT_SHIFT 2
#define MD7_HOST_PART_MAX      64
#define MD7_HOST_LONG_BODY_MAX 504    /* + header (5) + F7 = 510 < 512 */

/* ── MIDI relay for the Power In port ──────────────
 * Board A owns that port, Board C the editor's protocol.  Board A passes
 * complete MD-7 SysEx messages (F0 7D 4D 37 … F7) to Board C, which answers
 * them as source MIDI_IN_SRC_POWER_IN, and sends the replies and notices back
 * to the computer.  Either way: + flags(1) + up to MD7_RELAY_PART_MAX message
 * bytes, F0 and F7 included.  Flags are those of CMD_HOST_RSP_PART, with a
 * counter for each direction.  A lost piece drops its message; the host
 * resends.  Splitting, joining and pacing: md7_relay.h.
 *
 * A channel message (80-EF, 2 or 3 bytes, no running status) travels in the
 * same commands as it is: its first byte is 80 or more, and flags never are.
 * It may come between the pieces of a SysEx message and does not count. */
#define CMD_RELAY_TO_C         0x9A
#define CMD_RELAY_TO_A         0x9B
#define MD7_RELAY_PART_MAX     120
#define MD7_RELAY_MSG_MAX      512    /* MD7_SYSEX_MAX_MSG on Board C */

/* ── USB ports released for the firmware updater ───
 * Board A→C: + enabled(1).  Board C's Data port can only be either its USB
 * role (audio host or MIDI+HID device) or the USB-Serial-JTAG console that
 * the web updater flashes.  enabled=1 makes Board C boot with both USB roles
 * off, leaving the console up, without touching the saved roles; enabled=0
 * returns to the saved role.  Either answer reboots Board C, and the state
 * is kept in NVS so it survives the updater's flash and reset.  Board A
 * sends 1 when Settings → Firmware opens and 0 when it closes or at boot. */
#define CMD_USB_UPDATE_MODE    0x9C

/* ── Per-source output gain (Board A→C) ───
 * + source(1) + gain(2, big-endian).  gain is a linear Q15 multiplier:
 * 0x0000 = silence, 0x7FFF = unity.  The hardware output stage stays at
 * full scale; source 0 scales the synth/sampler/looper buses and source 1
 * scales the Turntable's DJ deck bus, so a background WAV keeps its own
 * Turntable-mode volume while another mode's volume knob is turned. */
#define CMD_SET_SOURCE_GAIN    0x9D
#define SRC_GAIN_SYNTH         0
#define SRC_GAIN_DECK          1

/* Parameter pages and ids.  Ids are the wire contract: add at the end. */
#define MD7_PAGE_SOUND         0   /* Free Play sound */
#define MD7_PAGE_SETTINGS      1
#define MD7_PAGE_MIDI          2   /* the MIDI / USB page */
#define MD7_PAGE_VOLUMES       3   /* of the mode showing, per output */
#define MD7_PAGE_LOOPER        4   /* Drum Looper; settable while it shows */

typedef enum {
    MD7_SOUND_BEND = 0,            /* -127..127, 0 = centre, stays until set */
    MD7_SOUND_MOD,                 /* 0..127, as is all below unless noted   */
    MD7_SOUND_CUTOFF,
    MD7_SOUND_RESONANCE,
    MD7_SOUND_FILTER_ENV,
    MD7_SOUND_KEY_TRACK,
    MD7_SOUND_FILTER_TYPE,         /* 0=LP12, 1=LP24, 2=BP, 3=HP */
    MD7_SOUND_VIBRATO,
    MD7_SOUND_ATTACK,
    MD7_SOUND_DECAY,
    MD7_SOUND_SUSTAIN,
    MD7_SOUND_RELEASE,
    MD7_SOUND_PATCH,               /* 0..359 */
    MD7_SOUND_OCTAVE,              /* -2..2 */
    MD7_SOUND_ARP_BPM,             /* 40..240 */
    MD7_SOUND_COUNT
} md7_sound_param_t;

typedef enum {
    MD7_SETTING_USB_AUDIO = 0,     /* 0/1, reboots Board C */
    MD7_SETTING_DUAL_OUT,          /* 0/1 */
    MD7_SETTING_LED_BRIGHTNESS,    /* 0..100 */
    MD7_SETTING_MIC_GAIN,          /* 0..100 */
    MD7_SETTING_COUNT
} md7_setting_param_t;

typedef enum {
    MD7_MIDI_BLUETOOTH = 0,        /* 0/1, only while USB is off            */
    MD7_MIDI_USB,                  /* 0/1, only while Bluetooth is off;
                                    * reboots Board C                       */
    MD7_MIDI_CHANNEL,              /* 1..16                                 */
    MD7_MIDI_M0_FEEL,              /* 0..4, the page's disc laws, M0        */
    MD7_MIDI_M0_FEATURE,           /* 0..4, what the disc sends a PC        */
    MD7_MIDI_M1_FEEL,
    MD7_MIDI_M1_FEATURE,
    MD7_MIDI_COUNT
} md7_midi_param_t;

typedef enum {
    MD7_VOLUME_SPEAKER = 0,        /* 0..100, of the mode showing */
    MD7_VOLUME_HEADPHONE,
    MD7_VOLUME_USB,
    MD7_VOLUME_COUNT
} md7_volume_param_t;

/* Runs of ids: a run's step or voice n (from 0) is its first id + n. */
#define MD7_LOOPER_STEPS       16
#define MD7_LOOPER_VOICES      7
typedef enum {
    MD7_LOOPER_STEP = 0,           /* 0..127: bit v = voice v plays here    */
    MD7_LOOPER_PLAYING = MD7_LOOPER_STEP + MD7_LOOPER_STEPS,     /* 0/1     */
    MD7_LOOPER_BPM,                /* 60..400                               */
    MD7_LOOPER_SOUND,              /* 0..20 built-in drum, 258..359 user
                                    * slot; anything else changes nothing   */
    MD7_LOOPER_VOLUME = MD7_LOOPER_SOUND + MD7_LOOPER_VOICES,    /* 0..127  */
    MD7_LOOPER_PAN = MD7_LOOPER_VOLUME + MD7_LOOPER_VOICES,      /* 0..127  */
    MD7_LOOPER_PITCH = MD7_LOOPER_PAN + MD7_LOOPER_VOICES,       /* -12..12 */
    MD7_LOOPER_SWING = MD7_LOOPER_PITCH + MD7_LOOPER_VOICES,     /* 50..75 %:
                                    * the first 16th's share of each pair   */
    MD7_LOOPER_COUNT
} md7_looper_param_t;

/* Card sync session: + state(1).
 * C→A: ACTIVE at SYNC_BEGIN (Board A shows "Syncing..."), ENDED when the
 * session is over (Board A reloads sample slots and the kit).
 * A→C: CANCELLED, the user pressed a key. */
#define CMD_HOST_SYNC          0x93
#define MD7_SYNC_ENDED         0
#define MD7_SYNC_ACTIVE        1
#define MD7_SYNC_CANCELLED     2

#define CMD_USB_HEADSET_REPORT 0x8B  /* Board C→A: len(1)+raw HID report+USB volume(1) */
#define CMD_VU_STREAM          0x5C  /* Board A→C: + enabled(1) — start/stop the 30 Hz VU feed */
#define CMD_VU_LEVEL           0x5D  /* Board C→A: + level(1): AMY output peak 0-100 (log-mapped) */
#define CMD_WAVE_STREAM        0x5E  /* Board A→C: + enabled(1) — start/stop the 30 Hz waveform feed */
#define CMD_WAVE_DATA          0x5F  /* Board C→A: 128 signed 8-bit samples (left ch, trigger-aligned) */
#define CMD_SAMPLER_MODE       0x60  /* Board A→C: + enabled(1) + bank(1): 0xFF = last loaded
                                      * SD WAV — note on/off play the sample (file-backed
                                      * PCM, pitched from C4) instead of the AMY patch */
#define CMD_SAMPLER_KIT        0x61  /* Board A→C: + 13×{slot_lo(1),slot_hi(1),bank(1)} = 39 bytes;
                                      * slot 0xFFFF = no slot, bank 0xFF = default bank */

/* ── Beat & Sampler · slot records / waveform / trim ── */
#define CMD_SLOT_SET           0x6A  /* Board A→C: + slot(2) + fname_len(1) + fname(N) — set a slot's
                                      * WAV FILE RECORD (probe header only; NO bank is opened) */
#define CMD_SLOT_SET_RESP      0x6B  /* Board C→A: + slot(2) + ok(1) */
#define CMD_SLOT_LIST_REQ      0x6C  /* Board A→C: no payload — list all populated slot file records */
#define CMD_SLOT_LIST_RESP     0x6D  /* Board C→A: + total(1)+idx(1)+slot(2)+name_len(1)+name(N);
                                      * one frame per populated slot; total=0 = no slot records */
#define CMD_SLOT_BANK_LOAD     0x6E  /* Board A→C: + slot(2) + bank(1) — open the slot's file record
                                      * into a WAV bank; the FULL file name is resolved from
                                      * load_info.json (never sent over the wire) */
#define CMD_SLOT_BANK_LOAD_RESP 0x6F /* Board C→A: + slot(2) + bank(1) + ok(1) */
#define CMD_KIT_GET            0x70  /* Board A→C: no payload — read the key→slot kit from the
                                      * SD manifest (load_info.json is the single truth) */
#define CMD_KIT_GET_RESP       0x71  /* Board C→A: + ok(1) + 13×slot(2); ok=0 = not restored yet */
#define CMD_KIT_SET            0x72  /* Board A→C: + 13×slot(2) — persist the kit into the SD manifest */
#define CMD_KIT_SET_RESP       0x73  /* Board C→A: + ok(1) */
#define CMD_MIC_REC            0x74  /* Board A→C: + action(1): 1=start, 0=stop, 2=status, 3=clear result,
                                      * 4=cancel+delete */
#define CMD_MIC_RESP           0x75  /* Board C→A: + state(1)+level(1)+peak(1)+secs(2)+name_len(1)+name(N) */
#define CMD_SET_MIC_VOL        0x76  /* Board A→C: + gain_pct(1): USB mic input gain 0-100 */
#define CMD_SLOT_PITCH_SET     0x77  /* Board A→C: +slot(2)+semi(1)+cents(1) — base pitch tune (JSON) */
#define CMD_SLOT_PITCH_SET_RESP 0x78 /* Board C→A: +slot(2)+ok(1) */
#define CMD_SLOT_PATCH_ARM      0x79 /* Board A→C: +slot(2) — decode the slot's WAV into a RAM
                                      * PCM preset and arm the patch sampler (polyphonic) */
#define CMD_SLOT_PATCH_ARM_RESP 0x7A /* Board C→A: +slot(2)+ok(1) */
#define CMD_SEQ_NOTE            0x7B /* Board A→C: +step(1)+pattern_len(1)+note(1)+vel(1)
                                      * +dur_steps(1)+target(1)+tag(1)+tag_off(1) — schedule a
                                      * sequencer-page note (target: 0=GM drums, 1=current melodic,
                                      * 2=patch sampler). dur_steps=0 → no note-off (drums). */
/* ── Sequencer track channels (4-track sequencer) ──
 * Each track is an independent sound channel on Board C:
 *   NOTES   — one factory patch per track, played via a per-track synth
 *   SAMPLER — per-key sources (user WAV slot or built-in drum sample) */
#define CMD_SEQ_TRK_SETUP       0x80 /* Board A→C: + track(1) + type(1) + patch_lo(1) + patch_hi(1)
                                      *   type: SEQ_TRACK_NOTES / SEQ_TRACK_SAMPLER */
#define CMD_SEQ_TRK_KIT         0x81 /* Board A→C: + track(1) + 13×{kind(1),val_lo(1),val_hi(1),bank(1)}
                                      *   kind: SEQ_KIT_*; WAV: val=slot, bank; DRUM: val=drum note */
#define CMD_SEQ_TRK_NOTE        0x82 /* Board A→C: + track(1) + on(1) + note(1) + vel(1) */
#define CMD_SEQ_TRK_PARAM       0x83 /* Board A→C: + track(1) + param(1) + value(1)
                                      *   param: SEQ_TRK_PARAM_* */
/* ── Drum Looper per-voice mixer ──
 * Every looper voice owns a dedicated PCM drum synth on Board C, so pitch and
 * pan can be set per voice (AMY only supports them per synth).  Volume stays
 * on the trigger's velocity, scaled here in Board A. */
#define CMD_LOOPER_VOICE_NOTE   0x87 /* Board A→C: + voice(1) + drum_note(1) + vel(1) */
#define CMD_LOOPER_VOICE_FX     0x88 /* Board A→C: + voice(1) + pan(1, 0..127) +
                                      *   pitch(1, semitones +24; 24 = 0) —
                                      *   voice = 0xFF sets the looper-active flag
                                      *   (pan byte: 1 = on, 0 = off) so the shared
                                      *   track-3 sampler only takes the looper FX
                                      *   while the looper page owns it */
#define CMD_SET_DUAL_OUT        0x89 /* Board A→C: + enabled(1) — 1 keeps the speaker
                                      *   amp on while headphones are plugged so both
                                      *   outputs play; 0 restores speaker muting */
/* ── Fast shaft telemetry (Board B → Board A) ──
 * The Turntable's scratch path cannot wait for the 5 ms CMD_MOTOR_STATUS, so
 * this frame carries just the two shaft angles and their rates on a 2 ms
 * cadence.  Two properties matter:
 *
 *   ABSOLUTE, not a delta — a dropped or late frame costs one sample instead
 *   of permanently offsetting the disc→file mapping, because the next frame
 *   states the true position again.
 *   RATE from Board B's FOC observer — direction-corrected and already clean,
 *   so the consumer no longer differences a quantised angle and re-filters it.
 *
 *   + mask(1)                        bit0 = M0, bit1 = M1
 *   + per set bit, in mask order:    angle_cdeg(2 BE)    0..35999, 0.01°
 *                                    rate_ddeg_s(2 BE)  signed, 0.1°/s
 *
 * Both values are in the USER frame (see motor_control_b.cpp), like
 * CMD_MOTOR_STATUS, so phase-wired variants report identical numbers.
 * 9 data bytes → 13 on the wire; at 2 ms and 460800 baud that is 14% of the
 * link on top of the status frame's 6.5%. */
#define CMD_SHAFT_TELEMETRY     0x8C

/* ── Factory diagnostics (Settings → Diagnostics) ── */
#define CMD_FW_VERSION          0x8D /* Board A→B and Board A→C: no payload.
                                      * Reply, same command:
                                      *   + major(1) + minor(1) + patch(1)
                                      * Each board reports its own build so the
                                      * diagnostics page can show all three.
                                      * Bump FW_VERSION_* in that board's
                                      * fw_version.h on every release. */
#define CMD_DIAG_CODEC          0x84 /* Board A→C: no payload — codec register readback
                                      *   Board C→A: + ok(1) + 4×{reg(1),val(1)} */
#define CMD_DIAG_TONE           0x85 /* Board A→C: + freq_lo(1)+freq_hi(1)+dur_10ms(1) —
                                      *   speaker test tone on the local DAC
                                      *   Board C→A: + ok(1)+peak_hi(1)+peak_lo(1)+usb(1) */
#define CMD_DIAG_SD             0x86 /* Board A→C: + size_kb(1, 4 KB units, 0=default) —
                                      *   SD read/write speed test with read-back verify
                                      *   Board C→A: + mounted(1)+ok(1)+wr_kbps(2)+
                                      *   rd_kbps(2)+size_kb(2)+verified(1)+free_mb(2) */
/* ── Beat & Sampler · slot info / waveform / trim ── */
#define CMD_SLOT_INFO          0x64  /* Board A→C: + slot_lo(1) + slot_hi(1) — query a slot's WAV info */
#define CMD_SLOT_INFO_RESP     0x65  /* Board C→A: + slot(2)+ok(1)+rate_hz(4)+ch(1)+frames(4)+dur_ms(4)+trim_start(4)+trim_end(4) = 24B */
#define CMD_WAVEFORM           0x66  /* Board A→C: + slot(2) + buckets(1) — request min/max envelope */
#define CMD_WAVEFORM_RESP      0x67  /* Board C→A: + seq(1)+total(1)+n(1)+n×(min,max int8) — streamed chunks */
#define CMD_TRIM_SET           0x68  /* Board A→C: + slot(2) + start(4) + end(4) — save trim range (frames) */
#define CMD_TRIM_SET_RESP      0x69  /* Board C→A: + slot(2) + ok(1) */

/* AMY patch bank size (0-127 Juno-6, 128-255 DX7, 256 dpwe piano, 257 amyboard).
 * Was a private #define in Board A's mode_freeplay.c AND Board C's
 * amy_bridge.cpp — both must agree, so it lives here.  Distinct from
 * sound_fx_t below, which is the 25-entry sound-FX menu. */
#define NUM_PATCHES            258

#define DJ_MIX_CROSSFADER      0x00
#define DJ_MIX_MASTER          0x01
#define DJ_MIX_EQ_TILT         0x02
#define CMD_ACK_KEYPRESS       0xFD  /* Board C → A: ack for note on/off, + note(1) (legacy, deprecated) */

/* ── MIDI clock and transport (Board A ⇄ C) ───────
 * Board C owns the clock: the AMY sequencer lives there and beat pulses
 * (CMD_BEAT_PULSE) already carry its time to Board A, so Board A never sees
 * a clock tick.  A MIDI Clock byte (F8) from a host is consumed on Board C
 * and is NOT forwarded in CMD_MIDI_IN.  Start, Continue and Stop (FA, FB,
 * FC) are still forwarded there, so Board A can start and stop its page.
 *
 * Ids 0xA0-0xA2 are chosen clear of every id in use or in an open branch. */

/* A→C: + mode(1) — where tempo comes from.
 *   MD7_CLOCK_INTERNAL  the unit's own clock; sends nothing
 *   MD7_CLOCK_SEND      the unit's own clock, and send MIDI Clock, Start and
 *                       Stop to the hosts while a page is playing
 *   MD7_CLOCK_EXTERNAL  follow MIDI Clock from a host; sends nothing
 * Board C starts in MD7_CLOCK_INTERNAL, so Board A sends this after a Board C
 * reboot (as for CMD_MIDI_CFG).  Any other value is treated as internal. */
#define CMD_MIDI_CLOCK_MODE    0xA0
#define MD7_CLOCK_INTERNAL     0
#define MD7_CLOCK_SEND         1
#define MD7_CLOCK_EXTERNAL     2

/* A→C: + action(1) + align(1) — Board A's page has started or stopped
 * playing, for the hosts to follow (MD7_CLOCK_SEND only; ignored otherwise).
 * action: MD7_TRANSPORT_START or MD7_TRANSPORT_STOP.  For a start, `align` is
 * the number of PPQ-48 ticks between the steps on which the page can begin
 * (step ticks × steps per beat the page waits for); Board C sends Start on
 * the next tick that is a multiple of it, the same tick on which the page
 * fires its first step, so the host and the page start together. */
#define CMD_MIDI_TRANSPORT     0xA1
#define MD7_TRANSPORT_STOP     0
#define MD7_TRANSPORT_START    1

/* C→A: + state(1) + bpm(2, little-endian) — what the external clock is
 * doing.  Sent when the state changes, and while locked when the tempo has
 * moved by 1 BPM or more (at most about 4 a second).  bpm is the tempo Board C
 * is running at: the followed tempo when locked, and the last followed tempo
 * when lost (Board C keeps playing at it on its own clock), else 0. */
#define CMD_MIDI_CLOCK_STATE   0xA2
#define MD7_CLOCK_STATE_OFF    0   /* not following (mode is not external) */
#define MD7_CLOCK_STATE_WAIT   1   /* following, no clock yet: internal tempo */
#define MD7_CLOCK_STATE_LOCKED 2   /* following the host's clock */
#define MD7_CLOCK_STATE_LOST   3   /* the clock stopped: internal, last tempo */

/* ── Sequencer track channel enums ─────────────── */
#define SEQ_TRK_COUNT     4
#define SEQ_TRK_KEYS      13   /* C4..B4 + C-HIGH */

typedef enum {
    SEQ_TRACK_NOTES = 0,       /* one factory patch per track */
    SEQ_TRACK_SAMPLER = 1,     /* per-key WAV slot / drum sample */
    SEQ_TRACK_OFF = 0xFF       /* release the track's synth (mode exit) */
} seq_track_type_t;

typedef enum {
    SEQ_KIT_NONE = 0,          /* key silent */
    SEQ_KIT_WAV  = 1,          /* val = user WAV slot (258..359), bank = loaded bank */
    SEQ_KIT_DRUM = 2           /* val = GM drum note */
} seq_kit_kind_t;

typedef enum {
    SEQ_TRK_PARAM_ATK = 0,     /* ADSR attack 0..127 */
    SEQ_TRK_PARAM_LPF = 1,     /* low-pass cutoff 0..127 */
    SEQ_TRK_PARAM_HPF = 2,     /* high-pass cutoff 0..127 */
    SEQ_TRK_PARAM_PITCH = 3,   /* reserved (Board A transposes NOTES tracks) */
    SEQ_TRK_PARAM_REL = 4,     /* ADSR release 0..127 */
    SEQ_TRK_PARAM_PAN = 5,     /* pan 0..127, 64 = centre */
    SEQ_TRK_PARAM_VOL = 6      /* track volume 0..127, 127 = full */
} seq_trk_param_t;

/* ── Enums ──────────────────────────────────────── */
typedef enum {
    PRESET_ANALOG = 0,
    PRESET_FM,
    PRESET_SAMPLER
} sound_preset_t;

typedef enum {
    MOTOR_MODE_DETENT = 0,
    MOTOR_MODE_FREE_SPIN,
    MOTOR_MODE_SPRING_RETURN,
    MOTOR_MODE_END_STOP,
    /* Click landmarks without a positioning spring: the knob turns freely
     * and rests wherever it is left, but ticks once per detent. */
    MOTOR_MODE_HAPTIC_CLICKS,
    /* Detents with the soft "fine spacing" spring + click model at any
     * count.  The stiff spring law hunts once the cells get small, so a
     * mid-count knob (e.g. 36) needs the fine model to sit still. */
    MOTOR_MODE_FINE_DETENT
} motor_mode_t;

typedef enum {
    LOOPER_RECORD = 0,
    LOOPER_PLAY,
    LOOPER_STOP,
    LOOPER_OVERDUB,
    LOOPER_CLEAR
} looper_action_t;

/* CMD_SET_PARAM parameter IDs.  This table is the wire contract: Board A is
 * the only sender and Board C the only consumer, so A's numbering wins.
 *
 * 0x08-0x0B are A-side motor/arp assignments.  Board C's deleted header
 * called those slots QUICK_DAMP_VALUE / QUICK_DAMP_THRES /
 * MODULATION_DEPTH / SOUND_C1 and shifted SOUND_C1/C2 to 0x0B/0x0C, so a
 * CMD_SET_PARAM(PARAM_SOUND_C1) would have set C2 on the far end.  None of
 * those six legacy names was ever referenced by Board C code (only defined),
 * and Board A never sends 0x08-0x0D, so the divergence was latent — dropping
 * them here removes the trap. */
typedef enum {
    PARAM_VOLUME          = 0x00,
    PARAM_FX_TYPE         = 0x01,
    PARAM_FX_MIX          = 0x02,
    PARAM_FX_TIME         = 0x03,
    PARAM_FX_FEEDBACK     = 0x04,
    PARAM_FX_RATE         = 0x05,
    PARAM_FILTER_CUTOFF   = 0x06,
    PARAM_FILTER_RES      = 0x07,
    PARAM_MOTOR0_ASSIGN   = 0x08,
    PARAM_MOTOR1_ASSIGN   = 0x09,
    PARAM_ARP_MODE        = 0x0A,
    PARAM_ARP_OCTAVES     = 0x0B,
    PARAM_SOUND_C1        = 0x0C,
    PARAM_SOUND_C2        = 0x0D,
    PARAM_VIBRATO         = 0x0E,   /* 0 = off, else vibrato depth */
    PARAM_ADSR_ATTACK     = 0x0F,
    PARAM_ADSR_DECAY      = 0x10,
    PARAM_ADSR_SUSTAIN    = 0x11,
    PARAM_ADSR_RELEASE    = 0x12,
    PARAM_FILTER_TYPE     = 0x13,   /* 0=LP12, 1=LP24, 2=BP, 3=HP */
    PARAM_FILTER_ENV      = 0x14,   /* eg0 → cutoff depth */
    PARAM_FILTER_KBD      = 0x15,   /* key tracking */
    PARAM_FILTER_MOD      = 0x16,   /* LFO → cutoff depth */
    /* Free Play part mix from a MIDI host (CC7, CC11, CC10), 0..127 each.
     * They scale the synth bus before the unit's own volume, so the volume
     * control on the unit is left alone.  127/127/64 is neutral. */
    PARAM_PART_VOLUME     = 0x17,   /* CC7, squared law */
    PARAM_PART_EXPRESSION = 0x18,   /* CC11, squared law, multiplies CC7 */
    PARAM_PART_PAN        = 0x19    /* CC10, 0 = left, 64 = centre, 127 = right */
} param_id_t;

/* ── Semantic aliases for common effect parameters   */
#define I2C_PARAM_MASTER_VOLUME     PARAM_VOLUME
#define I2C_PARAM_REVERB            PARAM_FX_MIX        /* wet/dry for reverb */
#define I2C_PARAM_CHORUS            PARAM_FX_RATE       /* chorus rate */
#define I2C_PARAM_DELAY             PARAM_FX_TIME       /* delay time */
#define I2C_PARAM_FILTER_CUTOFF     PARAM_FILTER_CUTOFF
#define I2C_PARAM_FILTER_RESONANCE  PARAM_FILTER_RES

typedef enum {
    ASSIGN_FILTER_CUTOFF  = 0,
    ASSIGN_FILTER_RES,
    ASSIGN_FX_MIX,
    ASSIGN_FX_TIME,
    ASSIGN_VOLUME,
    ASSIGN_BPM,
    ASSIGN_ARP_RATE,
    ASSIGN_NONE
} motor_assign_t;

typedef enum {
    CHORD_MAJOR = 0,
    CHORD_MINOR,
    CHORD_DIM,
    CHORD_AUG
} chord_quality_t;

typedef enum {
    EFFECT_REVERB = 0,
    EFFECT_DELAY,
    EFFECT_CHORUS,
    EFFECT_FILTER,
    EFFECT_TREMOLO,
    EFFECT_FLANGER
} effect_type_t;

/* ── Sound Effect IDs (for CMD_SET_SOUND_FX) ─────── */
typedef enum {
    /* ── Engine: MultiSawSynth (detuned oscillator stack) ── */
    SOUND_FX_MULTISAW_SAW        = 0,
    SOUND_FX_MULTISAW_SINE       = 1,
    SOUND_FX_MULTISAW_TRIANGLE   = 2,
    SOUND_FX_MULTISAW_SQUARE     = 3,
    /* ── Engine: FmSynth (4-op YM2612-style FM) ── */
    SOUND_FX_FMSYNTH_EPIANO      = 4,
    SOUND_FX_FMSYNTH_BELL        = 5,
    /* ── Engine: ML_EPiano (physical-model timbres) ── */
    SOUND_FX_EPIANO_PIANO        = 6,
    SOUND_FX_EPIANO_STRINGS      = 7,
    /* ── Engine: MultiSawSynth (hybrid patches) ── */
    SOUND_FX_MULTISAW_JUNO_POLY  = 8,
    /* ── Engine: ML_EPiano (physical-model) ── */
    SOUND_FX_EPIANO_FLUTE        = 9,
    /* ── Engine: EasySynth (wavetable / polyphonic) ── */
    SOUND_FX_EASYSYNTH_BRASS     = 10,
    /* ── Engine: ML_EPiano ── */
    SOUND_FX_EPIANO_OCEAN_PAD    = 11,
    /* ── Engine: EasySynth ── */
    SOUND_FX_EASYSYNTH_CLARINET  = 12,
    /* ── Engine: ML_EPiano ── */
    SOUND_FX_EPIANO_WURLI        = 13,
    SOUND_FX_EPIANO_VOX_AHH      = 14,
    /* ── Engine: EasySynth ── */
    SOUND_FX_EASYSYNTH_VIBRAPHONE = 15,
    /* ── Engine: ML_EPiano ── */
    SOUND_FX_EPIANO_ACOUSTIC     = 16,
    /* ── Engine: EasySynth ── */
    SOUND_FX_EASYSYNTH_HARP      = 17,
    /* ── Engine: ML_EPiano ── */
    SOUND_FX_EPIANO_HUMMING      = 18,
    /* ── Engine: MultiSawSynth (aggressive / percussive) ── */
    SOUND_FX_MULTISAW_ROBBO      = 19,
    SOUND_FX_MULTISAW_SHUTTER    = 20,
    SOUND_FX_MULTISAW_SAWSQUARE  = 21,
    /* ── Engine: Organ (tonewheel drawbar engine) ── */
    SOUND_FX_ORGAN_JAZZ          = 22,
    SOUND_FX_ORGAN_FULL          = 23,
    SOUND_FX_ORGAN_SOFT          = 24,
    SOUND_FX_COUNT
} sound_fx_t;
