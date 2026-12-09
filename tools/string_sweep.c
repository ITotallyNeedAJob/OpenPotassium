// Exhaustive sweep for blobs encrypted with the stub cipher.
//
//   out[i] = c[i] ^ ((rol32(SEED, i & 31) + i) & 0xFF)
//
// Seeded at i = 0 for every candidate start offset, because that is how the
// original calls it: each blob is decrypted from its own first byte. Stepping
// by four (as the Python tool does) misses every blob on an odd boundary.
//
// Prints one line per hit: <file offset> <length> <text>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define SEED 0x8CB073B8u
#define MINLEN 7
#define MAXLEN 200

static uint8_t key[256];

static void build_key(void) {
    for (unsigned i = 0; i < 256; ++i) {
        uint32_t n = i & 31;
        uint32_t r = (SEED << n) | (SEED >> (32 - n));
        key[i] = (uint8_t)((r + i) & 0xFF);
    }
}

static int printable(int c) { return c >= 32 && c < 127; }

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "usage: sweep <binary>\n"); return 2; }
    build_key();

    FILE* f = fopen(argv[1], "rb");
    if (!f) { perror("open"); return 1; }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t* d = (uint8_t*)malloc((size_t)len);
    if (fread(d, 1, (size_t)len, f) != (size_t)len) { fprintf(stderr, "read\n"); return 1; }
    fclose(f);

    unsigned long hits = 0;
    for (long o = 0; o < len - MINLEN; ++o) {
        int n = 0;
        while (n < MAXLEN && o + n < len) {
            int c = d[o + n] ^ key[n & 255];
            if (!printable(c)) break;
            ++n;
        }
        if (n >= MINLEN) {
            printf("%08lx %d ", (unsigned long)o, n);
            for (int i = 0; i < n; ++i) putchar(d[o + i] ^ key[i & 255]);
            putchar(10);
            ++hits;
        }
    }
    fprintf(stderr, "hits=%lu\n", hits);
    free(d);
    return 0;
}