/* VitaOrbisBoot: optional SceShell user module. No hooks, no forced app termination.
   Poll AppMgr, wait for a stable LiveArea, and bound each launch attempt. */
#include <vitasdk.h>
#include <string.h>
#define DIR "ux0:/data/VitaOrbis"
#define TITLE "ORBS00001"
#define SHELL "NPXS10079"
static volatile int stop;
static SceUID thread=-1;
static int exists(const char *p){SceUID f=sceIoOpen(p,SCE_O_RDONLY,0);if(f<0)return 0;sceIoClose(f);return 1;}
static void mark(const char *p){SceUID f=sceIoOpen(p,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666);if(f>=0){sceIoWrite(f,"1",1);sceIoClose(f);}}
static void note(const char *s){SceUID f=sceIoOpen(DIR "/boot.log",SCE_O_WRONLY|SCE_O_CREAT|SCE_O_APPEND,0666);if(f>=0){sceIoWrite(f,s,strlen(s));sceIoWrite(f,"\n",1);sceIoClose(f);}}
static int name_for(SceInt32 id,char *name,SceUID *pid){memset(name,0,16);*pid=sceAppMgrGetProcessIdByAppIdForShell(id);return *pid>0&&sceAppMgrGetNameById(*pid,name)>=0&&name[0];}
static int alive(SceUID pid,const char *name){char b[16]={0};return pid>0&&sceAppMgrGetNameById(pid,b)>=0&&!strcmp(b,name);}
static int native(const char *s){static const char *const a[]={"NPXS10000","NPXS10001","NPXS10002","NPXS10003","NPXS10004","NPXS10006","NPXS10008","NPXS10009","NPXS10010","NPXS10012","NPXS10014","NPXS10015","NPXS10016","NPXS10090"};for(unsigned i=0;i<sizeof a/sizeof a[0];i++)if(!strcmp(a[i],s))return 1;return 0;}
static int app(const char *s){return s[0]&&strcmp(s,TITLE)&&strcmp(s,SHELL)&&(strncmp(s,"NPXS",4)||native(s));}
static unsigned held(void){SceCtrlData p={0};sceCtrlPeekBufferPositive(0,&p,1);return p.buttons;}
/* Peek only; never consume or suppress system controller events.
   Shell privilege is required to distinguish PS from intercepted input.
   25 ms samples, real elapsed time, and a post-release grace reject chords. */
static unsigned ps_down,ps_cancel,ps_grace;
static uint64_t ps_start,ps_release,ps_until;
static int ps_ready,ps_read_error;
static void note_rc(const char *tag,int rc){
    static const char hex[]="0123456789ABCDEF";char msg[128];unsigned n=0;
    while(*tag&&n<110)msg[n++]=*tag++;
    msg[n++]=' ';msg[n++]='r';msg[n++]='c';msg[n++]='=';
    for(int shift=28;shift>=0;shift-=4)msg[n++]=hex[((unsigned)rc>>shift)&15];
    msg[n]=0;note(msg);
}
static void ps_reset(void){ps_down=ps_cancel=ps_grace=ps_ready=0;ps_start=ps_release=ps_until=0;}
static void ps_sample(void){
    SceCtrlData pad={0};
    /* Extended peek observes buttons intercepted by common dialogs/IME.
       Use ordinary peek only as fallback for PS; combine other chord bits. */
    SceCtrlData normal={0};
    int ex=sceCtrlPeekBufferPositiveExt(0,&pad,1),nr=sceCtrlPeekBufferPositive(0,&normal,1);
    if(ex<=0&&nr<=0){if(!ps_read_error){note_rc("PS extended peek",ex);note_rc("PS normal peek",nr);ps_read_error=1;}ps_reset();return;}
    if(ps_read_error){note("PS sampling recovered");ps_read_error=0;}
    if(ex<=0&&nr>0)pad=normal;
    else if(nr>0)pad.buttons|=normal.buttons&~SCE_CTRL_PSBUTTON;
    unsigned keys=pad.buttons;uint64_t now=sceKernelGetProcessTimeWide();
    unsigned ps=keys&SCE_CTRL_PSBUTTON;
    unsigned chord=keys&(0x0000ffffu|SCE_CTRL_VOLUP|SCE_CTRL_VOLDOWN);
    if(ps){
        if(!ps_down){ps_down=1;ps_cancel=0;ps_start=now;ps_ready=ps_grace=0;note("PS down observed");}
        if(chord||now-ps_start>350000)ps_cancel=1;
    }else if(ps_down){
        if(!ps_cancel&&!chord&&now-ps_start<=350000){ps_grace=1;ps_release=now;}
        else {ps_grace=0;note("PS hold/chord rejected");}
        ps_down=0;
    }
    if(ps_grace){
        if(chord||ps){ps_grace=0;}
        else if(now-ps_release>=200000){ps_grace=0;ps_ready=1;ps_until=now+3000000;note("PS short press accepted; awaiting LiveArea");}
    }
    if(ps_ready&&now>ps_until){ps_ready=0;note("PS request expired before LiveArea");}
}
/* Keep the known-working 16-slot cold-boot query from build 44.
   The explicit handoff supplements tracking only after the launcher is seen. */
