#include <assert.h>
#include <stdio.h>
#include "../runtime/dg.c"
static unsigned frame;
static unsigned char keys[8];
unsigned game_frame(void){return frame&2047;}
int game_keyboard(unsigned char *state){
    if(state)memcpy(state,keys,8);
    return 1;
}
void devices_wait_tick(void){frame++;}
static uint32_t screen[810*600+1];
int main(void){
    frame=2046;
    DG_Init();
    DG_SleepMs(6);
    assert(DG_GetTicksMs()==6);
    assert(!game_video(NULL,800,600,800,1));
    assert(game_video(screen,800,480,810,1));
    diagnostic[0]=0x123456;
    diagnostic[63999]=0xabcd01;
    DG_DrawFrame();
    assert(!screen[79]&&screen[80]==0x123456);
    assert(screen[479*810+719]==0xabcd01&&!screen[479*810+720]);
    assert(game_video(screen,800,600,810,0));
    DG_DrawFrame();
    assert(screen[0]==0x563412&&screen[599*810+799]==0x01cdab);
    int down;unsigned char code;
    keys[0]=1;keys[2]=82;keys[3]=44;
    assert(DG_GetKey(&down,&code)&&down&&code==KEY_USE);
    assert(DG_GetKey(&down,&code)&&down&&code==KEY_FIRE);
    assert(DG_GetKey(&down,&code)&&down&&code==KEY_UPARROW);
    assert(!DG_GetKey(&down,&code));
    keys[2]=0;
    assert(DG_GetKey(&down,&code)&&!down&&code==KEY_UPARROW);
    assert(!DG_GetKey(&down,&code));
    puts("DG: RGB, pitch, 4:3, timer rollover, simultaneous keys and release OK");
    return 0;
}
