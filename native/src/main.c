#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/appmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/touch.h>
#include <vita2d.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <errno.h>
#include <stdarg.h>

#define ID "ORBS00001"
#define DATA "ux0:/data/VitaOrbis"
#define MAX_APPS 512
#define C(r,g,b,a) RGBA8(r,g,b,a)
#define WHITE C(242,249,255,255)
#define LIGHT C(188,220,247,255)

typedef struct { char id[10], name[128], category[12]; int kind, favorite; unsigned recent; } App;
enum { ALL, GAMES, APPLICATIONS, HOMEBREW, RECENT, FAVORITES, CAT_COUNT };
static const char *cats[]={"All","Games","Applications","Homebrew","Recent","Favorites"};
static int cat=ALL, lib_pos, lib_count, lib_items[MAX_APPS], cat_focus=1;
static unsigned recent_counter;
static void log_event(const char *fmt,...){
    FILE *f=fopen(DATA "/session.log","a");if(!f)return;
    fprintf(f,"[%lu] ",(unsigned long)time(NULL));
    va_list ap;va_start(ap,fmt);vfprintf(f,fmt,ap);va_end(ap);
    fputc('\n',f);fclose(f);
}
static App apps[MAX_APPS];
static int count, selected, function, profile, running=1;
enum { LOGIN, HOME, FUNCTIONS, DETAILS, LIBRARY, SETTINGS };
static int zone=LOGIN, setting=0, lib_top;
static vita2d_pgf *font;
static char status[160];
static float content_y=190, function_y=115, scroll;
static uint16_t u16(const unsigned char *p) { return p[0]|((uint16_t)p[1]<<8); }
static uint32_t u32(const unsigned char *p) { return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }

static int valid_id(const char *s) {
    if(strlen(s)!=9) return 0;
    for(int i=0;i<9;i++) if(!((s[i]>='A'&&s[i]<='Z')||(s[i]>='0'&&s[i]<='9'))) return 0;
    return strcmp(s,ID)!=0;
}
static int read_sfo(const char *path,const char *field,char *out,size_t cap) {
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
        if(strcmp(key,field)) continue;
        size_t k=0; while(k<len && k+1<cap && b[values+vo+k]) {
            unsigned char ch=b[values+vo+k]; out[k]=(ch<32)?' ':ch; k++;
        }
        out[k]=0; return k>0;
    }
    return 0;
}
static int cmp_app(const void *a,const void *b){return strcmp(((const App*)a)->name,((const App*)b)->name);}
static void save_history(void){
    FILE *f=fopen(DATA "/library.tmp","w");if(!f){log_event("history write failed errno=%d",errno);return;}
    for(int i=0;i<count;i++)if(apps[i].favorite||apps[i].recent)fprintf(f,"%s %d %u\n",apps[i].id,apps[i].favorite,apps[i].recent);
    if(fclose(f)==0){
        if(sceIoRename(DATA "/library.tmp",DATA "/library.txt")<0){
            sceIoRemove(DATA "/library.txt");sceIoRename(DATA "/library.tmp",DATA "/library.txt");
        }
    }
}
static void load_history(void){
    FILE *f=fopen(DATA "/library.txt","r");if(!f)return;
    char id[10];int fav;unsigned rec;
    while(fscanf(f,"%9s %d %u",id,&fav,&rec)==3)
        for(int i=0;i<count;i++)if(!strcmp(id,apps[i].id)){apps[i].favorite=!!fav;apps[i].recent=rec;if(rec>recent_counter)recent_counter=rec;break;}
    fclose(f);
}
static int classify(const App *a){
    if(!strncmp(a->id,"NPXS",4))return APPLICATIONS;
    if(!strncmp(a->id,"PCS",3)||!strncmp(a->id,"VC",2))return GAMES;
    if(!strcmp(a->category,"gdc"))return GAMES;
    if(!strcmp(a->category,"gda"))return HOMEBREW;
    return APPLICATIONS;
}
static void scan_root(const char *root){
    SceUID d=sceIoDopen(root);
    if(d<0){log_event("scan %s rc=%08X",root,(unsigned)d);return;}
    SceIoDirent ent;
    while(count<MAX_APPS){
        memset(&ent,0,sizeof ent);
        if(sceIoDread(d,&ent)<=0)break;
        if(!valid_id(ent.d_name))continue;
        int duplicate=0;for(int i=0;i<count;i++)if(!strcmp(apps[i].id,ent.d_name)){duplicate=1;break;}
        if(duplicate)continue;
        char path[160];snprintf(path,sizeof path,"%s/%.9s/param.sfo",root,ent.d_name);
        App a={0};
        if(!read_sfo(path,"TITLE",a.name,sizeof a.name)){
            snprintf(path,sizeof path,"%s/%.9s/sce_sys/param.sfo",root,ent.d_name);
            if(!read_sfo(path,"TITLE",a.name,sizeof a.name))continue;
        }
        memcpy(a.id,ent.d_name,9);a.id[9]=0;
        read_sfo(path,"CATEGORY",a.category,sizeof a.category);
        a.kind=classify(&a);apps[count++]=a;
        log_event("title id=%s category=%s class=%s",a.id,a.category,cats[a.kind]);
    }
    sceIoDclose(d);
}
static void scan(void){
    count=0; selected=0;lib_top=0;scroll=0;recent_counter=0;
    scan_root("ux0:/app");scan_root("ur0:/appmeta");
    qsort(apps,count,sizeof apps[0],cmp_app);load_history();
    snprintf(status,sizeof status,"%d installed titles",count);
    log_event("scan complete count=%d",count);
}
static int matches(int i){
    return cat==ALL||(cat==RECENT&&apps[i].recent)||(cat==FAVORITES&&apps[i].favorite)||apps[i].kind==cat;
}
static void rebuild_library(void){
    lib_count=0;
    for(int i=0;i<count;i++)if(matches(i))lib_items[lib_count++]=i;
    if(cat==RECENT)for(int i=1;i<lib_count;i++){
        int x=lib_items[i],j=i;while(j>0&&apps[lib_items[j-1]].recent<apps[x].recent){lib_items[j]=lib_items[j-1];j--;}lib_items[j]=x;
    }
    lib_pos=0;lib_top=0;
    log_event("library category=%s count=%d",cats[cat],lib_count);
}

