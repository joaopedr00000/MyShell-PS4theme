#!/bin/sh
# Replay the actual native/plugin/main.c against a minimal AppMgr/IO/input shim.
# No Vita hardware is simulated beyond the listed process and input events.
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
mkdir -p "$tmp/psp2"
: > "$tmp/psp2/touch.h"
cat > "$tmp/vitasdk.h" <<'EOF'
#pragma once
#include <stdint.h>
#include <stddef.h>
typedef int SceUID;
typedef int SceInt32;
typedef unsigned SceSize;
typedef struct {uint64_t timeStamp;unsigned buttons;} SceCtrlData;
typedef struct {uint64_t timeStamp;unsigned reportNum;} SceTouchData;
enum {SCE_O_RDONLY=1,SCE_O_WRONLY=2,SCE_O_CREAT=4,SCE_O_TRUNC=8,SCE_O_APPEND=16};
enum {SCE_CTRL_SELECT=1,SCE_CTRL_START=8,SCE_CTRL_UP=16,SCE_CTRL_LTRIGGER=256,SCE_CTRL_RTRIGGER=512,SCE_CTRL_VOLUP=0x10000,SCE_CTRL_VOLDOWN=0x20000,SCE_CTRL_PSBUTTON=0x100000};
enum {SCE_TOUCH_PORT_FRONT=0,SCE_KERNEL_START_SUCCESS=0,SCE_KERNEL_STOP_SUCCESS=0};
int sceIoOpen(const char*,int,int);
int sceIoClose(SceUID);
int sceIoRead(SceUID,void*,unsigned);
int sceIoWrite(SceUID,const void*,unsigned);
int sceIoRemove(const char*);
int sceAppMgrGetProcessIdByAppIdForShell(int);
int sceAppMgrGetNameById(int,char*);
int sceAppMgrGetRunningAppIdListForShell(int*,int);
int sceAppMgrGetIdByName(SceUID*,const char*);
int sceAppMgrLaunchAppByUri(int,const char*);
int sceCtrlPeekBufferPositive(int,SceCtrlData*,int);
int sceCtrlPeekBufferPositiveExt(int,SceCtrlData*,int);
int sceTouchPeek(int,SceTouchData*,int);
uint64_t sceKernelGetProcessTimeWide(void);
int sceKernelDelayThread(unsigned);
int sceKernelCreateThread(const char*,int(*)(SceSize,void*),int,int,int,int,void*);
int sceKernelStartThread(int,int,void*);
int sceKernelWaitThreadEnd(int,void*,void*);
int sceKernelDeleteThread(int);
EOF
cat > "$tmp/replay.c" <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "main.c"
enum {NORMAL,SUSPEND,MANUAL,TOUCH,RESTART,CONFLICT,COLD,WITHDRAW,SKIP,RETRY,OTHER};
static int scenario,mark_launch,mark_return,launches,launch_flags,config_read;
static uint64_t us,first_launch;
static int marker_on_launch;
static const char *game="PCSA00001";
static const char *different="PCSA00002";
static int front(void){
    if(scenario==COLD)return 9;
    if(us<1000000)return 1;
    if(us<2000000)return 2;
    if(scenario==RESTART&&us>=3000000&&us<4000000)return 3;
    if(scenario==OTHER&&us>=2500000&&us<3500000)return 4;
    return 9;
}
static int proc(int p){
    if(p==1)return us<1000000&&scenario!=COLD;
    if(p==2)return scenario!=COLD&&us>=1000000&&us<((scenario==SUSPEND||scenario==OTHER)?4000000:2000000);
    if(p==3)return scenario==RESTART&&us>=3000000&&us<4000000;
    if(p==4)return scenario==OTHER&&us>=2500000&&us<3500000;
    return p==9;
}
int sceIoOpen(const char *p,int flags,int mode){
    (void)mode;
    if(strstr(p,"boot.launch"))return mark_launch?1:-1;
    if(strstr(p,"boot.return")){if(flags&SCE_O_WRONLY)mark_return=1;return mark_return?2:-1;}
    if(strstr(p,"boot.log"))return 3;
    if(strstr(p,"config.txt")){config_read=0;return scenario==CONFLICT?4:-1;}
    if(strstr(p,"eboot.bin"))return 5;
    return -1;
}
int sceIoClose(SceUID f){(void)f;return 0;}
int sceIoRead(SceUID f,void *b,unsigned n){
    if(f==1){memcpy(b,game,9);return 9;}
    if(f==4&&!config_read++){
        const char *c="*main\nur0:tai/return-to-launcher.suprx\n";
        assert(strlen(c)<=n);memcpy(b,c,strlen(c));return strlen(c);
    }return 0;
}
int sceIoWrite(SceUID f,const void *b,unsigned n){(void)f;(void)b;return n;}
int sceIoRemove(const char *p){if(strstr(p,"boot.launch"))mark_launch=0;if(strstr(p,"boot.return"))mark_return=0;return 0;}
int sceAppMgrGetProcessIdByAppIdForShell(int id){return id;}
int sceAppMgrGetNameById(int pid,char *name){
    if(!proc(pid))return -1;
    strcpy(name,pid==1?TITLE:pid==9?SHELL:pid==4?different:game);return 0;
}
int sceAppMgrGetRunningAppIdListForShell(int *ids,int n){assert(n>0);ids[0]=front();return 1;}
int sceAppMgrGetIdByName(SceUID *pid,const char *name){
    for(int p=1;p<=9;p++){char b[16];if(sceAppMgrGetNameById(p,b)>=0&&!strcmp(b,name)){*pid=p;return 0;}}return -1;
}
int sceAppMgrLaunchAppByUri(int flags,const char *uri){
    assert(!strcmp(uri,"psgm:play?titleid=" TITLE));assert(front()==9);
    if(!launches){first_launch=us;launch_flags=flags;}
    launches++;marker_on_launch=mark_return;
    return scenario==RETRY&&launches<=2?-1:0;
}
int sceCtrlPeekBufferPositive(int port,SceCtrlData *d,int n){
    (void)port;(void)n;d[0].timeStamp=us;
    d[0].buttons=scenario==SKIP&&us==2750000?SCE_CTRL_UP:0;return 1;
}
int sceCtrlPeekBufferPositiveExt(int port,SceCtrlData *d,int n){return sceCtrlPeekBufferPositive(port,d,n);}
int sceTouchPeek(int port,SceTouchData *d,int n){
    (void)port;(void)n;d[0].timeStamp=us;
    d[0].reportNum=scenario==TOUCH&&us==2750000;return 1;
}
uint64_t sceKernelGetProcessTimeWide(void){return us;}
int sceKernelDelayThread(unsigned delta){
    us+=delta;
    if(us==500000&&scenario!=MANUAL&&scenario!=COLD)mark_launch=1;
    if(us==750000&&scenario==WITHDRAW)mark_launch=0;
    if(us>=17000000)stop=1;
    return 0;
}
int sceKernelCreateThread(const char *a,int(*b)(SceSize,void*),int c,int d,int e,int f,void*g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;return 1;}
int sceKernelStartThread(int a,int b,void*c){(void)a;(void)b;(void)c;return 0;}
int sceKernelWaitThreadEnd(int a,void*b,void*c){(void)a;(void)b;(void)c;return 0;}
int sceKernelDeleteThread(int a){(void)a;return 0;}
static void run(int s,int count,uint64_t earliest,int flags,const char *name){
    scenario=s;us=first_launch=0;mark_launch=mark_return=launches=launch_flags=config_read=marker_on_launch=0;
    in_primed=in_touch_primed=in_touch=in_prev=0;in_ct=in_tt=0;ps_reset();stop=0;
    loop(0,NULL);
    if(launches!=count||(count&&(first_launch<earliest||launch_flags!=flags||!marker_on_launch))){
        fprintf(stderr,"FAIL %s launches=%d first=%llu flags=%x marker=%d\n",name,launches,(unsigned long long)first_launch,launch_flags,marker_on_launch);exit(1);
    }
    printf("PASS %s\n",name);
}
int main(void){
    run(NORMAL,1,3500000,0x20000,"game closes; one accepted return only");
    run(SUSPEND,1,5000000,0x20000,"suspended game not treated as closed");
    run(MANUAL,0,0,0,"unrelated LiveArea game");
    run(TOUCH,0,0,0,"touch cancels pending return");
    run(RESTART,1,5500000,0x20000,"same title restart tracked");
    run(CONFLICT,0,0,0,"external return plugin conflict");
    run(COLD,1,1000000,0xFFFFF,"cold boot direct home");
    run(WITHDRAW,0,0,0,"withdrawn launch marker");
    run(SKIP,0,0,0,"skip button on LiveArea");
    run(RETRY,3,3500000,0x20000,"retry errors only; no duplicate accepted request");
    run(OTHER,0,0,0,"unrelated foreground while suspended");
    puts("11 return state replays passed");
    return 0;
}
EOF
cc -std=c11 -Wall -Wextra -I"$tmp" -I"$here" "$tmp/replay.c" -o "$tmp/replay"
"$tmp/replay"
