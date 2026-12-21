#include "latter.h"
#include <stdint.h>
static char trace[7];
static unsigned pos;
static void worker(void *arg){
    const char *s=arg;
    for(int i=0;i<3;i++){
        if(pos<6)trace[pos++]=s[i];
        task_yield();
    }
}
int task_check(void){
    pos=0;
    if(!task_spawn(worker,"ABC")||!task_spawn(worker,"123"))return 0;
    for(unsigned i=0;i<12 && task_step();i++){}
    return pos==6 && (!strcmp(trace,"A1B2C3")||!strcmp(trace,"1A2B3C"));
}
int libc_check(void){
    size_t before=heap_free_bytes();
    char *p=calloc(16,1);
    if(!p)return 0;
    int ok=!p[15]&&!((uintptr_t)p&15);
    memcpy(p,"abc",4);
    memmove(p+1,p,4);
    char *q=realloc(p,256);
    ok=ok&&q&&strlen(q)==4&&!memcmp(q,"aabc",5);
    free(q?q:p);
    return ok&&before==heap_free_bytes();
}
