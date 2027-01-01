// SPDX-License-Identifier: BSD-2-Clause
// CFUniCharApplyUnicodeBidiAlgorithm over every sequence of two and three character classes and a run of longer random ones.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern void CFUniCharApplyUnicodeBidiAlgorithm(uint8_t, uint8_t *, uint8_t *, long);

static unsigned long long hash = 1469598103934665603ULL;
static void run(int base, const uint8_t *classes, int n, int show) {
    uint8_t copy[64], levels[64];
    memcpy(copy, classes, n);
    memset(levels, 9, sizeof levels);
    CFUniCharApplyUnicodeBidiAlgorithm(base, copy, levels, n);
    if (show) {
        printf("base %d classes", base);
        for (int i = 0; i < n; i++) printf(" %d", classes[i]);
        printf(" levels ");
        for (int i = 0; i < n; i++) printf("%d ", levels[i]);
        printf("\n");
    }
}

int main(void) {
    // classes 0..13 (no embedding controls), every pair and, behind a strong letter, every triple
    for (int base = 0; base < 2; base++) {
        for (int a = 0; a < 14; a++)
            for (int b = 0; b < 14; b++) {
                uint8_t c[2] = {a, b};
                run(base, c, 2, 1);
            }
        for (int a = 0; a < 14; a++)
            for (int b = 0; b < 14; b++) {
                uint8_t c[3] = {2, a, b};
                run(base, c, 3, 1);
            }
    }
    // embeddings and overrides
    static const uint8_t controls[][6] = {{1, 15, 2, 1, 18, 1}, {2, 17, 1, 2, 18, 2}, {1, 14, 1, 1, 18, 1}, {2, 16, 2, 2, 18, 2}, {1, 15, 4, 0, 18, 1}};
    for (int base = 0; base < 2; base++)
        for (unsigned i = 0; i < sizeof controls / sizeof *controls; i++) run(base, controls[i], 6, 1);
    // random
    unsigned seed = 1;
    for (int k = 0; k < 300; k++) {
        uint8_t c[12];
        for (int i = 0; i < 12; i++) {
            seed = seed * 1103515245 + 12345;
            c[i] = (seed >> 16) % 14;
        }
        run(k & 1, c, 12, 1);
    }
    return 0;
}
