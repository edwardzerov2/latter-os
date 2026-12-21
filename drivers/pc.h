#pragma once
// PC lab only. The polling kernel is single-threaded and leaves NMIs enabled.
static u8 cmos_read(u8 index){
    out8(0x70,index);
    return in8(0x71);
}
static int rtc_number(u8 raw,int binary){
    if(binary)return raw;
    if((raw&15)>9 || (raw>>4)>9)return -1;
    return (raw>>4)*10+(raw&15);
}
static int rtc_sample(u8 *out){
    if(cmos_read(10)&128)return 0;
    u8 mode=cmos_read(11);
    if(mode&128)return 0;
    u8 sec=cmos_read(0),min=cmos_read(2),hour=cmos_read(4);
    if(cmos_read(10)&128)return 0;
    int binary=mode&4;
    int h=rtc_number(hour&127,binary);
    int m=rtc_number(min,binary),s=rtc_number(sec,binary);
    if(h<0||m<0||s<0||m>59||s>59)return 0;
    if(mode&2){
        if((hour&128)||h>23)return 0;
    }else{
        if(h<1||h>12)return 0;
        h=h%12+((hour&128)?12:0);
    }
    out[0]=h;out[1]=m;out[2]=s;
    return 1;
}
// On success write exactly HH:MM:SS and a newline.
int devices_rtc(u8 *out,u32 capacity){
    if(!out||capacity<9)return 0;
    u8 a[3],b[3];
    for(int retry=0;retry<8;retry++){
        if(rtc_sample(a)&&rtc_sample(b)&&equal(a,b,3)){
            for(int i=0;i<3;i++){
                out[i*3]='0'+a[i]/10;
                out[i*3+1]='0'+a[i]%10;
                out[i*3+2]=i==2?'\n':':';
            }
            return 9;
        }
        wait_ms(1);
    }
    return 0;
}
static void pci_hex(u8 *dst,u32 value,int width){
    while(width){
        u8 digit=value&15;
        dst[--width]=digit<10?'0'+digit:'a'+digit-10;
        value>>=4;
    }
}
// Bus 00 only. Each row is "00:dd.f vvvv:pppp ccss\n".
int devices_lspci(u8 *out,u32 capacity){
    u32 used=0;
    if(!out)return 0;
    for(u32 dev=0;dev<65536;dev+=256){
        u32 id=pci(dev,0);
        if((id&65535)==65535)continue;
        if(capacity-used<23)return -1;
        u8 *p=out+used;
        p[0]='0';p[1]='0';p[2]=':';
        pci_hex(p+3,dev>>11,2);
        p[5]='.';p[6]='0'+((dev>>8)&7);p[7]=' ';
        pci_hex(p+8,id,4);p[12]=':';pci_hex(p+13,id>>16,4);
        p[17]=' ';pci_hex(p+18,pci(dev,8)>>16,4);p[22]='\n';
        used+=23;
    }
    return (int)used;
}
