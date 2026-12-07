/* VitaOrbisBoot: optional SceShell user module. No hooks, no forced app termination.
   Poll AppMgr, wait for a stable LiveArea, and bound each launch attempt. */
#include <vitasdk.h>
#include <string.h>
#include <stdio.h>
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
static int loop(SceSize n,void *arg){
    (void)n;(void)arg;int stable=0,armed=1,seen_orbis=0,session_off=0,waiting=0,wait_ticks=0,returning=0;
    char tracked[16]={0};SceUID tracked_pid=-1;
    note("VitaOrbisBoot started");
    while(!stop){
        sceKernelDelayThread(250000);unsigned b=held();
        if(exists(DIR "/boot.disabled")||session_off)continue;
        int explicit_exit=exists(DIR "/boot.exit");
        if(explicit_exit){armed=waiting=returning=0;tracked_pid=-1;stable=0;seen_orbis=0;}
        SceInt32 ids[16]={0};if(sceAppMgrGetRunningAppIdListForShell(ids,16)<0)continue;
        char fg[16]={0};SceUID fgpid=-1;int known=ids[0]&&name_for(ids[0],fg,&fgpid);
        if(!known)continue; /* never guess that no result means LiveArea */
        if(explicit_exit){if(strcmp(fg,TITLE))sceIoRemove(DIR "/boot.exit");continue;}
        if(!strcmp(fg,TITLE)){
            if(!exists(DIR "/boot.exit")){armed=1;seen_orbis=1;returning=0;}
            waiting=stable=0;tracked_pid=-1;continue;
        }
        if(waiting){if(++wait_ticks>=24){waiting=0;armed=0;sceIoRemove(DIR "/boot.return");note("launch not confirmed; stopped");}continue;}
        if(!armed)continue;
        if(app(fg)){memcpy(tracked,fg,16);tracked_pid=fgpid;returning=seen_orbis;stable=0;continue;}
        if(strcmp(fg,SHELL)){stable=0;continue;}
        if(tracked_pid>0&&alive(tracked_pid,tracked)){stable=0;continue;}
        int busy=0;for(int j=0;j<16&&ids[j];j++){char name[16];SceUID p;if(!name_for(ids[j],name,&p)){busy=1;break;}if(app(name)||!strcmp(name,TITLE)){busy=1;break;}}
        if(busy){stable=0;continue;}
        /* If Orbis itself was closed/crashed, never relaunch it blindly. */
        if(seen_orbis&&tracked_pid<0){if(++stable>=12){armed=0;stable=0;}continue;}
        if(++stable<4)continue;stable=0;
        if((b&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){session_off=1;note("redirects disabled for this session");continue;}
        if(b&SCE_CTRL_SELECT){armed=0;note("redirect skipped");continue;}
        if(!exists("ux0:app/" TITLE "/eboot.bin")||exists(DIR "/boot.exit")){armed=0;continue;}
        if(returning&&exists(DIR "/boot.profile"))mark(DIR "/boot.return");else sceIoRemove(DIR "/boot.return");
        int rc=sceAppMgrLaunchAppByUri(0xFFFFF,"psgm:play?titleid=" TITLE);
        note(rc<0?"launch rejected; stopped":"launch submitted");
        if(rc<0){armed=0;sceIoRemove(DIR "/boot.return");}else{waiting=1;wait_ticks=0;}
        tracked_pid=-1;
    }return 0;
}
int module_start(SceSize n,const void *arg){(void)n;(void)arg;stop=0;thread=sceKernelCreateThread("OrbisBoot",loop,0x40,0x10000,0,0,NULL);if(thread>=0)sceKernelStartThread(thread,0,NULL);return SCE_KERNEL_START_SUCCESS;}
int module_stop(SceSize n,const void *arg){(void)n;(void)arg;stop=1;if(thread>=0){sceKernelWaitThreadEnd(thread,NULL,NULL);sceKernelDeleteThread(thread);}return SCE_KERNEL_STOP_SUCCESS;}
