#include "latter.h"
#include <stdint.h>
#define SLOTS 4
struct task {
    _Alignas(16) uintptr_t stack[2048];
    uintptr_t *sp;
    void (*entry)(void *);
    void *arg;
};
static struct task slots[SLOTS],*active;
static uintptr_t *dispatcher;
static unsigned cursor;
extern void switch_stack(uintptr_t **save,uintptr_t *load);

void task_yield(void){
    if(active)switch_stack(&active->sp,dispatcher);
}
static void begin(void){
    active->entry(active->arg);
    active->entry=NULL;
    task_yield();
    __builtin_trap();
}
int task_spawn(void (*entry)(void *),void *arg){
    if(!entry)return 0;
    for(unsigned i=0;i<SLOTS;i++){
        struct task *t=slots+i;
        if(t->entry)continue;
        t->entry=entry;
        t->arg=arg;
        // Six saved registers, return target and ABI alignment padding.
        t->sp=t->stack+2048-8;
        for(unsigned j=0;j<6;j++)t->sp[j]=0;
        t->sp[6]=(uintptr_t)begin;
        return 1;
    }
    return 0;
}
int task_step(void){
    if(active)return 0;
    for(unsigned i=0;i<SLOTS;i++){
        struct task *t=slots+cursor;
        cursor=(cursor+1)%SLOTS;
        if(!t->entry)continue;
        active=t;
        switch_stack(&dispatcher,t->sp);
        active=NULL;
        return 1;
    }
    return 0;
}
