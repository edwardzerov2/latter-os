// Linux-only test harness for the locally built PE. No hardware access.
// Firmware callbacks use the Microsoft ABI. User-mode port faults are
// interpreted against fake devices; unknown instructions fail the test.
#define _GNU_SOURCE
#include <assert.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <ucontext.h>
#include <unistd.h>
#define EFI __attribute__((ms_abi))
typedef uint64_t U;
typedef uint32_t D;
typedef uint16_t W;
typedef unsigned char B;
static U q(const B *p) { U x; memcpy(&x,p,8); return x; }
static D d(const B *p) { D x; memcpy(&x,p,4); return x; }
static W w(const B *p) { W x; memcpy(&x,p,2); return x; }
typedef U (EFI *Entry)(void *,void *);
static Entry load(void) {
    FILE *file=fopen("build/usb/BOOTX64.EFI","rb");
    assert(file);
    B raw[65536];
    size_t len=fread(raw,1,sizeof raw,file);
    fclose(file);
    assert(len>512 && len<sizeof raw && w(raw)==0x5a4d);
    U off=d(raw+60);
    assert(off+264<len);
    B *pe=raw+off, *opt=pe+24;
    assert(d(pe)==0x4550 && w(pe+4)==0x8664 && w(opt)==0x20b && w(opt+68)==10);
    U sz=d(opt+56);
    assert(sz>0 && sz<(16<<20));
    B *mem=mmap(0,sz,PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_PRIVATE|MAP_32BIT,-1,0);
    assert(mem!=MAP_FAILED);
    U delta=(uintptr_t)mem-q(opt+24);
    assert(delta);
    B *sec=opt+w(pe+20);
    for(int i=0;i<w(pe+6);i++){
        B *s=sec+40*i;
        assert(s+40<=raw+len);
        U size=d(s+16), rva=d(s+12), start=d(s+20);
        assert(start+size<=len && rva+size<=sz && rva+d(s+8)<=sz);
        memcpy(mem+rva,raw+start,size);
    }
    U r=d(opt+152), end=r+d(opt+156);
    assert(r<end && end<=sz);
    while(r<end){
        U page=d(mem+r), n=d(mem+r+4);
        assert(n>=8 && n<=end-r);
        for(U i=8;i<n;i+=2){
            W fix=w(mem+r+i);
            if(!fix) continue;
            U pos=page+(fix&4095);
            assert((fix>>12)==10 && pos+8<=sz);
            U value=q(mem+pos)+delta;
            memcpy(mem+pos,&value,8);
        }
        r+=n;
    }
    for(int i=0;i<w(pe+6);i++){
        B *s=sec+40*i;
        if(d(s+36)&0x20000000)
            assert(!mprotect(mem+d(s+12),d(s+8),PROT_READ|PROT_EXEC));
    }
    return (Entry)(mem+d(opt+16));
}

