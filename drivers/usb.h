// UHCI 1.1. One directly attached boot keyboard on root port 1.
// The frame list, QH and TDs remain resident after a timeout.
struct td {u32 next;volatile u32 status;u32 token,buffer;};
static u32 frames[1024] ALIGNED(4096);
static volatile u32 qh[4] ALIGNED(16);
static struct td td[35] ALIGNED(4096);
static u8 setup[8] ALIGNED(16), reply[256] ALIGNED(256), report[8] ALIGNED(16);
static u8 previous[8], pending[6];
static int queued,read_at;
static u16 base;
static u32 speed;
static u8 addr,ep,toggle,packet;
static int usb_ready;
#define ACTIVE (1u<<23)
#define TD_ERRORS (0x3bu<<17)
#define PTR(a) ((u32)(uintptr_t)(a))
static void descriptor(int index,u8 pid,int endpoint,int dt,u8 *buf,int n){
    td[index].next=1;
    td[index].token=pid|((u32)addr<<8)|(endpoint<<15)|(dt<<19)|(((u32)(n-1)&2047)<<21);
    td[index].buffer=PTR(buf);
    td[index].status=ACTIVE|speed|(3u<<27)|2047;
    if(index)td[index-1].next=PTR(&td[index])|4;
}
static void submit(u32 *head){
    barrier();qh[1]=PTR(head);barrier();
}
static unsigned actual(int i){return (td[i].status+1)&2047;}
static int control(u8 type,u8 request,u16 value,u16 index,int n){
    if(n<0 || n>256)return 0;
    setup[0]=type;setup[1]=request;setup[2]=value;setup[3]=value>>8;
    setup[4]=index;setup[5]=index>>8;setup[6]=n;setup[7]=n>>8;
    descriptor(0,0x2d,0,0,setup,8);
    int last=1;
    for(int pos=0;pos<n;pos+=packet){
        int count=n-pos<packet?n-pos:packet;
        descriptor(last,0x69,0,last&1,reply+pos,count);
        last++;
    }
    descriptor(last,n?0xe1:0x69,0,1,NULL,0);
    submit(&td[0].next);
    for(int t=0;t<200;t++){
        wait_ms(1);
        if(!(qh[1]&1))continue;
        barrier();
        for(int j=0;j<=last;j++)
            if(td[j].status&(ACTIVE|TD_ERRORS))return 0;
        for(int j=1;j<last;j++)
            if(actual(j)!=(td[j].token>>21)+1)return 0;
        return 1;
    }
    return 0;
}
static int keyboard_endpoint(int n,int *iface){
    int hid=0;
    for(int pos=0;pos<n;){
        const u8 *d=reply+pos;
        if(n-pos<2 || d[0]<2 || d[0]>n-pos)return 0;
        if(d[1]==4){
            if(d[0]<9)return 0;
            hid=!d[3] && d[5]==3 && d[6]==1 && d[7]==1;
            *iface=d[2];
        }
        if(hid && d[1]==5 && d[0]>=7 && (d[2]&0x80) && (d[3]&3)==3 &&
           d[4]>=8 && !d[5])return d[2]&15;
        pos+=d[0];
    }
    return 0;
}
static void arm(void){
    descriptor(0,0x69,ep,toggle,report,8);
    submit(&td[0].next);
}
static int enumerate(void){
    out16(base,0);wait_ms(3);
    out16(base,2);wait_ms(12);
    if(in16(base)&2)return 0;
    out16(base+4,0);
    out16(base+6,0);
    out32(base+8,PTR(frames));
    qh[0]=qh[1]=1;
    for(int i=0;i<1024;i++)frames[i]=PTR(qh)|2;
    barrier();
    out16(base+18,0);
    out16(base+16,512);wait_ms(55);
    out16(base+16,0);wait_ms(15);
    out16(base+16,14);wait_ms(12);
    u16 port=in16(base+16);
    if((port&5)!=5)return 0;
    speed=(port&256)?1u<<26:0;
    addr=0;packet=8;
    out16(base,0xc1);
    if(!control(128,6,0x100,0,8) || reply[1]!=1)return 0;
    packet=reply[7];
    if(packet!=8 && packet!=16 && packet!=32 && packet!=64)return 0;
    if(!control(0,5,1,0,0))return 0;
    wait_ms(5);addr=1;
    if(!control(128,6,0x200,0,9) || reply[1]!=2)return 0;
    int n=reply[2]+256*reply[3],iface=0;
    if(n<9 || !control(128,6,0x200,0,n))return 0;
    ep=keyboard_endpoint(n,&iface);
    if(!ep || !control(0,9,reply[5],0,0) || !control(33,11,0,iface,0))return 0;
    toggle=0;arm();return 1;
}
static u8 translate(u8 k,u8 mods){
    static const char normal[]="1234567890-=";
    static const char shifted[]="!@#$%^&*()_+";
    int upper=mods&0x22;
    if(k>=4 && k<=29){
        if(mods&17)return k==24?21:0;
        return (upper?'A':'a')+k-4;
    }
    if(k>=30 && k<=39)return (upper?shifted:normal)[k-30];
    if(k==40)return 13;
    if(k==42)return 8;
    if(k==44)return ' ';
    if(k==45 || k==46)return (upper?shifted:normal)[k-35];
    return 0;
}
static void decode(void){
    queued=read_at=0;
    for(int i=2;i<8;i++)if(report[i]>0 && report[i]<4)return;
    for(int i=2;i<8;i++){
        u8 key=translate(report[i],report[0]);
        for(int j=2;j<8;j++)if(previous[j]==report[i])key=0;
        if(key)pending[queued++]=key;
    }
    copy(previous,report,8);
}
static int usb_poll(void){
    if(!usb_ready)return 0;
    if(read_at<queued)return pending[read_at++];
    if(td[0].status&ACTIVE)return 0;
    if(td[0].status&TD_ERRORS){usb_ready=0;return 0;}
    if(!(qh[1]&1))return 0;
    barrier();
    if(actual(0)==8)decode();
    toggle^=1;arm();
    return read_at<queued?pending[read_at++]:0;
}
