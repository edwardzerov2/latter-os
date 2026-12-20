// USB Mass Storage Bulk-Only Transport on the second UHCI root port.
// The boot keyboard remains on port 1; this path stores one FAT32 test file.
#include "block.h"
struct PACKED storage_cbw {
    u32 signature, tag, length;
    u8 flags, lun, command_length, command[16];
};
struct PACKED storage_csw {u32 signature,tag,residue;u8 status;};
static u8 storage_in,storage_out,storage_interface;
static u16 storage_packet;
static u8 storage_toggle_in,storage_toggle_out;
static u32 storage_tag;
static struct storage_cbw storage_cbw ALIGNED(16);
static struct storage_csw storage_csw ALIGNED(16);
static u8 storage_data[512] ALIGNED(16);
static u8 storage_directory[512] ALIGNED(16);
static u8 storage_fat[512] ALIGNED(16);
static const u8 storage_name[11]={'L','A','T','T','E','R',' ',' ','D','A','T'};
static const u8 storage_record[]="Latter OS native storage OK.\n";

static int bulk_transfer(u8 endpoint,int input,u8 *buffer,unsigned length,u8 *toggle){
    unsigned count=(length+storage_packet-1)/storage_packet;
    if(!count||count>34)return 0;
    unsigned pos=0;
    for(unsigned i=0;i<count;i++){
        unsigned n=length-pos;
        if(n>storage_packet)n=storage_packet;
        descriptor(i,input?0x69:0xe1,endpoint,*toggle,buffer+pos,n);
        *toggle^=1;pos+=n;
    }
    td[count-1].next=1;
    submit(&td[0].next);
    for(int wait=0;wait<500;wait++){
        wait_ms(1);
        if(qh[1]&1){
            barrier();
            for(unsigned i=0;i<count;i++)
                if(td[i].status&(ACTIVE|TD_ERRORS))return 0;
            return 1;
        }
    }
    return 0;
}

static int scsi_command(const u8 *command,u8 command_length,u8 *buffer,
                        u32 length,int input){
    storage_cbw.signature=0x43425355;
    storage_cbw.tag=++storage_tag;
    storage_cbw.length=length;
    storage_cbw.flags=input?0x80:0;
    storage_cbw.lun=0;
    storage_cbw.command_length=command_length;
    for(int i=0;i<16;i++)storage_cbw.command[i]=i<command_length?command[i]:0;
    if(!bulk_transfer(storage_out,0,(u8*)&storage_cbw,sizeof storage_cbw,
                      &storage_toggle_out))return 0;
    if(length && !bulk_transfer(input?storage_in:storage_out,input,buffer,length,
                                input?&storage_toggle_in:&storage_toggle_out))return 0;
    if(!bulk_transfer(storage_in,1,(u8*)&storage_csw,sizeof storage_csw,
                      &storage_toggle_in))return 0;
    return storage_csw.signature==0x53425355 &&
           storage_csw.tag==storage_cbw.tag && storage_csw.status==0;
}

static int storage_endpoints(int length){
    int found=0,valid_interface=0;
    storage_in=storage_out=0;
    storage_interface=0;
    for(int pos=0;pos<length;){
        const u8 *d=reply+pos;
        if(length-pos<2||d[0]<2||d[0]>length-pos)return 0;
        if(d[1]==4){
            if(d[0]<9)return 0;
            valid_interface=d[5]==8&&d[6]==6&&d[7]==0x50;
            if(valid_interface)storage_interface=d[2];
        }else if(valid_interface&&d[1]==5&&d[0]>=7&&(d[3]&3)==2){
            u16 packet=d[4]|((u16)d[5]<<8);
            if(packet<8||packet>64)return 0;
            if(d[2]&0x80){storage_in=d[2]&15;storage_packet=packet;}
            else storage_out=d[2]&15;
            if(storage_in&&storage_out)found=1;
        }
        pos+=d[0];
    }
    return found;
}

