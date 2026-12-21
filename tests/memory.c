#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stddef.h>
#include <sys/mman.h>
#include "../drivers/memory.h"
int main(void){
    u8 *p=mmap(NULL,16384,PROT_READ|PROT_WRITE,MAP_32BIT|MAP_ANONYMOUS|MAP_PRIVATE,-1,0);
    assert(p!=MAP_FAILED);
    u64 a=(uintptr_t)p;
    struct efi_range map[]={
        {7,0,a+8192,0,1,0},{7,0,a,0,1,0},{2,0,a+4096,0,1,0},
        {7,0,a+12288,0,1,0x20000},{7,0,0,0,256,0},
        {7,0,1ULL<<32,0,2,0},{5,0,2ULL<<32,0,3,0},
        {7,0,3ULL<<32,0,1,1ULL<<63}
    };
    assert(memory_start(map,sizeof map,40,1));
    assert(free_frames==2&&runtime_pages==3);
    p[0]=1;p[4096]=2;p[12288]=3;
    assert(page_alloc()==p&&!p[0]);
    assert(page_alloc()==p+8192&&!page_alloc());
    assert(!page_free(p+1)&&!page_free(p+4096)&&!page_free(NULL));
    assert(page_free(p)&&!page_free(p));
    assert(page_test()==1&&free_frames==1);
    assert(page_free(p+8192)&&free_frames==2);
    assert(p[4096]==2&&p[12288]==3);
    assert(!memory_start(map,sizeof map-1,40,1));
    assert(!memory_start(map,sizeof map,0,1));
    assert(!memory_start(map,sizeof map,40,2));
    map[2].start=a;
    assert(!memory_start(map,sizeof map,40,1)&&!page_alloc());
    map[2].start=UINT64_MAX-4095;
    assert(!memory_start(map,sizeof map,40,1));
    munmap(p,16384);
    puts("RAM: reserved regions, allocation, reuse, bad maps and overflow OK");
}
