#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../drivers/fat32.h"
static u8 image[64][512];
static int read_sector(u32 lba,u8 *out){if(lba>=64)return 0;memcpy(out,image[lba],512);return 1;}
static int write_sector(u32 lba,u8 *in){if(lba>=64)return 0;memcpy(image[lba],in,512);return 1;}
static int flush(void){return 1;}
int main(void){
    u8 name[11]={'L','A','T','T','E','R',' ',' ','D','A','T'};
    struct block_device disk={512,read_sector,write_sector,flush};
    image[0][510]=0x55;image[0][511]=0xaa;image[0][450]=0xef;
    image[0][454]=1;image[0][458]=63;
    image[1][11]=0;image[1][12]=2;image[1][510]=0x55;image[1][511]=0xaa;image[1][13]=1;
    image[1][14]=1;image[1][16]=2;image[1][36]=1;image[1][44]=2;
    image[2][8]=0xff;image[2][9]=0xff;image[2][10]=0xff;image[2][11]=0x0f;
    image[2][12]=0xff;image[2][13]=0xff;image[2][14]=0xff;image[2][15]=0x0f;
    image[4][0]=name[0];memcpy(image[4],name,11);image[4][11]=0x20;
    image[4][26]=3;image[4][28]=5;
    image[5][0]='h';image[5][1]='e';image[5][2]='l';image[5][3]='l';image[5][4]='o';
    u8 output[8]={0};u32 size=0;
    u8 listing[64]={0};
    assert(fat32_list_root(&disk,listing,sizeof listing)==11);
    assert(!memcmp(listing,"LATTER.DAT\n",11));
    assert(fat32_list_root(&disk,listing,10)==-1);
    image[4][32]=0x41;image[4][32+11]=0x0f;
    memcpy(image[4]+64,"GAMES      ",11);image[4][64+11]=0x10;
    assert(fat32_list_root(&disk,listing,sizeof listing)==18);
    assert(!memcmp(listing,"LATTER.DAT\nGAMES/\n",18));
    assert(fat32_read_file(&disk,&name,1,output,sizeof output,&size));
    assert(size==5&&!memcmp(output,"hello",5));
    assert(!fat32_read_file(&disk,&name,1,output,4,&size));
    // A fragmented file ends three bytes into the second cluster.
    u8 large[516]={0};
    image[4][28]=3;image[4][29]=2;
    image[2][12]=6;image[2][13]=image[2][14]=image[2][15]=0;
    memset(image[2]+24,0xff,4);
    memset(image[5],0xa5,512);
    memcpy(image[8],"end!",4);
    assert(fat32_read_file(&disk,&name,1,large,sizeof large,&size));
    assert(size==515&&!memcmp(large,image[5],512));
    assert(!memcmp(large+512,"end",3)&&large[515]==0);

    // A loop can provide enough bytes but never ends at the declared size.
    memset(image[2]+24,0,4);
    image[2][24]=3;
    assert(!fat32_read_file(&disk,&name,1,large,sizeof large,&size));
    assert(size==0);
    image[2][12]=3;
    assert(!fat32_read_file(&disk,&name,1,large,sizeof large,&size));
    memset(image[2]+12,0xff,4);
    assert(!fat32_read_file(&disk,&name,1,large,sizeof large,&size));
    image[4][29]=0;
    image[2][12]=0xf7; // Bad cluster even though the bytes fit.
    assert(!fat32_read_file(&disk,&name,1,large,sizeof large,&size));
    image[4][28]=image[4][26]=0;
    assert(fat32_read_file(&disk,&name,1,NULL,0,&size)&&size==0);
    name[0]='X';
    assert(!fat32_read_file(&disk,&name,1,output,sizeof output,&size));
    puts("FAT32: root lookup, fragmentation and chain validation OK");
}
