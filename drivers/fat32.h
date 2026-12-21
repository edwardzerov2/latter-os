#pragma once
#include "block.h"

static u8 fat32_sector[512] __attribute__((aligned(16)));

static u16 fat32_u16(const u8 *p){return (u16)p[0]|((u16)p[1]<<8);}
static u32 fat32_u32(const u8 *p){
    return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);
}
// 8.3 directory listing. Returns byte count, or -1 on I/O/format error.
static int fat32_list_dir(struct block_device *disk,const u8 path[][11],u32 depth,
                          u8 *output,u32 capacity){
    u8 *sector=fat32_sector;
    if(!disk||!disk->read_sector||disk->sector_size!=512||!output||!capacity)return -1;
    if(!disk->read_sector(0,sector)||sector[510]!=0x55||sector[511]!=0xaa)return -1;
    u8 type=sector[450];
    if(type!=0x0b&&type!=0x0c&&type!=0xef)return -1;
    u32 partition=fat32_u32(sector+454),partition_size=fat32_u32(sector+458);
    if(!partition||!partition_size||partition+partition_size<partition||
       !disk->read_sector(partition,sector))return -1;
    u32 spc=sector[13],reserved=fat32_u16(sector+14),fats=sector[16];
    u32 fat_size=fat32_u32(sector+36),root=fat32_u32(sector+44);
    if(fat32_u16(sector+11)!=512||sector[510]!=0x55||sector[511]!=0xaa||
       !spc||(spc&(spc-1))||spc>128||!reserved||!fats||fats>2||!fat_size||root<2)return -1;
    u32 end=partition+partition_size,data=partition+reserved+fats*fat_size;
    if(data<partition||data>=end)return -1;
    u32 clusters=(end-data)/spc;
    if(root>=clusters+2)return -1;
    u32 used=0,cluster=root;
    if(depth&&!path)return -1;
    for(u32 level=0;level<depth;level++){
        int found=0,terminated=0;
        for(u32 chain=0;chain<clusters&&!found&&!terminated;chain++){
            if(cluster<2||cluster>=clusters+2)return -1;
            for(u32 s=0;s<spc&&!found&&!terminated;s++){
                u32 lba=data+(cluster-2)*spc+s;
                if(lba>=end||!disk->read_sector(lba,sector))return -1;
                for(int i=0;i<16;i++){
                    const u8 *entry=sector+i*32;
                    if(entry[0]==0){terminated=1;break;}
                    if(entry[0]==0xe5||(entry[11]&8)||!(entry[11]&16))continue;
                    int same=1;
                    for(int n=0;n<11;n++)if(entry[n]!=path[level][n])same=0;
                    if(same){
                        cluster=((u32)fat32_u16(entry+20)<<16)|fat32_u16(entry+26);
                        found=1;break;
                    }
                }
            }
            if(!found&&!terminated){
                u32 fat_lba=partition+reserved+(cluster*4)/512;
                if(fat_lba>=partition+reserved+fat_size||!disk->read_sector(fat_lba,sector))return -1;
                cluster=fat32_u32(sector+(cluster*4)%512)&0x0fffffff;
                if(cluster>=0x0ffffff8)terminated=1;
            }
        }
        if(!found)return -1;
    }
    for(u32 chain=0;chain<clusters;chain++){
        if(cluster<2||cluster>=clusters+2)return -1;
        for(u32 s=0;s<spc;s++){
            u32 lba=data+(cluster-2)*spc+s;
            if(lba>=end||!disk->read_sector(lba,sector))return -1;
            for(int i=0;i<16;i++){
                const u8 *entry=sector+i*32;
                if(entry[0]==0)return (int)used;
                if(entry[0]==0xe5||(entry[11]&8))continue;
                for(int n=0;n<8 && entry[n]!=' ';n++){
                    if(used>=capacity)return -1;
                    output[used++]=entry[n];
                }
                if(!(entry[11]&16) && entry[8]!=' '){
                    if(used>=capacity)return -1;
                    output[used++]='.';
                    for(int n=8;n<11 && entry[n]!=' ';n++){
                        if(used>=capacity)return -1;
                        output[used++]=entry[n];
                    }
                }
                if(entry[11]&16){
                    if(used>=capacity)return -1;
                    output[used++]='/';
                }
                if(used>=capacity)return -1;
                output[used++]='\n';
            }
        }
        u32 fat_lba=partition+reserved+(cluster*4)/512;
        if(fat_lba>=partition+reserved+fat_size||!disk->read_sector(fat_lba,sector))return -1;
        cluster=fat32_u32(sector+(cluster*4)%512)&0x0fffffff;
        if(cluster>=0x0ffffff8)return (int)used;
    }
    return -1;
}
static int fat32_list_root(struct block_device *disk,u8 *output,u32 capacity){
    return fat32_list_dir(disk,NULL,0,output,capacity);
}
static int fat32_read_file(struct block_device *disk,const u8 path[][11],u32 depth,
                                u8 *output,u32 capacity,u32 *file_size){
    u8 *sector=fat32_sector;
    if(!file_size)return 0;
    *file_size=0;
    if(!disk||!disk->read_sector||disk->sector_size!=512||!path||!depth)return 0;
    if(!disk->read_sector(0,sector)||sector[510]!=0x55||sector[511]!=0xaa)return 0;
    u8 type=sector[450];
    if(type!=0x0b&&type!=0x0c&&type!=0xef)return 0;
    u32 partition=fat32_u32(sector+454),partition_size=fat32_u32(sector+458);
    if(!partition||!partition_size||!disk->read_sector(partition,sector))return 0;
    u32 spc=sector[13],reserved=fat32_u16(sector+14),fats=sector[16];
    u32 fat_size=fat32_u32(sector+36),root=fat32_u32(sector+44);
    if(fat32_u16(sector+11)!=512||sector[510]!=0x55||sector[511]!=0xaa||
       !spc||(spc&(spc-1))||spc>128||!reserved||!fats||fats>2||!fat_size||root<2)return 0;
    u32 end=partition+partition_size,data=partition+reserved+fats*fat_size;
    if(end<partition||(u64)reserved+(u64)fats*fat_size>=partition_size)return 0;
    u32 clusters=(end-data)/spc;
    if(root>=clusters+2)return 0;
    u32 found_cluster=0,size=0,dir_cluster=root;
    for(u32 level=0;level<depth;level++){
        int found=0,terminated=0;
        for(u32 chain=0;chain<clusters&&!found&&!terminated;chain++){
            if(dir_cluster<2||dir_cluster>=clusters+2)return 0;
            for(u32 s=0;s<spc&&!found&&!terminated;s++){
                u32 lba=data+(dir_cluster-2)*spc+s;
                if(lba>=end||!disk->read_sector(lba,sector))return 0;
                for(int i=0;i<16;i++){
                    u8 *entry=sector+i*32;
                    if(entry[0]==0){terminated=1;break;}
                    if(entry[0]==0xe5||(entry[11]&8))continue;
                    if(!!(entry[11]&16)!=(level+1<depth))continue;
                    int same=1;for(int n=0;n<11;n++)if(entry[n]!=path[level][n])same=0;
                    if(same){
                        found_cluster=((u32)fat32_u16(entry+20)<<16)|fat32_u16(entry+26);
                        size=fat32_u32(entry+28);found=1;break;
                    }
                }
            }
            if(!found&&!terminated){
                u32 fat_lba=partition+reserved+(dir_cluster*4)/512;
                if(fat_lba>=partition+reserved+fat_size||!disk->read_sector(fat_lba,sector))return 0;
                dir_cluster=fat32_u32(sector+(dir_cluster*4)%512)&0x0fffffff;
                if(dir_cluster>=0x0ffffff8)terminated=1;
            }
        }
        if(!found)return 0;
        dir_cluster=found_cluster;
    }
    if((size && (found_cluster<2||found_cluster>=clusters+2))||size>capacity||
       (size&&!output))return 0;
    u32 written=0,cluster=found_cluster;
    while(written<size){
        if(cluster<2||cluster>=0x0ffffff0||cluster-2>=clusters)return 0;
        for(u32 s=0;s<spc&&written<size;s++){
            u32 lba=data+(cluster-2)*spc+s;
            if(lba>=end||!disk->read_sector(lba,sector))return 0;
            u32 n=size-written;if(n>512)n=512;
            for(u32 i=0;i<n;i++)output[written+i]=sector[i];
            written+=n;
        }
        // Require EOC exactly at the last cluster. A cyclic chain can
        // satisfy the byte count but cannot reach an end marker.
        u32 index=cluster/128;
        if(index>=fat_size||!disk->read_sector(partition+reserved+index,sector))return 0;
        cluster=fat32_u32(sector+(cluster%128)*4)&0x0fffffff;
        if(written==size){
            if(cluster<0x0ffffff8)return 0;
        }else if(cluster>=0x0ffffff0)return 0;
    }
    *file_size=size;
    return 1;
}
