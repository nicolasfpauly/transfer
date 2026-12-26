/* Optional R45 preview in frames 128..3615 of the 4096-sample TX delay.
   Neither sync nor payload emits 9 (the first legacy header symbol).
   4 occupancy planes, markers, loop. Never used for restoring audio. */
#define RV_LEN 216
#define RV_PREFIX 32
#define RV_FRAMES (RV_PREFIX+16*RV_LEN)
static uint8_t rv_packet[RV_LEN];
static unsigned rv_sync,rv_byte;
static volatile int rv_done;
uint8_t reel_map[6][260];
volatile int rv_valid;
unsigned rv_bpm,rv_clips;
static unsigned rv_crc(void){
    unsigned c=~0u;
    for(int i=0;i<RV_LEN-4;i++){
        c^=rv_packet[i];for(int k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);
    }
    return ~c;
}
static void rv_put(int i,unsigned n){for(int j=0;j<4;j++){rv_packet[i+j]=n;n>>=8;}}
static unsigned rv_get(int i){unsigned n=0;for(int j=3;j>=0;j--)n=n*256+rv_packet[i+j];return n;}
static unsigned rv_x(unsigned n){
    if(n>=sp.end)return 260;
    return ((n>>3)*260u)/((sp.end+7)>>3);
}
static void rv_build(int total,int nm){
    for(int i=0;i<RV_LEN;i++)rv_packet[i]=0;
    rv_put(0,0x31564d52);rv_put(4,sp.end);
#ifdef SPOOL_TEST
    rv_bpm=120;
#else
    extern int32_t op1_tape_bpm10(void);
    rv_bpm=(op1_tape_bpm10()+5)/10;
#endif
    rv_clips=total;rv_put(8,(rv_bpm<<16)|rv_clips);
    for(int i=0;i<nm;i++){unsigned x=rv_x(marker_samples[i]);reel_map[4][x<260?x:259]=1;}
    if(sp.loop)for(unsigned x=rv_x(sp.lo);x<rv_x(sp.hi);x++)reel_map[5][x]=1;
    for(int t=0;t<6;t++)for(int x=0;x<260;x++)
        rv_packet[14+t*33+(x>>3)]|=reel_map[t][x]<<(x&7);
    rv_put(RV_LEN-4,rv_crc());rv_valid=1;
}
static void rv_send(uint8_t *p,unsigned i){
    unsigned b;
    if(i<RV_PREFIX)b=i<16?7:8;
    else{
        i-=RV_PREFIX;
        unsigned v=(rv_packet[i>>4]>>((i>>1)&6))&3;
        b=(v&1?5:3)^(v&2?15:0)^((i&4)?15:0);
    }
    for(int t=0;t<4;t++){p[t*4]=p[t*4+2]=0;p[t*4+1]=p[t*4+3]=(b&(1u<<t))?254:2;}
}
static void rv_rx(unsigned b){
    unsigned i=rv_sync;
    if(i<RV_PREFIX){
        if(b==(i<16?7u:8u))rv_sync=i+1;
        else rv_sync=b==7?(i==16?16:1):0;
        return;
    }
    unsigned j=i-RV_PREFIX;
    if((j&3)==2){
        b^=(j&4)?15:0;
        if(b!=3&&b!=5&&b!=12&&b!=10){rv_sync=0;return;}
        unsigned v=(b==5||b==10)|((b==12||b==10)?2:0);
        if((j&15)==2)rv_byte=0;
        rv_byte|=v<<((j>>1)&6);
        if((j&15)==14)rv_packet[j>>4]=rv_byte;
    }
    rv_sync=i+1;
    if(rv_sync==RV_FRAMES){rv_done=1;rv_sync=0;}
}
static void rv_publish(void){
    rv_done=0;
    if(rv_get(0)!=0x31564d52||rv_get(4)!=sp.end||rv_get(RV_LEN-4)!=rv_crc())return;
    unsigned n=rv_get(8);
    if(!(n&65535)||(n&65535)>512||(n>>16)>999)return;
    rv_bpm=n>>16;rv_clips=n&65535;
    for(int t=0;t<6;t++)for(int x=0;x<260;x++)
        reel_map[t][x]=(rv_packet[14+t*33+(x>>3)]>>(x&7))&1;
    rv_valid=1;
}
