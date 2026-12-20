// Compare the native filesystem reader with the original executable.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../drivers/fat32.h"

static FILE *image;
static int read_sector(u32 lba,u8 *out){
    return fseek(image,(long)lba*512,SEEK_SET)==0 && fread(out,1,512,image)==512;
}

int main(int argc,char **argv){
    assert(argc==3);
    image=fopen(argv[1],"rb");
    FILE *original=fopen(argv[2],"rb");
    assert(image && original && fseek(original,0,SEEK_END)==0);
    long length=ftell(original);
    assert(length>0 && length<=1048576);
    rewind(original);
    u8 *expected=malloc(length), *actual=malloc(length);
    assert(expected && actual && fread(expected,1,length,original)==(size_t)length);
    struct block_device disk={512,read_sector,NULL,NULL};
    u8 listing[256]={0};
    int listed=fat32_list_root(&disk,listing,sizeof listing-1);
    assert(listed>0 && listed<(int)sizeof listing);
    listing[listed]=0;
    assert(strstr((char*)listing,"EFI/\n"));
    static const u8 path[][11]={{'E','F','I',' ',' ',' ',' ',' ',' ',' ',' '},
        {'G','A','M','E','S',' ',' ',' ',' ',' ',' '},
        {'S','N','A','K','E',' ',' ',' ','E','F','I'}};
    listed=fat32_list_dir(&disk,path,1,listing,sizeof listing-1);
    assert(listed>0 && listed<(int)sizeof listing);
    listing[listed]=0;
    assert(strstr((char*)listing,"GAMES/\n"));
    listed=fat32_list_dir(&disk,path,2,listing,sizeof listing-1);
    assert(listed>0 && listed<(int)sizeof listing);
    listing[listed]=0;
    assert(strstr((char*)listing,"SNAKE.EFI\n"));
    u32 size=0;
    assert(fat32_read_file(&disk,path,3,actual,length,&size));
    assert(size==(u32)length && memcmp(expected,actual,size)==0);
    printf("FAT32 /EFI/GAMES/SNAKE.EFI: %u bytes conferidos\n",size);
    free(actual);free(expected);fclose(original);fclose(image);
}
