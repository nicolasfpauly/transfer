/* SPOOL v1 trailer: four parallel sign bits, 4 samples per symbol.
   One byte per 8 frames. Only in outbound USB, never on the source deck. */
#define SD_SIZE 4300
#define SD_HEAD 40
static uint8_t sd_bytes[SD_SIZE];
static op1_tape_clip sd_rows[512];
static const uint8_t sd_sync[16]={9,6,1,14,7,8,2,13,5,10,3,12,4,11,15,0};
static struct {
    volatile unsigned sent,tx,rx,sync,locked,complete,len,anchor,first,flow;
    int markerr;
} sd;
static void sd_put(unsigned i,unsigned v){
    for(int j=0;j<4;j++){sd_bytes[i+j]=v;v>>=8;}
}
static unsigned sd_get(unsigned i){
    unsigned v=0;for(int j=3;j>=0;j--)v=(v<<8)|sd_bytes[i+j];return v;
}
static unsigned sd_crc(unsigned n){
    unsigned c=~0u;
    for(unsigned i=0;i<n;i++){
        c^=sd_bytes[i];for(int k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);
    }
    return ~c;
}
static void sd_reset(void){
    sd.rx=sd.sync=sd.locked=sd.complete=sd.len=sd.tx=sd.markerr=0;
}
#include "sp43_sound.h"
static uint8_t hd43[20];
static volatile unsigned intro43,tail43;
#include "reel45.h"
static int sd_build(void){

    sd_put(0,0x484c5053);sd_put(4,20);sd_put(8,sp.end);sd_put(12,44100);sd_put(16,sd_crc(16));
    for(int i=0;i<20;i++)hd43[i]=sd_bytes[i];
    rv_valid=0;for(int t=0;t<6;t++)for(int i=0;i<260;i++)reel_map[t][i]=0;
    sd_reset();sd_put(0,0x314c5053u);sd_put(8,sp.end);
    sd_put(12,sp.lo);sd_put(16,sp.hi);sd_bytes[20]=!!sp.loop;
    int nm=op1_tape_markers_get(marker_samples,32);
    if(nm<0||nm>32){marker_unavailable=1;return 0;}
    sd_bytes[21]=nm;/* Optional tenths of BPM, covered by the existing trailer CRC. */
    unsigned tempo=op1_tape_bpm10();
    if(tempo<400||tempo>2200)tempo=0;
    sd_bytes[22]=tempo;sd_bytes[23]=tempo>>8;
    unsigned p=SD_HEAD,total=0;
    for(int t=0;t<4;t++){
        int n=op1_tape_clips_get(t,sd_rows,512);
        if(n<0||total+n>512)return 0;
        total+=n;sd_put(24+t*4,n);
        for(int i=0;i<n;i++){
            unsigned a=rv_x(sd_rows[i].start),b=rv_x(sd_rows[i].stop);
            if(a<260)reel_map[t][a]=1;
            for(unsigned j=a+1;j+2<b;j++)reel_map[t][j]=1;
            sd_put(p,sd_rows[i].start);sd_put(p+4,sd_rows[i].stop);p+=8;
        }
    }
    for(int i=0;i<nm;i++){sd_put(p,marker_samples[i]);p+=4;}
    if(total)rv_build(total,nm);
    sd.len=p+4;sd_put(4,sd.len);sd_put(p,sd_crc(p));return total>0;
}
#define EX_LEAD (3840u+4096u)
/* Last 8192 sign vectors before the verified timing header. No extra
   reads from USB, no scan or checksum in the isochronous callback. */