#define CACHE 12
typedef struct { int index, stamp; vita2d_texture *tex; } Cache;
static Cache icons[CACHE];
static int stamp;
static vita2d_texture *bg_current,*bg_previous;
static int bg_index=-2,bg_wanted=-2,bg_delay;
static float bg_fade=1;
static int safe_name(const char *s){
    size_t n=strlen(s);if(!n||n>95||strstr(s,".."))return 0;
    for(size_t i=0;i<n;i++){unsigned char c=s[i];if(!(isalnum(c)||c=='_'||c=='-'||c=='.'||c==' '))return 0;}
    return 1;
}
static int xml_name(const char *dir,int background,char *out,size_t cap){
    char path[256];snprintf(path,sizeof path,"%s/template.xml",dir);
    FILE *f=fopen(path,"rb");if(!f)return 0;
    char xml[16384];size_t n=fread(xml,1,sizeof xml-1,f);fclose(f);xml[n]=0;
    const char *group=background?"<livearea-background":"<gate";
    const char *close=background?"</livearea-background>":"</gate>";
    const char *tag=background?"<image":"<startup-image";
    const char *endtag=background?"</image>":"</startup-image>";
    char *p=strstr(xml,group);if(!p)return 0;char *end=strstr(p,close);if(!end)return 0;
    p=strstr(p,tag);if(!p||p>=end)return 0;p=strchr(p,'>');if(!p||p>=end)return 0;p++;
    char *q=strstr(p,endtag);if(!q||q>end)return 0;
    while(p<q&&isspace((unsigned char)*p))p++;
    while(q>p&&isspace((unsigned char)q[-1]))q--;
    size_t len=(size_t)(q-p);if(!len||len>=cap)return 0;memcpy(out,p,len);out[len]=0;return safe_name(out);
}
static vita2d_texture *load_art(const char *path){
    SceIoStat st;if(sceIoGetstat(path,&st)<0||st.st_size<=0||st.st_size>8*1024*1024)return NULL;
    const char *ext=strrchr(path,'.');if(!ext)return NULL;
    vita2d_texture *t=NULL;
    if(!strcasecmp(ext,".png")){
        unsigned char h[24];FILE *f=fopen(path,"rb");if(!f)return NULL;size_t n=fread(h,1,sizeof h,f);fclose(f);
        if(n!=24||memcmp(h,"\x89PNG\r\n\x1a\n",8))return NULL;
        unsigned w=((unsigned)h[16]<<24)|((unsigned)h[17]<<16)|((unsigned)h[18]<<8)|h[19];
        unsigned y=((unsigned)h[20]<<24)|((unsigned)h[21]<<16)|((unsigned)h[22]<<8)|h[23];
        if(!w||!y||w>2048||y>2048||(uint64_t)w*y>2097152)return NULL;
        t=vita2d_load_PNG_file(path);
    }else if(!strcasecmp(ext,".jpg")||!strcasecmp(ext,".jpeg"))t=vita2d_load_JPEG_file(path);
    if(t){unsigned w=vita2d_texture_get_width(t),h=vita2d_texture_get_height(t);if(!w||!h||w>2048||h>2048||(uint64_t)w*h>2097152){vita2d_free_texture(t);return NULL;}}
    return t;
}
static vita2d_texture *art_for(int ix,int background){
    if(ix<0||ix>=count)return NULL;
    const char *formats[]={"ur0:/appmeta/%s/livearea/contents","ux0:/app/%s/sce_sys/livearea/contents","vs0:/app/%s/sce_sys/livearea/contents","gro0:/app/%s/sce_sys/livearea/contents"};
    const char *bg[]={"bg0.png","bg.png","background.png"};
    const char *gate[]={"startup.png","default_gate.png","gate.png"};
    char dir[160],name[100],path[272];vita2d_texture *t=NULL;
    snprintf(path,sizeof path,DATA "/%s/%.9s.png",background?"backgrounds":"covers",apps[ix].id);
    if((t=load_art(path)))goto found;
    snprintf(path,sizeof path,DATA "/%s/%.9s.jpg",background?"backgrounds":"covers",apps[ix].id);
    if((t=load_art(path)))goto found;
    for(int k=0;k<4;k++){
        snprintf(dir,sizeof dir,formats[k],apps[ix].id);
        if(xml_name(dir,background,name,sizeof name)){
            snprintf(path,sizeof path,"%s/%s",dir,name);if((t=load_art(path)))goto found;
        }
        for(int j=0;j<3;j++){
            snprintf(path,sizeof path,"%s/%s",dir,background?bg[j]:gate[j]);if((t=load_art(path)))goto found;
        }
    }
    if(!background){
        const char *fallback[]={"ur0:/appmeta/%s/icon0.png","ux0:/app/%s/sce_sys/icon0.png","vs0:/app/%s/sce_sys/icon0.png","gro0:/app/%s/sce_sys/icon0.png"};
        for(int k=0;k<4;k++){snprintf(path,sizeof path,fallback[k],apps[ix].id);if((t=load_art(path)))goto found;}
    }
    log_event("art missing id=%s role=%s",apps[ix].id,background?"background":"cover");return NULL;
found:
    log_event("art id=%s role=%s size=%ux%u path=%s",apps[ix].id,background?"background":"cover",vita2d_texture_get_width(t),vita2d_texture_get_height(t),path);
    return t;
}
static void clear_icons(void){
    vita2d_wait_rendering_done();
    for(int i=0;i<CACHE;i++){if(icons[i].tex)vita2d_free_texture(icons[i].tex);icons[i]=(Cache){.index=-1};}
    if(bg_current)vita2d_free_texture(bg_current);
    if(bg_previous)vita2d_free_texture(bg_previous);
    bg_current=bg_previous=NULL;bg_index=bg_wanted=-2;bg_fade=1;
}
static vita2d_texture *icon_for(int ix){
    for(int i=0;i<CACHE;i++)if(icons[i].index==ix){icons[i].stamp=++stamp;return icons[i].tex;}
    return NULL;
}
static void preload_icon(int ix){
    if(ix<0||ix>=count)return;
    for(int i=0;i<CACHE;i++)if(icons[i].index==ix){icons[i].stamp=++stamp;return;}
    int slot=0;for(int i=1;i<CACHE;i++)if(icons[i].index<0||icons[i].stamp<icons[slot].stamp)slot=i;
    if(icons[slot].tex){vita2d_wait_rendering_done();vita2d_free_texture(icons[slot].tex);}
    icons[slot]=(Cache){ix,++stamp,art_for(ix,0)};
}
static void prepare_art(void){
    int wanted=-1;
    if(zone==HOME||zone==DETAILS||zone==FUNCTIONS){
        int center=(int)(scroll/130.f);
        for(int i=center-2;i<=center+7;i++)preload_icon(i);
        if(zone!=FUNCTIONS&&selected<count)wanted=selected;
    }else if(zone==LIBRARY){
        if(lib_pos<lib_top)lib_top=lib_pos;
        if(lib_pos>=lib_top+5)lib_top=lib_pos-4;
        for(int i=lib_top;i<lib_count&&i<lib_top+5;i++)preload_icon(lib_items[i]);
        if(!cat_focus&&lib_count)wanted=lib_items[lib_pos];
    }
    if(wanted!=bg_wanted){bg_wanted=wanted;bg_delay=0;}else if(bg_delay<10)bg_delay++;
    if(bg_wanted!=bg_index&&(bg_delay>=8||wanted<0)){
        vita2d_wait_rendering_done();
        if(bg_previous)vita2d_free_texture(bg_previous);
        bg_previous=bg_current;bg_current=art_for(wanted,1);bg_index=wanted;bg_fade=0;
    }
    if(bg_fade<1)bg_fade=fminf(1,bg_fade+.075f);
    else if(bg_previous){vita2d_wait_rendering_done();vita2d_free_texture(bg_previous);bg_previous=NULL;}
}
static void fit_art(vita2d_texture *t,float x,float y,float w,float h,int cover){
    float tw=vita2d_texture_get_width(t),th=vita2d_texture_get_height(t);
    if(!tw||!th)return;
    float k=cover?fmaxf(w/tw,h/th):fminf(w/tw,h/th);
    if(cover){float sw=w/k,sh=h/k;vita2d_draw_texture_part_scale(t,x,y,(tw-sw)/2,(th-sh)/2,sw,sh,k,k);}
    else vita2d_draw_texture_scale(t,x+(w-tw*k)/2,y+(h-th*k)/2,k,k);
}
static void draw_bg(vita2d_texture *t,float alpha){
    if(!t||alpha<=0)return;
    float w=vita2d_texture_get_width(t),h=vita2d_texture_get_height(t),k=fmaxf(960/w,544/h);
    float sw=960/k,sh=544/k;
    vita2d_draw_texture_tint_part_scale(t,0,0,(w-sw)/2,(h-sh)/2,sw,sh,k,k,C(255,255,255,(int)(255*alpha)));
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
        if(tex)fit_art(tex,x,y,size,size,0);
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
    text(70,513,.78,LIGHT,"X  Enter    O  Back    START  Library    TRIANGLE  Favorite");
}
static void list_draw(void){
    topbar();text(75,104,1.5,WHITE,zone==SETTINGS?"Settings":"Library");
    if(zone==SETTINGS){
        const char *rows[]={"Refresh installed titles","Diagnostics: ux0:/data/VitaOrbis/session.log","Return to home"};
        for(int i=0;i<3;i++){float y=145+i*64;box(75,y,810,55,C(29,94,169,130));text(92,y+34,.95,WHITE,rows[i]);if(i==setting)outline(75,y,810,55);}
    }else{
        for(int i=0;i<CAT_COUNT;i++){
            float y=145+i*51;box(55,y,225,44,C(18,71,139,185));
            text(70,y+28,.9,WHITE,cats[i]);
            if(i==cat){if(cat_focus)outline(55,y,225,44);else box(55,y,4,44,WHITE);}
        }
        char heading[80];snprintf(heading,sizeof heading,"%s  (%d)",cats[cat],lib_count);text(311,130,.9,LIGHT,heading);
        for(int i=lib_top;i<lib_count&&i<lib_top+5;i++){
            int ix=lib_items[i];float y=145+(i-lib_top)*66;
            box(310,y,585,60,C(14,51,103,190));
            vita2d_texture *t=icon_for(ix);if(t)fit_art(t,317,y+4,74,52,0);
            char title[144];snprintf(title,sizeof title,"%s%s",apps[ix].favorite?"* ":"",apps[ix].name);
            text(402,y+27,.8,WHITE,title);text(402,y+47,.65,LIGHT,apps[ix].id);
            if(!cat_focus&&i==lib_pos)outline(310,y,585,60);
        }
        if(!lib_count)text(315,190,1,WHITE,"No titles in this category.");
    }
    text(55,510,.75,LIGHT,"X  Select / Launch    O  Back    LEFT / RIGHT  Categories    TRIANGLE  Favorite");
}
static void move_zone(int z){
    if(zone!=z)log_event("zone %d -> %d",zone,z);
    zone=z;if(z==LIBRARY){cat_focus=1;rebuild_library();}
}
static void launch(void){
    if(selected>=count){move_zone(LIBRARY);return;}
    char uri[80];snprintf(uri,sizeof uri,"psgm:play?titleid=%.9s",apps[selected].id);
    log_event("launch request id=%s",apps[selected].id);
    int rc=sceAppMgrLaunchAppByUri(0xFFFFF,uri);
    log_event("launch result id=%s rc=%08X",apps[selected].id,(unsigned)rc);
    if(rc<0)snprintf(status,sizeof status,"Launch failed: %08X",(unsigned)rc);
    else {apps[selected].recent=++recent_counter;save_history();running=0;}
}
static void favorite(int ix){
    if(ix<0||ix>=count)return;
    apps[ix].favorite=!apps[ix].favorite;save_history();
    log_event("favorite id=%s value=%d",apps[ix].id,apps[ix].favorite);
    snprintf(status,sizeof status,"%s %s",apps[ix].favorite?"Favorite added:":"Favorite removed:",apps[ix].id);
}
static int clamp(int x,int n){return x<0?0:x>n?n:x;}
static void input(unsigned p){
    if(!p)return;
    if(zone==LOGIN){
        if(p&SCE_CTRL_LEFT)profile=clamp(profile-1,2);
        if(p&SCE_CTRL_RIGHT)profile=clamp(profile+1,2);
        if(p&SCE_CTRL_CROSS)move_zone(HOME);
        if(p&SCE_CTRL_CIRCLE)running=0;
        return;
    }
    if(p&SCE_CTRL_START){move_zone(LIBRARY);return;}
    if(p&SCE_CTRL_CIRCLE){if(zone==LIBRARY&&!cat_focus){cat_focus=1;return;}move_zone(zone==HOME?LOGIN:HOME);return;}
    if(zone==SETTINGS){
        if(p&SCE_CTRL_UP)setting=clamp(setting-1,2);
        if(p&SCE_CTRL_DOWN)setting=clamp(setting+1,2);
        if(p&SCE_CTRL_CROSS){
            if(setting==0){clear_icons();scan();}
            else if(setting==1)snprintf(status,sizeof status,"Send session.log and previous.log for diagnostics");
            else move_zone(HOME);
        }
    }else if(zone==LIBRARY){
        if(p&SCE_CTRL_LEFT)cat_focus=1;
        if(p&SCE_CTRL_RIGHT&&lib_count)cat_focus=0;
        if(cat_focus){
            int old=cat;
            if(p&SCE_CTRL_UP)cat=clamp(cat-1,CAT_COUNT-1);
            if(p&SCE_CTRL_DOWN)cat=clamp(cat+1,CAT_COUNT-1);
            if(cat!=old)rebuild_library();
            if((p&SCE_CTRL_CROSS)&&lib_count)cat_focus=0;
        }else if(lib_count){
            if(p&SCE_CTRL_UP)lib_pos=clamp(lib_pos-1,lib_count-1);
            if(p&SCE_CTRL_DOWN)lib_pos=clamp(lib_pos+1,lib_count-1);
            if(p&SCE_CTRL_TRIANGLE){favorite(lib_items[lib_pos]);if(cat==FAVORITES)rebuild_library();}
            if((p&SCE_CTRL_CROSS)&&lib_count){selected=lib_items[lib_pos];launch();}
        }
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
        int old=selected;
        if(p&SCE_CTRL_LEFT)selected=clamp(selected-1,count);
        if(p&SCE_CTRL_RIGHT)selected=clamp(selected+1,count);
        if(old!=selected)log_event("selection id=%s",selected<count?apps[selected].id:"library");
        if(p&SCE_CTRL_TRIANGLE)favorite(selected);
        if(p&SCE_CTRL_UP)move_zone(zone==DETAILS?HOME:FUNCTIONS);
        if(p&SCE_CTRL_DOWN)move_zone(DETAILS);
        if(p&SCE_CTRL_CROSS)launch();
    }
}
int main(void){
    sceIoMkdir(DATA,0777);sceIoMkdir(DATA "/covers",0777);sceIoMkdir(DATA "/backgrounds",0777);
    sceIoRemove(DATA "/previous.log");sceIoRename(DATA "/session.log",DATA "/previous.log");
    log_event("VitaOrbis 00.03 boot; audio disabled");
    int rc=vita2d_init();if(rc<0){log_event("vita2d init rc=%08X",(unsigned)rc);return 1;}
    vita2d_set_clear_color(C(4,25,90,255));
    font=vita2d_load_default_pgf();if(!font){log_event("font load failed");vita2d_fini();return 1;}
    for(int i=0;i<CACHE;i++)icons[i].index=-1;
    scan();sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    unsigned last=0;float frame=0;int repeat=0;
    while(running){
        SceCtrlData pad;memset(&pad,0,sizeof pad);sceCtrlPeekBufferPositive(0,&pad,1);
        unsigned buttons=pad.buttons;
        if(pad.lx<55)buttons|=SCE_CTRL_LEFT;
        if(pad.lx>200)buttons|=SCE_CTRL_RIGHT;
        if(pad.ly<55)buttons|=SCE_CTRL_UP;
        if(pad.ly>200)buttons|=SCE_CTRL_DOWN;
        unsigned press=buttons&~last;
        if(buttons==last && buttons){repeat++;if(repeat>=20&&(repeat-20)%6==0)press|=buttons&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_UP|SCE_CTRL_DOWN);}
        else repeat=0;
        last=buttons;input(press);if(!running)break;
        prepare_art();
        vita2d_start_drawing();vita2d_clear_screen();backdrop(frame/60.f);
        draw_bg(bg_previous,1-bg_fade);draw_bg(bg_current,bg_fade);
        if(bg_current||bg_previous)box(0,0,960,544,C(3,15,48,105));
        if(zone==LOGIN)login_draw();else if(zone==LIBRARY||zone==SETTINGS)list_draw();else home_draw();
        if(status[0]&&zone!=LOGIN)text(70,478,.72,LIGHT,status);
        vita2d_end_drawing();vita2d_swap_buffers();frame++;
    }
    log_event("normal exit");
    clear_icons();vita2d_free_pgf(font);vita2d_fini();return 0;
}
