#pragma once
#include <stddef.h>
#include "types.h"

// Polling kernel, identity mapping. Keep allocations addressable by 32-bit DMA.
#define FRAME_LIMIT (1u<<20)
static u8 available[FRAME_LIMIT/8],allocated[FRAME_LIMIT/8];
static u64 conventional,free_frames,runtime_pages;
static int map_valid;
static char vendor_name[65];
static u32 firmware_rev,uefi_rev;

void firmware_snapshot(const u16 *vendor,u32 revision,u32 spec){
    unsigned i=0;
    if(vendor)for(;i<64 && vendor[i];i++)
        vendor_name[i]=vendor[i]>=32 && vendor[i]<=126?(char)vendor[i]:'?';
    vendor_name[i]=0;
    firmware_rev=revision;
    uefi_rev=spec;
}

struct efi_range {u32 type,pad;u64 start,virt,pages,attr;};
static int bit_get(const u8 *bits,u32 i){return (bits[i/8]>>(i%8))&1;}
static void bit_set(u8 *bits,u32 i){bits[i/8]|=1u<<(i%8);}

// Called once, after the successful ExitBootServices attempt.
int memory_start(const void *raw,u64 bytes,u64 stride,u32 version){
    const u8 *map=raw;
    map_valid=0;
    conventional=free_frames=runtime_pages=0;
    if(!map||((uintptr_t)map&7)||version!=1||!bytes||bytes>262144||
       stride<sizeof(struct efi_range)||(stride&7)||bytes%stride)return 0;
    for(u32 i=0;i<sizeof available;i++)available[i]=allocated[i]=0;
    for(u64 pos=0;pos<bytes;pos+=stride){
        const struct efi_range *r=(const void *)(map+pos);
        if(!r->pages||(r->start&4095)||r->pages>((UINT64_MAX-r->start)>>12))return 0;
        u64 end=r->start+(r->pages<<12);
        // Firmware may return unsorted records. Reject ambiguous ownership.
        for(u64 j=0;j<pos;j+=stride){
            const struct efi_range *p=(const void *)(map+j);
            if(p->start<end && r->start<p->start+(p->pages<<12))return 0;
        }
        if(r->type==5||r->type==6)runtime_pages+=r->pages;
        if(r->type!=7)continue;
        conventional+=r->pages;
        // Exclude runtime, read/write protected, read-only and special purpose.
        if(r->attr & ((1ULL<<63)|0x40000|0x20000|0x1000|0x2000))continue;
        u64 first=r->start>>12,last=end>>12;
        if(first<256)first=256;
        if(last>FRAME_LIMIT)last=FRAME_LIMIT;
        for(u64 i=first;i<last;i++){bit_set(available,i);free_frames++;}
    }
    map_valid=1;
    return 1;
}

void *page_alloc(void){
    if(!map_valid||!free_frames)return NULL;
    for(u32 i=256;i<FRAME_LIMIT;i++){
        if(!bit_get(available,i)||bit_get(allocated,i))continue;
        bit_set(allocated,i);
        free_frames--;
        u8 *page=(u8 *)((uintptr_t)i<<12);
        for(unsigned j=0;j<4096;j++)page[j]=0;
        return page;
    }
    return NULL;
}
int page_free(void *page){
    uintptr_t addr=(uintptr_t)page;
    if(!map_valid||(addr&4095)||(addr>>12)>=FRAME_LIMIT)return 0;
    u32 i=addr>>12;
    if(!bit_get(allocated,i))return 0;
    allocated[i/8]&=~(1u<<(i%8));
    free_frames++;
    return 1;
}

static int page_test(void){
    u8 *page=page_alloc();
    if(!page)return -1;
    volatile u8 *p=page;
    int ok=1;
    for(unsigned pass=0;pass<2;pass++){
        unsigned mask=pass?0xaa:0x55;
        for(unsigned i=0;i<4096;i++)p[i]=(u8)(i^mask);
        for(unsigned i=0;i<4096;i++)if(p[i]!=(u8)(i^mask))ok=0;
    }
    return page_free(page)&&ok;
}
static char *mem_text(char *p,const char *s){
    while(*s)*p++=*s++;
    return p;
}
static char *mem_uint(char *p,u64 n){
    char buf[20];unsigned i=0;
    do{buf[i++]='0'+n%10;n/=10;}while(n);
    while(i)*p++=buf[--i];
    return p;
}
// Console supplies 512 bytes. No firmware calls after handoff.
int memory_report(char *out,u32 cmd){
    char *p=out;
    if(cmd==61){
        p=mem_text(p,"UEFI ");
        p=mem_uint(p,uefi_rev>>16);*p++='.';
        if((uefi_rev&65535)<10)*p++='0';
        p=mem_uint(p,uefi_rev&65535);
        p=mem_text(p," | ");
        p=mem_text(p,vendor_name[0]?vendor_name:"?");
        p=mem_text(p," | rev ");
        p=mem_uint(p,firmware_rev);
        if(map_valid){
            p=mem_text(p,"\nRAM de runtime UEFI (KiB): ");
            p=mem_uint(p,runtime_pages*4);
        }
    }else if(!map_valid)p=mem_text(p,"Mapa UEFI invalido.");
    else if(cmd==60){
        p=mem_text(p,"RAM convencional (KiB): ");
        p=mem_uint(p,conventional*4);
        p=mem_text(p,"\nLivre no alocador (KiB): ");
        p=mem_uint(p,free_frames*4);
        p=mem_text(p,"\nPaginas livres de 4 KiB: ");
        p=mem_uint(p,free_frames);
    }else{
        int result=page_test();
        p=mem_text(p,result<0?"Sem pagina livre.":result?"RAM 4 KiB: OK":"RAM 4 KiB: falha");
    }
    *p++='\n';
    return (int)(p-out);
}
