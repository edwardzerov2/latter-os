#include <stdint.h>
#include "latter.h"

typedef uint32_t Pixel;
extern const unsigned char glyphs[];
struct surface {volatile Pixel *base; int w,h,pitch,bgr;};
static struct surface d;

static Pixel color(Pixel rgb){
    if(d.bgr)return rgb;
    return (rgb&0xff00)|((rgb&255)<<16)|(rgb>>16);
}
static void box(int x,int y,int w,int h,Pixel rgb){
    if(x<0){w+=x;x=0;}
    if(y<0){h+=y;y=0;}
    if(x+w>d.w)w=d.w-x;
    if(y+h>d.h)h=d.h-y;
    if(w<=0||h<=0)return;
    Pixel c=color(rgb);
    for(int j=0;j<h;j++){
        volatile Pixel *row=d.base+(j+y)*d.pitch+x;
        for(int i=0;i<w;i++)row[i]=c;
    }
}
static void label(int x,int y,const char *s,int scale,Pixel ink){
    while(*s){
        unsigned ch=(unsigned char)*s++;
        if(ch<32||ch>126)ch='?';
        for(int j=0;j<7;j++){
            unsigned bits=glyphs[(ch-32)*7+j];
            for(int i=0;i<7;i++)
                if(bits&(64>>i))box(x+i*scale,y+j*scale,scale,scale,ink);
        }
        x+=7*scale;
    }
}
static int number(int x,int y,unsigned n,int scale){
    if(n>=10)x=number(x,y,n/10,scale);
    char digit[2]={'0'+n%10,0};
    label(x,y,digit,scale,0xe3e6e8);
    return x+7*scale;
}
static unsigned noise(unsigned x){
    x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;
    return x^(x>>16);
}
static int ridge(int x,int step,unsigned seed){
    unsigned k=x/step;
    int f=x%step;
    return ((int)(noise(k+seed)%128)*(step-f)+(int)(noise(k+1+seed)%128)*f)/step;
}
static void landscape(void){
    int w=d.w,h=d.h;
    for(int y=0;y<h;y++){
        int t=32*y/h;
        box(0,y,w,1,0x141720+t*0x020202);
    }
    for(unsigned i=1;i<160;i++)
        box(noise(i)%w,noise(i+501)%(h/2),1+(i%11==0),1,0x808392);
    int r=(w<h?w:h)/9;
    for(int y=-r;y<=r;y++){
        int x=r;
        while(x*x+y*y>r*r)x--;
        box(3*w/4-x,h*34/100+y,2*x+1,1,0xd1c0aa);
    }
    static const Pixel mountains[]={0x555969,0x3d4252,0x2b303d,0x1c202a,0x11151d};
    for(int layer=0;layer<5;layer++){
        for(int x=0;x<w;x++){
            int u=x*1024/w+layer*263;
            int v=ridge(u,128,17)+ridge(u,39,123)/3+ridge(u,9,74)/8;
            int y=h*(525+layer*90-v)/1000;
            box(x,y,1,h-y,mountains[layer]);
            if(layer==3 && x%3==0){
                int size=3+noise(x)%15;
                for(int j=0;j<size;j++)box(x-j/5,y-size+j,1+j/5*2,1,mountains[layer]);
            }
        }
    }
}
int display_draw(volatile Pixel *base,unsigned w,unsigned h,unsigned pitch,unsigned format,unsigned panel){
    if(!base||w<640||h<400||pitch<w||pitch>16384||h>16384||format>1)return 0;
    d=(struct surface){base,w,h,pitch,format};
    landscape();
    int s=1;
    while(s<4 && w>=640u*(s+1) && h>=360u*(s+1))s++;
    int x=24*s,y=(int)h/2-100*s;
    const Pixel white=0xe3e6e8,dim=0xa2a8b4,warm=0xd1b89c;
    box(0,0,w,32*s,0x101319);
    box(16*s,9*s,3*s,13*s,warm);box(19*s,19*s,9*s,3*s,warm);
    label(38*s,12*s,"LATTER OS",s,white);
    label(w-120*s,12*s,"DISPLAY  /  01",s,dim);
    if(panel){
        box(x+5*s,y+5*s,298*s,200*s,0x11141b);
        box(x,y,298*s,200*s,0x1a1e27);
        box(x,y,298*s,2*s,warm);
        x+=18*s;y+=20*s;
        label(x,y,"SISTEMA",2*s,white);
        label(x,y+30*s,"X86-64    /    UEFI GOP",s,dim);
        box(x,y+52*s,262*s,s,0x393f4b);
        label(x,y+73*s,"RESOLUCAO",s,dim);
        int nx=number(x+114*s,y+73*s,w,s);
        label(nx,y+73*s," x ",s,dim);
        number(nx+21*s,y+73*s,h,s);
        label(x,y+99*s,"PIXEL",s,dim);
        label(x+114*s,y+99*s,format?"BGRX 32":"RGBX 32",s,white);
        label(x,y+125*s,"HEAP LIVRE",s,dim);
        nx=number(x+114*s,y+125*s,heap_free_bytes()/1024,s);
        label(nx,y+125*s," KiB",s,white);
        box(x,y+155*s,6*s,6*s,warm);
        label(x+14*s,y+155*s,"FRAMEBUFFER ATIVO",s,warm);
    }
    label(20*s,h-25*s,panel?"[I] OCULTAR PAINEL":"[I] MOSTRAR PAINEL",s,dim);
    label(w-104*s,h-25*s,"[Q] TERMINAL",s,white);
    return 1;
}
