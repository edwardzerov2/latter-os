// Fixed fake DMA addresses for the model: compile this test with -no-pie.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define MODEL
#include "../drivers/devices.c"
static u32 regs[32768] ALIGNED(131072),selector;
static int enabled,requests,mode=3,tail;
static const u8 peer[]={2,0,0,0,0,2};
static u8 index_reg,rtc_regs[12];
static int rollover;
static void out8(u16 port,u8 value){
    assert(port==0x70 && value<12);
    index_reg=value;
}
static u8 in8(u16 port){
    assert(port==0x71);
    if(index_reg==0 && rollover){rollover=0;return 0x59;}
    return rtc_regs[index_reg];
}
static u32 in32(u16 p){
    assert(p==0xcfc);
    switch(selector&65535){
    case 0:return 0x12378086;
    case 0x800:return 0x100e8086;
    case 0x808:return 0x02000001;
    case 0x810:return PTR(regs);
    case 0x1000:return 0x70208086;
    case 0x1020:return 0xc001;
    default:return ~0u;
    }
}
static void out32(u16 p,u32 v){
    if(p==0xcf8)selector=v;
    else assert(p==0xc008 && v==PTR(frames) && !(v&4095));
}
static void out16(u16 p,u16 v){
    if(p==0xcfc){assert(v&4);enabled++;}
}
static u16 in16(u16 p){return p==0xc010?5:0;}
static void transfer(void){
    if(qh[1]!=PTR(td) || (td[0].token&255)!=0x2d)return;
    const u8 conf[]={9,2,34,0,1,1,0,0x80,50,9,4,0,0,1,3,1,1,0,
                     9,33,0,1,0,1,34,63,0,7,5,0x81,3,8,0,10};
    const u8 dev[]={18,1,0,2,0,0,0,8};
    assert(td[0].buffer==PTR(setup));
    const u8 *src=setup[3]==1?dev:conf;
    int n=setup[6],pos=0;
    for(int i=0;i<35;i++){
        struct td *t=td+i;
        int size=((t->token>>21)+1)&2047;
        assert(t->status&ACTIVE);
        if(i && size){
            assert(pos+size<=n && (t->token&255)==0x69);
            memcpy((void *)(uintptr_t)t->buffer,src+pos,size);
            pos+=size;
        }
        t->status=(size-1)&2047;
        if(t->next==1)break;
        assert((t->next&~15u)==PTR(t+1));
    }
    assert(pos==n);requests++;qh[1]=1;
}
static void exchange(void){
    while(tail!=ti){
        u8 *p=output[tail],*r=input[ri];
        assert(tx[tail].len==60 && tx[tail].b==11);
        tail=(tail+1)%8;
        tx[(tail+7)%8].status=1;
        if(mode==1)continue;
        memcpy(r,p,60);copy(r,mac,6);copy(r+6,peer,6);
        if(be(p+12)==0x806){
            assert(be(p+20)==1 && equal(p+38,remote,4));
            put16(r+20,2);copy(r+22,peer,6);copy(r+28,remote,4);
            copy(r+32,mac,6);copy(r+38,local,4);
        }else{
            assert(be(p+12)==0x800 && !checksum(p+14,20) && !checksum(p+34,16));
            assert(p[34]==8 && equal(p,peer,6));
            copy(r+26,remote,4);copy(r+30,local,4);r[34]=0;put16(r+36,0);
            put16(r+36,checksum(r+34,16));
            if(mode==2)r[36]^=1;
        }
        rx[ri].len=60;rx[ri].status=3;
    }
}
static void wait_ms(int n){(void)n;transfer();exchange();}
static int key_event(int mod,int code){
    memset(report,0,8);report[0]=mod;report[2]=code;
    td[0].status=7;qh[1]=1;
    return devices_poll();
}
int main(void){
    regs[0x5400/4]=0x03020102;regs[0x5404/4]=0x80000504;regs[2]=2;
    devices_init();
    u8 buf[70]={0};
    assert(devices_lspci(buf,68)==-1);
    assert(devices_lspci(buf,69)==69 && buf[69]==0);
    assert(!memcmp(buf+23,"00:01.0 8086:100e 0200\n",23));
    assert(devices_rtc(buf,8)==0);
    rtc_regs[4]=0x12;
    assert(devices_rtc(buf,9)==9&&!memcmp(buf,"00:00:00\n",9));
    rtc_regs[4]=0x92;
    assert(devices_rtc(buf,9)==9&&!memcmp(buf,"12:00:00\n",9));
    rtc_regs[11]=6;rtc_regs[4]=23;rtc_regs[2]=58;rtc_regs[0]=57;
    assert(devices_rtc(buf,9)==9&&!memcmp(buf,"23:58:57\n",9));
    rtc_regs[11]=2;rtc_regs[4]=0x21;rtc_regs[2]=0x50;rtc_regs[0]=0;
    rollover=1;
    assert(devices_rtc(buf,9)==9&&!memcmp(buf,"21:50:00\n",9));
    rtc_regs[2]=0x2a;
    assert(!devices_rtc(buf,9));
    rtc_regs[2]=0;rtc_regs[10]=128;
    assert(!devices_rtc(buf,9));
    puts("RTC: BCD, binary, rollover and timeout OK; PCI: IDs and capacity OK");
    assert(enabled==2 && devices_usb() && devices_link());
    assert(requests==6 && ep==1 && addr==1 && qh[1]==PTR(td));
    assert(key_event(0,4)=='a' && key_event(0,4)==0);
    assert(!key_event(0,0) && key_event(2,4)=='A');
    assert(key_event(1,24)==21 && key_event(0,40)==13 && key_event(0,42)==8);
    assert(key_event(0,30)=='1' && key_event(0,44)==' ');
    int iface=0;reply[0]=0;
    assert(!keyboard_endpoint(34,&iface));
    puts("UHCI: setup, configuration, HID, modifiers, release and invalid descriptor OK");
    assert(REG(0x2800)==PTR(rx) && REG(0x3800)==PTR(tx));
    for(int i=0;i<12;i++)assert(devices_ping()==3);
    mode=1;assert(devices_ping()==1);
    mode=2;assert(devices_ping()==2);
    regs[2]=0;assert(!devices_link() && !devices_ping());
    puts("E1000: ring wrap, ARP, ICMP, bad checksum, timeout and link down OK");
}
