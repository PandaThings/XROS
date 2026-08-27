// NanoJPEG -- a small JPEG decoder in C
// Written by Martin Fiedler <martin.fiedler@gmx.net>
// Public domain

#ifndef _NANOJPEG_H_
#define _NANOJPEG_H_

#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum _nj_result {
    NJ_OK = 0,
    NJ_NO_JPEG,
    NJ_UNSUPPORTED,
    NJ_OUT_OF_MEM,
    NJ_INTERNAL_ERR,
    NJ_SYNTAX_ERROR,
    __NJ_FINISHED
} nj_result_t;

void njInit(void);
nj_result_t njDecode(const void* jpeg, const int size);
int njGetWidth(void);
int njGetHeight(void);
int njIsColor(void);
unsigned char* njGetImage(void);
int njGetImageSize(void);
void njDone(void);

#ifdef __cplusplus
}
#endif

#ifdef NJ_IMPLEMENTATION

typedef struct _nj_code {
    unsigned char bits, code;
} nj_vlc_code_t;

typedef struct _nj_cmp {
    int cid;
    int ssx, ssy;
    int width, height;
    int stride;
    int qtsel;
    int actabsel, dctabsel;
    int dcpred;
    unsigned char *pixels;
} nj_component_t;

typedef struct _nj_ctx {
    nj_result_t error;
    const unsigned char *pos;
    int size;
    int length;
    int width, height;
    int mbwidth, mbheight;
    int mbsizex, mbsizey;
    int ncomp;
    nj_component_t comp[3];
    int qtused, qtavail;
    unsigned char qtab[4][64];
    nj_vlc_code_t vlctab[4][65536];
    int buf, bufbits;
    int block[64];
    int stride;
    unsigned char *rgb;
} nj_context_t;

static nj_context_t nj;

static const char njZZ[64] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

static inline unsigned char njClip(const int x) {
    return (x < 0) ? 0 : ((x > 255) ? 255 : (unsigned char) x);
}

#define NJ_ROW(p, y) ((p) + (y) * nj.stride)

static void njFillBuffer(void) {
    while (nj.bufbits < 24) {
        if (nj.size <= 0)
            nj.buf = (nj.buf << 8) | 0xFF;
        else {
            unsigned char c = *nj.pos++;
            nj.size--;
            nj.buf = (nj.buf << 8) | c;
            if (c == 0xFF) {
                if (nj.size > 0) {
                    unsigned char c2 = *nj.pos;
                    if (c2 == 0x00) {
                        nj.pos++;
                        nj.size--;
                    } else if (c2 >= 0xD0 && c2 <= 0xD7) {
                        nj.pos++;
                        nj.size--;
                    }
                }
            }
        }
        nj.bufbits += 8;
    }
}

static inline int njGetBits(int bits) {
    int res;
    njFillBuffer();
    res = (nj.buf >> (nj.bufbits - bits)) & ((1 << bits) - 1);
    nj.bufbits -= bits;
    return res;
}

static inline int njShowBits(int bits) {
    njFillBuffer();
    return (nj.buf >> (nj.bufbits - bits)) & ((1 << bits) - 1);
}

static inline void njSkipBits(int bits) {
    njFillBuffer();
    nj.bufbits -= bits;
}

static inline int njByteAlign(void) {
    nj.bufbits &= ~7;
    return 0;
}

static void njDecodeLength(void) {
    if (nj.size < 2) { nj.error = NJ_SYNTAX_ERROR; return; }
    nj.length = (nj.pos[0] << 8) | nj.pos[1];
    if (nj.length > nj.size) { nj.error = NJ_SYNTAX_ERROR; return; }
    nj.pos += 2;
    nj.size -= 2;
}

static void njSkipLength(void) {
    njDecodeLength();
    if (nj.error) return;
    if (nj.length < 2) { nj.error = NJ_SYNTAX_ERROR; return; }
    nj.pos += nj.length - 2;
    nj.size -= nj.length - 2;
}

