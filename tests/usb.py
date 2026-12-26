"""Exercise the descriptor and receive code with in-memory USB buffers."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess, sys
screens = Path(sys.argv[1]).resolve()/'screens'
src = (screens/'usb4_impl.h').read_text()
hk = (screens/'usbtrack.c').read_text()
test = '''
#include <assert.h>
#include <stdint.h>
static uint8_t usb_oplab,usb_tracks_live;
static uint8_t packet[736];
static int mute,errors,count;
static int receive(const uint8_t *p,unsigned frames){
 if(!p){ errors++;return 1; }
 assert(p==packet);count+=frames;return mute;
}
''' + hk[hk.index('#define USB_MAXPKT6'):hk.index('/* One to-host packet')] + src[:src.index('#include "../kennel/')] + src[src.index('int nfp_receive(int bytes)'):].replace('((const uint8_t *(*)(void))0x01A693A8)()', 'packet') + '''
int main(void){
 uint8_t ac[256]={0},tx[128]={0},rx[128]={0};
 uint16_t out,in;
 usb4_client client={1,0,receive};usb4_owner=&client;
 for(int repeat=0;repeat<4;repeat++){
  sw_layout(ac,tx,rx,&out,&in,0);
  assert(out==736&&in==276&&usb_4trk_live&&!di.live);
  assert(tx[61]==8&&tx[62]==2&&tx[63]==16&&rx[61]==2);
  sw_layout(ac,tx,rx,&out,&in,1);
  assert(out==184&&in==736&&!usb_4trk_live&&di.live);
  assert(tx[61]==2&&rx[61]==8&&rx[62]==2&&rx[63]==16);
  for(int i=0;i<736;i++)packet[i]=i+1;
  for(int n=43;n<=46;n++){
   count=mute=0;assert(nfp_receive(n*16)==n&&count==n);
   for(int i=0;i<n;i++){
    const uint8_t *p=nfp_packet+i*6;
    assert(!p[0]&&!p[3]&&p[1]==packet[i*16]&&p[5]==packet[i*16+3]);
   }
   mute=1;assert(nfp_receive(n*16)==n);
   for(int i=0;i<n*6;i++)assert(nfp_packet[i]==0);
  }
  errors=0;
  assert(!nfp_receive(687)&&!nfp_receive(737)&&!nfp_receive(701)&&errors==3);
  sw_layout(ac,tx,rx,&out,&in,-1);
  assert(out==828&&in==276&&!di.live&&tx[61]==6&&tx[63]==24&&rx[63]==24);
  assert(nfp_receive(264)==44&&nfp_packet==packet);
 }
}
'''
with TemporaryDirectory() as tmp:
    exe = Path(tmp)/'usb'
    subprocess.run(['gcc','-I',str(screens),'-fsanitize=undefined','-fno-sanitize-recover=all','-x','c','-','-o',exe],input=test,text=True,check=True)
    subprocess.run([exe],check=True)
