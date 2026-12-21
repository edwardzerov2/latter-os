// Platform adapter for a 320x200, 32-bit DoomGeneric build.
// The standalone diagnostic supplies its own screen, never game data.
#include <stdint.h>
#include "latter.h"
#ifdef LATTER_DG_ENGINE
#include "doomgeneric.h"
#include "doomkeys.h"
_Static_assert(DOOMGENERIC_RESX==320 && DOOMGENERIC_RESY==200,"expected 320x200");
_Static_assert(sizeof(*DG_ScreenBuffer)==4,"expected 32-bit pixels");
#else
static uint32_t diagnostic[320*200];
static uint32_t *DG_ScreenBuffer=diagnostic;
enum {KEY_RIGHTARROW=0xae,KEY_LEFTARROW=0xac,KEY_DOWNARROW=0xaf,KEY_UPARROW=0xad,
      KEY_ESCAPE=27,KEY_ENTER=13,KEY_USE=0xa2,KEY_FIRE=0xa3,KEY_RSHIFT=0xb6};
#endif
extern unsigned game_frame(void);
extern int game_keyboard(unsigned char *state);
extern void devices_wait_tick(void);
static volatile uint32_t *video;
static unsigned pitch,bgr,left,top,width,height,last,ticks;
static unsigned short xmap[16384];
static unsigned char held[256],target[256];

int game_video(volatile uint32_t *fb,unsigned w,unsigned h,unsigned stride,unsigned format){
    video=NULL;
    if(!fb||w<320||h<200||stride<w||stride>16384||h>16384||format>1)return 0;
    video=fb;pitch=stride;bgr=format;
    width=w*3<=h*4?w:h*4/3;
    height=width*3/4;
    left=(w-width)/2;top=(h-height)/2;
    for(unsigned i=0;i<width;i++)xmap[i]=i*320/width;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)video[y*pitch+x]=0;
    return 1;
}
void DG_Init(void){
    ticks=0;last=game_frame();
    memset(held,0,sizeof held);memset(target,0,sizeof target);
}
void DG_DrawFrame(void){
    if(!video||!DG_ScreenBuffer)return;
    for(unsigned y=0;y<height;y++){
        const uint32_t *src=DG_ScreenBuffer+(y*200/height)*320;
        volatile uint32_t *dst=video+(y+top)*pitch+left;
        for(unsigned x=0;x<width;x++){
            uint32_t p=src[xmap[x]]&0xffffff;
            dst[x]=bgr?p:((p&255)<<16)|(p&0xff00)|(p>>16);
        }
    }
}
// UHCI FRNUM advances once per ms. Sample at least once per 2048 ms.
uint32_t DG_GetTicksMs(void){
    unsigned n=game_frame();
    ticks+=(n-last)&2047;last=n;
    return ticks;
}
void DG_SleepMs(uint32_t n){
    while(n--){devices_wait_tick();DG_GetTicksMs();}
}
void DG_SetWindowTitle(const char *title){(void)title;}
static unsigned translate_usage(unsigned k){
    if(k>=4&&k<=29)return 'a'+k-4;
    if(k>=30&&k<=39)return "1234567890"[k-30];
    switch(k){
        case 40:return KEY_ENTER;
        case 41:return KEY_ESCAPE;
        case 42:return 127;
        case 43:return 9;
        case 44:return KEY_USE;
        case 79:return KEY_RIGHTARROW;
        case 80:return KEY_LEFTARROW;
        case 81:return KEY_DOWNARROW;
        case 82:return KEY_UPARROW;
        default:return 0;
    }
}
static int next_event(int *pressed,unsigned char *key){
    for(int i=1;i<256;i++)if(held[i]!=target[i]){
        *pressed=held[i]=target[i];*key=i;
        return 1;
    }
    return 0;
}
int DG_GetKey(int *pressed,unsigned char *key){
    if(next_event(pressed,key))return 1;
    unsigned char hid[8];
    if(!game_keyboard(hid))return 0;
    memset(target,0,sizeof target);
    if(hid[0]&0x11)target[KEY_FIRE]=1;
    if(hid[0]&0x22)target[KEY_RSHIFT]=1;
    for(int i=2;i<8;i++)target[translate_usage(hid[i])]=1;
    return next_event(pressed,key);
}
#ifndef LATTER_DG_ENGINE
extern const unsigned char glyphs[];
static void text_at(int x,int y,const char *s){
    while(*s){
        const unsigned char *g=glyphs+7*(*s++-32);
        for(int j=0;j<7;j++)for(int i=0;i<7;i++)
            if(g[j]&(64>>i))diagnostic[(y+j)*320+x+i]=0xe3e6e8;
        x+=7;
    }
}
static void digits(int x,int y,unsigned n){
    char buf[11];int i=10;buf[i]=0;
    do{buf[--i]='0'+n%10;n/=10;}while(n);
    text_at(x,y,buf+i);
}
static void show(unsigned key,int down){
    static const uint32_t colors[]={0xb45e57,0xc79667,0xc1b782,0x679478,0x568d9d,0x626bab,0x92699a,0xbcc0cb};
    for(int y=0;y<200;y++)for(int x=0;x<320;x++)
        diagnostic[y*320+x]=(y>=47&&y<84)?colors[x/40]:0x181c26;
    text_at(16,16,"LATTER OS   /   DGTEST");
    text_at(16,31,"320 X 200    RGB    4:3");
    text_at(16,101,"TECLA");digits(91,101,key);
    text_at(165,101,down?"PRESSIONADA":"SOLTA");
    text_at(16,122,"TEMPO MS");digits(91,122,DG_GetTicksMs());
    text_at(16,151,"TESTE SETAS, CTRL, SHIFT E ESPACO");
    text_at(16,175,"[Q] VOLTAR AO TERMINAL");
    DG_DrawFrame();
}
int game_test(void){
    DG_Init();
    DG_SleepMs(4);
    if(!DG_GetTicksMs())return 0;
    show(0,0);
    unsigned start=DG_GetTicksMs();
    unsigned budget=30000;
    while(budget-- && DG_GetTicksMs()-start<30000){
        int down;unsigned char key;
        if(DG_GetKey(&down,&key)){
            if(down&&(key=='q'||key==KEY_ESCAPE))return 1;
            show(key,down);
        }else DG_SleepMs(1);
        if(!game_keyboard(NULL))return 0;
    }
    return 1;
}
#endif