static void *table[16], *bs[41], *in[3], *out[7], *gop[4];
static void *loaded[4], *fs[2], *root[11], *file[11], *dir[11];
static void *device=(void*)0x1234, *child=(void*)0x5678;
static B persisted[64];
static U persisted_size,persisted_pos;
static int data_open;
static int directory_index;
static int directory_kind;
static D pixels[656*480], info[]={0,640,480,1,0,0,0,0,656};
static U mode[]={1,(U)info,sizeof info,(U)pixels,sizeof pixels};
static const char *keys;
static char display[16384], serial[16384];
static int nd,ns,ready,attempts,maps,clears,exited,failed_map,started,unloaded;
static EFI U watchdog(U t,U code,U n,void *p){
    assert(!t&&!code&&!n&&!p);return 0;
}
static EFI U clear(void *self){assert(self==out&&!exited);clears++;return 0;}
static EFI U output(void *self,W *str){
    assert(self==out&&!exited && nd<16000 && !str[1]);
    display[nd++]=str[0];return 0;
}
static EFI U next(void *self,W *k){
    assert(self==in&&!exited);
    if(!ready) return 0x8000000000000006ULL;
    ready=0;
    assert(*keys);
    k[0]=0;k[1]=*keys++;return 0;
}
static EFI U waitkey(U n,void **event,U *index){
    assert(n==1 && event[0]==in && !exited);
    ready=1;*index=0;return 0;
}
static EFI U locate(void *id,void *reg,void **result){
    assert(d(id)==0x9042a9de && !reg && !exited);
    *result=gop;return 0;
}
static EFI U handle(void *image,void *guid,void **result){
    assert(!exited);
    if(d(guid)==0x5b1b31a1){assert(image==table);*result=loaded;}
    else if(d(guid)==0x964e5b22){assert(image==device);*result=fs;}
    else assert(0);
    return 0;
}
static EFI U open_volume(void *self,void **result){
    assert(self==fs && !exited);directory_index=0;directory_kind=0;*result=root;return 0;
}
static EFI U read_directory(void *self,U *size,void *buffer){
    assert((self==root||self==dir) && !exited && *size>=112);
    static const char *names[][2]={{"EFI","LATTER.DAT"},{"BOOT","GAMES"},{"SNAKE.EFI",NULL}};
    const char *name=directory_index<2?names[directory_kind][directory_index]:NULL;
    if(!name){*size=0;return 0;}
    directory_index++;
    B *info=buffer;
    memset(info,0,*size);
    U len=80+2*(strlen(name)+1);
    memcpy(info,&len,8);
    if(!strcmp(name,"EFI")||!strcmp(name,"BOOT")||!strcmp(name,"GAMES"))info[72]=16;
    for(size_t i=0;i<=strlen(name);i++)info[80+i*2]=name[i];
    *size=len;
    return 0;
}
static EFI U open_file(void *self,void **result,W *path,U mode,U attr){
    static const W snake[]={92,69,70,73,92,71,65,77,69,83,92,
                            83,78,65,75,69,46,69,70,73,0};
    static const W data[]={92,76,65,84,84,69,82,46,68,65,84,0};
    assert(self==root && !exited);
    if(path[1]=='E' && (path[4]==0 || (path[10]==0 && path[5]=='G'))){
        assert(mode==1 && !attr);
        directory_kind=path[4]==0?1:2;
        directory_index=0;
        *result=dir;
        return 0;
    }
    if(path[1]=='E'){
        assert(mode==1 && !attr);
        for(unsigned i=0;i<sizeof snake/sizeof snake[0];i++)assert(path[i]==snake[i]);
        data_open=0;
    }else{
        assert(mode==0x8000000000000003ULL && attr==0x20);
        for(unsigned i=0;i<sizeof data/sizeof data[0];i++)assert(path[i]==data[i]);
        data_open=1;persisted_pos=0;
    }
    *result=file;return 0;
}
static EFI U close_file(void *self){
    assert((self==root||self==file||self==dir) && !exited);return 0;
}
static EFI U read_file(void *self,U *size,void *buffer){
    assert(self==file && !exited);
    if(data_open){
        U available=persisted_size-persisted_pos;
        if(*size>available)*size=available;
        memcpy(buffer,persisted+persisted_pos,*size);persisted_pos+=*size;
        return 0;
    }
    assert(*size==1048576);
    FILE *source=fopen("build/usb/GAMES/SNAKE.EFI","rb");assert(source);
    *size=fread(buffer,1,*size,source);fclose(source);
    assert(*size>512);return 0;
}
static EFI U write_file(void *self,U *size,void *buffer){
    assert(self==file && data_open && !exited && *size<=sizeof persisted);
    memcpy(persisted,buffer,*size);persisted_size=*size;persisted_pos=*size;return 0;
}
static EFI U set_position(void *self,U position){
    assert(self==file && data_open && !exited && position<=persisted_size);
    persisted_pos=position;return 0;
}
static EFI U flush_file(void *self){
    assert(self==file && data_open && !exited);return 0;
}
static EFI U load_image(U policy,void *parent,void *path,void *source,U size,void **result){
    assert(!policy && parent==table && !path && !exited);
    assert(size>512 && ((B*)source)[0]=='M' && ((B*)source)[1]=='Z');
    *result=child;return 0;
}
static EFI U start_image(void *image,U *exit_size,void **exit_data){
    assert(image==child && !exit_size && !exit_data && !exited);started++;return 0;
}
static EFI U unload_image(void *image){
    assert(image==child && !exited);unloaded++;return 0;
}
static B *ram;
static EFI U getmap(U *size,void *map,U *key,U *desc,D *version){
    assert(*size>=4096 && map && !exited);
    *desc=48;*key=++maps;*version=1;*size=96;
    U entries[12]={7,(U)ram,0,attempts?2:1};
    entries[6]=6;entries[7]=(U)ram+8192;entries[9]=1;
    memcpy(map,entries,sizeof entries);
    return failed_map ? 0x8000000000000005ULL : 0;
}
static EFI U leave(void *handle,U key){
    assert(handle==table && key==(U)maps && !exited);
    if(!attempts++)return 0x8000000000000002ULL;
    exited=1;return 0;
}

