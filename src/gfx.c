#include "gfx.h"
#include "cpu.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

static uint32_t *screen;
static uint32_t ptr;
static uint8_t vram[32768];
static int in_vblank;

void gfx_init_screen(void){
    screen = malloc(320*480*sizeof(uint32_t));
}

uint32_t *gfx_get_screen(void){
    return screen;
}

void gfx_set_vblank(int vblank){
    in_vblank = vblank;
}

void gfx_reset_ptr() {
    ptr = 0;

}

void gfx_init_vram(){
    for(int i=0;i<32768;++i){
        vram[i] = rand();
    }
}

void gfx_clear(){
    memset(screen, 0, 320*480*4);
    for(int i=0;i<320*480/8;++i){
        for(int j=0;j<8;++j){
            if(vram[i] & (1 << j)){
                screen[ptr] = 0xffffffff;
            }
            else{
                screen[ptr] = 0;
            }
            ++ptr;


        }
    }
}

uint8_t* gfx_get_addr(uint16_t addr){
    cpu_gfx_wait_state(in_vblank);

    return &vram[addr];
}
