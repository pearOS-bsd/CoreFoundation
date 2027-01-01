// SPDX-License-Identifier: BSD-2-Clause
// Copyright 2027 pearOS contributors
//
// CFUniCharApplyUnicodeBidiAlgorithm, which UIFoundation imports: the Unicode bidirectional algorithm (UAX 9, the version without isolates and
// bracket pairs) over character classes instead of text.  Written from UAX 9 and compared with macOS 26.7.2 by tests/parity/uba.c.
// ICU is not used: it answers the paragraph level for runs it knows to look the same (Arabic numbers in a left-to-right line).
#include <stdint.h>
#include <stdlib.h>

// kCFUniCharBiDiProperty...
enum { ON, L, R, AN, EN, AL, NSM, CS, ES, ET, BN, S, WS, B, RLO, RLE, LRO, LRE, PDF };
enum { kMaxDepth = 61 };

static int removed(int c) { return c == BN || c >= RLO; }
static int strongOf(int level) { return level & 1 ? R : L; }
static int neutral(int c) { return c == ON || c == S || c == WS; }
static int side(int c) { return c == L ? L : c == R || c == AN || c == EN ? R : -1; }

// one run of equal embedding level: at[] are the positions that take part
static void resolveRun(uint8_t *t, const long *at, long n, int level, int sor, int eor, uint8_t *levels) {
    int previous = sor, strong = sor;
    for (long i = 0; i < n; i++) {	// W1, W2, W3
        int c = t[at[i]];
        if (c == NSM) c = previous;
        previous = c;
        if (c == EN && strong == AL) c = AN;
        if (c == L || c == R || c == AL) strong = c;
        t[at[i]] = c == AL ? R : c;
    }
    for (long i = 1; i + 1 < n; i++) {	// W4
        int c = t[at[i]], a = t[at[i - 1]], b = t[at[i + 1]];
        if (c == ES && a == EN && b == EN) t[at[i]] = EN;
        if (c == CS && a == b && (a == EN || a == AN)) t[at[i]] = a;
    }
    for (long i = 0; i < n; ) {	// W5
        if (t[at[i]] != ET) { i++; continue; }
        long end = i;
        while (end < n && t[at[end]] == ET) end++;
        if ((i && t[at[i - 1]] == EN) || (end < n && t[at[end]] == EN))
            for (long k = i; k < end; k++) t[at[k]] = EN;
        i = end;
    }
    strong = sor;
    for (long i = 0; i < n; i++) {	// W6, W7
        int c = t[at[i]];
        if (c == ET || c == ES || c == CS) c = ON;
        if (c == EN && strong == L) c = L;
        if (c == L || c == R) strong = c;
        t[at[i]] = c;
    }
    for (long i = 0; i < n; ) {	// N1, N2
        if (!neutral(t[at[i]])) { i++; continue; }
        long end = i;
        while (end < n && neutral(t[at[end]])) end++;
        int before = i ? side(t[at[i - 1]]) : sor, after = end < n ? side(t[at[end]]) : eor;
        int c = before == after ? before : strongOf(level);
        for (long k = i; k < end; k++) t[at[k]] = c;
        i = end;
    }
    for (long i = 0; i < n; i++) {	// I1, I2
        int c = t[at[i]];
        if (level & 1) levels[at[i]] = level + (c == R ? 0 : 1);
        else levels[at[i]] = level + (c == R ? 1 : c == L ? 0 : 2);
    }
}

static void resolveParagraph(uint8_t *t, uint8_t *levels, long n, int base) {
    long *at = malloc(n * sizeof *at);
    uint8_t stack[kMaxDepth + 2], override[kMaxDepth + 2];
    int depth = 0, overflow = 0, level = base, forced = 0;
    for (long i = 0; i < n; i++) {	// X1 - X9
        int c = t[i];
        levels[i] = level;
        if (c == RLE || c == LRE || c == RLO || c == LRO) {
            int next = c == RLE || c == RLO ? (level + 1) | 1 : (level + 2) & ~1;
            if (next <= kMaxDepth && !overflow) {
                stack[depth] = level, override[depth++] = forced;
                level = next;
                forced = c == RLO ? R : c == LRO ? L : 0;
            } else {
                overflow++;
            }
        } else if (c == PDF) {
            if (overflow) overflow--;
            else if (depth) level = stack[--depth], forced = override[depth];
        } else if (c != BN && c != B && forced) {
            t[i] = forced;
        }
    }
    long count = 0;
    for (long i = 0; i < n; i++)
        if (!removed(t[i]) && t[i] != B) at[count++] = i;
    for (long from = 0, before = base; from < count; ) {	// X10
        int here = levels[at[from]];
        long end = from;
        while (end < count && levels[at[end]] == here) end++;
        int after = end < count ? levels[at[end]] : base;
        int sor = strongOf(before > here ? before : here), eor = strongOf(after > here ? after : here);
        before = here;
        resolveRun(t, at + from, end - from, here, sor, eor, levels);
        from = end;
    }
    // a removed character keeps the level of the one before it
    for (long i = 0; i < n; i++)
        if (removed(t[i]) || t[i] == B) levels[i] = i ? levels[i - 1] : base;
    free(at);
}

__attribute__((visibility("default"))) void CFUniCharApplyUnicodeBidiAlgorithm(uint8_t baseLevel, uint8_t *classes, uint8_t *levels, long length) {
    for (long from = 0, i = 0; i < length; ) {
        if (classes[i++] == B || i == length) {
            resolveParagraph(classes + from, levels + from, i - from, baseLevel & 1);
            from = i;
        }
    }
}
