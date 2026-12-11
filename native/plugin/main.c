/* VitaOrbisBoot: optional SceShell user module. No hooks, no forced app termination.
   Poll AppMgr, wait for a stable LiveArea, and bound each launch attempt. */
#include <vitasdk.h>
#include <string.h>
#include <psp2/touch.h>
#include "../valcover_api.h"
/* Return state and buffered LiveArea input adapted from jimbob4000/Vita-Return-to-Launcher.
 * https://github.com/jimbob4000/Vita-Return-to-Launcher (plugin/main.c)
 * MIT License
 * 
 * Copyright (c) 2026 jimbob4000
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 * 
 */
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
/* ReturnToLauncher integration: explicit VitaOrbis handoff replaces the
 * generic launcher-exit heuristic. Do not follow unrelated LiveArea games.
 * Keep the existing VitaOrbis boot, recovery flags and optional PS shortcut. */
#define HANDOFF_US 8000000ULL
#define RETURN_US 1000000ULL
#define RESTART_US 1500000ULL
#define INPUT_GRACE_US 400000ULL
#define SKIP_LOOKBACK_US 5000000ULL
#define VERIFY_US 10000000ULL
#define RETRY_US 5000000ULL
#define IN_BUFS 16
static SceCtrlData in_cbuf[IN_BUFS];
static SceTouchData in_tbuf[IN_BUFS];
static unsigned in_prev;
static uint64_t in_ct,in_tt;
static int in_primed,in_touch,in_touch_primed;
typedef struct {unsigned held,pressed;int touched;} ReturnInput;
static void return_input(ReturnInput *o){
    memset(o,0,sizeof *o);
    int n=sceCtrlPeekBufferPositive(0,in_cbuf,IN_BUFS);
    if(n>IN_BUFS)n=IN_BUFS;
    if(n>0){
        int rev=n>1&&in_cbuf[0].timeStamp>in_cbuf[n-1].timeStamp;
        for(int k=0;k<n;k++){
            const SceCtrlData *d=&in_cbuf[rev?n-1-k:k];
            if(in_primed&&d->timeStamp<=in_ct)continue;
            o->held|=d->buttons;
            if(in_primed)o->pressed|=d->buttons&~in_prev;
            in_prev=d->buttons;in_ct=d->timeStamp;in_primed=1;
        }
        o->held|=in_prev;
    }
    n=sceTouchPeek(SCE_TOUCH_PORT_FRONT,in_tbuf,IN_BUFS);
    if(n>IN_BUFS)n=IN_BUFS;
    if(n>0){
        int rev=n>1&&in_tbuf[0].timeStamp>in_tbuf[n-1].timeStamp;
        for(int k=0;k<n;k++){
            const SceTouchData *d=&in_tbuf[rev?n-1-k:k];
            if(in_touch_primed&&d->timeStamp<=in_tt)continue;
            int down=d->reportNum>0;
            if(in_touch_primed&&down&&!in_touch)o->touched=1;
            in_touch=down;in_tt=d->timeStamp;in_touch_primed=1;
        }
    }
}
static int lower_ascii(int c){return c>='A'&&c<='Z'?c+('a'-'A'):c;}
static int has_word(const char *s,const char *word){
    for(;*s;s++){int i=0;while(word[i]&&s[i]&&lower_ascii(s[i])==word[i])i++;if(!word[i])return 1;}return 0;
}
static int conflict_line(char *s){
    while(*s==' '||*s=='\t')s++;
    if(!*s||*s=='#'||*s=='*')return 0;
    char *comment=strchr(s,'#');if(comment)*comment=0;
    return has_word(s,"return-to-launcher")||has_word(s,"vdreturn")||
           has_word(s,"auto-launcher")||has_word(s,"autolauncher")||
           has_word(s,"pocketshelf_boot")||has_word(s,"autoboot");
}
static int other_redirect(void){
    const char *paths[]={"ux0:tai/config.txt","ur0:tai/config.txt"};
    static char chunk[1024],line[512];
    for(int i=0;i<2;i++){
        SceUID fd=sceIoOpen(paths[i],SCE_O_RDONLY,0);if(fd<0)continue;
        int n,len=0,found=0;
        while(!found&&(n=sceIoRead(fd,chunk,sizeof chunk))>0){
            for(int k=0;k<n&&!found;k++){
                if(chunk[k]=='\n'){line[len]=0;found=conflict_line(line);len=0;}
                else if(len<(int)sizeof line-1)line[len++]=chunk[k];
            }
        }
        if(!found&&len){line[len]=0;found=conflict_line(line);}
        sceIoClose(fd);return found;
    }
    return 0;
}
static SceUID restart_pid(const char *id){
    SceUID pid=-1;
    return sceAppMgrGetIdByName(&pid,id)>=0&&alive(pid,id)?pid:-1;
}
static void discard_handoff(void){sceIoRemove(DIR "/boot.launch");}
#ifdef ORBIS_VALCOVER
static int vc_registered=0,vc_watch_pid=0;
static int vc_begin(void){
    if(!vc_enabled())return 0;
    if(!vc_registered){
        int rc=valCoverSetShell();
        note_rc("ValCover register shell",rc);
        if(rc<2)return 0; /* only tested ABI v2 (upstream v1.3.0) */
        vc_registered=1;mark(DIR "/cover.ready");
    }
    return 1;
}
static void vc_sync(int pid,int keep_cover){
    if(!vc_begin()){
        if(vc_registered&&vc_present()){valCoverWatch(0);vc_hide();}
        if(vc_registered){sceIoRemove(DIR "/cover.ready");vc_registered=0;}
        vc_watch_pid=0;return;
    }
    if(pid!=vc_watch_pid){
        valCoverWatch(pid);
        vc_watch_pid=pid;
        if(!pid&&!keep_cover)vc_hide();
    }
}
static void vc_cancel(void){
    if(vc_registered&&vc_present()){valCoverWatch(0);vc_hide();}
    vc_watch_pid=0;
}
#else
static void vc_sync(int pid,int keep_cover){(void)pid;(void)keep_cover;}
static void vc_cancel(void){}
#endif
static int loop(SceSize n,void *arg){
    (void)n;(void)arg;
    int cold=1,boot_pending=1,stable=0,session_off=0,conflict_checked=0,disabled_seen=0;
    int waiting=0,request=0,was_front=0,died_front=0,restart_ok=0;
    char target[10]={0},tracked[16]={0};
    SceUID tracked_pid=-1;
    uint64_t request_at=0,gone_at=0,left_at=0,skip_at=0,wait_at=0,retry_at=0;
    uint64_t start=sceKernelGetProcessTimeWide();
    int ps_was_enabled=0;
#ifdef ORBIS_VALCOVER
    int vc_marker_cleared=0;
#endif
    /* Do not write anything in module_start or before storage/shell readiness.
       Preserve the known working cold-boot shell signal and direct-home marker. */
    while(!stop){
        int ps_enabled=!cold&&!session_off&&exists(DIR "/boot.ps");
        if(ps_enabled!=ps_was_enabled){ps_reset();ps_was_enabled=ps_enabled;}
        if(ps_enabled){for(int k=0;k<10&&!stop;k++){sceKernelDelayThread(25000);ps_sample();}}
        else sceKernelDelayThread(250000);
        if(stop)break;
        uint64_t now=sceKernelGetProcessTimeWide();
        ReturnInput in;return_input(&in);
        if(exists(DIR "/boot.disabled")){
            vc_cancel();ps_reset();waiting=request=0;tracked_pid=-1;gone_at=retry_at=0;stable=0;
            if(!disabled_seen&&!cold){discard_handoff();sceIoRemove(DIR "/boot.return");}
            disabled_seen=1;boot_pending=0;continue;
        }
        disabled_seen=0;
        if(session_off){vc_cancel();continue;}
        SceInt32 ids[16]={0};
        int nr=sceAppMgrGetRunningAppIdListForShell(ids,16);
        if(nr<0){stable=0;continue;}
        char fg[16]={0};SceUID fgpid=-1;
        int known=0,unknown=0;
        /* Prefer the foreground non-system title when multiple IDs appear,
           as ReturnToLauncher does. Do not treat a failed query as a close. */
        for(int j=0;j<16&&ids[j];j++){
            char name[16];SceUID pid;
            if(!name_for(ids[j],name,&pid)){unknown=1;continue;}
            name[15]=0;
            if(!known||(!strncmp(fg,"NPXS",4)&&strncmp(name,"NPXS",4))){
                memcpy(fg,name,16);fgpid=pid;known=1;
            }
        }
        if(unknown){stable=0;continue;}
        int shell=known&&!strcmp(fg,SHELL);
        int launcher=known&&!strcmp(fg,TITLE);
        int other=known&&!shell&&!launcher;
        int livearea=shell||(!known&&ids[0]==0);
        if(cold){
            if(now-start>60000000ULL){cold=0;boot_pending=0;}
            else if(shell||launcher||(other&&strncmp(fg,"NPXS",4))){
                cold=0;
                if(!shell)boot_pending=0;
                if(shell){
                    sceIoRemove(DIR "/boot.exit");discard_handoff();sceIoRemove(DIR "/boot.return");
                }
                note("VitaOrbisBoot v6: ReturnToLauncher state integration");
            }else continue;
        }
        if(!conflict_checked){
            conflict_checked=1;
            if(other_redirect()){note("another launcher/autoboot plugin configured; VitaOrbis redirects disabled");session_off=1;continue;}
        }
        #ifdef ORBIS_VALCOVER
        if(!vc_marker_cleared){sceIoRemove(DIR "/cover.ready");vc_marker_cleared=1;}
#endif
        if(exists(DIR "/boot.exit")){
            vc_cancel();ps_reset();waiting=request=0;tracked_pid=-1;gone_at=retry_at=0;boot_pending=0;stable=0;
            discard_handoff();sceIoRemove(DIR "/boot.return");
            if(!launcher)sceIoRemove(DIR "/boot.exit");
            continue;
        }
        if(launcher){
            if(waiting){note("launcher observed; request confirmed");waiting=0;ps_reset();}
            if(tracked_pid>0){note("return cancelled: launcher opened manually");tracked_pid=-1;gone_at=retry_at=0;}
            boot_pending=0;stable=0;
        }
        /* Register in SceShell before launcher dispatch. Watch only tracked
           games; native system app dialogs must remain visible. */
        vc_sync(tracked_pid>0&&strncmp(tracked,"NPXS",4)?tracked_pid:0,waiting||request);
        if(waiting){
            if(now-wait_at>=VERIFY_US){note("accepted launch not observed; no duplicate launch");waiting=0;vc_cancel();sceIoRemove(DIR "/boot.return");}
            continue;
        }
        /* Explicit PS shortcut remains opt-in and uses the previous URI flags.
           One accepted request owns the verification window for every path. */
        if(ps_enabled&&ps_ready&&shell){
            ps_reset();
            if(!(in.held&(SCE_CTRL_SELECT|SCE_CTRL_START|SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))&&
               exists("ux0:app/" TITLE "/eboot.bin")){
                mark(DIR "/boot.return");
                if(exists(DIR "/boot.return")){
                    int rc=sceAppMgrLaunchAppByUri(0xFFFFF,"psgm:play?titleid=" TITLE);
                    note_rc("PS launch request",rc);
                    if(rc>=0){waiting=1;wait_at=now;request=0;tracked_pid=-1;gone_at=retry_at=0;discard_handoff();}
                    else sceIoRemove(DIR "/boot.return");
                }
            }
            continue;
        }
        /* Only an explicit launch marker produced by VitaOrbis can arm return.
           Unlike a generic launcher heuristic this also covers native apps. */
        if(!request&&tracked_pid<0&&read_request(target)){
            request=1;request_at=now;skip_at=0;note("launcher handoff observed");note(target);
        }
        if(request&&!exists(DIR "/boot.launch")){request=0;note("handoff withdrawn by launcher");}
        if(request){
            if(other&&!strcmp(fg,target)){
                tracked_pid=fgpid;memcpy(tracked,fg,16);was_front=1;left_at=0;
                request=0;gone_at=retry_at=0;discard_handoff();note("tracking requested title");note(tracked);vc_sync(strncmp(tracked,"NPXS",4)?tracked_pid:0,1);
            }else if((other&&strcmp(fg,target))||now-request_at>=HANDOFF_US||
                     (livearea&&now-request_at>INPUT_GRACE_US&&(in.pressed||in.touched))){
                note("handoff cancelled: unrelated app, input, or timeout");request=0;discard_handoff();
            }
        }
        if(launcher)continue;
        if(tracked_pid>0){
            if(livearea&&(in.held&(SCE_CTRL_UP|SCE_CTRL_SELECT)))skip_at=now;
            if(!gone_at){
                if(alive(tracked_pid,tracked)){
                    if(other&&fgpid!=tracked_pid){
                        note("return cancelled: unrelated foreground app");tracked_pid=-1;continue;
                    }
                    int front=other&&fgpid==tracked_pid;
                    if(was_front&&!front)left_at=now;
                    was_front=front;
                    continue; /* suspended is alive, not closed */
                }
                died_front=was_front;
                restart_ok=was_front||(left_at&&now-left_at<=RESTART_US);
                gone_at=now;retry_at=0;note("tracked process ended; waiting for restart/LiveArea");
            }
            if(restart_ok){
                SceUID pid=restart_pid(tracked);
                if(pid>0&&pid!=tracked_pid){
                    tracked_pid=pid;was_front=other&&fgpid==pid;left_at=now;
                    gone_at=retry_at=0;note("same title restarted; return deferred");continue;
                }
            }
            if(other){
                if(died_front&&strncmp(fg,"NPXS",4)&&!retry_at){
                    /* A successor launched by a title that ended in front. */
                    tracked_pid=fgpid;memcpy(tracked,fg,16);was_front=1;left_at=0;
                    gone_at=retry_at=0;note("tracking successor of same launch");continue;
                }
                note("return cancelled: another title opened");tracked_pid=-1;gone_at=retry_at=0;continue;
            }
            if(!livearea)continue;
            if((in.held&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){
                session_off=1;note("redirects disabled for this session");continue;
            }
            if((skip_at&&now-skip_at<=SKIP_LOOKBACK_US)||
               (now-gone_at>INPUT_GRACE_US&&(in.pressed||in.touched))){
                note("return cancelled: user chose LiveArea");vc_cancel();tracked_pid=-1;gone_at=retry_at=0;continue;
            }
            if(now-gone_at<(restart_ok?RESTART_US:RETURN_US))continue;
            if(!retry_at){
                retry_at=now;
#ifdef ORBIS_VALCOVER
                if(strncmp(tracked,"NPXS",4)&&vc_begin())valCoverShow(3000);
#endif
            }
            if(now-retry_at>=RETRY_US){note("return retries exhausted");vc_cancel();tracked_pid=-1;gone_at=retry_at=0;continue;}
            if(!exists("ux0:app/" TITLE "/eboot.bin")){tracked_pid=-1;gone_at=retry_at=0;continue;}
            mark(DIR "/boot.return");
            int rc=sceAppMgrLaunchAppByUri(0x20000,"psgm:play?titleid=" TITLE);
            note_rc("return launch request",rc);
            if(rc>=0){waiting=1;wait_at=now;tracked_pid=-1;gone_at=retry_at=0;}
            else sceIoRemove(DIR "/boot.return");
            continue;
        }
        /* Cold boot stays separate from game-return state. Never arm it again
           after the launcher has been opened or a different app is active. */
        if(other){boot_pending=0;stable=0;}
        if(!boot_pending||!shell){stable=0;continue;}
        if((in.held&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){
            session_off=1;note("redirects disabled for this session");continue;
        }
        if(in.held&(SCE_CTRL_SELECT|SCE_CTRL_UP)){boot_pending=0;note("cold boot skipped");continue;}
        if(++stable<4)continue;
        boot_pending=0;
        if(!exists("ux0:app/" TITLE "/eboot.bin"))continue;
        mark(DIR "/boot.return");
        int rc=sceAppMgrLaunchAppByUri(0xFFFFF,"psgm:play?titleid=" TITLE);
        note_rc("cold boot launch request",rc);
        if(rc>=0){waiting=1;wait_at=now;}
        else sceIoRemove(DIR "/boot.return");
    }
    vc_cancel();
    return 0;
}
int module_start(SceSize n,const void *arg){(void)n;(void)arg;stop=0;thread=sceKernelCreateThread("OrbisBoot",loop,0x40,0x10000,0,0,NULL);if(thread>=0)sceKernelStartThread(thread,0,NULL);return SCE_KERNEL_START_SUCCESS;}
int module_stop(SceSize n,const void *arg){(void)n;(void)arg;stop=1;if(thread>=0){sceKernelWaitThreadEnd(thread,NULL,NULL);sceKernelDeleteThread(thread);}return SCE_KERNEL_STOP_SUCCESS;}
