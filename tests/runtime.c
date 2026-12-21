#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "../runtime/latter.h"
#define MODEL
#include "../runtime/x86.c"
static _Alignas(4096) word pool[5][512];
static int used,limit;
void *page_alloc(void){
    if(used==limit)return NULL;
    return memset(pool[used++],0,4096);
}
int page_free(void *p){
    assert(used>0 && p==pool[used-1]);
    used--;
    return 1;
}
extern int task_check(void),libc_check(void);
static void once(void *p){(*(int *)p)++;}
int main(void){
    for(int i=0;i<100;i++)assert(task_check()&&libc_check());
    int n=0;
    for(int i=0;i<4;i++)assert(task_spawn(once,&n));
    assert(!task_spawn(once,&n));
    while(task_step()){}
    assert(n==4);
    size_t total=heap_free_bytes();
    assert(!calloc(SIZE_MAX,2));
    char *a=malloc(5),*b=malloc(130);
    assert(a&&b);
    a[0]=42;
    assert(!realloc(a,SIZE_MAX)&&a[0]==42);
    free(a);free(b);
    a=malloc(total);
    assert(a&&!malloc(1));
    free(a);
    assert(heap_free_bytes()==total);
    for(limit=0;limit<5;limit++)assert(!vm_check()&&!used);
    model_root[0]=123;
    assert(vm_check()&&!used&&model_root[SLOT]==0&&pool[0][0]==123);
    model_root[SLOT]=1;
    assert(!vm_check()&&!used);
    install_gate(241,0xffff123456789abcULL,8);
    struct gate g=idt[241];
    assert(sizeof g==16&&g.lo==0x9abc&&g.mid==0x5678&&g.high==0xffff1234&&
           g.cs==8&&g.flags==0x8e&&!g.ist&&!g.reserved);
    puts("Runtime: cooperative stacks, C heap, modeled page walk and IDT descriptor OK");
}
