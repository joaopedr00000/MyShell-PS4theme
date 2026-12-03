#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
#include <psp2/appmgr.h>
#include <psp2/audioout.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/touch.h>
#include <vita2d.h>
#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <errno.h>

#define ID "ORBS00001"
#define DATA "ux0:/data/VitaOrbis"
#define MAX_APPS 512
#define C(r,g,b,a) RGBA8(r,g,b,a)
#define WHITE C(242,249,255,255)
#define LIGHT C(188,220,247,255)

typedef struct { char id[10], name[128]; } App;
static App apps[MAX_APPS];
static int count, selected, function, profile, running=1, muted;
enum { LOGIN, HOME, FUNCTIONS, DETAILS, LIBRARY, SETTINGS };
static int zone=LOGIN, setting=0, lib_top;
static vita2d_pgf *font;
static char status[160];
static float content_y=190, function_y=115, scroll;
static atomic_int audio_mode=0, audio_stop=0, sound_event=0;
static SceUID audio_thread=-1;
static atomic_int audio_state=0; /* 0 startup, 1 playing, 2 missing, 3 muted, 4 error */
static atomic_int audio_error=0;
static void audio_log(const char *message,int code){
    FILE *f=fopen(DATA "/audio.log","a");
    if(f){fprintf(f,"%s: 0x%08X\n",message,(unsigned)code);fclose(f);}
}
static uint16_t u16(const unsigned char *p) { return p[0]|((uint16_t)p[1]<<8); }
static uint32_t u32(const unsigned char *p) { return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }

