/* REEL 04.3. USB callback produces planar samples. Only the main loop touches
   the heap, clip metadata, transport, and the active tape file. */
#include "../../op1_feature_tape.h"
static int marker_unavailable;
static int32_t marker_samples[32];
static int reel_dir;
static int shift_held;
static struct {volatile unsigned count,level[8];} di;
#define SP_SHIFT shift_held
#define SP_DISK (usb_flags()&U4_DISK)
#define SP_END 0xf23fa0u
#include "transfer_api.h"
struct spool_state {
 volatile int open,input,state,cmd,abort,stop,writing,fault;
 volatile unsigned rd,wr,pos,end,last,cap,high;
 int partial,manual;
 volatile int seeking;
 int16_t *volatile buf;
 int tape,loop,ran;
 int32_t lo,hi;
 const char *volatile msg;
};
static struct spool_state sp;
static int sp_ready(void){
    return !!(usb_flags()&(sp.input?U4_IN:U4_OUT));
}
static const transfer_ops *const tr=&ops;
extern uint8_t reel_map[6][260];
extern volatile int rv_valid;
extern unsigned rv_bpm,rv_clips;
void spool_draw(void*r){
 if(!sp.open||!r)return;
 transfer_view v;
 v.input=sp.input;v.state=sp.state;v.seeking=sp.seeking;v.manual=sp.manual;
 v.ready=sp_ready();v.live=!!(usb_flags()&U4_IN);v.valid=rv_valid;
 v.wr=sp.wr;v.pos=sp.pos;v.end=sp.end;v.bpm=rv_bpm;v.clips=rv_clips;
 v.count=di.count;v.msg=sp.msg;v.map=reel_map;
 for(int i=0;i<4;i++){v.level[i]=di.level[2*i];if(v.input)di.level[2*i]=0;}
 tr->draw(r,&v);
}
static int sp_last_clip(void);
#include "sp_data.h"
static int sp_last_clip(void){
    int last=0;
    for(int t=0;t<4;t++){
        int n=op1_tape_clips_get(t,sd_rows,512);
        if(n<0||n>512)return -1;
        for(int i=0;i<n;i++)if(sd_rows[i].stop>last)last=sd_rows[i].stop;
    }
    return (unsigned)last>SP_END?-1:last;
}
/* Report only the span about to change. Announcing five minutes at once
 * makes the Undo provider read 106 MB before the first USB batch drains. */
static int write_batch(int at,int n,const int16_t *base,unsigned stride){
    const int16_t *d[4]={base,base+stride,base+2*stride,base+3*stride};
    int count=0,result=-1;
    for(;count<4;count++)if(op1_tape_tool_edit(count,at,at+n,1)<0)break;
    if(count==4)result=op1_tape_restore_tracks(at,n,d);
    while(count>0)op1_tape_tool_edit(--count,at,at+n,0);
    return result;
}
static void sp_finish(const char *);
static int sp_clear(void);
#include "sp_switch.h"
#include "direct46.h"

