/* NFP Transfer 2.0.0, OP-1 OG. GPL-3.0-or-later with OP-1 firmware permission.
 * Based on Hundekraft SDK and NFP REEL. The USB endpoints stay in the firmware. */
#include "../../op1_synth.h"
#include "../../op1_feature.h"
#include "transfer_api.h"
#include "../../screens/usb4.h"
static usb4_control usb;
static int usb_flags(void){return usb?usb(USB4_STATE,0):0;}
#include "../../seq/seq_text.h"
#include "../../screens/ntext.h"
#include "sp43_panel.h"
#define U(v) OP1_Q10(v)
#define ln sq_rline
static const uint8_t c_white[]={255,255,255,255},c_red[]={255,57,90,255},
 c_blue[]={71,207,255,255},c_green[]={0,237,149,255},c_black[]={0,0,0,255},
 c_grey[]={166,181,184,255},c_dim[]={38,36,53,255},lamp[]={255,79,69,255},
 lavender[]={215,215,255,255};
static kb_text rv_text[7];
static void rv_label(void*r,int id,int x,int y,int size,const char*s,const uint8_t*c,int align){
    int w=kb_tset(&rv_text[id],size,s,c);
    kb_tdraw(r,&rv_text[id],U(x)-(align==2?w/2:align?w:0),U(y));
}
static void rv_number(void*r,int id,int y,unsigned n){
    char a[4]={'0'+n/100%10,'0'+n/10%10,'0'+n%10,0};
    rv_label(r,id,304,y,12,a+(n<100)+(n<10),c_white,1);
}
static void reel_art(void*r,unsigned frame){
    unsigned w=op1_panel_rows(r);
    uint16_t *pixels=*(uint16_t**)r;
    if(!pixels||w<320||w>400||w>((uint32_t*)r)[3])return;
    unsigned step=(320u<<16)/w,top=(w*74+160)/320;
    for(unsigned i=0;i<w;i++){
        unsigned x=(i*step+step/2)>>16;
        uint16_t*dst=pixels+(w-1-i)*256;
        for(unsigned j=0;j<top;j++){
            unsigned y=(j*step+step/2)>>16;
            if(y<74)dst[j]=colors43[panel43[y*320+x]];
        }
    }
    static const signed char sin32[]={0,12,24,36,45,53,59,63,64,63,59,53,45,36,24,12,0,-12,-24,-36,-45,-53,-59,-63,-64,-63,-59,-53,-45,-36,-24,-12,0,12,24,36,45,53,59,63};
    int a=U(229.5),b=U(35.5);
    for(int i=0;i<32;i+=8){
        int k=(i+frame)&31,x=sin32[k],y=sin32[k+8];
        ln(r,a+96*x,b+96*y,a+208*x,b+208*y,U(1),i?c_grey:c_white);
    }
    for(int i=0;i<32;i+=4)ln(r,a+72*sin32[i],b+72*sin32[i+8],a+72*sin32[i+4],b+72*sin32[(i+4)%32+8],U(1),c_grey);
    ln(r,a,b,a,b+U(0.5),U(2),c_white);
}
static void reel_clock(void*r,unsigned pos,int small){
    unsigned s=pos/44100,m=(pos%44100)/441;
    char tm[9]={'0'+s/600,'0'+s/60%10,':','0'+s%60/10,'0'+s%10,':','0'+m/10,'0'+m%10,0};
    if(small)tm[5]=0;
    rv_label(r,small,small?304:160,small?136:132,small?12:16,tm,small?c_grey:c_white,small?1:2);
}
/* Meter only the four channels the recorder actually reads. Consume peaks
   once per paint. A stalled stream decays to zero without holding old peaks. */
