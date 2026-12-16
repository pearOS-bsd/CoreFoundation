// SPDX-License-Identifier: BSD-2-Clause
#include <stdint.h>
typedef struct { uint16_t u; uint8_t c; } CFPearEightBitMap;
typedef struct { uint32_t encoding; const uint16_t *toUnicode; const CFPearEightBitMap *fromUnicode; int count; } CFPearEightBitTable;
extern const CFPearEightBitTable __CFPearEightBitTables[];
