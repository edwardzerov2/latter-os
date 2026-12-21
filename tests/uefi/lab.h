// Simulate PCI configuration, UHCI DMA and an E1000 register page for
// the actual PE code. No host device is opened.
static int lab;
static D cfg,flbase;
static volatile D *nic;
static unsigned usb_step,net_tail,net_head;
static const char script[]="dgtest\raqdisplay\riqrtc\rlspci\rusb\rnet\rping\rhalt\r";
static void model_keyboard(void){
    if(!flbase)return;
    D *frame=(D *)(uintptr_t)flbase;
    D *head=(D *)(uintptr_t)(frame[0]&~15u);
    if(!head || head[1]&1)return;
    D *t=(D *)(uintptr_t)(head[1]&~15u);
    if(!(t[1]&(1<<23)))return;
    if((t[2]&255)==0x2d){
        const B conf[]={9,2,34,0,1,1,0,0x80,50,9,4,0,0,1,3,1,1,0,
                        9,33,0,1,0,1,34,63,0,7,5,0x81,3,8,0,10};
        const B dev[]={18,1,0,2,0,0,0,8};
        B *setup=(B *)(uintptr_t)t[3];
        const B *data=setup[3]==1?dev:conf;
        for(int i=0;i<10;i++){
            unsigned n=((t[2]>>21)+1)&2047;
            if(i && n){
                if(n>8)_exit(101);
                B *to=(B *)(uintptr_t)t[3];
                while(n--)*to++=*data++;
            }
            t[1]=t[2]>>21;
            if(t[0]&1)break;
            t=(D *)(uintptr_t)(t[0]&~15u);
        }
    }else{
        B *data=(B *)(uintptr_t)t[3];
        B c=script[usb_step/2];
        if(!c)return;
        data[2]=usb_step%2?0:c==13?40:c-'a'+4;
        usb_step++;
        t[1]=7;
    }
    head[1]=1;
}
static void model_wire(void){
    if(nic[0x3818/4]==net_tail)return;
    B *desc=(B *)(uintptr_t)nic[0x3800/4]+net_tail*16;
    B *in=(B *)(uintptr_t)nic[0x2800/4]+net_head*16;
    B *p=(B *)(uintptr_t)q(desc),*r=(B *)(uintptr_t)q(in);
    const B peer[]={2,3,4,5,6,7};
    for(int i=0;i<60;i++)r[i]=p[i];
    for(int i=0;i<6;i++){r[i]=p[6+i];r[6+i]=peer[i];}
    if(p[13]==6){
        r[21]=2;
        for(int i=0;i<6;i++){r[22+i]=peer[i];r[32+i]=p[6+i];}
        for(int i=0;i<4;i++){r[28+i]=p[38+i];r[38+i]=p[28+i];}
    }else{
        for(int i=0;i<4;i++){r[26+i]=p[30+i];r[30+i]=p[26+i];}
        r[34]=0;
        unsigned sum=(r[36]<<8)+r[37]+2048;
        sum=(sum&65535)+(sum>>16);r[36]=sum>>8;r[37]=sum;
    }
    in[8]=60;in[9]=0;in[12]=3;desc[12]=1;
    net_tail=(net_tail+1)%8;net_head=(net_head+1)%8;
}
static int lab_io(greg_t *r){
    static unsigned frame=2046;
    B *pc=(B *)r[REG_RIP];
    W port=r[REG_RDX];
    static B index_reg;
    if(*pc==0xe6 && pc[1]==0x70){
        index_reg=(B)r[REG_RAX];
        r[REG_RIP]++;
    }else if(*pc==0xe4 && pc[1]==0x71){
        static const B rtc[12]={[0]=0x56,[2]=0x34,[4]=0x12,[11]=2};
        assert(index_reg<12);
        r[REG_RAX]=(r[REG_RAX]&~255LL)|rtc[index_reg];
        r[REG_RIP]++;
    }else if(*pc==0xef){
        if(port==0xcf8)cfg=r[REG_RAX];
        else if(port==0xc008)flbase=r[REG_RAX];
        else return 0;
    }else if(*pc==0xed && port==0xcfc){
        switch(cfg&65535){
        case 0:r[REG_RAX]=0x12378086;break;
        case 0x800:r[REG_RAX]=0x100e8086;break;
        case 0x808:r[REG_RAX]=0x02000001;break;
        case 0x810:r[REG_RAX]=(uintptr_t)nic;break;
        case 0x1000:r[REG_RAX]=0x70208086;break;
        case 0x1020:r[REG_RAX]=0xc001;break;
        default:r[REG_RAX]=0xffffffffu;
        }
    }else if(*pc==0x66 && (pc[1]==0xed||pc[1]==0xef)){
        if(pc[1]==0xed)r[REG_RAX]=(r[REG_RAX]&~65535LL)|(port==0xc010?5:port==0xc006?(frame++&2047):0);
        r[REG_RIP]++;
    }else if((*pc==0xe4 || *pc==0xe6) && (pc[1]==0x61||pc[1]==0x43||pc[1]==0x42)){
        if(*pc==0xe4){
            r[REG_RAX]=(r[REG_RAX]&~255LL)|32;
            model_keyboard();model_wire();
        }
        r[REG_RIP]++;
    }else return 0;
    r[REG_RIP]++;
    return 1;
}