static unsigned reel_meter(unsigned a){
    if(a<8)return 0;
    unsigned k=0,n=a;
    while(n>=16){n>>=1;k++;}
    unsigned w=1+22*k+((n-8)*22>>3);
    return w>260?260:w;
}
static void reel_monitor(void*r,int active,const transfer_view *v0){
    static unsigned held[4],last;
    unsigned count=v0->count;
    for(int t=0;t<4;t++){
        unsigned a=v0->level[t];

        if(!active){held[t]=0;continue;}
        unsigned width=reel_meter(count!=last?a:0);
        unsigned v=held[t]>10?held[t]-10:0;
        held[t]=v=width>v?width:v;
        int y=95+4*t;
        sq_vbar(r,U(31),U(y),U(291),U(y+2),c_dim);
        if(v)sq_vbar(r,U(31),U(y),U(31+v),U(y+2),c_blue);
        if(v>248)sq_vbar(r,U(279),U(y),U(31+v),U(y+2),c_white);
    }
    last=count;
}
static void rv_timeline(void*r,unsigned pos,unsigned end,const uint8_t reel_map[6][260],int mode){
    unsigned head=end?(pos>>3)*260u/((end+7)>>3):0;
    if(head>259)head=259;
    for(int t=0;t<4;t++){
        int y=95+4*t;
        sq_vbar(r,U(31),U(y),U(291),U(y+2),c_dim);
        for(unsigned x=0;x<260;){
            if(!reel_map[t][x]){x++;continue;}
            unsigned b=x++;
            while(x<260&&reel_map[t][x])x++;
            sq_vbar(r,U(31+b),U(y),U(31+x),U(y+2),mode==1&&b<=head&&head<x?c_blue:c_red);
        }
    }
    if(mode<0)return;
    for(int j=0;j<260;j++){
        int x=31+j;
        if(reel_map[4][j]){
            ln(r,U(x-3),U(85),U(x),U(90),U(1),c_red);
            ln(r,U(x+3),U(85),U(x),U(90),U(1),c_red);
        }
    }
    for(int j=0;j<260;j++){
        if(reel_map[5][j]){
            int b=31+j;
            while(j+1<260&&reel_map[5][j+1])j++;
            sq_vbar(r,U(b),U(77),U(j+32),U(79),c_green);
            sq_vbar(r,U(b),U(79),U(b+1),U(82),c_green);
            sq_vbar(r,U(j+31),U(79),U(j+32),U(82),c_green);
        }
    }
    for(int i=0;i<=32;i++){
        int x=31+(260*i+16)/32;
        sq_vbar(r,U(x),U(115),U(x+1),U(115+(i%8==0?7:i%4==0?4:2)),c_grey);
    }
    if(mode==1)sq_vbar(r,U(31+head),U(91),U(32+head),U(113),c_white);
}
static int eq(const char*a,const char*b){if(!a)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void bar(void*r,int x,int y,int w,int h,const uint8_t*c){
 sq_vbar(r,U(x),U(y),U(x+w),U(y+h),c);
}
static void tag(void*r,const char*s,int input){
 int width=kb_tset(&rv_text[5],14,s,c_white);
 int half=(width+2047)/2048+9;if(half<48)half=48;
 int x=160-half;
 const uint8_t *c=input?c_red:c_blue;
 bar(r,x,92,2*half,24,c);bar(r,x+1,93,2*half-2,22,c_black);
 kb_tdraw(r,&rv_text[5],U(160)-width/2,U(97));
}
static void dim(void*r){
 unsigned w=op1_panel_rows(r);uint16_t*pix=*(uint16_t**)r;
 if(!pix||w<320||w>400||w>((uint32_t*)r)[3])return;
 for(unsigned i=0;i<w;i++){
  uint16_t*a=pix+i*256;
  for(unsigned j=0;j<w/2;j++){
   unsigned z=a[j];if(!z)continue;
   a[j]=((((z>>11)*2+2)/5)<<11)|(((((z>>5)&63)*2+2)/5)<<5)|(((z&31)*2+2)/5);
  }
 }
}
static void result(void*r,const char*s,int saving){
 static unsigned phase;
 int warn=!saving&&!eq(s,"RESTORED")&&!eq(s,"SAVED")&&!eq(s,"END")&&!eq(s,"CANCELLED")&&!eq(s,"STOPPED");
 int w=kb_tset(&rv_text[6],21,s,lavender);
 int h=((w+2047)>>11)+((warn||saving)?17:0);if(h<58)h=58;if(h>146)h=146;
 dim(r);bar(r,148-h,63,2*h+24,35,c_black);
 kb_tdraw(r,&rv_text[6],U((warn||saving)?143:160)-w/2,U(70));
 int x=160+h-10;
 if(saving){
  static const signed char q[]={0,4,7,9,10,9,7,4,0,-4,-7,-9,-10,-9,-7,-4,0,4,7,9,10};
  int k=(phase++>>1)&15;
  for(int i=0;i<16;i++)ln(r,U(x+q[i]),U(80-q[i+4]),U(x+q[i+1]),U(80-q[i+5]),U(1.5),((i-k)&15)<4?lavender:c_dim);
 }else if(warn){
  ln(r,U(x-10),U(89),U(x),U(71),U(1.6),lavender);
  ln(r,U(x),U(71),U(x+10),U(89),U(1.6),lavender);
  ln(r,U(x-10),U(89),U(x+10),U(89),U(1.6),lavender);
  bar(r,x-1,77,2,6,lavender);bar(r,x-1,85,2,2,lavender);
 }
}
static int usb_configured(void){return usb&&usb(USB4_CONFIGURED,0);}
static const uint8_t disconnected[]={77,77,77,255};
static void link_arrow(void *r,int in,int pending,int linked){
 static unsigned epoch;
 static int phase;
 int next=pending?1+in:0;
 if(next){
  unsigned now=op1_cycles();
  if(next!=phase)epoch=now;
  phase=next;
  unsigned dt=now-epoch;
  while(dt>=400000000u)dt-=400000000u;
  epoch=now-dt;
  if(dt>=200000000u)return;
 }else phase=0;
 const uint8_t *ink=linked||pending?c_blue:disconnected;
 int tip=in?181:199,d=in?6:-6;
 ln(r,U(181),U(40),U(199),U(40),U(1),ink);
 ln(r,U(tip+d),U(35),U(tip),U(40),U(1),ink);
 ln(r,U(tip+d),U(45),U(tip),U(40),U(1),ink);
}
static void draw(void*r,const transfer_view*v){
 int in=v->input,s=v->state,rec=s==SP_REC&&!v->seeking,run=rec||s==SP_PLAY||s==SP_DATA;
 int wait=s==SP_REC&&v->seeking;
 int done=s==SP_IDLE&&v->msg;
 int finishing=done||s==SP_DRAIN;
 int prior=finishing&&v->end&&(in?v->wr:v->pos);
 unsigned pos=(run||prior)?(in?v->wr:v->pos):0;
 unsigned end=wait||(in&&v->manual)||(!prior&&finishing)?0:v->end;
 if(end&&pos>end)pos=end;
 int map=v->valid&&end&&(run||prior||s==SP_START||s==SP_INTRO||(!in&&s==SP_IDLE&&!done));
 bar(r,0,0,320,160,c_black);reel_art(r,run?pos/5513u:0);
 int busy=s==SP_DETACH||s==SP_WAIT;
 int linked=s!=SP_SELECT&&!busy&&v->ready&&usb_configured();
 int pending=busy||(s!=SP_SELECT&&!finishing&&!linked);
 link_arrow(r,in,pending,linked);
 int meter=in&&v->live&&!map&&!wait&&!finishing;
 reel_monitor(r,meter,v);
 if(map){
  rv_number(r,2,20,v->bpm);rv_number(r,3,43,v->clips);
  rv_timeline(r,pos,end,v->map,prior||s==SP_DATA?-1:run?1:0);
 }else{
  if(!meter)for(int t=0;t<4;t++)bar(r,31,95+4*t,260,2,c_dim);
  for(int j=0;j<=32;j++)bar(r,31+(260*j+16)/32,115,1,j%8==0?7:j%4==0?4:2,c_grey);
 }
 reel_clock(r,pos,0);reel_clock(r,end,1);
 /* 400 MHz, unsigned differences also work across CYCLES wrap. */
 static unsigned start;
 static int blinking;
 int armed=s==SP_ASK||wait;
 int active=rec||s==SP_PLAY;
 int lit=1;
 if(active){
  unsigned now=op1_cycles();
  if(!blinking)start=now;
  unsigned elapsed=now-start;
  while(elapsed>=400000000u)elapsed-=400000000u;
  start=now-elapsed;lit=elapsed<200000000u;
 }
 blinking=active;
 if(lit&&(run||prior||armed||s==SP_START||s==SP_INTRO))
  ln(r,U(20),U(141),U(20),U(142),U(9),run||prior||in?lamp:c_blue);
 if(!busy&&s!=SP_SELECT&&(linked||run||prior||armed||s==SP_START||s==SP_INTRO))
  rv_label(r,4,31,136,12,run||prior?"REC":in?"ARM":"PLAY",run||prior||(armed&&in)?lamp:c_white,0);
 if(finishing)result(r,s==SP_DRAIN?"SAVING":v->msg,s==SP_DRAIN);
 else if(wait)tag(r,"WAIT SYNC",1);
 else if(s==SP_START)tag(r,"PREPARING",0);
 else if(s==SP_INTRO)tag(r,"START",0);
 else if(s==SP_DATA)tag(r,"DATA",0);
}
static int trigger(int in,int key){return key==(in?0x21:0x22);}
static int direction(int knob,int delta){return knob||!delta?-1:delta<0;}
static const transfer_ops ops={1,draw,trigger,direction};

#include "spool.h"
static int rx_packet(const uint8_t *p,unsigned frames){
    if(!sp.open||!sp.input)return 1;
    if(!p){if(sp.state==SP_REC)sp.fault=5;return 1;}
    if(sp.state==SP_REC)sp_receive(p,frames);
    for(unsigned i=0;i<frames;i++,p+=16)for(unsigned t=0;t<4;t++){
        int v=(int16_t)(p[4*t]|p[4*t+1]<<8);
        unsigned peak=v<0?-v:v;
        if(peak>di.level[2*t])di.level[2*t]=peak;
    }
    di.count++;
    return (sd.locked||sp.seeking||(!sp.manual&&sp.wr>=sp.end))&&(sp.state==SP_REC||sp.state==SP_DRAIN);
}
static const usb4_client client={1,sd_emit,rx_packet};
static void event(int id,int32_t arg){
    if(id==OP1_EV_REGISTER)usb=op1_usb4_bind(&client);
    if(!usb)return;
    if(id==OP1_EV_SERVICE&&(sp.open||sw_exit))spool_service();
    if((id==OP1_EV_DISK&&arg)||(id==OP1_EV_TAPE_SWITCH&&(arg&65536))){
        if(sp.open){sp.abort=1;sp.stop=1;sp.fault=2;}
    }
}
static int input(const op1_input *in){
    if(!usb)return 0;
    shift_held=in->shift;
    if(in->type==OP1_IN_KEY)return spool_key(in->code,in->pressed,in->mode);
    if(in->type==OP1_IN_KNOB&&sp.open)return spool_turn(in->code,in->delta);
    return 0;
}
static void paint(void *r,int32_t screen){(void)screen;if(sp.open)spool_draw(r);}
static const char *const claims[]={"key:album:transfer",0};
const op1_feature_t FEATURE_transfer={.api=OP1_FEATURE_API,.priority=605,.name="transfer",.event=event,.input=input,.overlay=paint,.claims=claims};