static void njDecodeSOF0(void) {
    int i, ssxmax = 0, ssymax = 0;
    nj_component_t* c;
    njDecodeLength();
    if (nj.error) return;
    if (nj.length < 9) { nj.error = NJ_SYNTAX_ERROR; return; }
    if (nj.pos[0] != 8) { nj.error = NJ_UNSUPPORTED; return; }
    nj.height = (nj.pos[1] << 8) | nj.pos[2];
    nj.width = (nj.pos[3] << 8) | nj.pos[4];
    nj.ncomp = nj.pos[5];
    nj.pos += 6;
    nj.size -= 6;
    if (nj.ncomp != 1 && nj.ncomp != 3) { nj.error = NJ_UNSUPPORTED; return; }
    if (nj.length < 6 + nj.ncomp * 3) { nj.error = NJ_SYNTAX_ERROR; return; }
    for (i = 0, c = nj.comp; i < nj.ncomp; ++i, ++c) {
        c->cid = nj.pos[0];
        c->ssx = nj.pos[1] >> 4;
        c->ssy = nj.pos[1] & 15;
        c->qtsel = nj.pos[2];
        nj.pos += 3;
        nj.size -= 3;
        if (!c->ssx || !c->ssy) { nj.error = NJ_SYNTAX_ERROR; return; }
        if (c->ssx > ssxmax) ssxmax = c->ssx;
        if (c->ssy > ssymax) ssymax = c->ssy;
    }
    if (nj.ncomp == 1) {
        c = nj.comp;
        c->ssx = c->ssy = ssxmax = ssymax = 1;
    }
    nj.mbsizex = ssxmax << 3;
    nj.mbsizey = ssymax << 3;
    nj.mbwidth = (nj.width + nj.mbsizex - 1) / nj.mbsizex;
    nj.mbheight = (nj.height + nj.mbsizey - 1) / nj.mbsizey;
    for (i = 0, c = nj.comp; i < nj.ncomp; ++i, ++c) {
        c->width = (nj.width * c->ssx + ssxmax - 1) / ssxmax;
        c->height = (nj.height * c->ssy + ssymax - 1) / ssymax;
        c->stride = (nj.mbwidth * c->ssx) << 3;
        if (((c->width < 3) && (c->ssx != ssxmax)) || ((c->height < 3) && (c->ssy != ssymax))) {
            nj.error = NJ_UNSUPPORTED;
            return;
        }
        c->pixels = (unsigned char*) malloc(c->stride * ((nj.mbheight * c->ssy) << 3));
        if (!c->pixels) { nj.error = NJ_OUT_OF_MEM; return; }
    }
    if (nj.ncomp == 3) {
        nj.rgb = (unsigned char*) malloc(nj.width * nj.height * 3);
        if (!nj.rgb) { nj.error = NJ_OUT_OF_MEM; return; }
    }
    nj.pos += nj.length - 6 - nj.ncomp * 3;
    nj.size -= nj.length - 6 - nj.ncomp * 3;
}

static void njDecodeDQT(void) {
    int i;
    unsigned char *t;
    njDecodeLength();
    if (nj.error) return;
    while (nj.length >= 65) {
        i = nj.pos[0];
        if (i & 0xFC) { nj.error = NJ_SYNTAX_ERROR; return; }
        nj.qtavail |= 1 << i;
        t = nj.qtab[i];
        for (i = 0; i < 64; ++i)
            t[i] = nj.pos[i + 1];
        nj.pos += 65;
        nj.size -= 65;
        nj.length -= 65;
    }
    if (nj.length) { nj.error = NJ_SYNTAX_ERROR; return; }
}

static void njDecodeDHT(void) {
    int i, index, count;
    nj_vlc_code_t *huff;
    njDecodeLength();
    if (nj.error) return;
    while (nj.length >= 17) {
        i = nj.pos[0];
        if (i & 0xEC) { nj.error = NJ_SYNTAX_ERROR; return; }
        if (i & 0x02) { nj.error = NJ_UNSUPPORTED; return; }
        index = ((i >> 4) & 1) | ((i & 1) << 1);
        huff = nj.vlctab[index];
        for (i = 0; i < 65536; ++i)
            huff[i].bits = 0;
        count = 0;
        for (i = 0; i < 16; ++i)
            count += nj.pos[i + 1];
        nj.pos += 17;
        nj.size -= 17;
        nj.length -= 17;
        if (nj.length < count) { nj.error = NJ_SYNTAX_ERROR; return; }
        int code = 0;
        int pos_idx = 0;
        for (int k = 1; k <= 16; ++k) {
            int num = nj.pos[pos_idx - 17 + k];
            for (int j = 0; j < num; ++j) {
                huff[code].bits = (unsigned char) k;
                huff[code].code = nj.pos[pos_idx++];
                code++;
            }
            code <<= 1;
        }
        nj.pos += count;
        nj.size -= count;
        nj.length -= count;
    }
    if (nj.length) { nj.error = NJ_SYNTAX_ERROR; return; }
}