static int storage_port_init(void){
    u16 port=base+18;
    out16(port,0);wait_ms(3);
    out16(port,2);wait_ms(12);
    if(in16(port)&2)return 0;
    out16(port,0);wait_ms(10);
    out16(port,512);wait_ms(55);
    out16(port,0);wait_ms(15);
    out16(port,14);wait_ms(12);
    u16 status=in16(port);
    if((status&5)!=5)return 0;
    speed=(status&256)?1u<<26:0;
    addr=0;packet=8;
    out16(base,0xc1);
    if(!control(128,6,0x100,0,8)||reply[1]!=1)return 0;
    packet=reply[7];
    if(packet!=8&&packet!=16&&packet!=32&&packet!=64)return 0;
    if(!control(0,5,2,0,0))return 0;
    wait_ms(5);addr=2;
    if(!control(128,6,0x200,0,9)||reply[1]!=2)return 0;
    int total=reply[2]+256*reply[3];
    if(total<9||total>256||!control(128,6,0x200,0,total))return 0;
    u8 config=reply[5];
    if(!storage_endpoints(total)||!control(0,9,config,0,0))return 0;
    if(!control(33,0xff,0,storage_interface,0))return 0;
    if(!control(2,1,0,storage_in,0)||!control(2,1,0,storage_out,0))return 0;
    storage_toggle_in=storage_toggle_out=0;
    return 1;
}

static u32 storage_u32(const u8 *p){
    return (u32)p[0]|((u32)p[1]<<8)|((u32)p[2]<<16)|((u32)p[3]<<24);
}
static u16 storage_u16(const u8 *p){return (u16)p[0]|((u16)p[1]<<8);}
static void storage_put32(u8 *p,u32 v){
    p[0]=v;p[1]=v>>8;p[2]=v>>16;p[3]=v>>24;
}
static int storage_read_sector(u32 lba,u8 *buffer){
    u8 command[10]={0x28,0,(u8)(lba>>24),(u8)(lba>>16),
                    (u8)(lba>>8),(u8)lba,0,0,1,0};
    return scsi_command(command,10,buffer,512,1);
}
static int storage_write_sector(u32 lba,u8 *buffer){
    u8 command[10]={0x2a,0,(u8)(lba>>24),(u8)(lba>>16),
                    (u8)(lba>>8),(u8)lba,0,0,1,0};
    return scsi_command(command,10,buffer,512,0);
}
static int storage_flush(void){
    u8 command[10]={0x35};
    return scsi_command(command,10,0,0,0);
}
static struct block_device usb_block_device={512,storage_read_sector,
                                             storage_write_sector,storage_flush};

