// AIFF and AIFF-C with plain samples, which Windows doesn't read. Portable C, so that it can be checked anywhere.
// Whole numbers come out left-justified in 32 bits, floating ones as f32: the same values the file holds.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define AIFF_SEEK(f, to) _fseeki64(f, to, SEEK_SET)
#else
#define AIFF_SEEK(f, to) fseek(f, (long)(to), SEEK_SET)
#endif

struct aiff {
    FILE *file; // the caller opens it; `aiff_close` closes it
    uint32_t channels, rate, bits, step; // step: bytes of one sample
    bool little, is_float, is_unsigned;
    int64_t frames, data, next;
    uint8_t *disk;
    size_t disk_room;
};

static uint32_t aiff_be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint32_t aiff_be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }

static void aiff_close(struct aiff *a) {
    if (!a) return;
    if (a->file) fclose(a->file);
    free(a->disk);
    free(a);
}

// Takes `file` over, also when it fails.
static struct aiff *aiff_open(FILE *file) {
    struct aiff *a = file ? calloc(1, sizeof *a) : NULL;
    if (!a) { if (file) fclose(file); return NULL; }
    a->file = file;
    uint8_t h[30];
    if (fread(h, 1, 12, file) != 12 || memcmp(h, "FORM", 4) || (memcmp(h + 8, "AIFF", 4) && memcmp(h + 8, "AIFC", 4))) goto bad;
    bool compressed_kind = !memcmp(h + 8, "AIFC", 4), described = false;
    int64_t at = 12, held = 0, said = 0;
    for (int chunk = 0; chunk < 1000 && !(described && a->data); chunk++) {
        if (AIFF_SEEK(file, at) || fread(h, 1, 8, file) != 8) break;
        int64_t size = aiff_be32(h + 4);
        if (!memcmp(h, "COMM", 4)) {
            size_t need = compressed_kind ? 22 : 18;
            if (size < (int64_t)need || fread(h + 8, 1, need, file) != need) goto bad;
            a->channels = aiff_be16(h + 8);
            said = aiff_be32(h + 10);
            a->bits = aiff_be16(h + 14);
            // The rate is an 80-bit float.
            uint64_t m = (uint64_t)aiff_be32(h + 18) << 32 | aiff_be32(h + 22);
            double rate = ldexp((double)m, (int)(aiff_be16(h + 16) & 0x7FFF) - 16383 - 63);
            if (!(rate >= 1000 && rate <= 1000000)) goto bad;
            a->rate = (uint32_t)(rate + 0.5);
            a->step = (a->bits + 7) / 8;
            const char *kind = compressed_kind ? (const char *)h + 26 : "NONE";
            if (!memcmp(kind, "NONE", 4) || !memcmp(kind, "twos", 4) || !memcmp(kind, "in24", 4) || !memcmp(kind, "in32", 4)) {}
            else if (!memcmp(kind, "sowt", 4)) a->little = true;
            else if (!memcmp(kind, "raw ", 4) && a->step == 1) a->is_unsigned = true;
            else if (!memcmp(kind, "fl32", 4) || !memcmp(kind, "FL32", 4)) { a->is_float = true; a->step = 4; a->bits = 32; }
            else if (!memcmp(kind, "fl64", 4) || !memcmp(kind, "FL64", 4)) { a->is_float = true; a->step = 8; a->bits = 64; }
            else goto bad; // packed sound
            described = true;
        } else if (!memcmp(h, "SSND", 4)) {
            if (size < 8 || fread(h + 8, 1, 8, file) != 8) goto bad;
            uint32_t offset = aiff_be32(h + 8);
            if (offset > size - 8) goto bad;
            a->data = at + 16 + offset;
            held = size - 8 - offset;
        }
        at += 8 + size + (size & 1);
    }
    if (!described || !a->data || !a->channels || a->channels > 32 || !a->step || a->step > 8 || (!a->is_float && a->step > 4)) goto bad;
    a->frames = held / (a->channels * a->step);
    if (said < a->frames) a->frames = said;
    return a;
bad:
    aiff_close(a);
    return NULL;
}

// Up to `n` frames from `a->next` on, `channels` numbers of 4 bytes each. 0 at the end.
static size_t aiff_read(struct aiff *a, size_t n, void *out) {
    size_t frame = (size_t)a->channels * a->step;
    if (a->next >= a->frames) return 0;
    if ((int64_t)n > a->frames - a->next) n = (size_t)(a->frames - a->next);
    if (n * frame > a->disk_room) {
        uint8_t *more = realloc(a->disk, n * frame);
        if (!more) return 0;
        a->disk = more;
        a->disk_room = n * frame;
    }
    if (AIFF_SEEK(a->file, a->data + a->next * (int64_t)frame)) return 0;
    n = fread(a->disk, frame, n, a->file);
    const uint8_t *p = a->disk;
    uint8_t *o = out;
    for (size_t i = 0; i < n * a->channels; i++, p += a->step, o += 4) {
        uint64_t v = 0; // the sample's bytes, the first one highest
        for (uint32_t k = 0; k < a->step; k++) v = v << 8 | p[a->little ? a->step - 1 - k : k];
        if (a->is_float) {
            float f;
            if (a->step == 8) { double d; memcpy(&d, &v, 8); f = (float)d; }
            else { uint32_t w = (uint32_t)v; memcpy(&f, &w, 4); }
            memcpy(o, &f, 4);
        } else {
            uint32_t w = (uint32_t)v << (32 - 8 * a->step);
            if (a->is_unsigned) w ^= 0x80000000u;
            memcpy(o, &w, 4);
        }
    }
    a->next += (int64_t)n;
    return n;
}