static int read_request(char *tid){
    SceUID f=sceIoOpen(DIR "/boot.launch",SCE_O_RDONLY,0);if(f<0)return 0;
    char id[10]={0};int n=sceIoRead(f,id,9);sceIoClose(f);
    if(n!=9)return 0;
    for(int i=0;i<9;i++)if(!((id[i]>='A'&&id[i]<='Z')||(id[i]>='0'&&id[i]<='9')))return 0;
    memcpy(tid,id,10);return 1;
}
static int loop(SceSize n,void *arg){
    (void)n;(void)arg;int stable=0,armed=1,seen_orbis=0,session_off=0,waiting=0,wait_ticks=0,returning=0;
    char tracked[16]={0},target[10]={0};SceUID tracked_pid=-1;
    int request=0,request_age=0,cold=1,blocked_logged=0;
    int ps_wait=0,ps_from_app=0,ps_was_enabled=0;
    note("VitaOrbisBoot v5 started (extended PS peek, bounded redirect)");
    while(!stop){
        int ps_enabled=!cold&&!session_off&&exists(DIR "/boot.ps");
        if(ps_enabled!=ps_was_enabled){ps_reset();ps_from_app=0;ps_was_enabled=ps_enabled;note(ps_enabled?"PS shortcut enabled":"PS shortcut disabled");}
        if(ps_enabled){for(int sample=0;sample<10&&!stop;sample++){sceKernelDelayThread(25000);ps_sample();}}
        else sceKernelDelayThread(250000);
        unsigned b=held();
        if(exists(DIR "/boot.disabled")||session_off){ps_reset();continue;}
        SceInt32 ids[16]={0};if(sceAppMgrGetRunningAppIdListForShell(ids,16)<0){stable=0;if(!blocked_logged){note("AppMgr list query failed");blocked_logged=1;}continue;}
        char fg[16]={0};SceUID fgpid=-1;int known=ids[0]&&name_for(ids[0],fg,&fgpid);
        if(cold&&known&&!strcmp(fg,SHELL)){
            /* Clear stale prior-session markers only when shell/storage are ready. */
            sceIoRemove(DIR "/boot.exit");sceIoRemove(DIR "/boot.launch");sceIoRemove(DIR "/boot.return");cold=0;
            note("cold boot: shell ready");
        }
        int explicit_exit=exists(DIR "/boot.exit");
        if(explicit_exit){ps_reset();ps_wait=ps_from_app=0;armed=waiting=returning=request=0;tracked_pid=-1;stable=0;seen_orbis=0;sceIoRemove(DIR "/boot.launch");sceIoRemove(DIR "/boot.return");if((known&&strcmp(fg,TITLE))||!ids[0])sceIoRemove(DIR "/boot.exit");continue;}
        if(known&&!strcmp(fg,TITLE)){
            /* Keep short-press intent until LiveArea becomes observable. */
            if(ps_wait){ps_reset();ps_wait=ps_from_app=0;note("PS launch observed");}
            cold=0;
            if(!seen_orbis||waiting){note("launcher observed");seen_orbis=1;armed=1;waiting=0;stable=0;}
            if(read_request(target)){if(!request){request=1;request_age=0;note("launch intent");note(target);}}
            else if(request&&tracked_pid<0){request=0;request_age=0;}
            /* User may intentionally return to a still-alive launcher. */
            if(tracked_pid>0&&!alive(tracked_pid,tracked)){request=returning=0;tracked_pid=-1;sceIoRemove(DIR "/boot.launch");}
            continue;
        }
        if(ps_ready&&known&&strcmp(fg,SHELL)){note("PS pending foreground:");note(fg);}
        if(waiting){if(++wait_ticks>=40){waiting=0;armed=0;sceIoRemove(DIR "/boot.return");note("launch not confirmed; stopped");}continue;}
        /* Separate bounded PS path: leave the proven V3 boot/exit state alone.
           A short press must be followed by the real LiveArea foreground.
           A running game may trigger the system's normal confirmation dialog. */
        if(ps_wait>0){
            if(--ps_wait==0){sceIoRemove(DIR "/boot.return");note("PS launch not observed; native behavior retained");}
            else if(known&&!strcmp(fg,SHELL)){stable=0;continue;}
        }
        if(ps_enabled&&known){
            if(app(fg))ps_from_app=1;
            if(ps_ready&&!strcmp(fg,SHELL)&&!ps_wait){
                ps_reset();
                if((b&(SCE_CTRL_SELECT|SCE_CTRL_START|SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==0
                   &&!exists(DIR "/boot.exit")&&!exists(DIR "/boot.disabled")&&exists("ux0:app/" TITLE "/eboot.bin")){
                    mark(DIR "/boot.return");
                    if(exists(DIR "/boot.return")){
                        note(ps_from_app?"PS short press after app: requesting native launch":"PS short press at LiveArea: requesting launch");
                        /* Same tested URI flags as the automatic return path. */
                        int pr=sceAppMgrLaunchAppByUri(0xFFFFF,"psgm:play?titleid=" TITLE);
                        note_rc("PS launch request",pr);
                        if(pr<0){sceIoRemove(DIR "/boot.return");note("PS launch rejected");}
                        else {ps_wait=40;note("PS launch submitted");}
                    }else note("PS launch marker failed");
                }
                ps_from_app=0;stable=0;continue;
            }
        }
        if(!armed)continue;
        if(seen_orbis&&read_request(target)&&!request){request=1;request_age=0;note("launch intent");note(target);}
        if(request&&request_age<240)request_age++;
        if(known&&(app(fg)||(request&&!strcmp(fg,target)))){
            if(tracked_pid!=fgpid){note("tracked application");note(fg);}
            memcpy(tracked,fg,16);tracked_pid=fgpid;returning=seen_orbis;stable=0;
            if(request)sceIoRemove(DIR "/boot.launch");continue;
        }
        /* Original boot requires the actual LiveArea foreground. Return may
           observe an empty list after a known title exits. */
        if(!known){if(ids[0]||!seen_orbis||(!request&&tracked_pid<0)){stable=0;continue;}}
        else if(strcmp(fg,SHELL)){stable=0;continue;}
        if(tracked_pid>0&&alive(tracked_pid,tracked)){stable=0;continue;}
        int busy=0;for(int j=0;j<16&&ids[j];j++){char name[16];SceUID pid;if(!name_for(ids[j],name,&pid)){busy=1;break;}if(app(name)||(request&&!strcmp(name,target))||!strcmp(name,TITLE)){busy=1;break;}}
        if(busy){stable=0;continue;}
        if(seen_orbis&&tracked_pid<0&&!request){if(++stable>=12){armed=0;stable=0;}continue;}
        if(request&&tracked_pid<0&&request_age<32){stable=0;continue;}
        if(++stable<4)continue;stable=0;
        if((b&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){session_off=1;note("redirects disabled for this session");continue;}
        if(b&SCE_CTRL_SELECT){armed=0;note("redirect skipped");continue;}
        if(!exists("ux0:app/" TITLE "/eboot.bin")||exists(DIR "/boot.exit")){armed=0;continue;}
        /* The marker is best effort, never a new prerequisite for cold boot. */
        mark(DIR "/boot.return");
        if(!exists(DIR "/boot.return"))note("direct-home marker unavailable");
        note(seen_orbis?"request return to launcher":"request cold boot launcher");
        int rc=sceAppMgrLaunchAppByUri(0xFFFFF,"psgm:play?titleid=" TITLE);
        note(rc<0?"launch rejected; stopped":"launch submitted");
        if(rc<0){armed=0;sceIoRemove(DIR "/boot.return");}else{waiting=1;wait_ticks=0;}
        tracked_pid=-1;request=0;request_age=0;returning=0;sceIoRemove(DIR "/boot.launch");
    }return 0;
}
int module_start(SceSize n,const void *arg){(void)n;(void)arg;stop=0;thread=sceKernelCreateThread("OrbisBoot",loop,0x40,0x10000,0,0,NULL);if(thread>=0)sceKernelStartThread(thread,0,NULL);return SCE_KERNEL_START_SUCCESS;}
int module_stop(SceSize n,const void *arg){(void)n;(void)arg;stop=1;if(thread>=0){sceKernelWaitThreadEnd(thread,NULL,NULL);sceKernelDeleteThread(thread);}return SCE_KERNEL_STOP_SUCCESS;}
