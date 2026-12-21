#include "latter.h"
#include <stdint.h>

void *memset(void *dst,int v,size_t n){
    unsigned char *d=dst;
    while(n--)*d++=(unsigned char)v;
    return dst;
}
void *memcpy(void *dst,const void *src,size_t n){
    unsigned char *d=dst;
    const unsigned char *s=src;
    while(n--)*d++=*s++;
    return dst;
}
void *memmove(void *dst,const void *src,size_t n){
    if((uintptr_t)dst<=(uintptr_t)src)return memcpy(dst,src,n);
    unsigned char *d=dst;
    const unsigned char *s=src;
    while(n){n--;d[n]=s[n];}
    return dst;
}
int memcmp(const void *a,const void *b,size_t n){
    const unsigned char *x=a,*y=b;
    for(size_t i=0;i<n;i++)if(x[i]!=y[i])return x[i]-y[i];
    return 0;
}
size_t strlen(const char *s){size_t i=0;while(s[i])i++;return i;}
int strcmp(const char *a,const char *b){
    while(*a && *a==*b){a++;b++;}
    return (unsigned char)*a-(unsigned char)*b;
}

// First fit, 16-byte units. A header occupies exactly one unit.
typedef union block {
    struct {size_t units,used;};
    _Alignas(16) unsigned char bytes[16];
} Block;
#define UNITS 32768
static Block arena[UNITS];
static void init(void){if(!arena[0].units)arena[0].units=UNITS;}
static Block *lookup(void *ptr){
    init();
    for(Block *b=arena;b<arena+UNITS;b+=b->units)
        if(b->used && b+1==ptr)return b;
    return NULL;
}
size_t heap_free_bytes(void){
    init();
    size_t n=0;
    for(Block *b=arena;b<arena+UNITS;b+=b->units)
        if(!b->used)n+=(b->units-1)*sizeof(Block);
    return n;
}
void *malloc(size_t n){
    if(!n||n>sizeof arena-sizeof(Block))return NULL;
    size_t need=1+(n+sizeof(Block)-1)/sizeof(Block);
    init();
    for(Block *b=arena;b<arena+UNITS;b+=b->units){
        if(b->used||b->units<need)continue;
        if(b->units-need>=2){
            b[need].units=b->units-need;
            b[need].used=0;
            b->units=need;
        }
        b->used=n;
        return b+1;
    }
    return NULL;
}
void free(void *ptr){
    if(!ptr)return;
    Block *old=lookup(ptr);
    if(!old)return;
    old->used=0;
    for(Block *b=arena;b<arena+UNITS;b+=b->units){
        if(b->used)continue;
        while(b+b->units<arena+UNITS && !b[b->units].used)
            b->units+=b[b->units].units;
    }
}
void *calloc(size_t count,size_t n){
    if(!count||n>SIZE_MAX/count)return NULL;
    void *p=malloc(count*n);
    return p?memset(p,0,count*n):NULL;
}
void *realloc(void *ptr,size_t n){
    if(!ptr)return malloc(n);
    if(!n){free(ptr);return NULL;}
    Block *b=lookup(ptr);
    if(!b)return NULL;
    if(n<=(b->units-1)*sizeof(Block)){b->used=n;return ptr;}
    void *next=malloc(n);
    if(next){memcpy(next,ptr,b->used);free(ptr);}
    return next;
}
