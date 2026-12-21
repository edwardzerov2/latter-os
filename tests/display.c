#include <stdio.h>
#include <assert.h>
#include <stdint.h>
#include "../runtime/display.c"
size_t heap_free_bytes(void){return 512*1024-16;}
static Pixel image[1280*720+1];
int main(int argc,char **argv){
    assert(!display_draw(NULL,640,400,640,1,1));
    assert(!display_draw(image,640,400,639,1,1));
    assert(!display_draw(image,640,400,640,2,1));
    assert(display_draw(image,640,400,656,0,1));
    assert(image[100*656+24]==0x9cb8d1&&image[640]==0);
    assert(display_draw(image,1280,720,1280,1,1));
    assert(image[1280*720]==0);
    if(argc==2){
        FILE *f=fopen(argv[1],"wb");
        assert(f);
        fprintf(f,"P6\n1280 720\n255\n");
        for(int i=0;i<1280*720;i++){
            fputc(image[i]>>16,f);fputc(image[i]>>8,f);fputc(image[i],f);
        }
        assert(!fclose(f));
    }
    puts("GOP: RGBX, BGRX, pitch, bounds and panel OK");
    return 0;
}
