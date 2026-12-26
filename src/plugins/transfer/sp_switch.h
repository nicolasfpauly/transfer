static unsigned sw_time,sw_flow,sw_in,sw_start;
static int sw_attach,sw_exit;
static void sw_select(int input){
    sp.input=input;sp.wr=0;sp.manual=0;rv_valid=0;sp.msg="SELECT";sp.pos=sp.end=0;
    sw_time=op1_cycles();sp.state=SP_SELECT;
}
static void sw_leave(void){
    sw_exit=!!(usb_flags()&(U4_OUT|U4_IN));
    sp.open=0;sp.state=sw_exit?SP_SELECT:SP_IDLE;sp.msg=0;
    sw_time=op1_cycles()-100000001u;
    op1_screen_redraw();
}
static void sw_end(const char*why){
    int closing=sw_exit;sw_exit=0;
    sp_finish(why);
#ifndef SPOOL_TEST
    if(closing&&why)op1_toast("USB: RESTART");
#else
    (void)closing;
#endif
}
static void sp_switch(void){
    unsigned now=op1_cycles();
    if(sp.state==SP_SELECT){
        if(now-sw_time<100000000u)return;
        if(!sw_exit&&sp_ready()){sw_end(0);return;}
        if((usb_flags()&U4_MIDI)){sw_end("MIDI ONLY");return;}
        if(SP_DISK||(usb_flags()&U4_HOST)||op1_setting_value("usbhost","on")){sw_end("HOST OR DISK");return;}
        if(!sw_exit&&!sp_clear()){sw_end("STOP TAPE");return;}
        sw_attach=!!(usb_flags()&U4_POWER);
        if(sw_attach)usb(USB4_DETACH,0);
        sw_start=sw_time=now;sw_flow=sd.flow;sw_in=di.count;
        sp.state=SP_DETACH;sp.msg="CONNECTING";return;
    }
    if(sp.state==SP_DETACH){
        const char*why=0;
        if((usb_flags()&U4_HOST)||SP_DISK)why="USB BUSY";
        else if((usb_flags()&U4_POWER)||sw_flow!=sd.flow||sw_in!=di.count){
            sw_flow=sd.flow;sw_in=di.count;sw_time=now;
            if(now-sw_start<800000000u){
                if(sw_attach&&(usb_flags()&U4_POWER))usb(USB4_DETACH,0);
                return;
            }
            why=(usb_flags()&U4_POWER)?"USB ATTACHED":"USB STREAM";
        }else if(now-sw_time<160000000u)return;
        else if(!sw_exit&&!sp_clear())why="STOP TAPE";
        else if(!usb(USB4_LAYOUT,sw_exit?-1:sp.input))why="USB FORMAT";
        if(sw_attach&&!(usb_flags()&U4_HOST)&&!SP_DISK)usb(USB4_ATTACH,0);
        if(why||sw_exit||!(usb_flags()&U4_VBUS)){sw_end(why);return;}
        sw_flow=sd.flow;sw_in=di.count;sw_time=now;
        sp.state=SP_WAIT;return;
    }
    /* A stopped recorder need not start an audio stream until PLAY/REC. */
    if((sp.input?di.count!=sw_in:sd.flow!=sw_flow)||now-sw_time>240000000u)sw_end(0);
}