static uint8_t rv_history[8192];
static volatile unsigned rv_head,rv_seen;
static void rv_decode(void){
    unsigned head=rv_head;
    if(rv_seen>=EX_LEAD){
        for(int copy=0;copy<2;copy++)for(int pass=0;pass<4;pass++){
            unsigned at=head-EX_LEAD+copy*1920+64+((pass+2)&3);
            for(int i=0;i<RV_LEN;i++,at+=8)
                rv_packet[i]=rv_history[at&8191]|(rv_history[(at+4)&8191]<<4);
            rv_publish();if(rv_valid)return;
        }
    }
    /* 4.5 had a variable lead. Look for the falling edge of the two
       16-sample sync pulses and try each phase, accepting only a full CRC. */
    unsigned range=rv_seen>8192?8192:rv_seen;
    rv_done=rv_sync=0;
    for(unsigned i=range;i>224;i--){
        unsigned b=rv_history[(head-i)&8191];
        rv_rx(b);
        if(rv_done){rv_publish();if(rv_valid)return;}
    }
    int tries=0;
    for(unsigned i=range;i>=RV_FRAMES-16+224&&tries<12;i--){
        unsigned a=head-i;
        if(rv_history[(a-1)&8191]!=7||rv_history[a&8191]!=8)continue;
        tries++;
        for(int pass=0;pass<4;pass++){
            unsigned at=a+16+((pass+2)&3);
            for(int j=0;j<RV_LEN;j++){
                unsigned v=0;
                for(int z=0;z<4;z++,at+=4){
                    unsigned b=rv_history[at&8191]^((z&1)?15:0);
                    v|=(((b==5||b==10)?1u:0u)|((b&8)?2u:0u))<<(2*z);
                }
                rv_packet[j]=v;
            }
            rv_publish();if(rv_valid)return;
        }
    }
}
static void header43(const uint8_t*p){
    unsigned b=0,k=sd.sync,weak=0;
    for(int t=0;t<4;t++){
        int v=(int16_t)(p[4*t]|(p[4*t+1]<<8));
        if(v<0)b|=1u<<t;
        if(k<64&&((v>-64&&v<64)||v>2048||v< -2048))weak=1;
    }
    rv_history[rv_head++&8191]=b;if(rv_seen<8192)rv_seen++;
    if(weak){sd.sync=0;return;}
    if(k<64){sd.sync=b==sd_sync[k>>2]?k+1:b==9?(k==4?4:1):0;return;}
    unsigned x=sd.rx++;
    if((x&3)==2){
        if(x&4)sd_bytes[x>>3]|=b<<4;else sd_bytes[x>>3]=b;
    }
    if(x==159){
        unsigned end=sd_get(8);
        if(sd_get(0)==0x484c5053&&sd_get(4)==20&&end>=0xdc8&&end<=SP_END&&sd_get(12)==44100&&sd_crc(16)==sd_get(16)){
            sp.end=end;sp.seeking=0;sp.msg="RECORDING";
        }
        sd.sync=sd.rx=0;
    }
}
static void voice43(uint8_t*p,int v){
    for(int j=0;j<16;j+=2){p[j]=v;p[j+1]=(unsigned)v>>8;}
}
static void bits43(uint8_t*p,unsigned x,const uint8_t*bytes,int flip){
    unsigned b=x<64?sd_sync[x>>2]:(bytes[(x-64)>>3]>>((x&4)?4:0))&15;
    b^=flip;
    for(int j=0;j<4;j++){
        p[4*j]=p[4*j+2]=0;p[4*j+1]=p[4*j+3]=(b&(1u<<j))?2:254;
    }
}
/* Two extra format-46 copies, followed by the original 45 preview and
   the unchanged 43 timing header. Counter is private to the USB producer. */

static volatile unsigned ex_frame;
static void sd_emit(uint8_t *dst,unsigned frames){
    sd.sent+=frames;sd.flow++;
    int state=sp.state;
    if(state!=SP_START&&state!=SP_INTRO&&state!=SP_PLAY&&state!=SP_DATA)return;
    unsigned limit=64+8*sd.len,x=sd.tx,k=intro43,n=ex_frame,rd=sp.rd;
    unsigned available=sp.wr;
    for(unsigned i=0;i<frames;i++,dst+=16){
        if(sp.stop||sp.fault||state==SP_START){voice43(dst,0);continue;}
        if(state==SP_INTRO){
            voice43(dst,k<sizeof(s43_in)?s43_in[k>>1]:0);k++;continue;
        }
        if(n<EX_LEAD){
            unsigned h=n<1920?n:n-1920;
            if(n<3840&&h>=64&&h<64+RV_LEN*8)bits43(dst,h,rv_packet,15);
            else if(n>=3968&&n<3968+RV_FRAMES)rv_send(dst,n-3968);
            else if(n>=EX_LEAD-224)bits43(dst,n-(EX_LEAD-224),hd43,15);
            else voice43(dst,0);
        }else if(rd<sp.end){
            if(rd>=available){sp.fault=1;voice43(dst,0);continue;}
            unsigned q=rd++&(sp.cap-1);
            for(unsigned t=0;t<4;t++){
                unsigned v=(uint16_t)sp.buf[t*sp.cap+q];uint8_t *p=dst+t*4;
                p[0]=p[2]=v;p[1]=p[3]=v>>8;
            }
        }else if(n<EX_LEAD+sp.end+4096u)voice43(dst,0);
        else{
            if(x<limit)bits43(dst,x,sd_bytes,0);
            else if(x<limit+sizeof(s43_out))voice43(dst,s43_out[(x-limit)>>1]);
            else voice43(dst,0);
            if(x<limit+sizeof(s43_out))x++;
        }
        n++;
    }
    intro43=k;ex_frame=n;sd.tx=x;sp.pos=rd;sp.rd=rd;
    if(state==SP_PLAY&&rd==sp.end)sp.state=SP_DATA;
}
/* Called on each incoming frame. After the signature no trailer bytes
   reach the tape. Keep the last batch in RAM until sync is ruled out. */