// Create/update LATTER.DAT in the FAT32 root and verify it through USB again.
static int storage_fat_roundtrip(struct block_device *disk){
    if(!disk||disk->sector_size!=512||!disk->read_sector(0,storage_data)||storage_data[510]!=0x55||
       storage_data[511]!=0xaa||
       (storage_data[450]!=0x0b&&storage_data[450]!=0x0c&&storage_data[450]!=0xef))
        return 0;
    u32 partition=storage_u32(storage_data+454);
    u32 partition_sectors=storage_u32(storage_data+458);
    if(!partition||!partition_sectors||!disk->read_sector(partition,storage_data))return 0;
    if(storage_u16(storage_data+11)!=512||storage_data[510]!=0x55||
       storage_data[511]!=0xaa)return 0;
    u32 spc=storage_data[13],reserved=storage_u16(storage_data+14);
    u32 fats=storage_data[16],fat_sectors=storage_u32(storage_data+36);
    u32 root=storage_u32(storage_data+44),data_lba;
    if(!spc||(spc&(spc-1))||spc>128||!reserved||!fats||fats>2||
       !fat_sectors||root<2||root>0x0fffffef)return 0;
    data_lba=partition+reserved+fats*fat_sectors;
    if(data_lba>=partition+partition_sectors||
       root>=2+(partition+partition_sectors-data_lba)/spc)return 0;
    u32 root_lba=data_lba+(root-2)*spc;
    if(root_lba>=partition+partition_sectors||!disk->read_sector(root_lba,storage_directory))return 0;
    int slot=-1;
    u32 file_cluster=0;
    for(int i=0;i<16;i++){
        u8 *entry=storage_directory+i*32;
        if(entry[0]==0||entry[0]==0xe5){if(slot<0)slot=i;continue;}
        if(equal(entry,storage_name,11)){
            file_cluster=((u32)storage_u16(entry+20)<<16)|storage_u16(entry+26);
            slot=i;break;
        }
    }
    if(slot<0)return 0;
    int existing=file_cluster>=2;
    u32 fat_index=0,fat_lba=0;
    if(!existing){
        int found=0;
        for(u32 sector=0;sector<fat_sectors&&!found;sector++){
            if(!disk->read_sector(partition+reserved+sector,storage_fat))return 0;
            for(u32 i=0;i<128;i++){
                u32 cluster=sector*128+i;
                if(cluster<2)continue;
                if(storage_u32(storage_fat+i*4)==0){file_cluster=cluster;fat_index=i;fat_lba=sector;found=1;break;}
            }
        }
        if(!found)return 0;
    }else{
        if(file_cluster>=2+(partition+partition_sectors-data_lba)/spc)return 0;
        fat_index=(file_cluster*4)%512/4;
        fat_lba=(file_cluster*4)/512;
        if(fat_lba>=fat_sectors||!disk->read_sector(partition+reserved+fat_lba,storage_fat))return 0;
    }
    for(int i=0;i<512;i++)storage_data[i]=0;
    for(unsigned i=0;i<sizeof storage_record-1;i++)storage_data[i]=storage_record[i];
    u32 file_lba=data_lba+(file_cluster-2)*spc;
    if(file_lba>=partition+partition_sectors||!disk->write_sector(file_lba,storage_data))return 0;
    if(!existing){
        storage_put32(storage_fat+fat_index*4,0x0fffffff);
        if(!disk->write_sector(partition+reserved+fat_lba,storage_fat))return 0;
        if(fats==2&&!disk->write_sector(partition+reserved+fat_sectors+fat_lba,storage_fat))return 0;
        u8 *entry=storage_directory+slot*32;
        for(int i=0;i<32;i++)entry[i]=0;
        for(int i=0;i<11;i++)entry[i]=storage_name[i];
        entry[11]=0x20;
        entry[20]=(u8)(file_cluster>>16);entry[21]=(u8)(file_cluster>>24);
        entry[26]=(u8)file_cluster;entry[27]=(u8)(file_cluster>>8);
        storage_put32(entry+28,sizeof storage_record-1);
        if(!disk->write_sector(root_lba,storage_directory))return 0;
    }else{
        u8 *entry=storage_directory+slot*32;
        storage_put32(entry+28,sizeof storage_record-1);
        if(!disk->write_sector(root_lba,storage_directory))return 0;
    }
    if(!disk->flush())return 0;
    u32 read_size=0;
    if(!fat32_read_file(disk,&storage_name,1,storage_data,sizeof storage_data,&read_size)||
       read_size!=sizeof storage_record-1)return 0;
    return equal(storage_data,storage_record,sizeof storage_record-1);
}

static int storage_access(u8 *game,u32 capacity,u8 *listing,u32 listing_capacity,u32 listing_depth){
    if(!base||!usb_ready)return 0;
    u8 old_addr=addr,old_ep=ep,old_toggle=toggle,old_packet=packet;
    u32 old_speed=speed;
    int ok=storage_port_init();
    if(ok){u8 inquiry[6]={0x12,0,0,0,36,0};ok=scsi_command(inquiry,6,storage_data,36,1);}
    if(ok && game){
        static const u8 path[][11]={{'E','F','I',' ',' ',' ',' ',' ',' ',' ',' '},
            {'G','A','M','E','S',' ',' ',' ',' ',' ',' '},
            {'S','N','A','K','E',' ',' ',' ','E','F','I'}};
        u32 size=0;
        ok=fat32_read_file(&usb_block_device,path,3,game,capacity,&size) &&
           size>=2 && game[0]=='M' && game[1]=='Z' ? (int)size : 0;
    }else if(ok && listing){
        static const u8 dirs[][11]={{'E','F','I',' ',' ',' ',' ',' ',' ',' ',' '},
            {'G','A','M','E','S',' ',' ',' ',' ',' ',' '}};
        if(listing_depth>2)ok=-1;
        else if(!listing_depth)ok=fat32_list_root(&usb_block_device,listing,listing_capacity);
        else ok=fat32_list_dir(&usb_block_device,dirs,listing_depth,listing,listing_capacity);
        if(ok==0)ok=-2;
    }else if(ok){
        ok=storage_fat_roundtrip(&usb_block_device);
    }
    addr=old_addr;ep=old_ep;toggle=old_toggle;packet=old_packet;speed=old_speed;
    if(usb_ready)arm();
    return ok;
}

int devices_storage_test(void){return storage_access(NULL,0,NULL,0,0);}
int devices_read_game(u8 *buffer,u32 capacity){return storage_access(buffer,capacity,NULL,0,0);}
int devices_list_dir(u8 *buffer,u32 capacity,u32 depth){
    return storage_access(NULL,0,buffer,capacity,depth);
}