static int valid_id(const char *s) {
    if(strlen(s)!=9) return 0;
    for(int i=0;i<9;i++) if(!((s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9'))) return 0;
    return strcmp(s,ID)!=0;
}
static int read_title(const char *path,char *out,size_t cap) {
    unsigned char b[8192]; FILE *f=fopen(path,"rb");
    if(!f) return 0;
    size_t n=fread(b,1,sizeof b,f); fclose(f);
    if(n<20 || memcmp(b,"\0PSF",4)) return 0;
    uint32_t keys=u32(b+8), values=u32(b+12), entries=u32(b+16);
    if(keys>=n || values>=n || entries>(n-20)/16) return 0;
    for(uint32_t i=0;i<entries;i++){
        const unsigned char *e=b+20+i*16;
        uint32_t ko=u16(e), len=u32(e+4), vo=u32(e+12);
        if(ko>=n-keys || vo>=n-values || len>n-values-vo) continue;
        const char *key=(const char*)b+keys+ko;
        if(!memchr(key,0,n-keys-ko)) continue;
        if(strcmp(key,"TITLE")) continue;
        size_t k=0; while(k<len && k+1<cap && b[values+vo+k]) {
            unsigned char ch=b[values+vo+k]; out[k]=(ch<32)?' ':ch; k++;
        }
        out[k]=0; return k>0;
    }
    return 0;
}
static int cmp_app(const void *a,const void *b){return strcmp(((const App*)a)->name,((const App*)b)->name);}
static void scan(void) {
    count=0; selected=0; lib_top=0; scroll=0;
    SceUID d=sceIoDopen("ux0:app");
    if(d<0){snprintf(status,sizeof status,"Cannot read ux0:app (%08X)",(unsigned)d);return;}
    SceIoDirent ent;
    while(count<MAX_APPS){
        memset(&ent,0,sizeof ent);
        if(sceIoDread(d,&ent)<=0)break;
        if(!valid_id(ent.d_name))continue;
        char path[128]; snprintf(path,sizeof path,"ux0:app/%.9s/sce_sys/param.sfo",ent.d_name);
        if(!read_title(path,apps[count].name,sizeof apps[count].name))continue;
        memcpy(apps[count].id,ent.d_name,9);apps[count].id[9]=0;count++;
    }
    sceIoDclose(d); qsort(apps,count,sizeof apps[0],cmp_app);
    snprintf(status,sizeof status,"%d installed titles",count);
}

#define CACHE 10
typedef struct { int index, stamp; vita2d_texture *tex; } Cache;
static Cache icons[CACHE];
static int stamp;
static void clear_icons(void){
    vita2d_wait_rendering_done();
    for(int i=0;i<CACHE;i++){if(icons[i].tex)vita2d_free_texture(icons[i].tex);icons[i]=(Cache){.index=-1};}
}
static vita2d_texture *icon_for(int ix){
    for(int i=0;i<CACHE;i++)if(icons[i].index==ix){icons[i].stamp=++stamp;return icons[i].tex;}
    int slot=0;
    for(int i=1;i<CACHE;i++)if(icons[i].index<0 || icons[i].stamp<icons[slot].stamp)slot=i;
    if(icons[slot].tex){vita2d_wait_rendering_done();vita2d_free_texture(icons[slot].tex);}
    char path[128];snprintf(path,sizeof path,"ux0:app/%s/sce_sys/icon0.png",apps[ix].id);
    icons[slot]=(Cache){ix,++stamp,vita2d_load_PNG_file(path)};
    return icons[slot].tex;
}
static void text(float x,float y,float scale,unsigned c,const char *s){vita2d_pgf_draw_text(font,x,y,c,scale,s);}
static void box(float x,float y,float w,float h,unsigned c){vita2d_draw_rectangle(x,y,w,h,c);}
static void outline(float x,float y,float w,float h){box(x-2,y-2,w+4,2,WHITE);box(x-2,y+h,w+4,2,WHITE);box(x-2,y,2,h,WHITE);box(x+w,y,2,h,WHITE);}
static void backdrop(float t){
    for(int y=0;y<544;y+=8){
        float f=y/544.f;box(0,y,960,8,C(5+(int)(4*f),80-(int)(55*f),160-(int)(63*f),255));
    }
    for(int layer=0;layer<2;layer++){
        for(int x=0;x<960;x+=16){
            float a=x*.004f+t*.24f+layer*.9f;
            float b=(x+16)*.004f+t*.24f+layer*.9f;
            float yy=376+layer*55+70*sinf(a)+23*sinf(a*1.7f);
            float zz=376+layer*55+70*sinf(b)+23*sinf(b*1.7f);
            for(int k=0;k<4;k++)vita2d_draw_line(x,yy+k,x+16,zz+k,C(99,196,255,26-layer*6));
        }
    }
}
static const char *funcs[]={"Notices","Profile","Library","Settings","Exit"};
static void topbar(void){
    char clock[32]="--:--";time_t now=time(NULL);struct tm *tm=localtime(&now);
    if(tm)strftime(clock,sizeof clock,"%H:%M",tm);
    char battery[32];snprintf(battery,sizeof battery,"%d%%",scePowerGetBatteryLifePercent());
    text(70,47,.85,LIGHT,"VitaOrbis");
    text(682,47,.85,LIGHT,battery);text(823,47,1,WHITE,clock);
}
static void login_draw(void){
    text(330,120,1.45,WHITE,"Welcome back");
    text(271,170,1,WHITE,"Who is using this controller?");
    const char *names[]={"New User","Player","Guest"};
    for(int i=0;i<3;i++){int x=240+i*170;box(x,220,140,140,C(22,83,148,200));text(x+46,298,1.6,WHITE,i==0?"+":i==1?"P":"G");text(x+20,390,1,WHITE,names[i]);if(i==profile)outline(x,220,140,140);}
    text(70,510,.8,LIGHT,"X  Continue     LEFT / RIGHT  Select");
}
static void tile(int ix,float x,float y,float size,int active){
    box(x,y,size,size,C(24,79,141,255));
    if(ix<count){
        vita2d_texture *tex=icon_for(ix);
        if(tex){float sx=size/vita2d_texture_get_width(tex),sy=size/vita2d_texture_get_height(tex);vita2d_draw_texture_scale(tex,x,y,sx,sy);}
        else text(x+8,y+size/2,.65,WHITE,apps[ix].id);
    } else text(x+10,y+size/2,1,WHITE,"Library");
    if(active){outline(x,y,size,size);box(x,y+size+3,size,27,C(24,110,196,180));text(x+12,y+size+23,.8,WHITE,ix<count?"Start":"Open");}
}
static void home_draw(void){
    topbar();
    float target_y=zone==FUNCTIONS?325:zone==DETAILS?90:190;
    float fy=zone==FUNCTIONS?190:zone==DETAILS?-75:115;
    content_y+=(target_y-content_y)*.18f;function_y+=(fy-function_y)*.18f;
    for(int i=0;i<5;i++){
        float x=90+i*165;
        if(zone==FUNCTIONS&&function==i){outline(x-8,function_y-28,144,39);box(x-8,function_y-28,144,39,C(45,135,205,85));}
        text(x,function_y,.87,WHITE,funcs[i]);
    }
    float target=selected*130.f;scroll+=(target-scroll)*.22f;
    for(int i=0;i<=count;i++){
        float x=75+i*130-scroll;
        if(i>selected)x+=32;
        float size=(i==selected)?150:118;
        if(x+size<0||x>960)continue;
        tile(i,x,content_y,size,i==selected&&zone!=FUNCTIONS);
    }
    if(zone!=FUNCTIONS){
        text(76,content_y+216,1.05,WHITE,selected<count?apps[selected].name:"Library");
        if(zone==DETAILS&&selected<count){text(76,content_y+250,.85,LIGHT,apps[selected].id);text(76,content_y+295,.9,WHITE,"X  Launch installed application");}
        else text(76,content_y+250,.75,LIGHT,"DOWN  Details");
    }
    text(70,513,.78,LIGHT,"X  Enter    O  Back    START  Library    SELECT  Audio");
}
static void list_draw(void){
    topbar();text(75,104,1.5,WHITE,zone==SETTINGS?"Settings":"Library");
    if(zone==SETTINGS){
        const char *rows[]={muted?"Music: Off":"Music: On","Refresh installed titles","Return to home"};
        for(int i=0;i<3;i++){float y=145+i*64;box(75,y,810,55,C(29,94,169,110));text(92,y+34,1,WHITE,rows[i]);if(i==setting)outline(75,y,810,55);}
    }else{
        if(selected>=count)selected=count?count-1:0;
        if(selected<lib_top)lib_top=selected;
        if(selected>=lib_top+6)lib_top=selected-5;
        for(int i=lib_top;i<count&&i<lib_top+6;i++){
            float y=135+(i-lib_top)*55;box(75,y,810,49,C(29,94,169,115));
            text(93,y+31,.93,WHITE,apps[i].name);text(740,y+31,.73,LIGHT,apps[i].id);
            if(i==selected)outline(75,y,810,49);
        }
        if(!count)text(75,180,1,WHITE,"No installed titles found.");
    }
    text(70,510,.8,LIGHT,"X  Select     O  Back");
}

/* Optional user-provided raw PCM: 48000 Hz stereo signed 16-bit LE.
   File I/O and audio output run off the rendering thread. */
static int audio_main(SceSize args,void *arg){
    (void)args;(void)arg;
    int port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,1024,48000,SCE_AUDIO_OUT_MODE_STEREO);
    audio_log("BGM port",port);
    if(port<0){
        port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,1024,48000,SCE_AUDIO_OUT_MODE_STEREO);
        audio_log("MAIN fallback port",port);
    }
    if(port<0){atomic_store(&audio_error,port);atomic_store(&audio_state,4);return 0;}
    int vol[2]={32768,32768};
    int rc=sceAudioOutSetVolume(port,SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH,vol);
    audio_log("Set volume",rc);
    FILE *fp=NULL;int last=-1;
    short pcm[2048] __attribute__((aligned(64)));
    float phase=0;int tail=0,hz=700,failed=0;
    while(!atomic_load(&audio_stop)){
        int mode=atomic_load(&audio_mode);
        if(mode!=last){
            if(fp)fclose(fp);
            fp=NULL;last=mode;tail=0;
            if(mode){
                const char *path=mode==1?DATA "/audio/login.pcm":DATA "/audio/main.pcm";
                fp=fopen(path,"rb");
                if(!fp)fp=fopen(mode==1?"app0:/audio/login.pcm":"app0:/audio/main.pcm","rb");
                if(fp){
                    audio_log(mode==1?"Login PCM opened":"Main PCM opened",0);
                    atomic_store(&audio_state,1);
                }else{
                    audio_log(mode==1?"Login PCM missing":"Main PCM missing",errno);
                    atomic_store(&audio_state,2);
                }
            }else atomic_store(&audio_state,3);
        }
        memset(pcm,0,sizeof pcm);
        if(fp){
            size_t n=fread(pcm,1,sizeof pcm,fp);
            if(n<sizeof pcm){
                if(ferror(fp)){audio_log("PCM read error",errno);fclose(fp);fp=NULL;atomic_store(&audio_state,2);}
                else {rewind(fp);fread((char*)pcm+n,1,sizeof pcm-n,fp);}
            }
        }
        int ev=atomic_exchange(&sound_event,0);
        if(ev&&mode){tail=4800;phase=0;hz=ev==1?780:ev==2?1040:440;}
        for(int i=0;i<1024;i++){
            int beep=0;
            if(tail>0&&mode){beep=(int)(sinf(phase)*3200.f*tail/4800.f);phase+=6.2831853f*hz/48000.f;tail--;}
            for(int ch=0;ch<2;ch++)pcm[2*i+ch]=(short)(mode?(pcm[2*i+ch]/2+beep):0);
        }
        rc=sceAudioOutOutput(port,pcm);
        if(rc<0){
            if(!failed)audio_log("Output error",rc);
            failed=1;
            atomic_store(&audio_error,rc);atomic_store(&audio_state,4);
            sceKernelDelayThread(20000);
        }else if(failed){
            failed=0;audio_log("Output recovered",rc);
            atomic_store(&audio_state,mode?(fp?1:2):3);
        }
    }
    if(fp)fclose(fp);
    sceAudioOutReleasePort(port);
    return 0;
}
static void audio_status_draw(void){
    int state=atomic_load(&audio_state);
    char line[110];
    if(state==4)snprintf(line,sizeof line,"Audio error: %08X - see audio.log",(unsigned)atomic_load(&audio_error));
    else if(state==2)snprintf(line,sizeof line,"Music files missing - copy VitaOrbis/audio to ux0:/data/");
    else if(state==3)snprintf(line,sizeof line,"Audio muted - SELECT to enable");
    else if(state==1)snprintf(line,sizeof line,"Audio: %s",zone==LOGIN?"Login music":"Main music");
    else snprintf(line,sizeof line,"Audio: initializing");
    if(state!=1||zone==LOGIN)text(70,448,.70,LIGHT,line);
}
static void update_audio(void){atomic_store(&audio_mode,muted?0:zone==LOGIN?1:2);}
static void move_zone(int z){zone=z;update_audio();}
static void launch(void){
    if(selected>=count){move_zone(LIBRARY);return;}
    char uri[80];snprintf(uri,sizeof uri,"psgm:play?titleid=%s",apps[selected].id);
    atomic_store(&audio_mode,0);
    int rc=sceAppMgrLaunchAppByUri(0xFFFFF,uri);
    if(rc<0){snprintf(status,sizeof status,"Launch failed: %08X",(unsigned)rc);update_audio();}
    else {snprintf(status,sizeof status,"Launch requested: %s",apps[selected].id);running=0;}
}
static int clamp(int x,int n){return x<0?0:x>n?n:x;}
static void input(unsigned p){
    if(!p)return;
    atomic_store(&sound_event,(p&SCE_CTRL_CROSS)?2:(p&SCE_CTRL_CIRCLE)?3:1);
    if(p&SCE_CTRL_SELECT){muted=!muted;update_audio();snprintf(status,sizeof status,"Audio %s",muted?"off":"on");return;}
    if(zone==LOGIN){
        if(p&SCE_CTRL_LEFT)profile=clamp(profile-1,2);
        if(p&SCE_CTRL_RIGHT)profile=clamp(profile+1,2);
        if(p&SCE_CTRL_CROSS)move_zone(HOME);
        if(p&SCE_CTRL_CIRCLE)running=0;
        return;
    }
    if(p&SCE_CTRL_START){move_zone(LIBRARY);return;}
    if(p&SCE_CTRL_CIRCLE){move_zone(zone==HOME?LOGIN:HOME);return;}
    if(zone==SETTINGS){
        if(p&SCE_CTRL_UP)setting=clamp(setting-1,2);
        if(p&SCE_CTRL_DOWN)setting=clamp(setting+1,2);
        if(p&SCE_CTRL_CROSS){if(setting==0){muted=!muted;update_audio();}else if(setting==1){clear_icons();scan();}else move_zone(HOME);}
    }else if(zone==LIBRARY){
        if(p&SCE_CTRL_UP)selected=clamp(selected-1,count?count-1:0);
        if(p&SCE_CTRL_DOWN)selected=clamp(selected+1,count?count-1:0);
        if((p&SCE_CTRL_CROSS)&&count)launch();
    }else if(zone==FUNCTIONS){
        if(p&SCE_CTRL_LEFT)function=clamp(function-1,4);
        if(p&SCE_CTRL_RIGHT)function=clamp(function+1,4);
        if(p&SCE_CTRL_DOWN)move_zone(HOME);
        if(p&SCE_CTRL_CROSS){
            if(function==0)snprintf(status,sizeof status,"No local notices");
            if(function==1)move_zone(LOGIN);
            if(function==2)move_zone(LIBRARY);
            if(function==3)move_zone(SETTINGS);
            if(function==4)running=0;
        }
    }else{
        if(p&SCE_CTRL_LEFT)selected=clamp(selected-1,count);
        if(p&SCE_CTRL_RIGHT)selected=clamp(selected+1,count);
        if(p&SCE_CTRL_UP)move_zone(zone==DETAILS?HOME:FUNCTIONS);
        if(p&SCE_CTRL_DOWN)move_zone(DETAILS);
        if(p&SCE_CTRL_CROSS)launch();
    }
}
int main(void){
    if(vita2d_init()<0)return 1;
    vita2d_set_clear_color(C(4,25,90,255));
    font=vita2d_load_default_pgf();if(!font){vita2d_fini();return 1;}
    for(int i=0;i<CACHE;i++)icons[i].index=-1;
    scan();sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    sceIoMkdir(DATA,0777);sceIoMkdir(DATA "/audio",0777);
    FILE *log=fopen(DATA "/audio.log","w");if(log){fputs("VitaOrbis audio diagnostics 00.02\n",log);fclose(log);}
    audio_thread=sceKernelCreateThread("orbisAudio",audio_main,0x10000100,64*1024,0,0,NULL);
    if(audio_thread>=0){int err=sceKernelStartThread(audio_thread,0,NULL);if(err<0){audio_log("Start audio thread",err);atomic_store(&audio_error,err);atomic_store(&audio_state,4);sceKernelDeleteThread(audio_thread);audio_thread=-1;}}
    else {audio_log("Create audio thread",audio_thread);atomic_store(&audio_error,audio_thread);atomic_store(&audio_state,4);}
    update_audio();
    unsigned last=0;float frame=0;int repeat=0;
    while(running){
        SceCtrlData pad;memset(&pad,0,sizeof pad);sceCtrlPeekBufferPositive(0,&pad,1);
        unsigned buttons=pad.buttons;
        if(pad.lx<55)buttons|=SCE_CTRL_LEFT;if(pad.lx>200)buttons|=SCE_CTRL_RIGHT;
        if(pad.ly<55)buttons|=SCE_CTRL_UP;if(pad.ly>200)buttons|=SCE_CTRL_DOWN;
        unsigned press=buttons&~last;
        if(buttons==last && buttons){repeat++;if(repeat>=20&&(repeat-20)%6==0)press|=buttons&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_UP|SCE_CTRL_DOWN);}
        else repeat=0;
        last=buttons;input(press);if(!running)break;
        vita2d_start_drawing();vita2d_clear_screen();backdrop(frame/60.f);
        if(zone==LOGIN)login_draw();else if(zone==LIBRARY||zone==SETTINGS)list_draw();else home_draw();
        audio_status_draw();
        if(status[0]&&zone!=LOGIN)text(70,478,.72,LIGHT,status);
        vita2d_end_drawing();vita2d_swap_buffers();frame++;
    }
    atomic_store(&audio_stop,1);
    if(audio_thread>=0){sceKernelWaitThreadEnd(audio_thread,NULL,NULL);sceKernelDeleteThread(audio_thread);}
    clear_icons();vita2d_free_pgf(font);vita2d_fini();return 0;
}