static int sd_sample(const uint8_t *p,unsigned *wr){
    unsigned b=0;
    for(int t=0;t<4;t++){
        int v=(int16_t)(p[t*4]|(p[t*4+1]<<8));
        if(!sd.locked&&((v>-64&&v<64)||v>2048||v< -2048)){sd.sync=0;return 0;}
        if(v>0)b|=1u<<t;
    }
    if(!sd.locked){
        unsigned k=sd.sync;
        if(b==sd_sync[k>>2])k++;
        else if(b==9)k=k==4?4:1;
        else k=0;
        sd.sync=k;
        if(k!=64)return 0;
        if(*wr<sp.rd+4159){sd.sync=0;return 0;}
        *wr-=4159;sd.locked=1;return 1;
    }
    if(sd.complete||sp.stop)return 1;
    unsigned x=sd.rx++;
    if((x&3)==2){
        if(x&4)sd_bytes[x>>3]|=b<<4;else sd_bytes[x>>3]=b;
    }
    if(sd.rx==64){
        sd.len=sd_get(4);
        if(sd_get(0)!=0x314c5053u||sd.len<SD_HEAD+4||sd.len>SD_SIZE){sp.stop=1;return 1;}
    }
    if(sd.len&&sd.rx==8*sd.len){sd.complete=1;sp.stop=1;}
    return 1;
}
static int sd_markers(int off,int nm,unsigned p){
    for(int i=0;i<nm;i++)marker_samples[i]=sd_get(p+4*i)+off;
    return op1_tape_markers_set(marker_samples,nm)==0;
}
/* Validate the complete map before publishing a single row. Align cuts
   to the trailer, keeping any extra recorded lead-in on the destination. */
static int sd_restore(void){
    unsigned len=sd.len;
    if(!sd.complete||sp.partial||len<SD_HEAD+4||len>SD_SIZE||sd_get(0)!=0x314c5053u||
       sd_get(4)!=len||sd_get(len-4)!=sd_crc(len-4)||sp_last_clip()!=0)return 0;
    unsigned end=sd_get(8),lo=sd_get(12),hi=sd_get(16),nm=sd_bytes[21];
    if((!sp.manual&&end!=sp.end)||!end||end>sp.rd||nm>32||lo>hi||hi>SP_END||sd_bytes[20]>1)return 0;
    unsigned off=sp.rd-end,p=SD_HEAD,n=0,max=0;
    for(int t=0;t<4;t++){
        unsigned count=sd_get(24+4*t),prev=0;
        if(count>512-n||p+count*8>len-4)return 0;
        for(unsigned i=0;i<count;i++){
            unsigned a=sd_get(p),b=sd_get(p+4);p+=8;
            if(a<prev||b<=a||b>end||b-a<0xdc8)return 0;
            sd_rows[n].start=a+off;sd_rows[n++].stop=b+off;
            prev=b;if(b>max)max=b;
        }
    }
    if(max!=end||p+4*nm!=len-4)return 0;
    for(unsigned i=0;i<nm;i++){
        unsigned v=sd_get(p+i*4);
        if(v>SP_END-off||(i&&v<=sd_get(p+i*4-4)))return 0;
    }
    n=0;
    for(int t=0;t<4;t++){
        int c=sd_get(24+t*4);
        if(c&&op1_tape_clips_set(t,sd_rows+n,c)<0){
            for(int j=0;j<=t;j++)op1_tape_clips_set(j,0,0);
            return 0;
        }
        n+=c;
    }
    if(hi>SP_END-off){hi=SP_END-off;if(lo>hi)lo=hi;}
    op1_tape_pos_set(0);
    if(op1_tape_loop_set(sd_bytes[20]&&lo<hi,lo+off,hi+off)<0)sd.markerr=2;
    unsigned tempo=sd_bytes[22]|(unsigned)sd_bytes[23]<<8;
    if(!tempo&&rv_valid&&rv_clips==n&&rv_bpm>=40&&rv_bpm<=220)tempo=rv_bpm*10;
    if(tempo&&(tempo<400||tempo>2200||op1_tape_bpm10_set(tempo)<0))sd.markerr=2;
    if(!sd_markers(off,nm,p))sd.markerr=1;
    op1_tape_notes_stale(15);return 1;
}
