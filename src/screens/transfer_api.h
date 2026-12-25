/* NFP TRANSFER 1.0. Read-only frame model. No buffer or filesystem API. */
#ifndef NFP_TRANSFER_API
#define NFP_TRANSFER_API
enum { SP_IDLE,SP_ASK,SP_START,SP_PLAY,SP_REC,SP_DRAIN,SP_SELECT,SP_DETACH,SP_WAIT,SP_DATA,SP_INTRO };
typedef struct {
 int input,state,seeking,manual,ready,live,valid;
 unsigned wr,pos,end,bpm,clips,count,level[4];
 const char *msg;
 const uint8_t (*map)[260];
} transfer_view;
typedef struct {
 unsigned version;
 void (*draw)(void*, const transfer_view*);
 int (*trigger)(int input,int key);
 int (*direction)(int knob,int delta);
} transfer_ops;
extern int kn_transfer_register(const transfer_ops*);
#endif
