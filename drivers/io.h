#pragma once
#include <stdint.h>
#include <stddef.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
#define ALIGNED(n) __attribute__((aligned(n)))
#define PACKED __attribute__((packed))
#define barrier() __asm__ volatile("mfence" ::: "memory")
#ifdef MODEL
static u16 in16(u16);
static void out16(u16,u16);
static u32 in32(u16);
static void out32(u16,u32);
static void wait_ms(int);
#else
#define PORT(bits,reg) \
static inline u##bits in##bits(u16 p){u##bits v; __asm__ volatile("in" reg " %1,%0":"=a"(v):"Nd"(p));return v;} \
static inline void out##bits(u16 p,u##bits v){__asm__ volatile("out" reg " %0,%1"::"a"(v),"Nd"(p):"memory");}
PORT(8,"b")
PORT(16,"w")
PORT(32,"l")
// PIT channel 2, one-shot, speaker disabled. Bound the wait for a missing PIT.
static void wait_ms(int ms){
    u8 saved=in8(0x61);
    while(ms--){
        out8(0x61,saved&~3);
        out8(0x43,0xb0);
        out8(0x42,1193&255);
        out8(0x42,1193>>8);
        out8(0x61,(saved&~3)|1);
        for(int i=0;i<200000 && !(in8(0x61)&32);i++) __asm__ volatile("pause");
    }
    out8(0x61,saved);
}
#endif
static u32 pci(u32 dev,u32 reg){
    out32(0xcf8,0x80000000|dev|reg);return in32(0xcfc);
}
static void enable(u32 dev,u16 flags){
    out32(0xcf8,0x80000004|dev);
    out16(0xcfc,in16(0xcfc)|flags|0x404);
}
static void copy(u8 *to,const u8 *from,unsigned n){
    for(unsigned i=0;i<n;i++) to[i]=from[i];
}
static int equal(const u8 *a,const u8 *b,unsigned n){
    for(unsigned i=0;i<n;i++) if(a[i]!=b[i])return 0;
    return 1;
}
