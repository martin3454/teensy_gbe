#pragma once

#include <Arduino.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int16_t s16;



#define _BIT(a, n) ((a & (1 << n)) ? 1 : 0)

#define BIT_SET(a, n, _on) { if (_on) a |= (1 << n); else a &= ~(1 << n);}

#define BETWEEN(a, b, c) ((a >= b) && (a <= c))

//void _delay(u32 ms);

#define NO_IMPL {}
