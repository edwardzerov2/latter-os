// 82540EM legacy descriptors, one queue. Fixed QEMU user-network addresses.
struct ring_entry {u64 buffer;u16 len;u8 a,b;volatile u8 status;u8 err;u16 special;};
_Static_assert(sizeof(struct ring_entry)==16,"descriptor size");
static struct ring_entry rx[8] ALIGNED(128),tx[8] ALIGNED(128);
static u8 input[8][2048] ALIGNED(4096),output[8][128] ALIGNED(128);
static volatile u32 *bar;
static int net_ready,ri,ti;
static u8 mac[6],gateway[6];
static const u8 local[4]={10,0,2,15},remote[4]={10,0,2,2};
static u16 sequence;
static int resolved,answered;
#define REG(x) bar[(x)/4]
static void set_addr(int offset,void *p){
    REG(offset)=(u32)(uintptr_t)p;
    REG(offset+4)=(u64)(uintptr_t)p>>32;
}
static int start_net(void){
    REG(0xd8)=~0u;
    REG(0x100)=0;REG(0x400)=0;
    REG(0)=REG(0)|64;
    u32 lo=REG(0x5400),hi=REG(0x5404);
    if(!(hi>>31)||!lo||(lo&1))return 0;
    for(int i=0;i<4;i++)mac[i]=lo>>(8*i);
    mac[4]=hi;mac[5]=hi>>8;
    for(int i=0;i<8;i++){
        rx[i].buffer=(uintptr_t)input[i];rx[i].status=0;
        tx[i].buffer=(uintptr_t)output[i];tx[i].status=1;
    }
    set_addr(0x2800,rx);REG(0x2808)=sizeof rx;REG(0x2810)=0;
    set_addr(0x3800,tx);REG(0x3808)=sizeof tx;REG(0x3810)=0;REG(0x3818)=0;
    barrier();REG(0x2818)=7;
    REG(0x410)=10|(8<<10)|(6<<20);
    REG(0x400)=2|8|(15<<4)|(64<<12);
    REG(0x100)=2|(1<<15)|(1<<26);
    return 1;
}
static u16 be(const u8 *p){return 256*p[0]+p[1];}
static void put16(u8 *p,u16 v){p[0]=v>>8;p[1]=v;}
static u16 checksum(const u8 *p,unsigned n){
    unsigned s=0;
    while(n>=2){s+=be(p);p+=2;n-=2;}
    if(n)s+=*p<<8;
    while(s>>16)s=(s&65535)+(s>>16);
    return (u16)~s;
}
static int transmit(const u8 *p,int n){
    if(!(tx[ti].status&1)||n>128)return 0;
    copy(output[ti],p,n);
    tx[ti].len=n;tx[ti].b=11;tx[ti].status=0;
    ti=(ti+1)%8;
    barrier();REG(0x3818)=ti;
    return 1;
}
static void arp(const u8 *dst,int op){
    u8 frame[60]={0};
    copy(frame,dst,6);copy(frame+6,mac,6);
    put16(frame+12,0x806);put16(frame+14,1);put16(frame+16,0x800);
    frame[18]=6;frame[19]=4;put16(frame+20,op);
    copy(frame+22,mac,6);copy(frame+28,local,4);
    if(op==2)copy(frame+32,dst,6);
    copy(frame+38,remote,4);
    transmit(frame,60);
}
static int echo(void){
    u8 f[60]={0},*ip=f+14,*icmp=f+34;
    copy(f,gateway,6);copy(f+6,mac,6);put16(f+12,0x800);
    ip[0]=0x45;put16(ip+2,36);ip[8]=64;ip[9]=1;
    copy(ip+12,local,4);copy(ip+16,remote,4);put16(ip+10,checksum(ip,20));
    icmp[0]=8;put16(icmp+4,0x4c54);put16(icmp+6,++sequence);
    copy(icmp+8,(const u8 *)"LatterOS",8);put16(icmp+2,checksum(icmp,16));
    return transmit(f,60);
}
static void receive(const u8 *p,int n){
    if(n<42)return;
    if(be(p+12)==0x806 && be(p+14)==1 && be(p+16)==0x800 && be(p+18)==0x604 &&
       equal(p+28,remote,4) && equal(p+38,local,4) && equal(p+6,p+22,6) && !(p[6]&1)){
        if(be(p+20)==1)arp(p+6,2);
        if(be(p+20)==2 && equal(p+32,mac,6) && equal(p,mac,6)){
            copy(gateway,p+6,6);resolved=1;
        }
    }
    if(n<50 || !resolved || !equal(p,mac,6) || !equal(p+6,gateway,6) || be(p+12)!=0x800)return;
    const u8 *ip=p+14,*icmp=p+34;
    if(ip[0]!=0x45 || ip[9]!=1 || be(ip+2)!=36 || (be(ip+6)&0x3fff) || checksum(ip,20))return;
    if(equal(ip+12,remote,4)&&equal(ip+16,local,4)&&!be(icmp)&&!checksum(icmp,16)&&
       be(icmp+4)==0x4c54 && be(icmp+6)==sequence &&
       equal(icmp+8,(const u8 *)"LatterOS",8))answered=1;
}
static void poll_net(void){
    for(int i=0;i<8 && (rx[ri].status&1);i++){
        barrier();
        if((rx[ri].status&2) && !rx[ri].err && rx[ri].len<=2048) receive(input[ri],rx[ri].len);
        rx[ri].status=0;barrier();REG(0x2818)=ri;
        ri=(ri+1)%8;
    }
}
static int ping_gateway(void){
    static const u8 broadcast[6]={255,255,255,255,255,255};
    if(!net_ready || !(REG(8)&2))return 0;
    resolved=answered=0;
    for(int i=0;i<500&&!resolved;i++){
        if(!(i%100))arp(broadcast,1);
        wait_ms(1);poll_net();
    }
    if(!resolved)return 1;
    answered=0;
    if(!echo())return 2;
    for(int i=0;i<800&&!answered;i++){wait_ms(1);poll_net();}
    return answered?3:2;
}