static sigjmp_buf stopped;
static const B scans[]={0x12,0x2e,0x23,0x18,0x39,0x19,0x1f,0x03,0x1c,
                         0x23,0x1e,0x26,0x14,0x1c,0};
static int scan, steps;
static const char *rx;
static int frames_seen;
#include "lab.h"
static void emulate(int sig,siginfo_t *unused,void *ctx){
    (void)sig;(void)unused;
    greg_t *r=((ucontext_t*)ctx)->uc_mcontext.gregs;
    B op=*(B*)r[REG_RIP];
    if(!exited || ++steps>100000) _exit(91);
    if(lab && lab_io(r))return;
    W port=r[REG_RDX];
    B val=r[REG_RAX];
    switch(op){
        case 0xfa:break; // cli
        case 0xf4:siglongjmp(stopped,1); // hlt
        case 0xec: // in al,dx
            if(port==0x3fd) val=32+!!*rx;
            else if(port==0x3f8 && *rx){
                if(pixels[0]==0x101319){
                    assert(pixels[640]==0x171717);
                    assert(pixels[140*656+24]==(frames_seen==1?0x262932:0xd1b89c));
                    frames_seen++;
                }
                val=*rx++;
            }
            else if(port==0x64){if(lab)model_keyboard();val=!lab && !!scans[scan];}
            else if(port==0x60 && scans[scan])val=scans[scan++];
            else _exit(92);
            r[REG_RAX]=(r[REG_RAX]&~255LL)|val;
            break;
        case 0xee: // out dx,al
            if(port==0x3f8 && val!=1 && ns<16000)serial[ns++]=val;
            else if(port<0x3f8 || port>0x3ff)_exit(93);
            break;
        default:_exit(94);
    }
    r[REG_RIP]++;
}
int main(int argc,char **argv){
    lab=argc==2 && !strcmp(argv[1],"lab");
    struct sigaction sa={.sa_sigaction=emulate,.sa_flags=SA_SIGINFO};
    assert(!sigaction(SIGSEGV,&sa,0));
    alarm(8);
    ram=mmap(NULL,12288,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);
    assert(ram!=MAP_FAILED);
    static W vendor[]={'T','e','s','t',0};
    table[1]=(void *)0x20046;table[3]=vendor;table[4]=(void *)42;
    table[6]=in;table[8]=out;table[12]=bs;
    in[1]=next;in[2]=in;out[1]=output;out[6]=clear;
    bs[32]=watchdog;bs[12]=waitkey;bs[40]=locate;bs[7]=getmap;bs[29]=leave;
    bs[19]=handle;bs[25]=load_image;bs[26]=start_image;bs[28]=unload_image;
    loaded[3]=device;fs[1]=open_volume;root[1]=open_file;root[2]=close_file;root[4]=read_directory;
    dir[2]=close_file;dir[4]=read_directory;
    file[2]=close_file;file[4]=read_file;file[5]=write_file;
    file[7]=set_position;file[10]=flush_file;
    gop[3]=mode;
    Entry entry=load();
    keys="help\rstatus\rfetch\rls\rls EFI\rls EFI/GAMES\recho abx\bc\rfoo\025echo ok\runknown\rclear\rstorage\rsnake\rexit\r";
    assert(entry(table,table)==0 && !*keys && !exited && clears==2);
    assert(strstr(display,"UEFI ativo") && strstr(display,"Architecture: x86-64") &&
        strstr(display,"EFI/\r\nLATTER.DAT\r\n") &&
        strstr(display,"BOOT/\r\nGAMES/\r\n") && strstr(display,"SNAKE.EFI\r\n") &&
        strstr(display,"\r\nabc\r\n") &&
        strstr(display,"\r\nok\r\n") && strstr(display,"Comando desconhecido"));
    assert(started==1 && unloaded==1);
    assert(persisted_size==22 && !memcmp(persisted,"Latter OS storage OK.\n",22));
    puts("PE relocations, EFI file persistence/loading, keyboard, help and exit OK");
    failed_map=1;keys="boot\rexit\r";entry=load();
    assert(entry(table,table)==0 && !exited && strstr(display,"Falha no mapa"));
    failed_map=0;keys=lab?"lab\r":"boot\r";entry=load();
    nic=mmap(NULL,131072,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);
    assert(nic!=MAP_FAILED);
    nic[0x5400/4]=0x03020102;nic[0x5404/4]=0x80000504;nic[2]=2;
    rx="display\riiqctest\rsched\rvmtest\rinttest\rram\rrom\rramtest\rstatus\recho serial\rstorage\rhelp\rhelp\rhelp\rhelp\rhelp\rhelp\rhelp\r";
    if(lab)rx="";
    if(!sigsetjmp(stopped,1)){
        entry(table,table);assert(0);
    }
    if(lab){
        assert(strstr(serial,"Display GOP"));
        assert(strstr(serial,"DGTEST concluido."));
        assert(exited && usb_step>=2*(sizeof script-1)-1 && net_head==2);
        assert(strstr(serial,"12:34:56") && strstr(serial,"00:01.0 8086:100e 0200"));
        assert(strstr(serial,"HID configurado") && strstr(serial,"link ativo") &&
               strstr(serial,"resposta ICMP") && !strstr(serial,"sem resposta"));
        puts("PE: lab via simulated PCI, USB HID typing, E1000 ARP and ICMP OK");
        return 0;
    }
    assert(frames_seen==3 && strstr(serial,"Display GOP"));
    assert(exited && attempts==2 && !*keys && !*rx && !scans[scan]);
    assert(strstr(serial,"kernel ativo") && strstr(serial,"\r\nserial\r\n")
        && strstr(serial,"\r\nps2\r\n") && strstr(serial,"USB Mass Storage nativo indisponivel.")
        && strstr(serial,"CPU parada."));
    assert(strstr(serial,"Livre no alocador (KiB): 8"));
    assert(strstr(serial,"UEFI 2.70 | Test | rev 42"));
    assert(strstr(serial,"RAM de runtime UEFI (KiB): 4"));
    assert(strstr(serial,"RAM 4 KiB: OK"));
    assert(strstr(serial,"C heap OK") && strstr(serial,"Scheduler OK"));
    assert(strstr(serial,"Requer lab"));
    int ink=0;
    for(unsigned i=0;i<656*480;i++){
        assert(pixels[i]==0x171717 || pixels[i]==0xdadada || pixels[i]==0xaaaaaa);
        if(pixels[i]==0xdadada)ink++;
    }
    assert(ink>500);
    puts("ExitBootServices retry, simulated COM1, PS/2, GOP scrolling and halt OK");
}