int spool_key(int k,int down,int mode){
    static int caught,took;
    if(k==0x23&&!down){int old=took;took=0;return old;}
    if(k==0x2c&&!down&&caught){caught=0;return 1;}
    if(!sp.open){
        if(k!=0x2c||!down||SP_SHIFT)return 0;
        /* Leave other modes and modified shortcuts to HK. */
        if(mode<0||mode>3||SP_DISK)return 0;
        caught=1;
        if(sw_exit)return 1;

        sw_select(reel_dir);
        if(sp_ready())sp_finish(0);
        sp.open=1;op1_screen_redraw();return 1;
    }
    if(k==0x26)return 0;
    if(!down)return k==0x21||k==0x22||k==0x23||k==0x2c;
    if(k==0x23)took=!!(sp.state||sp.cmd);
    if(sp.state==SP_DETACH)return 1;
    if((sp.state==SP_SELECT||sp.state==SP_WAIT)&&(k==0x2c||k<=5||k==0x15||k==0x2b))sp_finish(0);
    if(sp.state==SP_SELECT||sp.state==SP_WAIT){
        if(k==0x23)sp_finish(0);
        return 1;
    }
    if(k==0x23){
        if(!sp.state&&!sp.cmd){sp.msg=0;return 0;}
        sp.abort=!!SP_SHIFT;sp.stop=1;return 1;
    }
    if(sp.state>SP_ASK||sp.cmd)return 1;
    if(k==0x2c||k<=5||k==0x15||k==0x2b){
        sw_leave();
        if(k==0x2c&&!SP_SHIFT){caught=1;return 1;}
        return 0;
    }
    #ifdef SPOOL_TEST
    if(k==(sp.input?0x21:0x22))
#else
    if(tr&&tr->trigger(sp.input,k)&&k==(sp.input?0x21:0x22))
#endif
    {sp.manual=!!SP_SHIFT;sp.cmd=1;}
    return 1;
}
int spool_turn(int k,int delta){
    if(!sp.open)return 0;
#ifndef SPOOL_TEST

    int choice=tr->direction(k,delta);
    if((unsigned)choice>1)return 1;
    delta=choice?-1:1;k=0;
#endif
    if(!k&&delta&&sp.state==SP_DETACH){
        if(reel_dir!=(delta<0)){reel_dir=delta<0;}
        sp.input=reel_dir;return 1;
    }
    if(!k&&delta&&!sp.cmd&&(sp.state<=SP_ASK||sp.state==SP_SELECT||sp.state==SP_WAIT)){
        if(reel_dir!=(delta<0)){reel_dir=delta<0;}
        sw_select(reel_dir);
    }
    return 1;
}
static void sp_receive(const uint8_t *src,unsigned frames){
    sp.writing=1;
    if(sp.state==SP_REC&&!sp.stop&&!sp.fault){
        unsigned wr=sp.wr;
        if(sp.manual&&frames>SP_END-wr)frames=SP_END-wr;
        unsigned queued=wr-sp.rd+frames;
        if(queued>sp.cap)sp.fault=1;
        else{
            for(unsigned i=0;i<frames;i++,src+=16){
                if(sp.stop)break;
                if(sp.seeking){header43(src);continue;}
                if(!sp.manual){
                    if(wr>=sp.end){
                        unsigned dummy=sp.rd+4159;
                        sd_sample(src,&dummy);
                        if(++tail43>44100u)sp.stop=1;
                        continue;
                    }
                }else if(sd_sample(src,&wr))continue;
                unsigned q=wr++&(sp.cap-1);
                for(int t=0;t<4;t++)sp.buf[t*sp.cap+q]=(int16_t)(src[t*4]|(src[t*4+1]<<8));
            }
            if(queued>sp.high)sp.high=queued;
            sp.last=op1_cycles();sp.wr=wr;
            if(sp.manual&&sp.wr==SP_END)sp.stop=1;
        }
    }
    sp.writing=0;
}
static void sp_finish(const char *msg){
    sp.msg=msg;sp.cmd=sp.stop=sp.abort=0;sp.state=SP_IDLE;
}
static int sp_clear(void){
    return !SP_DISK&&!op1_tape_stefan()&&op1_tape_transport()==0;
}
static void sp_begin(void){
    if(!sp_ready()||op1_setting_value("usbhost","on")){sp_finish("CHECK USB");return;}
    if(!sp_clear()){sp_finish("STOP TAPE");return;}
    int end=sp_last_clip();
    if(end<0){sp_finish("CLIP ERROR");return;}
    if(!sp.input){
        if(!end){sp_finish("EMPTY TAPE");return;}
        sp.tape=op1_tape_current();sp.end=end;sp.pos=0;sp.ran=0;
        op1_tape_loop_get(&sp.loop,&sp.lo,&sp.hi);
        marker_unavailable=0;if(!sd_build()){sp_finish(marker_unavailable?"CHECK MARKERS":"MAP ERROR");return;}
        if(!ex_prepare()){sp_finish("MAP ERROR");return;}
        if(op1_tape_flush()<0){sp_finish("TAPE BUSY");return;}
        if(!ex_reserve()){sp_finish("NO RAM");return;}
        sp.wr=sp.rd=sp.fault=sp.stop=ex_frame=intro43=0;
        ex_idle=sd.flow;sp.last=op1_cycles();sp.cmd=0;sp.msg="BUFFER";sp.state=SP_START;
        return;
    }
    if(end){sp_finish("NEED EMPTY TAPE");return;}
    if(sp.state!=SP_ASK){
        sp.tape=op1_tape_current();sp.msg="REC AGAIN";sp.state=SP_ASK;sp.cmd=0;return;
    }
    if(sp.tape!=op1_tape_current()||op1_tape_flush()<0){sp_finish("TAPE BUSY");return;}
    if(op1_tape_markers_get(marker_samples,32)<0){sp_finish("CHECK MARKERS");return;}
    if(op1_flash_free()<0x100000u){sp_finish("NO SPACE");return;}
    /* Reserve memory for the rest of the firmware. Fall back on
       fragmented heaps, always keeping a power-of-two ring. */
    sp.high=sp.partial=0;sp.buf=0;
    unsigned avail=op1_heap_free_bytes();
    for(sp.cap=524288u;sp.cap>=32768u;sp.cap>>=1){
        if(avail>=8*sp.cap+0x80000u)sp.buf=op1_heap_alloc(8*sp.cap);
        if(sp.buf)break;
    }
    if(!sp.buf){sp_finish("NO RAM");return;}
    rv_head=rv_seen=rv_valid=rv_done=rv_sync=0;
    sd_reset();sp.rd=sp.wr=sp.pos=sp.fault=0;sp.end=SP_END;sp.last=op1_cycles();
    sp.seeking=!sp.manual;tail43=0;sp.msg=sp.seeking?"WAIT SYNC":"RECORDING";sp.state=SP_REC;sp.cmd=0;
}
static int sp_commit(void){
    if(sp.rd<0xdc8||sp_last_clip()!=0)return 0;
    op1_tape_clip c={0,(int32_t)sp.rd};
    for(int t=0;t<4;t++){
        if(op1_tape_clips_set(t,&c,1)<0){
            for(int j=0;j<t;j++)op1_tape_clips_set(j,0,0);
            return 0;
        }
    }
    op1_tape_pos_set(0);op1_tape_notes_stale(15);return 1;
}
void spool_service(void){
    if((sp.state==SP_REC||sp.state==SP_DRAIN)&&!sp.seeking&&!sp.manual&&rv_seen){rv_decode();rv_seen=0;}

    if(!sp.open){if(sw_exit)sp_switch();return;}
    op1_screen_redraw();
    if(sp.state==SP_SELECT||sp.state==SP_DETACH||sp.state==SP_WAIT){sp_switch();return;}
    if(ex_active()){ex_service();return;}
    if(sp.state<=SP_ASK){
#ifndef SPOOL_TEST
        // One read-only preview per OUT selection. PLAY always rebuilds it.
        if(!sp.input&&!sp.msg&&!sp.cmd&&!sp.stop&&!sp.end&&sp_clear()){
            int last=sp_last_clip();
            if(last>0){
                sp.end=last;
                op1_tape_loop_get(&sp.loop,&sp.lo,&sp.hi);
                if(!sd_build())rv_valid=0;
            }
        }
#endif
        if(sp.stop)sp_finish("CANCELLED");
        else if(sp.cmd)sp_begin();
        return;
    }
    int same=sp.tape==op1_tape_current()&&!op1_tape_stefan();
    if(!same||!sp_clear()){sp.fault=2;sp.abort=1;}
    if(sp.state==SP_REC&&!sp.fault&&!sp.stop){
        unsigned last=sp.last;
        if(!sp_ready()||op1_cycles()-last>600000000u)sp.fault=3;
    }
    if(sp.stop||sp.fault){sp.state=SP_DRAIN;sp.msg="SAVING";}
    if(sp.state==SP_DRAIN&&sp.writing)return;
    /* Once capture stops, salvage only the uninterrupted prefix.
       Never release the producer's buffer during a write. */
    if(sp.state==SP_DRAIN&&(sp.fault==1||sp.fault==3||sp.fault==5)){
        sp.partial=sp.fault;sp.fault=0;
    }
    unsigned rd=sp.rd,n=sp.wr-rd,cap=sp.cap;
    unsigned batch=cap>=131072u?32768u:cap/4;
    if(!sp.abort&&!sp.fault&&n&&(n>=batch+4224u||sp.state==SP_DRAIN)){
        unsigned q=rd&(cap-1);
        if(n>batch)n=batch;
        if(n>cap-q)n=cap-q;
        if(op1_flash_free()<0x80000u||sp_last_clip()!=0||
           write_batch(rd,n,sp.buf+q,cap)!=(int)n)sp.fault=4;
        else sp.pos=sp.rd=rd+n;
        return;
    }
    if(sp.state!=SP_DRAIN)return;
    const char *msg=sp.abort?"CANCELLED":sp.fault==2?"TAPE BUSY":sp.fault?"WRITE ERROR":
        sp.rd<0xdc8?(sp.partial?"NO AUDIO":"TOO SHORT"):
        sd.locked&&!sp.partial?(sd_restore()?(sd.markerr==2?"CHECK MAP":sd.markerr?"CHECK MARKERS":"RESTORED"):sp_commit()?"AUDIO ONLY":"CLIP ERROR"):
        !sp_commit()?"CLIP ERROR":sp.partial==1?"PART OVERRUN":sp.partial?"PART USB":"SAVED";
    op1_heap_free(sp.buf);sp.buf=0;sp_finish(msg);
}
