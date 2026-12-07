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
/* Explicit launch handoff. Inspect the full process list, including suspended apps. */
static int take_request(char *tid){
    SceUID f=sceIoOpen(DIR "/boot.launch",SCE_O_RDONLY,0);if(f<0)return 0;
    char b[10]={0};int n=sceIoRead(f,b,9);sceIoClose(f);if(n!=9)return 0;
    for(int i=0;i<9;i++)if(!((b[i]>='A'&&b[i]<='Z')||(b[i]>='0'&&b[i]<='9')))return 0;
    memcpy(tid,b,10);sceIoRemove(DIR "/boot.launch");return 1;
}
static int loop(SceSize n,void *arg){
    (void)n;(void)arg;
    int armed=1,session_off=0,waiting=0,wait_ticks=0,stable=0,seen=0,request=0,observed=0,age=0;
    char target[16]={0},tracked[16]={0};SceUID tracked_pid=-1;
    sceIoRemove(DIR "/boot.exit");sceIoRemove(DIR "/boot.return");sceIoRemove(DIR "/boot.launch");
    note("VitaOrbisBoot v2 started");
    while(!stop){
        sceKernelDelayThread(250000);unsigned b=held();
        if(exists(DIR "/boot.disabled")||session_off)continue;
        if(take_request(target)){armed=request=1;observed=age=stable=0;tracked_pid=-1;char msg[80];snprintf(msg,sizeof msg,"launch intent %s",target);note(msg);}
        SceInt32 ids[32]={0};if(sceAppMgrGetRunningAppIdListForShell(ids,32)<0){stable=0;continue;}
        int orbis=0,busy=0,shell=0,unknown=0,any=0;char candidate[16]={0};SceUID cp=-1;
        for(int j=0;j<32;j++){
            if(!ids[j])continue;any=1;char name[16];SceUID pid;
            if(!name_for(ids[j],name,&pid)){unknown=1;continue;}
            if(!strcmp(name,TITLE)){orbis=1;continue;}
            if(!strcmp(name,SHELL)){shell=1;continue;}
            if(app(name)||(request&&!strcmp(name,target))){busy=1;if(!candidate[0]||!strcmp(name,target)){memcpy(candidate,name,16);cp=pid;}}
            else if(j==0)unknown=1;
        }
        if(exists(DIR "/boot.exit")){
            armed=request=observed=seen=waiting=stable=0;tracked_pid=-1;
            sceIoRemove(DIR "/boot.launch");sceIoRemove(DIR "/boot.return");
            if(!orbis){sceIoRemove(DIR "/boot.exit");note("voluntary exit: LiveArea");}continue;
        }
        if(waiting){if(orbis){waiting=0;seen=armed=1;stable=0;note("launcher observed");}else if(++wait_ticks>=40){waiting=armed=0;sceIoRemove(DIR "/boot.return");note("launch not confirmed; stopped");}continue;}
        if(request&&age<241)age++;
        if(busy){if(armed&&(request||seen)){if(!observed||tracked_pid!=cp){char msg[80];snprintf(msg,sizeof msg,"tracked app %s pid=%d",candidate,(int)cp);note(msg);}observed=1;tracked_pid=cp;memcpy(tracked,candidate,16);}stable=0;continue;}
        if(orbis){seen=armed=1;stable=0;continue;}
        if(!armed||unknown){stable=0;continue;}
        if(tracked_pid>0&&alive(tracked_pid,tracked)){stable=0;continue;}
        int returning=request||observed;
        if(!returning&&!shell){stable=0;continue;}
        if(returning&&!shell&&any){stable=0;continue;}
        if(seen&&!returning){if(++stable>=12){armed=0;stable=0;}continue;}
        if(request&&!observed&&age<32){stable=0;continue;}
        if(++stable<4)continue;stable=0;
        if((b&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))==(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){session_off=1;note("redirects disabled for session");continue;}
        if(b&SCE_CTRL_SELECT){armed=request=observed=0;note("redirect skipped");continue;}
        if(!exists("ux0:app/" TITLE "/eboot.bin")||exists(DIR "/boot.exit")){armed=0;continue;}
        mark(DIR "/boot.return");
        if(!exists(DIR "/boot.return")){armed=0;note("launch marker failed");continue;}
        int rc=sceAppMgrLaunchAppByUri(0xFFFFF,"psgm:play?titleid=" TITLE);
        note(rc<0?"launch rejected; stopped":returning?"return submitted":"cold boot submitted");
        if(rc<0){armed=0;sceIoRemove(DIR "/boot.return");}else{waiting=1;wait_ticks=0;}
        request=observed=0;tracked_pid=-1;
    }return 0;
}
int module_start(SceSize n,const void *arg){(void)n;(void)arg;stop=0;thread=sceKernelCreateThread("OrbisBoot",loop,0x40,0x10000,0,0,NULL);if(thread>=0)sceKernelStartThread(thread,0,NULL);return SCE_KERNEL_START_SUCCESS;}
int module_stop(SceSize n,const void *arg){(void)n;(void)arg;stop=1;if(thread>=0){sceKernelWaitThreadEnd(thread,NULL,NULL);sceKernelDeleteThread(thread);}return SCE_KERNEL_STOP_SUCCESS;}