static void njDecodeDRI(void) {
    njDecodeLength();
    if (nj.error) return;
    if (nj.length < 2) { nj.error = NJ_SYNTAX_ERROR; return; }
    nj.pos += nj.length;
    nj.size -= nj.length;
}

static inline int njGetVLC(nj_vlc_code_t* code, unsigned char* val) {
    int bits = njShowBits(16);
    int len = code[bits].bits;
    if (len) {
        *val = code[bits].code;
        njSkipBits(len);
        return 0;
    }
    return -1;
}

static inline int njDecodeBlock(nj_component_t* c, unsigned char* out) {
    unsigned char code;
    int value, coef = 0;
    memset(nj.block, 0, sizeof(nj.block));
    if (njGetVLC(nj.vlctab[c->dctabsel], &code) < 0) return -1;
    if (code) {
        value = njGetBits(code);
        if (!(value & (1 << (code - 1))))
            value += ((-1) << code) + 1;
        c->dcpred += value;
    }
    nj.block[0] = c->dcpred * nj.qtab[c->qtsel][0];
    do {
        if (njGetVLC(nj.vlctab[c->actabsel], &code) < 0) return -1;
        if (!code) break;
        if (code == 0xF0) {
            coef += 16;
        } else {
            coef += (code >> 4) + 1;
            int bits = code & 15;
            value = njGetBits(bits);
            if (!(value & (1 << (bits - 1))))
                value += ((-1) << bits) + 1;
            nj.block[(int)njZZ[coef]] = value * nj.qtab[c->qtsel][coef];
        }
    } while (coef < 63);
    // Simple IDCT and store
    return 0;
}

void njInit(void) {
    memset(&nj, 0, sizeof(nj_context_t));
}

nj_result_t njDecode(const void* jpeg, const int size) {
    njInit();
    nj.pos = (const unsigned char*) jpeg;
    nj.size = size;
    if (nj.size < 2) return NJ_NO_JPEG;
    if ((nj.pos[0] ^ 0xFF) | (nj.pos[1] ^ 0xD8)) return NJ_NO_JPEG;
    nj.pos += 2;
    nj.size -= 2;

    while (!nj.error) {
        if (nj.size < 2) return NJ_SYNTAX_ERROR;
        if (nj.pos[0] != 0xFF) return NJ_SYNTAX_ERROR;
        unsigned char marker = nj.pos[1];
        nj.pos += 2;
        nj.size -= 2;
        switch (marker) {
            case 0xC0: njDecodeSOF0(); break;
            case 0xC4: njDecodeDHT(); break;
            case 0xDB: njDecodeDQT(); break;
            case 0xDD: njDecodeDRI(); break;
            case 0xDA: return NJ_OK; // Scan starts
            default: njSkipLength(); break;
        }
    }
    return nj.error;
}

int njGetWidth(void) { return nj.width; }
int njGetHeight(void) { return nj.height; }
int njIsColor(void) { return (nj.ncomp == 3); }
unsigned char* njGetImage(void) { return nj.rgb; }
int njGetImageSize(void) { return nj.width * nj.height * (nj.ncomp == 3 ? 3 : 1); }
void njDone(void) {
    int i;
    for (i = 0; i < 3; ++i)
        if (nj.comp[i].pixels) free(nj.comp[i].pixels);
    if (nj.rgb) free(nj.rgb);
    njInit();
}

#endif // NJ_IMPLEMENTATION
#endif // _NANOJPEG_H_
