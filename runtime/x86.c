#include <stdint.h>
#include "latter.h"
typedef uint64_t word;
extern void *page_alloc(void);
extern int page_free(void *);

// Use a private PML4, sharing existing identity mappings read-only from
// the builder's perspective. The scratch alias is supervisor-only.
#define SLOT 256
#define ALIAS 0xffff800000000000ULL
static int build_alias(word **pages,const word *original){
    if(original[SLOT]&1)return 0;
    memcpy(pages[0],original,4096);
    pages[0][SLOT]=(word)pages[1]|3;
    for(int i=1;i<=3;i++)pages[i][0]=(word)pages[i+1]|3;
    return 1;
}
static int probe_alias(word **pages,const word *original,word saved){
    if(!build_alias(pages,original))return 0;
#ifdef MODEL
    (void)saved;
    volatile word *alias=pages[0];
    for(int i=0;i<4;i++){
        word e=alias[i?0:SLOT];
        if((e&4095)!=3)return 0;
        alias=(word *)(e&~4095ULL);
    }
#else
    volatile word *alias=(word *)ALIAS;
    __asm__ volatile("mov %0,%%cr3"::"r"(pages[0]):"memory");
#endif
    *alias=0x1234abcd;
    int ok=*(volatile word *)pages[4]==0x1234abcd;
#ifndef MODEL
    __asm__ volatile("mov %0,%%cr3"::"r"(saved):"memory");
#endif
    return ok;
}
#ifdef MODEL
static word model_root[512];
#endif
int vm_check(void){
#ifdef MODEL
    word saved=(word)model_root;
    const word *original=model_root;
#else
    word saved,cr4;
    __asm__ volatile("mov %%cr4,%0":"=r"(cr4));
    if(cr4&((1ULL<<12)|(1ULL<<17)))return 0; // LA57 or PCID
    __asm__ volatile("mov %%cr3,%0":"=r"(saved));
    const word *original=(word *)(saved&0x000ffffffffff000ULL);
    if(!original)return 0;
#endif
    word *pages[5];
    int count=0;
    while(count<5){
        pages[count]=page_alloc();
        if(!pages[count])break;
        count++;
    }
    int ok=count==5 && probe_alias(pages,original,saved);
    while(count)if(!page_free(pages[--count]))ok=0;
    return ok;
}

struct __attribute__((packed)) idtr {uint16_t limit;word base;};
struct __attribute__((packed)) gate {
    uint16_t lo,cs;
    uint8_t ist,flags;
    uint16_t mid;
    uint32_t high,reserved;
};
static struct gate idt[256] __attribute__((aligned(16)));
static void install_gate(unsigned vector,word handler,uint16_t cs){
    idt[vector]=(struct gate){handler,cs,0,0x8e,handler>>16,handler>>32,0};
}
#ifndef MODEL
// Keep IF clear. Preserve firmware exception entries during this one INT.
extern void soft_entry(void);
volatile word soft_count;
__asm__(".text\nsoft_entry:\n incq soft_count(%rip)\n iretq\n");
int interrupt_check(void){
    struct idtr old;
    uint16_t cs;
    __asm__ volatile("sidt %0":"=m"(old));
    __asm__ volatile("mov %%cs,%0":"=r"(cs));
    if(!old.base||old.limit>=sizeof idt||old.limit<511)return 0;
    memset(idt,0,sizeof idt);
    memcpy(idt,(void *)old.base,old.limit+1u);
    install_gate(0xf1,(word)soft_entry,cs);
    struct idtr temp={sizeof idt-1,(word)idt};
    word before=soft_count;
    __asm__ volatile("lidt %0; int $0xf1; lidt %1"::"m"(temp),"m"(old):"memory","cc");
    return soft_count==before+1;
}
#endif
