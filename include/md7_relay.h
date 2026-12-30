/*
 * md7_relay.h — splitting, joining and pacing for the Power In MIDI relay
 * (CMD_RELAY_TO_C, CMD_RELAY_TO_A in md7_protocol.h).
 *
 * Both boards do both, so there is one copy, as for md7_uart_frame.h.  No
 * ESP-IDF here: md7_display's test/host runs it.
 */
#ifndef MD7_RELAY_H
#define MD7_RELAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "md7_protocol.h"
#include "md7_uart_frame.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MD7_RELAY_DATA_MAX   (1 + MD7_RELAY_PART_MAX)   /* flags + piece */
#define MD7_RELAY_BAUD       460800

/** A whole SysEx message: F0, 7-bit bytes, F7. */
static inline bool md7_relay_valid(const uint8_t *msg, size_t len)
{
    if (!msg || len < 2 || len > MD7_RELAY_MSG_MAX) return false;
    if (msg[0] != 0xF0 || msg[len - 1] != 0xF7) return false;
    for (size_t i = 1; i + 1 < len; i++) {
        if (msg[i] & 0x80) return false;
    }
    return true;
}

/** A whole channel message, which travels as it is.  Ask before joining. */
static inline bool md7_relay_is_short(const uint8_t *data, size_t n)
{
    if (!data || n < 2 || data[0] < 0x80 || data[0] >= 0xF0) return false;
    if (n != ((data[0] & 0xE0) == 0xC0 ? 2u : 3u)) return false;
    for (size_t i = 1; i < n; i++) {
        if (data[i] & 0x80) return false;
    }
    return true;
}

/* ── Splitting ─────────────────────────────────── */

/**
 * Writes the piece that starts at *off into out (MD7_RELAY_DATA_MAX bytes),
 * moves *off past it and steps *counter.  Returns the frame data length, or
 * 0 when the message is finished.
 */
static inline size_t md7_relay_split(const uint8_t *msg, size_t len,
                                     size_t *off, uint8_t *counter,
                                     uint8_t *out)
{
    if (*off >= len) return 0;
    size_t n = len - *off;
    if (n > MD7_RELAY_PART_MAX) n = MD7_RELAY_PART_MAX;
    uint8_t flags = (uint8_t)((*counter & 0x1F) << MD7_HOST_PART_COUNT_SHIFT);
    if (*off == 0) flags |= MD7_HOST_PART_FIRST;
    if (*off + n == len) flags |= MD7_HOST_PART_LAST;
    out[0] = flags;
    memcpy(out + 1, msg + *off, n);
    *off += n;
    *counter = (uint8_t)((*counter + 1) & 0x1F);
    return 1 + n;
}

/* ── Joining ───────────────────────────────────── */

typedef struct {
    uint8_t  msg[MD7_RELAY_MSG_MAX];
    size_t   len;
    bool     open;          /* a first piece came, the last not yet */
    bool     known;         /* next holds the counter to expect */
    uint8_t  next;
    uint32_t bad;           /* gaps, and messages that were not SysEx */
} md7_relay_join_t;

/**
 * Takes one frame's data.  Returns the length of the message in j->msg when
 * this piece completes one, else 0.  Any input is safe.
 */
static inline size_t md7_relay_join(md7_relay_join_t *j, const uint8_t *data,
                                    size_t n)
{
    if (!data || n < 2 || n > MD7_RELAY_DATA_MAX || (data[0] & 0x80)) {
        j->open = false;
        j->bad++;
        return 0;
    }
    uint8_t flags = data[0];
    uint8_t counter = (flags >> MD7_HOST_PART_COUNT_SHIFT) & 0x1F;
    if (j->known && counter != j->next) {
        j->open = false;
        j->bad++;
    }
    j->known = true;
    j->next = (uint8_t)((counter + 1) & 0x1F);

    if (flags & MD7_HOST_PART_FIRST) {
        j->open = true;
        j->len = 0;
    }
    if (!j->open) return 0;         /* the rest of a message already lost */
    if (n - 1 > sizeof(j->msg) - j->len) {
        j->open = false;
        j->bad++;
        return 0;
    }
    memcpy(j->msg + j->len, data + 1, n - 1);
    j->len += n - 1;
    if (!(flags & MD7_HOST_PART_LAST)) return 0;
    j->open = false;
    if (!md7_relay_valid(j->msg, j->len)) {
        j->bad++;
        return 0;
    }
    return j->len;
}

/* ── Pacing ────────────────────────────────────────
 * Notes, disc moves and beats share the line.  A sender keeps at most two of
 * its pieces queued, so anything else waits behind 5.4 ms of relay at most,
 * and the line still stays busy with a 1 ms tick. */

typedef struct {
    int64_t clear_us;       /* when what we sent will have left */
} md7_relay_pace_t;

/** Time on the wire of a frame with this much data. */
static inline uint32_t md7_relay_wire_us(size_t data_len)
{
    return (uint32_t)((uint64_t)(data_len + 1 + UART_FRAME_OVERHEAD) * 10 *
                      1000000 / MD7_RELAY_BAUD);
}

/** How long to wait before the next piece; 0 = send now. */
static inline uint32_t md7_relay_wait_us(const md7_relay_pace_t *p,
                                         int64_t now_us)
{
    int64_t early = p->clear_us - now_us -
                    (int64_t)md7_relay_wire_us(MD7_RELAY_DATA_MAX);
    return early > 0 ? (uint32_t)early : 0;
}

static inline void md7_relay_sent(md7_relay_pace_t *p, int64_t now_us,
                                  size_t data_len)
{
    if (p->clear_us < now_us) p->clear_us = now_us;
    p->clear_us += md7_relay_wire_us(data_len);
}

#ifdef __cplusplus
}
#endif

#endif /* MD7_RELAY_H */
