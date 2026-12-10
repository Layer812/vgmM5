// Cardputer R67 YM2413 realtime regression: output PCM for baseline vs fast.
// This file is a HOST fixture only, never flashed or linked into firmware.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../../lib/vgmM5lib/src/r31_vgm_bridge.h"
static void script(r31_vgm_bridge *b, unsigned n) {
    if(n==0) {
        r31_vgm_bridge_write(b,0x30,0x10);
        r31_vgm_bridge_write(b,0x31,0x22);
        r31_vgm_bridge_write(b,0x32,0x34);
        r31_vgm_bridge_write(b,0x10,0x8d);
        r31_vgm_bridge_write(b,0x11,0xbc);
        r31_vgm_bridge_write(b,0x12,0xf1);
        r31_vgm_bridge_write(b,0x20,0x15);
        r31_vgm_bridge_write(b,0x21,0x16);
        r31_vgm_bridge_write(b,0x22,0x17);
    } else if(n==3000) {
        r31_vgm_bridge_write(b,0x20,0x05);
        r31_vgm_bridge_write(b,0x21,0x06);
        r31_vgm_bridge_write(b,0x22,0x07);
    } else if(n==4500) {
        r31_vgm_bridge_write(b,0x20,0x15);
        r31_vgm_bridge_write(b,0x21,0x16);
        r31_vgm_bridge_write(b,0x22,0x17);
    } else if(n==6500) {
        r31_vgm_bridge_write(b,0x0e,0x3f); // rhythm on + all drums
        r31_vgm_bridge_write(b,0x36,0x09);
        r31_vgm_bridge_write(b,0x37,0x78);
        r31_vgm_bridge_write(b,0x38,0x67);
    } else if(n==8300) {
        r31_vgm_bridge_write(b,0x0e,0x20);
    }
}
int main(int argc, char**argv) {
    if(argc!=2){fprintf(stderr,"usage: %s OUT.raw\n",argv[0]);return 2;}
    FILE *out=fopen(argv[1],"wb");
    if(!out){perror(argv[1]);return 2;}
    r31_vgm_bridge b;
    r31_vgm_bridge_init(&b, 3579545u,44100u,YM2413_SMOOTH);
    for(unsigned i=0;i<44100;i++) {
        script(&b,i);
        int32_t mono=r31_vgm_bridge_next(&b);
        if(fwrite(&mono,sizeof(mono),1,out)!=1){fclose(out);return 3;}
    }
    fclose(out);
    if(b.frames!=44100){fprintf(stderr,"bad %llu\n",(unsigned long long)b.frames);return 4;}
    return 0;
}
