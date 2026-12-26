#include "op1_synth.h"
static unsigned clock_ticks=100;
#define op1_cycles() clock_ticks
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "plugins/transfer/transfer.c"
enum {N=13230000};
static int playing=1,tempo=1273,empty=0,fail=0,stage[4],tot,edits,looped,marked,blocked;
static int flags=U4_OUT;
int ctrl(int c,int v){
 if(c==USB4_LAYOUT){flags=v<0?0:v?U4_IN:U4_OUT;return 1;}
 return flags;
}
usb4_control op1_usb4_bind(const usb4_client *cl){return ctrl;}
void op1_screen_redraw(void){}
void op1_toast(const char *t){}
void *op1_heap_alloc(uint32_t n){return malloc(n);}
void op1_heap_free(void*p){free(p);}
uint32_t op1_heap_free_bytes(void){return 1000000;}
uint32_t op1_flash_free(void){return 150000000;}
int op1_tape_bpm10(void){return tempo;}
int op1_tape_bpm10_set(int v){tempo=v;return 0;}
int op1_tape_current(void){return 0;}
int op1_tape_flush(void){return 0;}
int op1_tape_stefan(void){return 0;}
int op1_tape_transport(void){return 0;}
void op1_tape_notes_stale(int mask){assert(mask==15);}
int op1_setting_value(const char *f,const char *id){return 0;}
int op1_tape_pos_set(int n){return 0;}
int op1_tape_loop_get(int*on,int*a,int*b){*on=1;*a=44100*96;*b=44100*112;return 1;}
int op1_tape_loop_set(int on,int a,int b){assert(on==1&&a==44100*96&&b==44100*112);looped++;return 0;}
int op1_tape_markers_get(int*a,int n){if(blocked)return -1;for(int i=0;i<32;i++)a[i]=i*400000;return 32;}
int op1_tape_markers_set(const int*a,int n){assert(n==32);for(int i=0;i<n;i++)assert(a[i]==i*400000);marked++;return 0;}
int op1_tape_tool_edit(int t,int a,int b,int before){assert(a>=0&&b<=N&&b>a&&b-a<=32768);edits+=before?1:-1;return 0;}
int op1_tape_clips_get(int t,op1_tape_clip*c,int n){
 if(empty)return 0;
 for(int i=0;i<128;i++){c[i].start=i*N/128;c[i].stop=(i+1)*N/128;}
 return 128;
}
int op1_tape_clips_set(int t,const op1_tape_clip*c,int n){
 if(fail==1){assert(n==1&&c->start==0&&c->stop==N);return 0;}
 assert(n==128);for(int i=0;i<n;i++){assert(c[i].start==i*N/128);assert(c[i].stop==(i+1)*N/128);}
 stage[t]=n;return 0;
}
static int16_t value(int t,int i){return (int16_t)(i*19+t*4321);}
int op1_tape_read(int t,int a,int n,int16_t*d){for(int i=0;i<n;i++)d[i]=value(t,a+i);return n;}
int op1_tape_restore_tracks(int a,int n,const int16_t*const d[4]){
 assert(a==tot&&a+n<=N&&edits==4);
 for(int t=0;t<4;t++)for(int i=0;i<n;i++)assert(d[t][i]==value(t,a+i));
 tot+=n;return n;
}
int main(){
 event(OP1_EV_REGISTER,0);
 op1_input key={.type=OP1_IN_KEY,.code=0x2c,.pressed=1,.shift=1,.mode=2};
 assert(!input(&key)&&!sp.open);
 key.shift=0;flags=U4_DISK;assert(!input(&key)&&!sp.open);
 flags=0;assert(input(&key)&&sp.open);
 key.pressed=0;assert(input(&key));
 clock_ticks+=100000001;spool_service();assert(sp.state==SP_DETACH);
 clock_ticks+=160000001;spool_service();assert(sp.state==SP_IDLE&&flags==U4_OUT);
 op1_input blue={.type=OP1_IN_KNOB,.code=0,.delta=-1};
 assert(input(&blue));clock_ticks+=100000001;spool_service();
 clock_ticks+=160000001;spool_service();assert(sp.input&&flags==U4_IN);
 sp_begin();assert(!strcmp(sp.msg,"NEED EMPTY TAPE")&&!tot);
 blue.delta=1;assert(input(&blue));clock_ticks+=100000001;spool_service();
 clock_ticks+=160000001;spool_service();assert(!sp.input&&flags==U4_OUT);
 key.code=0x22;key.pressed=1;assert(input(&key)&&sp.cmd);
 blocked=1;sp_begin();assert(!strcmp(sp.msg,"CHECK MARKERS"));blocked=0;
 sp_begin();assert(sp.state==SP_START);unsigned pos=0;
 uint8_t*data=calloc(N+500000,16);
 for(int i=0;sp.state!=SP_IDLE;i++){
  assert(i<320000);spool_service();if(sp.state==SP_IDLE)break;
  unsigned n=44+(i%10==9);
  sd_emit(data+16*pos,n);pos+=n;
 }
 assert(!strcmp(sp.msg,"END"));printf("Export %u frames\n",pos);
 for(unsigned j=0;j<pos;j++)for(int t=0;t<4;t++)assert(!memcmp(data+j*16+t*4,data+j*16+t*4+2,2));
 flags=U4_IN;empty=1;sp.input=1;tempo=800;
 for(fail=0;fail<2;fail++){
   tot=0;sp_begin();assert(sp.state==SP_ASK);sp_begin();assert(sp.state==SP_REC);
   for(unsigned j=0; j<pos && sp.state!=SP_IDLE;){
    int n=44+(j%441==0);if(j+n>pos)n=pos-j;
    rx_packet(data+16*j,n);j+=n;
    if(fail&&sd.complete&&sp.state==SP_REC)sd_bytes[72]^=1;
    spool_service();
   }
   for(int i=0;i<10&&sp.state!=SP_IDLE;i++)spool_service();
   printf("Import %d %s %d %d\n",fail,sp.msg,tot,tempo);
   assert(sp.state==SP_IDLE&&!edits&&tot==N&&tempo==1273);
   assert(!strcmp(sp.msg,fail?"AUDIO ONLY":"RESTORED"));
   assert(marked==1&&looped==1);for(int i=0;i<4;i++)assert(stage[i]==128);
 }
 key.code=0x2c;assert(input(&key)&&!sp.open);
 spool_service();clock_ticks+=160000001;spool_service();
 assert(!sw_exit&&flags==0);
 free(data);
}
