/* REEL 4.6. Main loop fills four planes. USB only consumes complete blocks.
   Never start or reposition the transport, never use the mixer for USB. */
static unsigned ex_cursor[4],ex_limit[4],ex_idle;
static int ex_reserve(void){
    unsigned avail=op1_heap_free_bytes();
    for(sp.cap=262144;sp.cap>=32768;sp.cap>>=1){
        if(avail>=8*sp.cap+0x80000u){
            sp.buf=op1_heap_alloc(8*sp.cap);
            if(sp.buf)return 1;
        }
    }
    return 0;
}
static int ex_prepare(void){
    unsigned p=SD_HEAD;
    for(int t=0;t<4;t++){
        unsigned n=sd_get(24+4*t),last=0;
        ex_cursor[t]=p;
        for(unsigned i=0;i<n;i++,p+=8){
            unsigned a=sd_get(p),b=sd_get(p+4);
            if(a<last||a>=b||b>sp.end)return 0;
            last=b;
        }
        ex_limit[t]=p;
    }
    return 1;
}
static int ex_fill(void){
    unsigned a=sp.wr,cap=sp.cap,q=a&(cap-1);
    if(a>=sp.end)return 1;
    unsigned n=cap>=65536?16384:8192;
    if(n>sp.end-a)n=sp.end-a;
    if(cap-(a-sp.rd)<n)return 1;
    for(int t=0;t<4;t++){
        int16_t *dst=sp.buf+t*cap+q;
        unsigned p=ex_cursor[t],limit=ex_limit[t],x=a;
        if(p<limit&&sd_get(p)<a+n&&op1_tape_read(t,a,n,dst)!=(int)n)return 0;
        /* Blank regions may contain deleted PCM in the backing file. */
        while(p<limit&&sd_get(p)<a+n){
            unsigned start=sd_get(p),end=sd_get(p+4);
            while(x<start)dst[x++-a]=0;
            x=end;
            if(end>a+n)break;
            p+=8;
        }
        while(x<a+n)dst[x++-a]=0;
        ex_cursor[t]=p;
    }
    __asm__ volatile("" ::: "memory");
    sp.wr=a+n;
    return 1;
}
static int ex_active(void){
    int s=sp.state;
    return !sp.input&&(s==SP_START||s==SP_INTRO||s==SP_PLAY||s==SP_DATA);
}
static void ex_exit(const char*msg){
    sp.state=SP_IDLE;
    __asm__ volatile("" ::: "memory");
    if(sp.buf){op1_heap_free(sp.buf);sp.buf=0;}
    sp_finish(msg);
}
static void ex_service(void){
    unsigned now=op1_cycles();
    if(sp.stop||sp.fault||!sp_ready()||!sp_clear()||sp.tape!=op1_tape_current()){
        ex_exit(sp.stop?"STOPPED":sp.fault?"UNDERRUN":"CHECK USB");return;
    }
    if(ex_idle!=sd.flow){ex_idle=sd.flow;sp.last=now;}
    if(now-sp.last>1200000000u){ex_exit("USB LOST");return;}
    if(sp.state==SP_DATA){
        if(sd.tx>=64+8*sd.len+sizeof(s43_out))ex_exit("END");
        return;
    }
    if(!ex_fill()){ex_exit("READ ERROR");return;}
    if(sp.state==SP_START&&(sp.wr==sp.end||sp.wr>=sp.cap/2)){
        sp.msg="START";sp.state=SP_INTRO;
    }
    if(sp.state==SP_INTRO&&intro43>=sizeof(s43_in)){
        sp.msg="SENDING";sp.state=SP_PLAY;
    }
}
