#include "io.h"
#include "memory.h"
#include "pc.h"
#include "usb.h"
#include "block.h"
#include "fat32.h"
#include "storage.h"
#include "net.h"

// Only the opt-in QEMU i440FX lab uses this identity-DMA configuration.
void devices_init(void){
    if(pci(0,0)!=0x12378086 || (uintptr_t)frames>0xffffffff ||
       (uintptr_t)td>0xffffffff || (uintptr_t)qh>0xffffffff ||
       (uintptr_t)setup>0xffffffff || (uintptr_t)reply>0xffffffff ||
       (uintptr_t)report>0xffffffff)return;
    for(u32 dev=0;dev<65536;dev+=256){
        u32 id=pci(dev,0);
        if(id==0x70208086 && !base){
            u32 io=pci(dev,0x20);
            if(!(io&1)||io<33||io>65535)continue;
            base=io&~31u;
            enable(dev,1);
            usb_ready=enumerate();
            if(!usb_ready)out16(base,0);
        }
        if(id==0x100e8086 && !bar){
            u32 addr=pci(dev,0x10);
            if((addr&7)||addr<0x100000 || addr>=0xfffe0000)continue;
            enable(dev,2);
            bar=(volatile u32 *)(uintptr_t)(addr&~15u);
            net_ready=start_net();
        }
    }
}
int devices_poll(void){
    if(net_ready)poll_net();
    return usb_poll();
}
int devices_usb(void){return usb_ready;}
int devices_link(void){return net_ready && (REG(8)&2);}
int devices_ping(void){return ping_gateway();}

// One polling interval for timed native console reads.
void devices_wait_tick(void){wait_ms(1);}

// Raw HID snapshots keep simultaneous keys and releases for game input.
unsigned game_frame(void){return base?in16(base+6)&2047:0;}
int game_keyboard(u8 *state){
    if(!state)return usb_ready;
    if(!usb_ready)return 0;
    (void)usb_poll();
    read_at=queued;
    copy(state,previous,8);
    return usb_ready;
}
