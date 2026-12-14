#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/appmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/cpu.h>
#include <psp2/shellutil.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/rtc.h>
#include <psp2/touch.h>
#include <psp2/ime_dialog.h>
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
#include <stdatomic.h>
#include <zlib.h>
#include <psp2/audioout.h>
#include <psp2/avplayer.h>
#include <psp2/camera.h>
#include <psp2/kernel/sysmem.h>
#include <malloc.h>
#include <vorbis/vorbisfile.h>
#include <png.h>
#include <jpeglib.h>
#include <setjmp.h>
#include <psp2/sysmodule.h>
#include <psp2/net/net.h>
#include <psp2/net/http.h>
#include <psp2/libssl.h>
#include <psp2/np/mgr.h>
#include <psp2/registrymgr.h>
typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
typedef struct {void *(*xMalloc)(int);void *(*xRealloc)(void*,int);void (*xFree)(void*);} OrbisSqliteMalloc;
extern int sceSqliteConfigMallocMethods(OrbisSqliteMalloc *);
extern int sqlite3_open_v2(const char *,sqlite3 **,int,const char *);
extern int sqlite3_prepare_v2(sqlite3 *,const char *,int,sqlite3_stmt **,const char **);
extern int sqlite3_step(sqlite3_stmt *);
extern const unsigned char *sqlite3_column_text(sqlite3_stmt *,int);
extern int sqlite3_finalize(sqlite3_stmt *);
extern int sqlite3_close(sqlite3 *);
extern const char *sqlite3_errmsg(sqlite3 *);
#define SQLITE_OK 0
#define SQLITE_ROW 100
#define SQLITE_OPEN_READONLY 1

#define ID "ORBS00001"
#define DATA "ux0:/data/VitaOrbis"
#define MAX_APPS 512
#define C(r,g,b,a) RGBA8(r,g,b,a)
#define WHITE C(242,249,255,255)
#define LIGHT C(188,220,247,255)
#include "graphics_options.h"
#include "i18n.h"

typedef struct { char id[10], name[128], category[12], content_id[64]; int kind, favorite, homebrew, override, tv_video; unsigned recent; uint64_t launched,installed,local_launch; } App;
enum { ALL, GAMES, APPLICATIONS, HOMEBREW, RECENT, FAVORITES, FOLDERS, CAT_COUNT };
static const char *cats[]={"All","Games","Applications","Homebrew","Recent","Favorites","Folders"};
static int cat=ALL, lib_pos, lib_count, lib_items[MAX_APPS], cat_focus=1;
static int lib_sort,sort_open,sort_choice;
static const char *sort_names[]={"Name: A-Z","Name: Z-A","Recently used","Install date"};
static unsigned recent_counter;
static FILE *log_file;
static uint64_t last_flush;
static float dt=1.f/60.f;
static uint64_t ticks(void){return sceKernelGetProcessTimeWide();}
static void log_event(const char *fmt,...){
    if(!log_file)return;
    fprintf(log_file,"[%lu] ",(unsigned long)time(NULL));
    va_list ap;va_start(ap,fmt);vfprintf(log_file,fmt,ap);va_end(ap);
    fputc('\n',log_file);
}
static void flush_log(void){if(log_file)fflush(log_file);}
static App apps[MAX_APPS];
static int count, selected, function=1, profile=1, running=1;
static int home_items[MAX_APPS+8],home_count,home_pos,home_limit=1,option_library,option_app=-1,info_parent=1,info_scroll;
static void classify_catalog(void);
static void gallery_enter(void);
static void move_zone(int z);
enum { LOGIN, HOME, FUNCTIONS, DETAILS, LIBRARY, SETTINGS, WELCOME, POWER_MENU, SAFETY_MENU, SETTINGS_SUB, SOCIAL_PAGE, INFO_PAGE, GALLERY, PHOTO_VIEW, VIDEO_VIEW, SYSTEM_PAGE };
enum {SYS_LIBRARY, SYS_GALLERY, SYS_STORE, SYS_NEWS, SYS_BROWSER, SYS_MEDIA, SYS_PLAYROOM,SYS_TV,SYS_NOW,SYS_CREATE_FOLDER};
static int system_page,system_pos,media_mode,store_filter,store_focus,store_count,store_items[MAX_APPS+4096];
static void store_art_wanted(unsigned char *keep,int *queue,int *n,int *wanted);
static int news_scroll;
static int ref_page,ref_cursor,ref_notice,ref_social_tab,ref_social_rail=1;
static float ref_page_mix;
static void ref_draw(void);
static void ref_unavailable(void){ref_notice=1;}
static void ref_input(unsigned p);
static void ref_open(int page);
static int ref_social_input(unsigned p);
static int ref_social_draw(void);
static int ref_touch(float x,float y);
static void ref_social_reset(void){ref_social_tab=0;ref_social_rail=1;}
#define FOLDER_MAX 32
#define FOLDER_BASE 10
static struct {char name[64];int n;char ids[MAX_APPS][10];} folders[FOLDER_MAX];
static int folder_n,folder_mode,folder_current,folder_cursor,folder_origin,folder_seed=-1,folder_ime,folder_draft[MAX_APPS];
static char folder_name[64];
static float folder_expand,folder_slide,folder_child_scale[MAX_APPS];
/* Virtual streaming collection: never written to folders.bin. */
#define TV_COLLECTION (-2)
static int tv_items[MAX_APPS],tv_count;
static int home_collection(int ix);
static void tv_rebuild(void);
static int collection_member(int f,int ix);
static int folder_inline(void){return folder_mode==3&&folder_origin==HOME;}
static void folder_home_draw(void);
static float folder_child_y(void);
static void folder_home_tick(void);
static int folder_nth(int f,int k);
static int folder_of(int ix);
static void folder_reindex(void);
static int folder_index(int ix){int f=ix-count-FOLDER_BASE;return f>=0&&f<folder_n?f:-1;}
static int find_app(const char *id);
static void folder_begin(int seed);
static void folder_open(int f);
static void folder_options(int f);
static void folder_draw(void);
static void folder_input(unsigned p);
static void folder_art_wanted(unsigned char *keep,int *queue,int *n);
static int folder_members(int f);
static int folder_cat_slot(int slot){return slot==3?FOLDERS:slot;}
static int folder_cat_row(void){return cat==FOLDERS?3:cat;}
static void offline_poll(void);
static int egg_kind,egg_stage;
static int egg_try(int kind,int force);
static void egg_tick(void);
static void egg_draw(void);
static void egg_finish(void);
static void offline_shutdown(void);
static int zone=WELCOME, setting=0, lib_top,power_pos,library_parent=HOME;
static int settings_group,settings_item,social_page,social_item;
static float settings_focus,sub_focus,settings_age=1.f,footer_age=99.f,footer_mix;
/* Stable-title footer, independent from transient L/R hints. */
static float app_footer_age,app_footer_mix;
static int app_footer_selected=-1,app_footer_kind,app_footer_zone=-1;
static int app_footer_target(void);
static vita2d_texture *loading_tex[4];
static vita2d_texture *welcome_logo,*avatar_tex,*boot_logo;
static vita2d_texture *ui_tex[20],*store_tile_tex,*news_tile_tex;
static const char *ui_names[]={"plus","info","friends","messages","trophy","settings","power","online","library","communities","events","party","shoulder_l","shoulder_r","capture_gallery","ps_store","whats_new","browser","media_player","playroom"};
static atomic_int social_stop,social_ready,social_state,social_state_rc,social_count,social_count_rc,social_entries_rc,social_entries;
static SceUID social_thread=-1;
#define FRIEND_LIMIT 128
static char friend_pending[FRIEND_LIMIT][17],friend_names[FRIEND_LIMIT][17];
static int friend_pending_count,friend_display_count,friend_status=-1;
static atomic_int friend_snapshot;
/* Read-only Vita NP exports not declared by public VitaSDK headers. */
extern int sceNpGetServiceState(int *state);
extern int sceNpBasicGetFriendListEntryCount(int *count);
extern int sceNpBasicGetFriendListEntries(unsigned start,SceNpId *ids,unsigned capacity,SceSize *received);
static char player_name[17]="Player";
static atomic_int account_name_ready;
static char account_name_pending[17];
/* Only read the public display name, never the email, account ID or token. */
static int account_name_valid(const char *s,size_t n){
    if(!n||n>16)return 0;
    for(size_t i=0;i<n;i++){unsigned char ch=s[i];if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='_'||ch=='-'))return 0;}
    return 1;
}
static int account_generic(const char *s,size_t n){
    if(n<=4||strncasecmp(s,"user",4))return 0;
    for(size_t i=4;i<n;i++)if(s[i]<'0'||s[i]>'9')return 0;
    return 1;
}
/* id.dat is UTF-8 text; extract only the documented public OID field.
   Never log or retain any other fields in the file. */
static int account_oid(char *name){
    FILE *f=fopen("ux0:/id.dat","rb");if(!f)return 0;
    char line[256];int ok=0;
    for(int i=0;i<32&&fgets(line,sizeof line,f);i++){
        const char *s=line;
        if(i==0&&(unsigned char)s[0]==0xef&&(unsigned char)s[1]==0xbb&&(unsigned char)s[2]==0xbf)s+=3;
        if(strncmp(s,"OID=",4))continue;
        s+=4;size_t n=strcspn(s,"\r\n");
        if(account_name_valid(s,n)){memcpy(name,s,n);name[n]=0;ok=1;}break;
    }
    fclose(f);return ok;
}
static void account_name_local(void){
    char name[128]={0};
    int rc=sceRegMgrGetKeyStr("/CONFIG/SYSTEM","username",name,sizeof name);
    size_t n=strnlen(name,sizeof name);
    if(account_oid(player_name))return;
    if(rc>=0&&account_name_valid(name,n)&&!account_generic(name,n)){memcpy(player_name,name,n);player_name[n]=0;}
}
static void account_name_psn(void){
    if(atomic_load(&account_name_ready))return;
    SceNpId id={0};int rc=sceNpManagerGetNpId(&id);
    const char *s=(const char*)id.onlineId.data;size_t n=strnlen(s,sizeof id.onlineId.data);
    if(rc>=0&&account_name_valid(s,n)&&!account_generic(s,n)){memcpy(account_name_pending,s,n);account_name_pending[n]=0;atomic_store(&account_name_ready,1);}
}

static int avatar_auto=1;
static SceUID avatar_thread=-1;
static atomic_int avatar_result,avatar_cancel;
static unsigned char avatar_rgba[128*128*4];
static char avatar_name[17];
static float welcome_age;
static int shared_intro_brand;
#define INTRO_END 9.6f
static int music_enabled=1, music_volume=100, sfx_enabled=1;
static atomic_int sfx_event,sfx_on,sfx_level,login_sfx_event;
static unsigned applied_ui_press;
static uint64_t login_sfx_due;
#define APP_FOOTER_DELAY 1.1f
static int sfx_volume=80;
#define FX_COUNT 11
#define FX_NEGATIVE_DIALOG 11
static struct {short *pcm;size_t frames;} fx[FX_COUNT+1];
static int fx_loaded;
static atomic_int music_active, music_stop, music_state, music_rc, music_level, music_track;
static SceUID music_thread=-1;
static vita2d_pgf *font;
static char status[160];
static float content_y=104, function_y=170, scroll, function_mix, lib_scroll;
static float ui_alpha=1.f,ui_y=0.f,page_age=1.f,focus_age=1.f;
static int page_from=WELCOME,option_open,option_pos,launch_pending=-1;
static float lib_rail_focus,lib_select_x,lib_select_y,lib_collapse;
static int touch_home_manual;
static float touch_home_index;
static float option_mix,launch_mix,profile_scale[3]={0,1,0},function_scale[11]={0,1};
#define LIB_COLS 3
#define LIB_ROWS 4
#define LIB_STEP 96.f
static float smooth01(float t){t=fminf(1.f,fmaxf(0.f,t));return t*t*(3.f-2.f*t);}
static unsigned opacity(unsigned c){return (c&0x00ffffffu)|((unsigned)(((c>>24)&255u)*fminf(1.f,fmaxf(0.f,ui_alpha)))<<24);}
static int home_zone(int z){return z==HOME||z==DETAILS||z==FUNCTIONS;}
static int dynamic_theme=1, game_art=1;
static float scene_time=0,theme_mix=0,scroll_motion=0;
static float tile_scale[MAX_APPS+9],tile_x[MAX_APPS+9],tile_size[MAX_APPS+9];
static unsigned art_loads,art_hits,art_misses,bg_loads;
static uint64_t art_us,art_max_us;
static char last_status[160];
static int status_frames=0;
static uint16_t u16(const unsigned char *p) { return p[0]|((uint16_t)p[1]<<8); }
static uint32_t u32(const unsigned char *p) { return p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }

static void load_effects(void){
    size_t total=0;
    for(int i=1;i<=FX_COUNT;i++){
        char path[100];snprintf(path,sizeof path,"app0:/audio/sfx/%02d.pcm",i);
        FILE *f=fopen(path,"rb");if(!f)continue;
        if(fseek(f,0,SEEK_END)){fclose(f);continue;}
        long n=ftell(f);rewind(f);
        if(n<=0||n>384000||(n&1)||total+(size_t)n>1800000){fclose(f);continue;}
        short *p=malloc(n);
        if(p&&fread(p,1,n,f)==(size_t)n){fx[i].pcm=p;fx[i].frames=n/2;total+=n;fx_loaded++;}
        else free(p);
        fclose(f);
    }
    log_event("sfx bank loaded=%d bytes=%lu",fx_loaded,(unsigned long)total);
}
static void free_effects(void){for(int i=1;i<=FX_COUNT;i++){free(fx[i].pcm);fx[i].pcm=NULL;fx[i].frames=0;}}
/* One streaming decoder and one output port, owned solely by this worker.
 * 0 = paused, 1 = welcome/login, 2 = home. No whole-track PCM allocation. */
static int music_worker(SceSize args,void *arg){
    (void)args;(void)arg;
    OggVorbis_File vf;
    int opened=0,track=0,port=-1,fade=0,rc=0;
    int effect=0,pos=0,login_pos=-1;
    short pcm[2048] __attribute__((aligned(64)));
    atomic_store(&music_state,1);
    while(!atomic_load(&music_stop)){
        int wanted=atomic_load(&music_active);
        if(!wanted){
            effect=0;login_pos=-1;atomic_store(&sfx_event,0);atomic_store(&login_sfx_event,0);
            if(port>=0){sceAudioOutReleasePort(port);port=-1;}
            sceKernelDelayThread(20000);continue;
        }
        if(wanted!=track){
            if(opened){ov_clear(&vf);opened=0;}
            track=wanted;fade=0;
            atomic_store(&music_track,track);
            const char *asset=track==3?"app0:/extras/error.ogg":track==4?"app0:/extras/startup.ogg":track==1?"app0:/audio/login.ogg":"app0:/audio/main.ogg";
            const char *local=track>=3?asset:track==1?DATA "/audio/login.ogg":DATA "/audio/main.ogg";
            FILE *f=fopen(asset,"rb");if(!f)f=fopen(local,"rb");
            if(!f){atomic_store(&music_rc,errno);atomic_store(&music_state,2);}
            else{
                rc=ov_open(f,&vf,NULL,0);
                if(rc<0){fclose(f);atomic_store(&music_rc,rc);atomic_store(&music_state,3);}
                else{
                    vorbis_info *vi=ov_info(&vf,-1);
                    if(!vi||vi->rate!=48000||vi->channels!=2||ov_streams(&vf)!=1){
                        ov_clear(&vf);atomic_store(&music_rc,-1);atomic_store(&music_state,3);
                    }else{opened=1;atomic_store(&music_rc,0);atomic_store(&music_state,1);}
                }
            }
        }
        if(port<0){
            port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,1024,48000,SCE_AUDIO_OUT_MODE_STEREO);
            if(port<0)port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,1024,48000,SCE_AUDIO_OUT_MODE_STEREO);
            if(port<0){atomic_store(&music_rc,port);atomic_store(&music_state,4);break;}
            int vol[2]={32768,32768};
            rc=sceAudioOutSetVolume(port,SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH,vol);
            if(rc<0){atomic_store(&music_rc,rc);atomic_store(&music_state,4);break;}
            fade=0;
        }
        int level=track>=3?(atomic_load(&sfx_on)?(atomic_load(&sfx_level)*35/100):0):atomic_load(&music_level);
        int got=0,attempts=0,section=0;
        memset(pcm,0,sizeof pcm);
        while(opened&&level>0&&got<(int)sizeof pcm&&attempts++<16&&!atomic_load(&music_stop)){
            long n=ov_read(&vf,(char*)pcm+got,sizeof pcm-got,0,2,1,&section);
            if(n>0){got+=(int)n;continue;}
            if(n==0){if(track>=3){ov_clear(&vf);opened=0;break;}rc=ov_pcm_seek(&vf,0);if(rc==0)continue;}
            else if(n==OV_HOLE)continue;
            else rc=(int)n;
            atomic_store(&music_rc,rc);atomic_store(&music_state,3);goto done;
        }
        if(track<3&&opened&&level>0&&!got){atomic_store(&music_rc,-2);atomic_store(&music_state,3);break;}
        if(atomic_load(&music_active)!=track||atomic_load(&music_stop))continue;
        /* Short original UI cues, mixed into the same port; no additional
         * decoder, asset or audio channel. Independent music and SFX toggles. */
        int event=atomic_exchange(&sfx_event,0);
        if(event){effect=event;pos=0;}
        if(atomic_exchange(&login_sfx_event,0))login_pos=0;
        if(track!=2||!atomic_load(&sfx_on))login_pos=-1;
        if(!atomic_load(&sfx_on))effect=0;
        for(int i=0;i<1024;i++){
            float gain=level*.01f*(fade<15360?fade++/15360.f:1.f);
            int beep=0;
            if(effect>0&&effect<=FX_COUNT&&fx[effect].pcm){
                if((size_t)pos<fx[effect].frames){
                    /* Restart on a new event, but apply 2 ms attack and release. */
                    size_t remain=fx[effect].frames-(size_t)pos;
                    float env=fminf(1.f,fminf((pos+1)/96.f,remain/96.f));
                    beep=(int)(fx[effect].pcm[pos++]*env*(atomic_load(&sfx_level)*.008f));
                }else effect=0;
            }else if(effect){
                /* Public builds without the private sound bank retain a cue. */
                int len=3600;
                float t=pos/48000.f,env=fmaxf(0.f,1.f-pos/(float)len)*fminf(1.f,pos/240.f);
                beep=(int)(env*env*3200.f*sinf(6.2831853f*740.f*t)*atomic_load(&sfx_level)*.01f);
                if(++pos>=len)effect=0;
            }
            if(login_pos>=0){
                if(fx[5].pcm&&(size_t)login_pos<fx[5].frames){size_t rem=fx[5].frames-(size_t)login_pos;float env=fminf(1.f,fminf((login_pos+1)/96.f,rem/96.f));beep+=(int)(fx[5].pcm[login_pos++]*env*(atomic_load(&sfx_level)*.008f));}
                else login_pos=-1;
            }
            for(int ch=0;ch<2;ch++){
                int v=(int)(pcm[2*i+ch]*gain*((effect||login_pos>=0)?.78f:1.f))+beep;
                pcm[2*i+ch]=(short)(v>32767?32767:v<-32768?-32768:v);
            }
        }
        rc=sceAudioOutOutput(port,pcm);
        if(rc<0){atomic_store(&music_rc,rc);atomic_store(&music_state,4);break;}
        if(opened&&level>0)atomic_store(&music_state,5);
    }
done:
    if(port>=0)sceAudioOutReleasePort(port);
    if(opened)ov_clear(&vf);
    return 0;
}
static void music_update(void){
    atomic_store(&music_level,music_enabled?music_volume:0);
    atomic_store(&sfx_on,sfx_enabled);
    atomic_store(&sfx_level,sfx_volume);
    atomic_store(&music_active,zone==VIDEO_VIEW?0:((music_enabled&&music_volume>0)||sfx_enabled)?(zone==WELCOME||zone==LOGIN?1:2):0);
}
static void music_start(void){
    FILE *f=fopen(DATA "/music.cfg","r");
    if(f){int v,vol,fx_on,fx_vol;if(fscanf(f,"%d",&v)==1)music_enabled=!!v;if(fscanf(f,"%d",&vol)==1&&vol>=0&&vol<=100)music_volume=vol;if(fscanf(f,"%d",&fx_on)==1)sfx_enabled=!!fx_on;if(fscanf(f,"%d",&fx_vol)==1&&fx_vol>=0&&fx_vol<=100)sfx_volume=fx_vol;fclose(f);}
    music_update();
    log_event("music enabled=%d volume=%d",music_enabled,music_volume);
    music_thread=sceKernelCreateThread("orbisBGM",music_worker,0x10000110,128*1024,0,SCE_KERNEL_CPU_MASK_USER_2,NULL);
    if(music_thread<0)music_thread=sceKernelCreateThread("orbisBGM",music_worker,0x10000110,128*1024,0,0,NULL);
    if(music_thread<0){atomic_store(&music_rc,music_thread);atomic_store(&music_state,4);return;}
    int rc=sceKernelStartThread(music_thread,0,NULL);
    if(rc<0){sceKernelDeleteThread(music_thread);music_thread=-1;atomic_store(&music_rc,rc);atomic_store(&music_state,4);}
}
static void music_shutdown(void){
    atomic_store(&music_active,0);atomic_store(&music_stop,1);
    if(music_thread>=0){sceKernelWaitThreadEnd(music_thread,NULL,NULL);sceKernelDeleteThread(music_thread);music_thread=-1;}
}
static void music_save(void){
    music_update();
    FILE *f=fopen(DATA "/music.cfg","w");
    if(f){fprintf(f,"%d %d %d %d\n",music_enabled,music_volume,sfx_enabled,sfx_volume);fclose(f);}
    log_event("music enabled=%d volume=%d",music_enabled,music_volume);
}
static void music_toggle(void){music_enabled=!music_enabled;music_save();}
static void cue(int type){if(sfx_enabled&&type>0&&type<=FX_COUNT){if(type==5)atomic_store(&login_sfx_event,1);else atomic_store(&sfx_event,type);}}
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
    for(int i=0;i<count;i++)if(apps[i].favorite||apps[i].recent||apps[i].local_launch)fprintf(f,"%s %d %u %llu\n",apps[i].id,apps[i].favorite,apps[i].recent,(unsigned long long)apps[i].local_launch);
    if(fclose(f)==0){
        if(sceIoRename(DATA "/library.tmp",DATA "/library.txt")<0){
            sceIoRemove(DATA "/library.txt");sceIoRename(DATA "/library.tmp",DATA "/library.txt");
        }
    }
}
static void load_history(void){
    FILE *f=fopen(DATA "/library.txt","r");if(!f)return;
    char line[128],id[10];int fav;unsigned rec;unsigned long long ts;
    while(fgets(line,sizeof line,f)){ts=0;if(sscanf(line,"%9s %d %u %llu",id,&fav,&rec,&ts)<3)continue;
        for(int i=0;i<count;i++)if(!strcmp(id,apps[i].id)){apps[i].favorite=!!fav;apps[i].recent=rec;apps[i].local_launch=ts;if(rec>recent_counter)recent_counter=rec;break;}}
    fclose(f);
}
static int classify(const App *a){
    if(!strncmp(a->id,"NPXS",4)||!strcmp(a->category,"gda")||!strcmp(a->category,"gdb"))return APPLICATIONS;
    if(!strncmp(a->id,"PCS",3)||!strcmp(a->category,"gdc"))return GAMES;
    return HOMEBREW; /* unknown: do not guess game vs utility */
}
static int is_homebrew(const App *a){return strncmp(a->id,"NPXS",4)&&strncmp(a->id,"PCS",3);}
static uint64_t date_key(const char *v){
    int y,m,d,h,mi,se,n=0;if(!v||sscanf(v,"%4d-%2d-%2d %2d:%2d:%2d%n",&y,&m,&d,&h,&mi,&se,&n)!=6||n!=19)return 0;
    if(y<2011||y>2099||m<1||m>12||d<1||d>31||h<0||h>23||mi<0||mi>59||se<0||se>60)return 0;
    if(v[n]&&v[n]!='.')return 0;
    return (((((uint64_t)y*100+m)*100+d)*100+h)*100+mi)*100+se;
}
static uint64_t local_date_now(void){time_t t=time(NULL);struct tm *u=gmtime(&t);char buf[32];if(!u||!strftime(buf,sizeof buf,"%Y-%m-%d %H:%M:%S",u))return 0;return date_key(buf);}
static uint64_t last_used(const App *a){return a->tv_video?0:(a->launched>a->local_launch?a->launched:a->local_launch);}
static int name_order(const App *a,const App *b){int v=strcasecmp(a->name,b->name);return v?v:strcmp(a->id,b->id);}
static int recent_order(const App *a,const App *b){
    if(a->tv_video!=b->tv_video)return a->tv_video?1:-1;
    uint64_t x=last_used(a),y=last_used(b);
    if(x!=y)return x>y?-1:1;
    if(a->recent!=b->recent)return a->recent>b->recent?-1:1;
    if(a->installed!=b->installed)return a->installed>b->installed?-1:1;
    return name_order(a,b);
}
static void home_rebuild(void){
    int keep=selected;folder_reindex();tv_rebuild();home_count=0;
    /* Collection members are reachable inside TV & Video, not duplicated
       in the recent Home row (regardless of saved or system history). */
    for(int i=0;i<count;i++)if(!apps[i].tv_video)home_items[home_count++]=i;
    for(int i=1;i<home_count;i++){
        int v=home_items[i],j=i;
        while(j>0&&recent_order(&apps[v],&apps[home_items[j-1]])<0){home_items[j]=home_items[j-1];j--;}
        home_items[j]=v;
    }
    /* Replace grouped titles by a single folder in recent order. */
    int out=0;unsigned seen=0;
    for(int i=0;i<home_count;i++){int ix=home_items[i],f=folder_of(ix);if(f<0)home_items[out++]=ix;else if(!(seen&(1u<<f))){seen|=1u<<f;home_items[out++]=count+FOLDER_BASE+f;}}
    home_count=out;
    if(home_limit&&home_count>15)home_count=15;
    /* Fixed system content is separate from the recent-title limit. */
    memmove(home_items+2,home_items,home_count*sizeof(home_items[0]));
    home_items[0]=count+SYS_STORE;home_items[1]=count+SYS_NEWS;home_count+=2;
    home_items[home_count++]=count+SYS_GALLERY;home_items[home_count++]=count+SYS_BROWSER;
    home_items[home_count++]=count+SYS_MEDIA;home_items[home_count++]=count+SYS_PLAYROOM;
    home_items[home_count++]=count+SYS_TV;home_items[home_count++]=count+SYS_NOW;
    home_pos=1;for(int i=0;i<home_count;i++)if(home_items[i]==keep){home_pos=i;break;}
    if(keep>=0&&keep<count&&apps[keep].tv_video){for(int i=0;i<home_count;i++)if(home_items[i]==count+SYS_TV){home_pos=i;break;}}
    if(keep==count&&count>0)home_pos=home_count;
    selected=home_pos<home_count?home_items[home_pos]:count;
    scroll=0;memset(tile_scale,0,sizeof tile_scale);memset(tile_x,0,sizeof tile_x);memset(tile_size,0,sizeof tile_size);
    log_event("home list count=%d limit=%d",home_count,home_limit);
}
static void home_sync(void){selected=home_pos<home_count?home_items[home_pos]:count;}
static void home_config(int save){
    FILE *f=fopen(DATA "/home.cfg",save?"w":"r");if(!f)return;
    if(save)fprintf(f,"%d %d\n",home_limit,lib_sort);else {int n,k=0;if(fscanf(f,"%d %d",&n,&k)>=1){home_limit=!!n;if(k>=0&&k<4)lib_sort=k;}}fclose(f);
}
static void type_overrides(int save){
    FILE *f=fopen(DATA "/classification.txt",save?"w":"r");if(!f)return;
    if(save){for(int i=0;i<count;i++)if(apps[i].override)fprintf(f,"%s %d\n",apps[i].id,apps[i].override);}
    else {char id[10];int k;while(fscanf(f,"%9s %d",id,&k)==2)if(k==GAMES||k==APPLICATIONS||k==HOMEBREW)for(int i=0;i<count;i++)if(!strcmp(apps[i].id,id)){apps[i].override=k;apps[i].kind=k;break;}}
    fclose(f);
}
static int find_app(const char *id){
    for(int i=0;i<count;i++)if(!strcmp(apps[i].id,id))return i;
    return -1;
}
static int get_meta(const char *id,const char *root,App *a){
    char path[192];const char *suffixes[]={"param.sfo","sce_sys/param.sfo"};
    for(int i=0;i<2;i++){
        snprintf(path,sizeof path,"%s/%.9s/%s",root,id,suffixes[i]);
        if(read_sfo(path,"TITLE",a->name,sizeof a->name)){
            read_sfo(path,"CATEGORY",a->category,sizeof a->category);read_sfo(path,"CONTENT_ID",a->content_id,sizeof a->content_id);return 1;
        }
    }
    return 0;
}
static void scan_root(const char *root,int physical){
    SceUID d=sceIoDopen(root);
    if(d<0){log_event("scan open root=%s rc=%08X",root,(unsigned)d);return;}
    SceIoDirent ent;int seen=0,added=0,missing=0,rc;
    while(count<MAX_APPS){
        memset(&ent,0,sizeof ent);
        rc=sceIoDread(d,&ent);if(rc<=0){log_event("scan end root=%s rc=%08X",root,(unsigned)rc);break;}
        if(!valid_id(ent.d_name))continue;
        seen++;
        if(find_app(ent.d_name)>=0)continue;
        App a={0};memcpy(a.id,ent.d_name,9);a.id[9]=0;
        if(!get_meta(a.id,root,&a)&&!get_meta(a.id,"ur0:appmeta",&a)&&!get_meta(a.id,"ux0:appmeta",&a)&&!(!strncmp(a.id,"NPXS",4)&&get_meta(a.id,"vs0:app",&a))){
            missing++;
            if(!physical){log_event("metadata unreadable id=%s root=%s",a.id,root);continue;}
            char exe[192];SceIoStat st;
            snprintf(exe,sizeof exe,"%s/%.9s/eboot.bin",root,a.id);
            if(sceIoGetstat(exe,&st)<0){log_event("skip no metadata or executable id=%s root=%s",a.id,root);continue;}
            snprintf(a.name,sizeof a.name,"%s",a.id);
        }
        a.kind=classify(&a);a.homebrew=is_homebrew(&a);apps[count++]=a;added++;
        log_event("title id=%s source=%s category=%s",a.id,root,a.category);
    }
    sceIoDclose(d);log_event("scan root=%s candidates=%d added=%d metadata_missing=%d",root,seen,added,missing);
}
static int sqlite_ready;
static void *orbis_sql_malloc(int n){return n>0?malloc((size_t)n):NULL;}
static void *orbis_sql_realloc(void *p,int n){return realloc(p,n>0?(size_t)n:0);}
static void orbis_sql_free(void *p){free(p);}
static int system_sqlite_ready(void){
    if(sqlite_ready)return 1;
    int rc=sceSysmoduleLoadModule(SCE_SYSMODULE_SQLITE);
    if(rc<0&&sceSysmoduleIsLoaded(SCE_SYSMODULE_SQLITE)!=0){log_event("system sqlite module rc=%08X",(unsigned)rc);return 0;}
    static OrbisSqliteMalloc methods={orbis_sql_malloc,orbis_sql_realloc,orbis_sql_free};
    rc=sceSqliteConfigMallocMethods(&methods);
    log_event("system sqlite allocator rc=%08X",(unsigned)rc);
    if(rc!=0)return 0;sqlite_ready=1;return 1;
}
static void scan_database(void){
    if(!system_sqlite_ready())return;
    sqlite3 *db=NULL;sqlite3_stmt *q=NULL;
    int rc=sqlite3_open_v2("ur0:shell/db/app.db",&db,SQLITE_OPEN_READONLY,NULL);
    if(rc!=SQLITE_OK){log_event("app.db open rc=%d",rc);if(db)sqlite3_close(db);return;}
    rc=sqlite3_prepare_v2(db,"SELECT DISTINCT titleId,title FROM tbl_appinfo_icon WHERE titleId IS NOT NULL AND title IS NOT NULL",-1,&q,NULL);
    if(rc!=SQLITE_OK){log_event("app.db query rc=%d %s",rc,sqlite3_errmsg(db));sqlite3_close(db);return;}
    int added=0;
    while(count<MAX_APPS&&(rc=sqlite3_step(q))==SQLITE_ROW){
        const char *id=(const char*)sqlite3_column_text(q,0),*name=(const char*)sqlite3_column_text(q,1);
        if(!id||!name||!valid_id(id)||find_app(id)>=0)continue;
        App a={0};memcpy(a.id,id,9);a.id[9]=0;
        snprintf(a.name,sizeof a.name,"%s",*name?name:id);
        char path[160];snprintf(path,sizeof path,"ur0:appmeta/%.9s/param.sfo",id);
        read_sfo(path,"CATEGORY",a.category,sizeof a.category);read_sfo(path,"CONTENT_ID",a.content_id,sizeof a.content_id);
        a.kind=classify(&a);a.homebrew=is_homebrew(&a);apps[count++]=a;added++;
        log_event("title id=%s source=app.db",a.id);
    }
    log_event("app.db added=%d step_rc=%d",added,rc);
    sqlite3_finalize(q);sqlite3_close(db);
}
/* Read-only system dates. Keys cross-checked against Pocket Shelf. */
static void scan_system_dates(void){
    if(!system_sqlite_ready())return;
    sqlite3 *db=NULL;sqlite3_stmt *q=NULL;
    int rc=sqlite3_open_v2("ur0:shell/db/app.db",&db,SQLITE_OPEN_READONLY,NULL);
    if(rc!=SQLITE_OK){log_event("system dates open rc=%d",rc);if(db)sqlite3_close(db);return;}
    rc=sqlite3_prepare_v2(db,"SELECT titleId,key,val FROM tbl_appinfo WHERE key IN (1281097414,2722548093)",-1,&q,NULL);
    if(rc!=SQLITE_OK){log_event("system dates query rc=%d",rc);sqlite3_close(db);return;}
    int launches=0,installs=0;
    while((rc=sqlite3_step(q))==SQLITE_ROW){
        const char *id=(const char*)sqlite3_column_text(q,0),*key=(const char*)sqlite3_column_text(q,1),*val=(const char*)sqlite3_column_text(q,2);
        if(!id||!key||!val)continue;int i=find_app(id);uint64_t d=date_key(val);if(i<0||!d)continue;
        if(!strcmp(key,"1281097414")){if(!apps[i].launched)launches++;if(d>apps[i].launched)apps[i].launched=d;}
        else if(!strcmp(key,"2722548093")){if(!apps[i].installed)installs++;if(d>apps[i].installed)apps[i].installed=d;}
    }
    sqlite3_finalize(q);sqlite3_close(db);
    log_event("system dates launches=%d installs=%d step_rc=%d",launches,installs,rc);
}
static void scan(void){
    count=0;selected=-1;lib_top=0;scroll=0;recent_counter=0;
    scan_database();
    scan_root("ux0:app",1);scan_root("ur0:appmeta",0);scan_root("ux0:appmeta",0);
    /* Raw vs0 includes internal shell modules without LiveArea icons. */
    scan_root("gro0:app",1);scan_root("uma0:app",1);
    qsort(apps,count,sizeof apps[0],cmp_app);load_history();scan_system_dates();classify_catalog();type_overrides(0);home_rebuild();
    snprintf(status,sizeof status,"%d installed titles",count);
    log_event("scan complete count=%d",count);
}
static int matches(int i){
    return cat==ALL||(cat==RECENT&&!apps[i].tv_video&&(apps[i].recent||last_used(&apps[i])))||(cat==FAVORITES&&apps[i].favorite)||(cat==HOMEBREW?apps[i].homebrew:apps[i].kind==cat);
}
static void rebuild_library(void){
    lib_count=0;
    if(cat==FOLDERS){for(int i=0;i<folder_n;i++)if(folder_members(i))lib_items[lib_count++]=count+FOLDER_BASE+i;lib_items[lib_count++]=count+SYS_CREATE_FOLDER;lib_pos=lib_top=0;lib_scroll=0;return;}
    for(int i=0;i<count;i++)if(matches(i))lib_items[lib_count++]=i;
    for(int i=1;i<lib_count;i++){
        int x=lib_items[i],j=i;
        while(j>0){
            const App *a=&apps[x],*b=&apps[lib_items[j-1]];int cmp;
            if(lib_sort==2)cmp=recent_order(a,b);
            else if(lib_sort==3&&a->installed!=b->installed)cmp=a->installed>b->installed?-1:1;
            else cmp=lib_sort==1?-name_order(a,b):name_order(a,b);
            if(cmp>=0)break;lib_items[j]=lib_items[j-1];j--;
        }lib_items[j]=x;
    }
    lib_pos=0;lib_top=0;lib_scroll=0;
    log_event("library category=%s count=%d sort=%d",tr(cats[cat]),lib_count,lib_sort);
}

#define CACHE 40
typedef struct { int index, stamp; vita2d_texture *tex; } Cache;
static Cache icons[CACHE];
static int stamp;
/* Three bounded, render-thread-owned background textures. A transition
   protects both endpoints from eviction; -1 is the continuously animated theme. */
#define BG_CACHE 4
typedef struct {int index;unsigned stamp;vita2d_texture *tex;} BgEntry;
static BgEntry backgrounds[BG_CACHE];
static unsigned char bg_missing[MAX_APPS];
static int bg_front=-1,bg_next=-1,bg_wanted=-2;
static uint64_t bg_since,bg_browse_until;
static float bg_mix=1.f;
static unsigned bg_cache_hits,bg_transitions,bg_evictions;
static int bg_find(int ix){
    if(ix<0)return -1;
    for(int i=0;i<BG_CACHE;i++)if(backgrounds[i].tex&&backgrounds[i].index==ix)return i;
    return -1;
}
static void bg_switch(int to){
    if(bg_mix<1.f||to==bg_front)return;
    bg_next=to;bg_mix=0;bg_transitions++;
    if(to>=0)backgrounds[to].stamp=++stamp;
}
static void bg_advance(void){
    if(bg_mix<1.f){bg_mix=fminf(1.f,bg_mix+dt/.39f);
        if(bg_mix>=1.f){bg_front=bg_next;bg_next=-1;}
    }
}
static unsigned art_epoch=1;
static atomic_int loader_state,background_state,loader_stop;
static SceUID loader_thread=-1,background_thread=-1;
typedef struct {int ix,bg;unsigned epoch;char id[10],path[272];unsigned w,h;unsigned char *pixels;uint64_t us;} ArtJob;
static ArtJob job,background_job;
static unsigned short icon_index[MAX_APPS];
static int art_upload_this_frame;
static uint64_t navigation_until;
static unsigned uploads,stale_jobs;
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
static int dimensions_ok(unsigned w,unsigned h,int bg){
    unsigned lim=bg?1920:512;
    return w&&h&&w<=lim&&h<=lim&&(uint64_t)w*h<=(bg?2073600u:262144u);
}
typedef struct {struct jpeg_error_mgr base;jmp_buf jump;} JpegError;
typedef struct {struct jpeg_decompress_struct c;JpegError err;FILE *f;unsigned char *pixels,*row;int created;} JpegWork;
static void jpeg_fail(j_common_ptr c){JpegError *e=(JpegError*)c->err;longjmp(e->jump,1);}
static unsigned char *decode_jpeg(const char *path,int bg,unsigned *w,unsigned *h){
    JpegWork *j=calloc(1,sizeof *j);if(!j)return NULL;
    unsigned char *out=NULL;
    j->f=fopen(path,"rb");if(!j->f){free(j);return NULL;}
    j->c.err=jpeg_std_error(&j->err.base);j->err.base.error_exit=jpeg_fail;
    if(setjmp(j->err.jump))goto done;
    jpeg_create_decompress(&j->c);j->created=1;jpeg_stdio_src(&j->c,j->f);
    jpeg_read_header(&j->c,TRUE);
    if(!dimensions_ok(j->c.image_width,j->c.image_height,bg))goto done;
    if(bg&&(j->c.image_width>960||j->c.image_height>960)){j->c.scale_num=1;j->c.scale_denom=2;}
    j->c.out_color_space=JCS_RGB;jpeg_start_decompress(&j->c);
    *w=j->c.output_width;*h=j->c.output_height;
    if(!dimensions_ok(*w,*h,bg)||j->c.output_components!=3)goto done;
    j->pixels=malloc((size_t)*w**h*4);j->row=malloc(*w*3);if(!j->pixels||!j->row)goto done;
    while(j->c.output_scanline<*h){
        unsigned y=j->c.output_scanline;JSAMPROW row=j->row;
        if(jpeg_read_scanlines(&j->c,&row,1)!=1)goto done;
        unsigned char *p=j->pixels+(size_t)y**w*4;
        for(unsigned x=0;x<*w;x++){p[x*4]=row[x*3];p[x*4+1]=row[x*3+1];p[x*4+2]=row[x*3+2];p[x*4+3]=255;}
    }
    jpeg_finish_decompress(&j->c);out=j->pixels;j->pixels=NULL;
done:
    if(j->created)jpeg_destroy_decompress(&j->c);
    fclose(j->f);free(j->row);free(j->pixels);free(j);return out;
}
static int load_art_cpu(const char *path,ArtJob *a){
    SceIoStat st;if(sceIoGetstat(path,&st)<0||st.st_size<=0||st.st_size>8*1024*1024)return 0;
    const char *ext=strrchr(path,'.');if(!ext)return 0;
    unsigned w=0,h=0;unsigned char *p=NULL;
    if(!strcasecmp(ext,".png")){
        png_image im;memset(&im,0,sizeof im);im.version=PNG_IMAGE_VERSION;
        if(!png_image_begin_read_from_file(&im,path)){png_image_free(&im);return 0;}
        w=im.width;h=im.height;
        if(!dimensions_ok(w,h,a->bg)){png_image_free(&im);return 0;}
        im.format=PNG_FORMAT_RGBA;p=malloc(PNG_IMAGE_SIZE(im));
        if(!p||!png_image_finish_read(&im,NULL,p,0,NULL)){free(p);png_image_free(&im);return 0;}
        png_image_free(&im);
    }else if(!strcasecmp(ext,".jpg")||!strcasecmp(ext,".jpeg"))p=decode_jpeg(path,a->bg,&w,&h);
    if(!p)return 0;
    /* Remove transparent padding from cover art before downsampling. */
    if(!a->bg){
        unsigned l=w,r=0,t=h,b=0;
        for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)if(p[((size_t)y*w+x)*4+3]>=48){if(x<l)l=x;if(x>r)r=x;if(y<t)t=y;if(y>b)b=y;}
        if(l<=r&&t<=b){unsigned nw=r-l+1,nh=b-t+1;
            if(nw<w||nh<h){for(unsigned y=0;y<nh;y++)memmove(p+(size_t)y*nw*4,p+((size_t)(y+t)*w+l)*4,nw*4);w=nw;h=nh;}
        }
    }
    /* Covers need at most 192 pixels on their longest side. Preserve aspect
       ratio and bound GPU storage; full-screen backgrounds stay native. */
    unsigned max=w>h?w:h,limit=a->bg?960:192;
    if(max>limit){
        unsigned nw=w*limit/max,nh=h*limit/max;if(!nw)nw=1;if(!nh)nh=1;
        unsigned char *small=malloc((size_t)nw*nh*4);
        if(!small){free(p);return 0;}
        if(small){
            for(unsigned y=0;y<nh;y++)for(unsigned x=0;x<nw;x++)
                memcpy(small+((size_t)y*nw+x)*4,p+((size_t)(y*h/nh)*w+x*w/nw)*4,4);
            free(p);p=small;w=nw;h=nh;
        }
    }
    a->pixels=p;a->w=w;a->h=h;snprintf(a->path,sizeof a->path,"%s",path);return 1;
}
static void art_for_cpu(ArtJob *a){
    const char *formats[]={"ur0:appmeta/%s/livearea/contents","ux0:app/%s/sce_sys/livearea/contents","vs0:app/%s/sce_sys/livearea/contents","gro0:app/%s/sce_sys/livearea/contents","uma0:app/%s/sce_sys/livearea/contents"};
    const char *bg[]={"bg0.png","bg.png","background.png"};
    const char *gate[]={"startup.png","default_gate.png","gate.png"};
    char dir[160],name[100],path[272];
    snprintf(path,sizeof path,DATA "/%s/%.9s.png",a->bg?"backgrounds":"covers",a->id);
    if(load_art_cpu(path,a))return;
    snprintf(path,sizeof path,DATA "/%s/%.9s.jpg",a->bg?"backgrounds":"covers",a->id);
    if(load_art_cpu(path,a))return;
    if(!a->bg){
        const char *fallback[]={"ur0:appmeta/%s/icon0.png","ux0:app/%s/sce_sys/icon0.png","vs0:app/%s/sce_sys/icon0.png","gro0:app/%s/sce_sys/icon0.png","uma0:app/%s/sce_sys/icon0.png"};
        for(int k=0;k<5;k++){snprintf(path,sizeof path,fallback[k],a->id);if(load_art_cpu(path,a))return;}
    }
    for(int k=0;k<5;k++){
        snprintf(dir,sizeof dir,formats[k],a->id);
        if(xml_name(dir,a->bg,name,sizeof name)){
            snprintf(path,sizeof path,"%s/%s",dir,name);if(load_art_cpu(path,a))return;
        }
        for(int j=0;j<3;j++){
            snprintf(path,sizeof path,"%s/%s",dir,a->bg?bg[j]:gate[j]);if(load_art_cpu(path,a))return;
        }
    }
}
static int art_run(ArtJob *a,atomic_int *state){
    while(!atomic_load(&loader_stop)){
        if(atomic_load(state)!=1){sceKernelDelayThread(4000);continue;}
        uint64_t start=ticks();art_for_cpu(a);a->us=ticks()-start;
        atomic_store(state,2);
    }
    return 0;
}
static int art_worker(SceSize n,void *arg){(void)n;(void)arg;return art_run(&job,&loader_state);}
static int bg_worker(SceSize n,void *arg){(void)n;(void)arg;return art_run(&background_job,&background_state);}
static SceUID start_worker(const char *name,SceKernelThreadEntry entry){
    /* Use only the three normal userland cores. If affinity is denied,
       preserve the proven thread creation path. No fourth-core plugin. */
    int priority=0x10000110;
    int mask=!strcmp(name,"orbisArt")?SCE_KERNEL_CPU_MASK_USER_1:
        !strcmp(name,"orbisBackground")?SCE_KERNEL_CPU_MASK_USER_2:
        SCE_KERNEL_CPU_MASK_USER_1|SCE_KERNEL_CPU_MASK_USER_2;
    SceUID id=sceKernelCreateThread(name,entry,priority,128*1024,0,mask,NULL);
    log_event("worker %s mask=%08X priority=%08X create=%08X",name,(unsigned)mask,(unsigned)priority,(unsigned)id);
    if(id<0)id=sceKernelCreateThread(name,entry,priority,128*1024,0,0,NULL);
    if(id<0){priority=0x10000100;id=sceKernelCreateThread(name,entry,priority,128*1024,0,0,NULL);}
    if(id<0)return id;
    int rc=sceKernelStartThread(id,0,NULL);
    log_event("worker %s start=%08X",name,(unsigned)rc);
    if(rc<0){sceKernelDeleteThread(id);return rc;}
    return id;
}
static void start_loader(void){
    loader_thread=start_worker("orbisArt",art_worker);
    background_thread=start_worker("orbisBackground",bg_worker);
    log_event("art workers icon=%08X bg=%08X",(unsigned)loader_thread,(unsigned)background_thread);flush_log();
}
static void stop_loader(void){
    atomic_store(&loader_stop,1);
    if(loader_thread>=0){sceKernelWaitThreadEnd(loader_thread,NULL,NULL);sceKernelDeleteThread(loader_thread);loader_thread=-1;}
    if(background_thread>=0){sceKernelWaitThreadEnd(background_thread,NULL,NULL);sceKernelDeleteThread(background_thread);background_thread=-1;}
    free(job.pixels);job.pixels=NULL;free(background_job.pixels);background_job.pixels=NULL;
}
static void queue_art(int ix,int bg){
    int separate=bg&&background_thread>=0;
    ArtJob *a=separate?&background_job:&job;atomic_int *state=separate?&background_state:&loader_state;
    if((separate?background_thread:loader_thread)<0||atomic_load(state)!=0||ix<0||ix>=count)return;
    memset(a,0,sizeof *a);a->ix=ix;a->bg=bg;a->epoch=art_epoch;
    memcpy(a->id,apps[ix].id,10);atomic_store(state,1);
}
static vita2d_texture *upload_art(const ArtJob *a){
    if(!a->pixels)return NULL;
    vita2d_texture *t=vita2d_create_empty_texture(a->w,a->h);
    if(!t)return NULL;
    unsigned char *dst=vita2d_texture_get_datap(t);unsigned stride=vita2d_texture_get_stride(t);
    if(!dst||stride<a->w*4){vita2d_free_texture(t);return NULL;}
    for(unsigned y=0;y<a->h;y++)memcpy(dst+(size_t)y*stride,a->pixels+(size_t)y*a->w*4,a->w*4);
    vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    uploads++;return t;
}
static void clear_icons(void){
    art_epoch++;
    vita2d_wait_rendering_done();
    for(int i=0;i<CACHE;i++){if(icons[i].tex)vita2d_free_texture(icons[i].tex);icons[i]=(Cache){.index=-1};}
    for(int i=0;i<BG_CACHE;i++){if(backgrounds[i].tex)vita2d_free_texture(backgrounds[i].tex);backgrounds[i]=(BgEntry){.index=-1};}
    memset(icon_index,0,sizeof icon_index);memset(bg_missing,0,sizeof bg_missing);bg_front=bg_next=-1;bg_wanted=-2;bg_mix=1;bg_since=bg_browse_until=0;
    memset(tile_scale,0,sizeof tile_scale);
}
static int cache_slot(int ix){
    if(ix<0||ix>=MAX_APPS)return -1;
    int slot=(int)icon_index[ix]-1;return slot>=0&&slot<CACHE&&icons[slot].index==ix?slot:-1;
}
static vita2d_texture *icon_for(int ix){
    int i=cache_slot(ix);if(i<0)return NULL;
    icons[i].stamp=++stamp;return icons[i].tex;
}
static int free_slot(const unsigned char *keep){
    int slot=-1;
    for(int i=0;i<CACHE;i++){
        if(icons[i].index<0)return i;
        if(!keep[icons[i].index]&&(slot<0||icons[i].stamp<icons[slot].stamp))slot=i;
    }
    return slot;
}
static void accept_art_lane(ArtJob *j,atomic_int *state,const unsigned char *keep,int wanted,int moving){
    if(atomic_load(state)!=2)return;
    int ix=j->ix;
    /* GPU allocation/upload is serialized on the render thread; defer a valid
       large background until input is quiet and no icon was uploaded. */
    if(j->bg&&j->pixels&&j->epoch==art_epoch&&ix==wanted&&(moving||art_upload_this_frame))return;
    art_loads++;if(j->bg)bg_loads++;art_us+=j->us;if(j->us>art_max_us)art_max_us=j->us;
    if(!j->pixels)art_misses++;
    int valid=j->epoch==art_epoch&&ix>=0&&ix<count&&!strcmp(j->id,apps[ix].id);
    if(valid&&j->bg&&ix==wanted){
        if(!j->pixels)bg_missing[ix]=1;
        else if(bg_find(ix)<0){
            int slot=-1;
            for(int i=0;i<BG_CACHE;i++){
                if(i==bg_front||i==bg_next)continue;
                if(!backgrounds[i].tex){slot=i;break;}
                if(slot<0||backgrounds[i].stamp<backgrounds[slot].stamp)slot=i;
            }
            if(slot>=0){
                if(backgrounds[slot].tex){vita2d_free_texture(backgrounds[slot].tex);backgrounds[slot].tex=NULL;bg_evictions++;}
                vita2d_texture *t=upload_art(j);art_upload_this_frame=1;
                backgrounds[slot]=(BgEntry){ix,++stamp,t};
                if(!t)bg_missing[ix]=1; /* avoid repeated allocation failure until refresh */
            }
        }
    }else if(valid&&!j->bg&&keep[ix]&&cache_slot(ix)<0){
        int slot=free_slot(keep);
        if(slot>=0){
            if(icons[slot].index>=0&&icons[slot].index<MAX_APPS)icon_index[icons[slot].index]=0;
            if(icons[slot].tex)vita2d_free_texture(icons[slot].tex);
            icons[slot]=(Cache){ix,++stamp,upload_art(j)};icon_index[ix]=(unsigned short)(slot+1);art_upload_this_frame=1;
        }
    }else stale_jobs++;
    if(!valid||!j->pixels||j->us>150000)log_event("art async id=%s bg=%d ms=%lu valid=%d size=%ux%u path=%s",j->id,j->bg,(unsigned long)(j->us/1000),valid,j->w,j->h,j->path);
    free(j->pixels);j->pixels=NULL;atomic_store(state,0);
}
static int app_footer_target(void){
    if((zone!=HOME&&zone!=DETAILS)||folder_mode||option_open||ref_page||ref_notice||launch_pending>=0||selected<0)return 0;
    if(selected<count)return 1;
    if(zone==HOME&&folder_index(selected)>=0)return 2;
    return 0;
}
static void update_layout(void){
    page_age=fminf(1.f,page_age+dt);focus_age=fminf(1.f,focus_age+dt);
    footer_age=fminf(99.f,footer_age+dt);
    int af=app_footer_target();
    if(!af||selected!=app_footer_selected||zone!=app_footer_zone||touch_home_manual){
        app_footer_age=0;app_footer_selected=selected;app_footer_zone=zone;
    }else app_footer_age=fminf(10.f,app_footer_age+dt);
    /* Revised delay from new reference/tester; preserve previous slide/fade. */
    int af_show=af&&app_footer_age>=(af==1?APP_FOOTER_DELAY:.18f);
    if(af_show)app_footer_kind=af;
    app_footer_mix=fmaxf(0,fminf(1,app_footer_mix+(af_show?dt/.24f:-dt/.13f)));
    if(zone!=HOME&&zone!=DETAILS){app_footer_mix=0;app_footer_age=0;}
    float ft=zone==HOME&&!folder_inline()&&!option_open&&footer_age<2.5f?1.f:0.f;
    footer_mix=fmaxf(0.f,fminf(1.f,footer_mix+(ft?1.f:-1.f)*dt/.30f));
    settings_age=fminf(1.f,settings_age+dt/.28f);
    settings_focus+=(setting-settings_focus)*(1-expf(-18.f*dt));
    sub_focus+=(settings_item-sub_focus)*(1-expf(-18.f*dt));
    float target_theme=zone==WELCOME||zone==LOGIN?0.f:1.f;
    theme_mix+=(target_theme-theme_mix)*(1-expf(-3.5f*dt));
    float k=1-expf(-15*dt);
    option_mix+=( (option_open?1.f:0.f)-option_mix)*(1-expf(-19*dt));
    if(fabsf(option_mix-(option_open?1.f:0.f))<.002f)option_mix=option_open?1.f:0.f;
    for(int i=0;i<3;i++)profile_scale[i]+=( (i==profile?1.f:0.f)-profile_scale[i])*k;
    if(zone==LIBRARY){
        lib_collapse+=((cat_focus?0.f:1.f)-lib_collapse)*(1-expf(-18.f*dt));
        if(fabsf(lib_collapse-(cat_focus?0.f:1.f))<.004f)lib_collapse=cat_focus?0.f:1.f;
        lib_rail_focus+=(folder_cat_row()-lib_rail_focus)*k;
        lib_select_x+=(lib_pos%LIB_COLS-lib_select_x)*k;
        lib_select_y+=(lib_pos/LIB_COLS-lib_select_y)*k;
        int row=lib_pos/LIB_COLS,top=lib_top/LIB_COLS;
        if(row<top)top=row;
        int visible=cat_focus?4:3;if(row>=top+visible)top=row-visible+1;
        lib_top=top*LIB_COLS;
        lib_scroll+=(top*LIB_STEP-lib_scroll)*k;
        if(fabsf(top*LIB_STEP-lib_scroll)<.4f)lib_scroll=top*LIB_STEP;
    }
    folder_home_tick();
    if(!home_zone(zone))return;
    function_mix+=((zone==FUNCTIONS?1.f:0.f)-function_mix)*k;
    if(fabsf(function_mix-(zone==FUNCTIONS?1.f:0.f))<.002f)function_mix=zone==FUNCTIONS?1.f:0.f;
    float target_y=zone==FUNCTIONS?459:zone==DETAILS&&selected==count+SYS_NEWS?-95:zone==DETAILS?77:104;
    if(zone==HOME&&home_collection(selected)!=-1)target_y=78.f-24.f*smooth01(folder_expand);
    float fy=zone==FUNCTIONS?368:55;
    content_y+=(target_y-content_y)*k;function_y+=(fy-function_y)*k;
    for(int i=0;i<11;i++)function_scale[i]+=((i==function?1.f:0.f)-function_scale[i])*k;
    float x=0;
    for(int i=0;i<=home_count;i++){
        float goal=i==home_pos&&zone!=FUNCTIONS?1:0;
        tile_scale[i]+=(goal-tile_scale[i])*k;
        tile_size[i]=gfx_size(100-8*function_mix+66*tile_scale[i]);
        tile_x[i]=x;x+=tile_size[i]+gfx_size(3);
    }
    /* Anchor selected tile near the left, even at the end of the row. */
    float target=fmaxf(0,tile_x[home_pos]-124);
    if(touch_home_manual&&zone==HOME){int i=(int)touch_home_index,j=i<home_count?i+1:i;float f=touch_home_index-i;target=fmaxf(0,tile_x[i]+(tile_x[j]-tile_x[i])*f-124);}
    float old_scroll=scroll;scroll+=(target-scroll)*(1-expf(-19*dt));
    float velocity=fmaxf(-1.f,fminf(1.f,(scroll-old_scroll)/(dt*850.f)));
    scroll_motion+=(velocity-scroll_motion)*(1-expf(-7.f*dt));
    if(fabsf(target-scroll)<.35f)scroll=target;
}
static void news_art_wanted(unsigned char *keep,int *queue,int *n);
static void prepare_art(void){
    unsigned char keep[MAX_APPS]={0};
    int queue[24],n=0,wanted=-1;
    uint64_t now=ticks();
    if(zone==HOME||zone==DETAILS||zone==FUNCTIONS){
        if(selected>=0&&selected<count){keep[selected]=1;queue[n++]=selected;}
        for(int i=0;i<home_count;i++){
            int ix=home_items[i];if(ix<0||ix>=count)continue;float x=72+tile_x[i]-scroll;
            if(x+tile_size[i]>=-124&&x<=1084){
                keep[ix]=1;if(ix!=selected&&n<24)queue[n++]=ix;
            }
        }
        if(zone==DETAILS&&selected==count+SYS_NEWS)news_art_wanted(keep,queue,&n);
        if(game_art&&zone!=FUNCTIONS&&selected>=0&&selected<count)wanted=selected;
    }else if(zone==SYSTEM_PAGE&&system_page==SYS_STORE){
        store_art_wanted(keep,queue,&n,&wanted);
    }else if(zone==LIBRARY){
        int first=(int)(lib_scroll/LIB_STEP);if(first<0)first=0;
        if(lib_count){int ix=lib_items[lib_pos];if(ix<count){keep[ix]=1;queue[n++]=ix;}}
        for(int i=first*LIB_COLS;i<lib_count&&i<(first+LIB_ROWS+1)*LIB_COLS;i++){int ix=lib_items[i];if(ix<count&&!keep[ix]&&n<24){keep[ix]=1;queue[n++]=ix;}}
        /* Library uses the stable blue theme, not unrelated game backgrounds. */
    }
    folder_art_wanted(keep,queue,&n);
    if(launch_pending>=0&&launch_pending<count){wanted=launch_pending;if(!keep[wanted]&&n<24){keep[wanted]=1;queue[n++]=wanted;}}
    if(wanted!=bg_wanted){
        if(wanted>=0&&bg_wanted>=0&&now-bg_since<220000)bg_browse_until=now+280000;
        bg_wanted=wanted;bg_since=now;
    }
    bg_advance();
    /* Consume worker results even during dissolves so scrolling never stalls. */
    int moving=now<navigation_until;art_upload_this_frame=0;
    accept_art_lane(&job,&loader_state,keep,wanted,moving);
    if(background_thread>=0)accept_art_lane(&background_job,&background_state,keep,wanted,moving);
    int quiet=wanted>=0&&!moving&&now-bg_since>=300000&&now>=bg_browse_until;
    int cached=bg_find(wanted);
    if(bg_mix>=1.f){
        if((wanted<0||(wanted>=0&&bg_missing[wanted]))&&!moving)bg_switch(-1);
        else if(quiet&&cached>=0&&cached!=bg_front){bg_cache_hits++;bg_switch(cached);}
        else if(!moving&&now-bg_since>750000&&cached<0)bg_switch(-1);
    }
    if(atomic_load(&loader_state)==0){
        int queued=0;
        if(n>0&&cache_slot(queue[0])<0){queue_art(queue[0],0);queued=1;}
        if(background_thread<0&&!queued&&quiet&&cached<0&&!bg_missing[wanted]){
            queue_art(wanted,1);queued=1;
        }
        if(!queued)for(int i=0;i<n;i++){
            if(cache_slot(queue[i])<0){queue_art(queue[i],0);break;}
            else art_hits++;
        }
    }
    if(background_thread>=0&&atomic_load(&background_state)==0&&quiet&&cached<0&&!bg_missing[wanted])queue_art(wanted,1);
}
static void fit_art(vita2d_texture *t,float x,float y,float w,float h,int cover){
    float tw=vita2d_texture_get_width(t),th=vita2d_texture_get_height(t);
    if(!tw||!th)return;
    float k=cover?fmaxf(w/tw,h/th):fminf(w/tw,h/th);
    if(cover){float sw=w/k,sh=h/k;vita2d_draw_texture_tint_part_scale(t,x,y+ui_y,(tw-sw)/2,(th-sh)/2,sw,sh,k,k,opacity(0xffffffffu));}
    else vita2d_draw_texture_tint_scale(t,x+(w-tw*k)/2,y+(h-th*k)/2+ui_y,k,k,opacity(0xffffffffu));
}
static void draw_bg(int slot,float alpha){
    if(slot<0||slot>=BG_CACHE||alpha<=.001f||!backgrounds[slot].tex)return;
    vita2d_texture *t=backgrounds[slot].tex;
    float w=vita2d_texture_get_width(t),h=vita2d_texture_get_height(t);
    if(w<=0||h<=0)return;
    float phase=scene_time*.105f+backgrounds[slot].index*.71f;
    float zoom=dynamic_theme?1.075f+.024f*sinf(phase*.63f):1.f;
    float k=fmaxf(960/w,544/h)*zoom,sw=960/k,sh=544/k;
    float px=.5f+(dynamic_theme?.26f*sinf(phase)+.12f*scroll_motion:0);
    float py=.5f+(dynamic_theme?.25f*cosf(phase*.79f):0);
    px=fmaxf(0,fminf(1,px));py=fmaxf(0,fminf(1,py));
    vita2d_draw_texture_tint_part_scale(t,0,0,(w-sw)*px,(h-sh)*py,sw,sh,k,k,C(255,255,255,(int)(255*alpha)));
}
/* Source-over compositing with complementary artwork weights, even when
   one endpoint is the neutral theme. No offscreen framebuffer required. */
static float draw_art_layers(void){
    float m=smooth01(bg_mix),a=(bg_front>=0?.86f:0.f)*(1.f-m),b=(bg_next>=0?.86f:0.f)*m;
    if(bg_mix>=1.f){a=bg_front>=0?.86f:0.f;b=0;}
    draw_bg(bg_front,a/fmaxf(.14f,1.f-b));draw_bg(bg_next,b);
    return a+b;
}
static void text(float x,float y,float scale,unsigned c,const char *s){vita2d_pgf_draw_text(font,x,y+ui_y,opacity(c),scale,tr(s));}
static void box(float x,float y,float w,float h,unsigned c){vita2d_draw_rectangle(x,y+ui_y,w,h,opacity(c));}
static void outline(float x,float y,float w,float h){x=roundf(x);y=roundf(y);w=roundf(w);h=roundf(h);box(x-2,y-2,w+4,2,WHITE);box(x-2,y+h,w+4,2,WHITE);box(x-2,y,2,h,WHITE);box(x+w,y,2,h,WHITE);}
/* Original vector geometry; no proprietary icon textures. 24-unit grid.
 * Strokes are converted to triangles in the transient GPU vertex pool. */
enum { I_INFO,I_FRIENDS,I_MAIL,I_USER,I_TROPHY,I_LIBRARY,I_SETTINGS,I_POWER,
       I_GRID,I_GAME,I_APP,I_CODE,I_CLOCK,I_STAR,I_PLUS,I_BATTERY,I_CROSS,I_CIRCLE,I_TRIANGLE,I_DOWN };
typedef struct { float x,y,k; unsigned color; vita2d_color_vertex v[768]; unsigned n; } Glyph;
static void gv(Glyph *g,float x,float y){
    if(g->n<768)g->v[g->n++]=(vita2d_color_vertex){g->x+x*g->k,g->y+y*g->k,0.5f,g->color};
}
static void stroke(Glyph *g,float x,float y,float a,float b){
    if(g->n+6>768)return;
    float dx=a-x,dy=b-y,len=sqrtf(dx*dx+dy*dy);if(len<.001f)return;
    float u=-dy*.72f/len,v=dx*.72f/len;
    gv(g,x+u,y+v);gv(g,x-u,y-v);gv(g,a+u,b+v);
    gv(g,a+u,b+v);gv(g,x-u,y-v);gv(g,a-u,b-v);
}
static void poly(Glyph *g,const float *p,int n,int closed){
    for(int i=1;i<n;i++)stroke(g,p[2*i-2],p[2*i-1],p[2*i],p[2*i+1]);
    if(closed)stroke(g,p[2*n-2],p[2*n-1],p[0],p[1]);
}
static void arc(Glyph *g,float x,float y,float r,float a,float b,int n){
    for(int i=0;i<n;i++){
        float t=a+(b-a)*i/n,u=a+(b-a)*(i+1)/n;
        stroke(g,x+r*cosf(t),y+r*sinf(t),x+r*cosf(u),y+r*sinf(u));
    }
}
static void rect_g(Glyph *g,float x,float y,float w,float h){
    float p[]={x,y,x+w,y,x+w,y+h,x,y+h};poly(g,p,4,1);
}
#include "reference_buttons.h"
#include "settings_atlas.h"
#include "social_atlas.h"
#include "pss_spinner.h"
static void glyph(int id,float x,float y,float size,unsigned color){
    if(id==I_CROSS||id==I_CIRCLE||id==I_TRIANGLE){ref_button(id==I_CROSS?RB_CROSS:id==I_CIRCLE?RB_CIRCLE:RB_TRIANGLE,x,y,size,size);return;}
    Glyph g={.x=x,.y=y+ui_y,.k=size/24.f,.color=opacity(color)};
    #define L(a,b,c,d) stroke(&g,a,b,c,d)
    #define R(a,b,c,d) rect_g(&g,a,b,c,d)
    #define O(a,b,c) arc(&g,a,b,c,0,6.2831853f,20)
    #define P(closed,...) do{const float p[]={__VA_ARGS__};poly(&g,p,sizeof(p)/sizeof(float)/2,closed);}while(0)
    switch(id){
    case I_INFO: O(12,12,9);L(12,10,12,17);L(12,6,12,7);break;
    case I_FRIENDS: O(9,7,3.4f);O(17,9,2.7f);P(0,2,20,2,17,4,13,9,12,14,13,16,17,16,20);P(0,17,14,21,15,22,19,22,20);break;
    case I_MAIL: R(2,5,20,14);P(0,2,6,12,13,22,6);break;
    case I_USER: O(12,7,4);P(0,3,21,3,18,6,14,12,12,18,14,21,18,21,21);break;
    case I_TROPHY: P(0,7,3,17,3,17,11,15,14,12,15,9,14,7,11,7,3);P(0,7,5,3,5,3,9,5,12,8,12);P(0,17,5,21,5,21,9,19,12,16,12);L(12,15,12,20);L(7,21,17,21);break;
    case I_LIBRARY: R(3,4,4,16);R(10,4,4,16);P(1,17,5,20,4,23,19,20,20);break;
    case I_SETTINGS: R(3,8,18,13);P(0,8,8,8,4,16,4,16,8);L(3,13,21,13);R(10,11,4,4);break;
    case I_POWER: arc(&g,12,12,9,-.9f,4.05f,26);L(12,2,12,12);break;
    case I_GRID: R(3,3,7,7);R(14,3,7,7);R(3,14,7,7);R(14,14,7,7);break;
    case I_GAME: P(1,4,7,8,5,16,5,20,7,23,17,21,20,18,19,15,15,9,15,6,19,3,20,1,17);L(5,10,11,10);L(8,7,8,13);O(17,9,1);O(20,12,1);break;
    case I_APP: R(3,3,18,18);L(3,8,21,8);L(6,5.5f,7,5.5f);break;
    case I_CODE: P(0,8,5,2,12,8,19);P(0,16,5,22,12,16,19);L(14,4,10,20);break;
    case I_CLOCK: O(12,12,9);P(0,12,6,12,12,17,15);break;
    case I_STAR: {float p[20];for(int i=0;i<10;i++){float a=-1.5707963f+i*.6283185f,r=i%2?4.7f:10.f;p[2*i]=12+r*cosf(a);p[2*i+1]=12+r*sinf(a);}poly(&g,p,10,1);break;}
    case I_PLUS:L(12,4,12,20);L(4,12,20,12);break;
    case I_BATTERY:R(2,7,18,10);L(22,10,22,14);break;
    case I_CROSS:L(5,5,19,19);L(19,5,5,19);break;
    case I_CIRCLE:O(12,12,8);break;
    case I_TRIANGLE:P(1,12,3,21,20,3,20);break;
    case I_DOWN:P(0,5,9,12,16,19,9);break;
    }
    #undef L
    #undef R
    #undef O
    #undef P
    if(g.n){
        vita2d_color_vertex *v=vita2d_pool_memalign(g.n*sizeof(*v),sizeof(float));
        if(v){memcpy(v,g.v,g.n*sizeof(*v));vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,v,g.n);}
    }
}
/* Smooth gradient + 4 animated translucent mesh ribbons. 9 GPU strips
 * instead of hundreds of separate line/rectangle draws each frame. */
static void gradient(float x,float y,float w,float h,unsigned a,unsigned b){
    y+=ui_y;a=opacity(a);b=opacity(b);
    vita2d_color_vertex *v=vita2d_pool_memalign(4*sizeof(*v),sizeof(float));if(!v)return;
    v[0]=(vita2d_color_vertex){x,y,.5f,a};v[1]=(vita2d_color_vertex){x+w,y,.5f,a};
    v[2]=(vita2d_color_vertex){x,y+h,.5f,b};v[3]=(vita2d_color_vertex){x+w,y+h,.5f,b};
    vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLE_STRIP,v,4);
}
/* Broad translucent curved ribbons travelling around the entire screen,
   not fixed horizontal sine waves. Four soft bands share each sampled curve. */
static void ribbon(float t,int layer,int edge,float strength){
    enum { N=41,BANDS=4 };
    (void)edge;
    if(strength<.006f)return;
    float ph=t*.112f+layer*1.45f;
    float angle=-.40f+1.18f*sinf(ph*.83f);
    float cs=cosf(angle),sn=sinf(angle);
    float cx=480+220*sinf(ph*.66f+layer*.4f)+scroll_motion*18.f;
    float cy=395-225*sinf(ph+layer*.38f);
    float width=(layer?52.f:72.f)+18.f*sinf(ph*1.31f);
    float bend=135.f+72.f*cosf(ph*.71f);
    float px[N][BANDS+1],py[N][BANDS+1],glow_at[N];
    const float offsets[]={-1.6f,-.48f,-.09f,.14f,1.0f};
    const float alphas[]={0,.12f,.88f,.44f,0};
    for(int i=0;i<N;i++){
        float u=2.f*i/(N-1)-1.f;
        float xx=u*850.f,yy=bend*u*u+26.f*sinf(u*3.2f+ph);
        float local=width*(.72f+.24f*cosf(u*2.4f+ph*.5f));
        glow_at[i]=(.72f+.28f*cosf(u*2.f-ph*.35f))*strength*(layer?.62f:1.f);
        for(int j=0;j<=BANDS;j++){
            float v=yy+offsets[j]*local;
            px[i][j]=cx+xx*cs-v*sn;py[i][j]=cy+xx*sn+v*cs;
        }
    }
    for(int j=0;j<BANDS;j++){
        vita2d_color_vertex *v=vita2d_pool_memalign(2*N*sizeof(*v),sizeof(float));if(!v)return;
        for(int i=0;i<N;i++){
            float glow=glow_at[i];
            int a=(int)(92*alphas[j]*glow),b=(int)(92*alphas[j+1]*glow);
            v[2*i]=(vita2d_color_vertex){px[i][j],py[i][j],.5f,C(38,133,245,a)};
            v[2*i+1]=(vita2d_color_vertex){px[i][j+1],py[i][j+1],.5f,C(82,186,255,b)};
        }
        vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLE_STRIP,v,2*N);
    }
}
static void backdrop(float t){
    /* Welcome has the deeper navy base seen in the reference; the home
       palette opens into brighter cobalt without resetting the wave phase. */
    gradient(0,0,960,544,C(5,75+(int)(theme_mix*4),173,255),
        C(3,10+(int)(theme_mix*33),61+(int)(theme_mix*65),255));
    gradient(0,0,960,260,C(13,102,216,38),C(5,50,161,0));
    ribbon(t,0,0,1.f);ribbon(t,1,0,.76f);
}
static const char *funcs[]={"PlayStation Plus","Notifications","Friends","Communities","Events","Messages","Party","Profile","Trophies","Settings","Power"};
static const int function_textures[]={0,1,2,9,10,3,11,-1,4,5,6};
static const int function_pages[]={5,0,1,6,7,2,8,3,4,-1,-1};
#define FUNC_COUNT 11
static const int category_icons[]={I_GRID,I_GAME,I_APP,I_CODE,I_CLOCK,I_STAR};
static void library_symbol(int category,float x,float y,float size,unsigned color){
    if(category==ALL){float v=size*.40f,step=size*.55f;for(int i=0;i<4;i++)box(x+(i%2)*step,y+(i/2)*step,v,v,color);}
    else if(category==APPLICATIONS){float v=size*.40f,step=size*.55f;for(int i=0;i<4;i++){float xx=x+(i%2)*step,yy=y+(i/2)*step;if(i==2||i==1)box(xx,yy,v,v,color);else {box(xx,yy,v,1.5,color);box(xx,yy+v-1.5,v,1.5,color);box(xx,yy,1.5,v,color);box(xx+v-1.5,yy,1.5,v,color);}}}
    else glyph(category_icons[category],x,y,size,color);
}
static void centered(float x,float y,float scale,unsigned color,const char *s){
    text(x-vita2d_pgf_text_width(font,scale,tr(s))/2.f,y,scale,color,s);
}
static void save_theme(void){
    FILE *f=fopen(DATA "/theme.cfg","w");if(f){fprintf(f,"%d %d\n",dynamic_theme,game_art);fclose(f);}
    log_event("theme motion=%d game_art=%d",dynamic_theme,game_art);
}
static void load_theme(void){
    FILE *f=fopen(DATA "/theme.cfg","r");if(f){int a,b;if(fscanf(f,"%d %d",&a,&b)==2){dynamic_theme=!!a;game_art=!!b;}fclose(f);}
}
/* Read only the NUL-terminated avatar URL field documented by ONEMenu.
 * No account identifiers, login credentials, or URLs are written to logs. */
static int avatar_url(char *url,size_t cap){
    FILE *f=fopen("ur0:user/00/np/myprofile.dat","rb");if(!f)return 0;
    if(fseek(f,0x38,SEEK_SET)){fclose(f);return 0;}
    char raw[512];size_t n=0;int ch;
    while(n+1<sizeof raw&&(ch=fgetc(f))!=EOF&&ch!=0&&ch>=33&&ch<=126)raw[n++]=(char)ch;
    fclose(f);raw[n]=0;if(!n)return 0;
    const char *p=!strncmp(raw,"https://",8)?raw+8:!strncmp(raw,"http://",7)?raw+7:NULL;
    if(!p)return 0;
    const char *hosts[]={"static-resource.np.community.playstation.net/","psn-rsc.prod.dl.playstation.net/"};
    int valid=0;
    for(int i=0;i<2;i++)if(!strncmp(p,hosts[i],strlen(hosts[i])))valid=1;
    if(!valid||strchr(p,'?')||strchr(p,'#')||strchr(p,'\\')||strstr(p,".."))return 0;
    for(const char *q=p;*q;q++)if(!isalnum((unsigned char)*q)&&!strchr("/._-%",*q))return 0;
    int len=snprintf(url,cap,"https://%s",p);return len>0&&(size_t)len<cap;
}
static unsigned url_hash(const char *p){unsigned h=2166136261u;while(*p){h^=(unsigned char)*p++;h*=16777619u;}return h;}
static int decode_avatar(const char *path){
    SceIoStat st;if(sceIoGetstat(path,&st)<0||st.st_size<=0||st.st_size>512*1024)return 0;
    png_image im;memset(&im,0,sizeof im);im.version=PNG_IMAGE_VERSION;
    if(!png_image_begin_read_from_file(&im,path)){png_image_free(&im);return 0;}
    if(!im.width||!im.height||im.width>512||im.height>512){png_image_free(&im);return 0;}
    im.format=PNG_FORMAT_RGBA;unsigned char *p=malloc(PNG_IMAGE_SIZE(im));
    if(!p||!png_image_finish_read(&im,NULL,p,0,NULL)){free(p);png_image_free(&im);return 0;}
    unsigned w=im.width,h=im.height,m=w<h?w:h;
    for(unsigned y=0;y<128;y++)for(unsigned x=0;x<128;x++)
        memcpy(avatar_rgba+((size_t)y*128+x)*4,p+((size_t)((h-m)/2+y*m/128)*w+(w-m)/2+x*m/128)*4,4);
    free(p);png_image_free(&im);return 1;
}
static atomic_int avatar_net_stage,avatar_net_rc;
static int avatar_step(int stage,int rc){atomic_store(&avatar_net_stage,stage);atomic_store(&avatar_net_rc,rc);return rc;}
static atomic_int meta_net_stage,meta_net_rc;
static int metadata_step(int stage,int rc){atomic_store(&meta_net_stage,stage);atomic_store(&meta_net_rc,rc);return rc;}
static atomic_flag http_lock=ATOMIC_FLAG_INIT;
static int fetch_resource_inner(const char *url,const char *dest,atomic_int *cancel,size_t limit,int avatar){
    int ni=0,si=0,hi=0,t=-1,c=-1,r=-1,result=-10;
    void *mem=malloc(1024*1024);FILE *f=NULL;
    if(!mem)return -11;
    if(sceSysmoduleLoadModule(SCE_SYSMODULE_NET)<0)goto done;
    SceNetInitParam np={0};np.memory=mem;np.size=1024*1024;
    if(sceNetInit(&np)<0)goto done;
    ni=1;
    if(sceSysmoduleLoadModule(SCE_SYSMODULE_SSL)<0)goto done;
    if(sceSslInit(512*1024)<0)goto done;
    si=1;
    if(sceSysmoduleLoadModule(SCE_SYSMODULE_HTTP)<0||sceSysmoduleLoadModule(SCE_SYSMODULE_HTTPS)<0)goto done;
    if(sceHttpInit(512*1024)<0)goto done;
    hi=1;
    result=sceHttpsEnableOption(SCE_HTTPS_FLAG_SERVER_VERIFY|SCE_HTTPS_FLAG_CN_CHECK|SCE_HTTPS_FLAG_NOT_AFTER_CHECK|SCE_HTTPS_FLAG_NOT_BEFORE_CHECK|SCE_HTTPS_FLAG_KNOWN_CA_CHECK);
    if(result<0)goto done;
    t=sceHttpCreateTemplate("VitaOrbis/0.0.20 (https://github.com/joaopedr00000/MyShell-PS4theme)",SCE_HTTP_VERSION_1_1,0);if(t<0){result=t;goto done;}
    #define NETSTEP(stage,call) (avatar?avatar_step(stage,(call)):metadata_step(stage,(call)))
    /* Configure per-request after connection creation. No auto redirect, auth or cookies. */
    if(atomic_load(cancel)){result=-13;goto done;}
    c=sceHttpCreateConnectionWithURL(t,url,0);if(c<0){result=c;goto done;}
    r=sceHttpCreateRequestWithURL(c,SCE_HTTP_METHOD_GET,url,0);if(r<0){result=r;goto done;}
    if((result=NETSTEP(1,sceHttpSetAutoRedirect(r,0)))<0)goto done;
    /* No auth credentials are configured; retain no-auth default if setter is unsupported. */
    NETSTEP(2,sceHttpSetAuthEnabled(r,0));
    /* Cookie engine is not initialized, no cookie jar or cookie headers are used. */
    NETSTEP(3,sceHttpSetResolveTimeOut(r,3000000));
    NETSTEP(4,sceHttpSetResolveRetry(r,1));
    if((result=NETSTEP(5,sceHttpSetConnectTimeOut(r,4000000)))<0)goto done;
    if((result=NETSTEP(6,sceHttpSetSendTimeOut(r,4000000)))<0)goto done;
    if((result=NETSTEP(7,sceHttpSetRecvTimeOut(r,4000000)))<0)goto done;
    result=NETSTEP(8,sceHttpSendRequest(r,NULL,0));if(result<0)goto done;
    int code=0;int status_rc=sceHttpGetStatusCode(r,&code);if(status_rc<0||code!=200){NETSTEP(9,status_rc<0?status_rc:code);result=status_rc<0?status_rc:-14;goto done;}
    f=fopen(dest,"wb");if(!f){result=-15;goto done;}
    unsigned char buf[4096];size_t size=0;uint64_t started=ticks();
    for(;;){
        if(atomic_load(cancel)||ticks()-started>20000000){result=-16;break;}
        int n=sceHttpReadData(r,buf,sizeof buf);if(n<0){result=n;break;}
        if(!n){result=size?0:-17;break;}
        if(size+(size_t)n>limit||fwrite(buf,1,n,f)!=(size_t)n){result=-18;break;}size+=n;
    }
done:
    if(f&&fclose(f))result=-19;
    if(r>=0)sceHttpDeleteRequest(r);if(c>=0)sceHttpDeleteConnection(c);if(t>=0)sceHttpDeleteTemplate(t);
    if(hi)sceHttpTerm();if(si)sceSslTerm();if(ni)sceNetTerm();free(mem);
    if(result!=0)sceIoRemove(dest);
    return result;
    #undef NETSTEP
}
static int fetch_resource(const char *url,const char *dest,atomic_int *cancel,size_t limit,int avatar){
    while(atomic_flag_test_and_set(&http_lock)){if(atomic_load(cancel))return -13;sceKernelDelayThread(20000);}
    int rc=atomic_load(cancel)?-13:fetch_resource_inner(url,dest,cancel,limit,avatar);
    atomic_flag_clear(&http_lock);return rc;
}
static int fetch_avatar(const char *url,const char *dest){return fetch_resource(url,dest,&avatar_cancel,512*1024,1);}

static int avatar_worker(SceSize n,void *arg){
    (void)n;(void)arg;
    if(decode_avatar(DATA "/avatar.png")){atomic_store(&avatar_result,2);return 0;}
    char url[520],cache[128],tmp[144];
    int rc=-2;
    for(int attempt=0;attempt<3&&!atomic_load(&avatar_cancel);attempt++){
        if(avatar_url(url,sizeof url)){
            snprintf(cache,sizeof cache,DATA "/avatar-%08X.png",url_hash(url));
            if(decode_avatar(cache)){atomic_store(&avatar_result,3);return 0;}
            snprintf(tmp,sizeof tmp,"%s.tmp",cache);
            rc=fetch_avatar(url,tmp);
            log_event("avatar download attempt=%d rc=%08X",attempt+1,(unsigned)rc);
            if(!rc&&decode_avatar(tmp)){
                sceIoRemove(cache);if(sceIoRename(tmp,cache)<0)sceIoRemove(tmp);
                atomic_store(&avatar_result,4);return 0;
            }
            sceIoRemove(tmp);
        }else log_event("avatar native profile URL unavailable attempt=%d",attempt+1);
        if(attempt<2)for(int i=0;i<20&&!atomic_load(&avatar_cancel);i++)sceKernelDelayThread(100000);
    }
    atomic_store(&avatar_result,-2);return 0;
}
static uint64_t avatar_retry_at;
static int avatar_retries;
static void avatar_start(void){
    if(avatar_thread>=0||avatar_tex)return;
    atomic_store(&avatar_result,0);
    avatar_thread=start_worker("orbisAvatar",avatar_worker);
    if(avatar_thread<0){atomic_store(&avatar_result,-2);avatar_retry_at=ticks()+15000000ULL;}
    log_event("avatar worker=%08X",(unsigned)avatar_thread);flush_log();
}
static void avatar_poll(void){
    int res=atomic_load(&avatar_result);
    if(!res)return;
    if(avatar_thread>=0){sceKernelWaitThreadEnd(avatar_thread,NULL,NULL);sceKernelDeleteThread(avatar_thread);avatar_thread=-1;}
    if(res>0&&!avatar_tex){
        ArtJob a={0};a.w=128;a.h=128;a.pixels=avatar_rgba;
        avatar_tex=upload_art(&a);
    }
    if(!avatar_tex&&avatar_retry_at==0)avatar_retry_at=ticks()+15000000ULL;
    if(res!=-3){
        log_event("avatar result=%08X texture=%d net_stage=%d net_rc=%08X",(unsigned)res,!!avatar_tex,atomic_load(&avatar_net_stage),(unsigned)atomic_load(&avatar_net_rc));
        atomic_store(&avatar_result,-3);
    }
    if(!avatar_tex&&avatar_retries<2&&ticks()>=avatar_retry_at){avatar_retries++;avatar_retry_at=0;avatar_start();}
}
static void avatar_resume(void){
    if(!avatar_tex&&avatar_thread<0){avatar_retries=0;avatar_retry_at=0;avatar_start();}
}
static void avatar_shutdown(void){
    atomic_store(&avatar_cancel,1);
    if(avatar_thread>=0){sceKernelWaitThreadEnd(avatar_thread,NULL,NULL);sceKernelDeleteThread(avatar_thread);avatar_thread=-1;}
}
static int social_worker(SceSize args,void *arg){
    (void)args;(void)arg;
    int np=sceSysmoduleLoadModule(SCE_SYSMODULE_NP);
    int basic=sceSysmoduleLoadModule(SCE_SYSMODULE_NP_BASIC);
    int np_loaded=sceSysmoduleIsLoaded(SCE_SYSMODULE_NP),basic_loaded=sceSysmoduleIsLoaded(SCE_SYSMODULE_NP_BASIC);
    log_event("presence modules np=%08X loaded=%08X basic=%08X loaded=%08X",(unsigned)np,(unsigned)np_loaded,(unsigned)basic,(unsigned)basic_loaded);
    /* Probe existing service only: no unverified init ABI, no login or mutation. */
    while(!atomic_load(&social_stop)){
        int state=-1,count=-1,entries_rc=-1;SceSize received=0;
        int sr=(np>=0||np_loaded==0)?sceNpGetServiceState(&state):np;
        if(np>=0||np_loaded==0)account_name_psn();
        /* Publish presence before friend list requests, which can be slow. */
        atomic_store(&social_state,sr>=0?state:-1);atomic_store(&social_state_rc,sr);atomic_fetch_add(&social_ready,1);
        int cr=(basic>=0||basic_loaded==0)?sceNpBasicGetFriendListEntryCount(&count):basic;
        if(cr>=0&&count>0&&count<=2000){
            if(!atomic_load(&friend_snapshot)){
                friend_pending_count=0;
                for(unsigned offset=0;offset<(unsigned)count&&offset<FRIEND_LIMIT;){
                    SceNpId ids[16]={0};SceSize got=0;
                    unsigned take=(unsigned)count-offset;if(take>16)take=16;if(take>FRIEND_LIMIT-offset)take=FRIEND_LIMIT-offset;
                    entries_rc=sceNpBasicGetFriendListEntries(offset,ids,take,&got);
                    if(entries_rc<0||!got||got>take)break;
                    for(unsigned j=0;j<got;j++){
                        const char *name=(const char*)ids[j].onlineId.data;
                        size_t n=strnlen(name,sizeof ids[j].onlineId.data);
                        if(account_name_valid(name,n)){memcpy(friend_pending[friend_pending_count],name,n);friend_pending[friend_pending_count++][n]=0;}
                    }
                    offset+=got;received+=got;
                    if(got<take)break;
                }
                atomic_store(&friend_snapshot,entries_rc>=0?1:2);
            }
        }else if(!atomic_load(&friend_snapshot)){
            friend_pending_count=0;atomic_store(&friend_snapshot,cr>=0&&count==0?1:2);
        }
        atomic_store(&social_state,sr>=0?state:-1);atomic_store(&social_state_rc,sr);
        atomic_store(&social_count,cr>=0&&count>=0&&count<=2000?count:-1);atomic_store(&social_count_rc,cr);
        atomic_store(&social_entries_rc,entries_rc);atomic_store(&social_entries,received);
        atomic_fetch_add(&social_ready,1);
        for(int i=0;i<100&&!atomic_load(&social_stop);i++)sceKernelDelayThread(100000);
    }
    return 0;
}
static void social_start(void){social_thread=start_worker("orbisSocial",social_worker);}
static void social_poll(void){
    static int name_applied=0;if(!name_applied&&atomic_load(&account_name_ready)){memcpy(player_name,account_name_pending,sizeof player_name);name_applied=1;log_event("PSN online display name read successfully");}
    int snap=atomic_load(&friend_snapshot);
    if(snap){friend_display_count=friend_pending_count;memcpy(friend_names,friend_pending,sizeof friend_names);friend_status=snap==1?0:-1;atomic_store(&friend_snapshot,0);}
    static int last=0;int n=atomic_load(&social_ready);if(!n||n==last)return;last=n;
    log_event("social probe state=%d state_rc=%08X total=%d count_rc=%08X entries_rc=%08X received=%d",atomic_load(&social_state),(unsigned)atomic_load(&social_state_rc),atomic_load(&social_count),(unsigned)atomic_load(&social_count_rc),(unsigned)atomic_load(&social_entries_rc),atomic_load(&social_entries));
}
static void social_shutdown(void){
    atomic_store(&social_stop,1);
    if(social_thread>=0){sceKernelWaitThreadEnd(social_thread,NULL,NULL);sceKernelDeleteThread(social_thread);social_thread=-1;}
}
static void ui_load(void){
    ref_buttons_load();settings_atlas_load();social_atlas_load();pss_spinner_load();
    store_tile_tex=vita2d_load_PNG_file("app0:/ui/icons/store_tile.png");
    news_tile_tex=vita2d_load_PNG_file("app0:/ui/icons/news_tile.png");
    if(store_tile_tex)vita2d_texture_set_filters(store_tile_tex,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    if(news_tile_tex)vita2d_texture_set_filters(news_tile_tex,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    int loaded=0;
    for(int i=0;i<20;i++){
        char p[100];snprintf(p,sizeof p,"app0:/ui/icons/%s.png",ui_names[i]);
        ui_tex[i]=vita2d_load_PNG_file(p);
        if(ui_tex[i]){vita2d_texture_set_filters(ui_tex[i],SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);loaded++;}
    }
    log_event("ui textures=%d/20",loaded);
}
static void ui_free(void){pss_spinner_free();ref_buttons_free();if(settings_atlas)vita2d_free_texture(settings_atlas);if(social_atlas)vita2d_free_texture(social_atlas);if(store_tile_tex)vita2d_free_texture(store_tile_tex);if(news_tile_tex)vita2d_free_texture(news_tile_tex);for(int i=0;i<4;i++)if(loading_tex[i])vita2d_free_texture(loading_tex[i]);for(int i=0;i<20;i++)if(ui_tex[i])vita2d_free_texture(ui_tex[i]);}
static void ui_icon(int id,float x,float y,float size){
    if(ui_tex[id])fit_art(ui_tex[id],x,y,size,size,0);
    else {const char *fallback[]={"+","i","Friends","Msg","Trophy","Settings","Power","","Library","Communities","Events","Party","L","R","Gallery","Store","What’s New","WWW","Media","Playroom"};if(id!=7)centered(x+size/2,y+size*.75f,.62f,WHITE,fallback[id]);}
}
#include "metadata.h"
static void load_spinner(void){
    for(int i=0;i<4;i++){char p[80];snprintf(p,sizeof p,"app0:/ui/icons/loading%d.png",i);loading_tex[i]=vita2d_load_PNG_file(p);}
}
static void user_footer(float y){
    float x=710;
    if(profile==1&&avatar_tex)fit_art(avatar_tex,x,y+4,24,24,1);
    else glyph(I_USER,x,y+4,24,LIGHT);
    const char *name=profile==2?tr("Guest"):profile==0?tr("New User"):player_name;
    float scale=.76f;while(scale>.56f&&vita2d_pgf_text_width(font,scale,name)>164)scale-=.04f;
    text(x+30,y+23,scale,WHITE,name);
    float nx=x+36+vita2d_pgf_text_width(font,scale,name);
    if(nx<930)ui_icon(0,nx,y+7,15);
}
/* Measure translated PGF text before placing adjacent controls. */
static float ui_fit_scale(const char *label,float scale,float width){
    float tw=vita2d_pgf_text_width(font,scale,tr(label));
    if(tw>width&&tw>0)scale*=width/tw;
    return scale;
}
static void ui_fit_text(float x,float y,float scale,float width,unsigned c,const char *label){
    text(x,y,ui_fit_scale(label,scale,width),c,label);
}
typedef struct {int icon;const char *label;unsigned action;float x,w,scale,end;} FooterHint;
enum {FOOT_APP,FOOT_FOLDER,FOOT_SETTINGS,FOOT_SOCIAL,FOOT_FRIENDS};
static int footer_layout(int type,FooterHint h[3]){
    int n=0;float x=type==FOOT_SETTINGS?42:type==FOOT_SOCIAL||type==FOOT_FRIENDS?55:54;
    float sc=type==FOOT_SOCIAL||type==FOOT_FRIENDS?.76f:.80f;
    if(type!=FOOT_FOLDER)h[n++]=(FooterHint){RB_CROSS,"Enter",SCE_CTRL_CROSS,0,18,sc,0};
    if(type>=FOOT_SETTINGS)h[n++]=(FooterHint){RB_CIRCLE,"Back",SCE_CTRL_CIRCLE,0,18,sc,0};
    if(type==FOOT_APP||type==FOOT_FOLDER||type==FOOT_FRIENDS)h[n++]=(FooterHint){RB_START,"Options Menu",SCE_CTRL_START,0,35,sc,0};
    /* Keep the original English anchors when possible; longer translations
       push the next hint right, never into the profile region. */
    float total=0;for(int i=0;i<n;i++){h[i].w=gfx_size(h[i].w);total+=h[i].w+4+vita2d_pgf_text_width(font,sc,tr(h[i].label))+18;}
    if(total>630-x){float fixed=0;for(int i=0;i<n;i++)fixed+=h[i].w+22;sc*=fmaxf(.35f,(630-x-fixed)/fmaxf(1,total-fixed));}
    for(int i=0;i<n;i++){
        float anchor=x;
        if(i==1)anchor=fmaxf(anchor,type==FOOT_SETTINGS?126:type==FOOT_APP?132:132);
        if(i==2)anchor=fmaxf(anchor,206);
        h[i].x=anchor;h[i].scale=sc;
        h[i].end=anchor+h[i].w+4+vita2d_pgf_text_width(font,sc,tr(h[i].label));
        x=h[i].end+18;
    }return n;
}
static void footer_hints_draw(int type,float y,float baseline){
    FooterHint h[3];int n=footer_layout(type,h);
    for(int i=0;i<n;i++){
        int start=h[i].icon==RB_START;
        ref_button(h[i].icon,h[i].x,y+(start?7:5),h[i].w,gfx_size(start?13:18));
        if(start)centered(h[i].x+h[i].w/2,y+17,.46f,WHITE,"START");
        text(h[i].x+h[i].w+4,y+baseline,h[i].scale,WHITE,h[i].label);
    }
}
static unsigned footer_hint_hit(int type,float x){
    FooterHint h[3];int n=footer_layout(type,h);
    for(int i=0;i<n;i++)if(x>=h[i].x-5&&x<=h[i].end+6)return h[i].action;
    return 0;
}
static int clock_12h;
static void clock_config(int save){
    if(!save){FILE *f=fopen(DATA "/clock.cfg","r");if(f){int v=24;if(fscanf(f,"%d",&v)==1)clock_12h=v==12;fclose(f);}return;}
    FILE *f=fopen(DATA "/clock.cfg.tmp","w");if(!f){log_event("clock preference write failed");return;}
    int ok=fprintf(f,"%d\n",clock_12h?12:24)>0;if(fclose(f))ok=0;
    if(ok){if(sceIoRename(DATA "/clock.cfg.tmp",DATA "/clock.cfg")<0){sceIoRemove(DATA "/clock.cfg");if(sceIoRename(DATA "/clock.cfg.tmp",DATA "/clock.cfg")<0)log_event("clock preference rename failed");}}
    else sceIoRemove(DATA "/clock.cfg.tmp");
}
static void vita_local_clock(char *out,size_t n){
    SceDateTime dtm={0};
    if(sceRtcGetCurrentClockLocalTime(&dtm)==0&&dtm.hour<24&&dtm.minute<60){
        if(clock_12h)snprintf(out,n,"%u:%02u %s",(unsigned)(dtm.hour%12?dtm.hour%12:12),(unsigned)dtm.minute,dtm.hour>=12?"PM":"AM");
        else snprintf(out,n,"%02u:%02u",(unsigned)dtm.hour,(unsigned)dtm.minute);
    }else snprintf(out,n,"--:--");
}
static void shoulder_hint(float x,float y,const char *key,const char *label){
    int id=key[0]=='L'?12:13;
    if(ui_tex[id])fit_art(ui_tex[id],x,y+6,gfx_size(32),gfx_size(18),0);
    else centered(x+16,y+20,.70f,WHITE,key);
    ui_fit_text(x+gfx_size(39),y+21,.72f,162,WHITE,label);
}
static void draw_home_footer(void){
    /* Draw after the home cards/details so the footer sits over the content.
       Keep the settings/social footers completely independent. */
    if(zone!=HOME&&zone!=DETAILS)return;
    if(ref_page||ref_notice||folder_mode||option_open||launch_pending>=0)return;
    /* The collection owns the lower title strip; do not overlay footer hints. */
    if(zone==HOME&&home_collection(selected)!=-1)return;
    if(app_footer_mix>.001f){
        float a=ui_alpha,m=smooth01(app_footer_mix);
        float y=544-68*m;ui_alpha=a*m;
        box(0,y,960,1,C(150,200,255,110));
        footer_hints_draw(app_footer_kind==1?FOOT_APP:FOOT_FOLDER,y,20);
        /* Real profile, with no unverified subscription badge. */
        if(profile==1&&avatar_tex)fit_art(avatar_tex,710,y+3,24,24,1);
        else glyph(I_USER,710,y+3,24,LIGHT);
        const char *name=profile==2?tr("Guest"):profile==0?tr("New User"):player_name;
        float sc=.80f;while(sc>.52f&&vita2d_pgf_text_width(font,sc,name)>183)sc-=.04f;
        text(739,y+20,sc,WHITE,name);
        ui_alpha=a;return;
    }
    if(zone!=HOME)return;
    if(footer_mix<=.001f)return;
    float a=ui_alpha,m=smooth01(footer_mix);ui_alpha*=m;
    float y=544-64*m;
    box(0,y,960,1,C(150,200,255,110));
    shoulder_hint(54,y,"L","To the Left End");shoulder_hint(265,y,"R","To the Right End");user_footer(y);
    if(zone==HOME&&footer_age<2.5f&&atomic_load(&loader_state)!=0){
        for(int i=0;i<4;i++){
            float pulse=.5f+.5f*sinf(footer_age*9.f-i*1.55f),sz=7.f+6.f*pulse;
            ui_alpha=a*m*(.22f+.78f*pulse);
            int shape=((int)(footer_age*3.0f)+i)%4;
            if(loading_tex[shape])fit_art(loading_tex[shape],454+i*17-sz/2,415-sz/2,sz,sz,0);
            else ref_button(shape==0?RB_SQUARE:shape==1?RB_TRIANGLE:shape==2?RB_CROSS:RB_CIRCLE,454+i*17-sz/2,415-sz/2,sz,sz);
        }
    }
    ui_alpha=a;
}
static long long trophy_home_total=-1;
static void presence_dot(float x,float y){
    if(profile!=1)return;
    int online=atomic_load(&social_ready)>0&&atomic_load(&social_state_rc)>=0&&atomic_load(&social_state)==3;
    /* A hollow neutral marker is visible even when the service is unavailable;
       blue fill is reserved for the observed online state. */
    vita2d_draw_fill_circle(x,y+ui_y,4,opacity(online?C(139,211,255,255):C(155,182,213,220)));
    vita2d_draw_fill_circle(x,y+ui_y,2.5f,opacity(online?C(61,158,239,255):C(16,67,143,255)));
}
static void topbar(void){
    char clock[32];vita_local_clock(clock,sizeof clock);
    

    ui_icon(0,58,21,gfx_size(25));ui_icon(1,101,21,gfx_size(25));
    ui_icon(2,355,20,gfx_size(29));
    /* ONLINE is state 3; signed-in alone is not an online claim. */
    presence_dot(405,34);
    if(profile==1&&avatar_tex)fit_art(avatar_tex,415,19,30,30,1);else glyph(I_USER,415,23,25,WHITE);
    text(451,44,.76,WHITE,profile==2?"Guest":profile==0?"New User":player_name);
    ui_icon(4,650,25,gfx_size(22));
    if(profile==1&&trophy_home_total>=0){char total[32];snprintf(total,sizeof total,"%lld",trophy_home_total);text(677,44,.68f,WHITE,total);}

    text(910-vita2d_pgf_text_width(font,1.f,clock),44,1,WHITE,clock);
}
static void brand_draw(float alpha){
    unsigned tint=opacity(C(255,255,255,(int)(255*fminf(1.f,alpha))));
    if(welcome_logo){
        float k=238.f/vita2d_texture_get_width(welcome_logo);
        vita2d_draw_texture_tint_scale(welcome_logo,52,31+ui_y,k,k,tint);
    }else text(55,79,1.75f,C(255,255,255,(int)(255*alpha)),"PS VITA");
}
static void welcome_draw(void){
    float t=welcome_age;
    if(t<8.2f){
        box(0,0,960,544,C(2,3,27,255));
        if(t<4.5f){
            float a=smooth01(t/.55f)*(1.f-smooth01((t-3.8f)/.7f));
            if(boot_logo){float h=100,w=h*vita2d_texture_get_width(boot_logo)/vita2d_texture_get_height(boot_logo);vita2d_draw_texture_tint_scale(boot_logo,480-w/2,272-h/2,w/vita2d_texture_get_width(boot_logo),h/vita2d_texture_get_height(boot_logo),C(255,255,255,(int)(255*a)));}
            else centered(480,280,1.6f,C(255,255,255,(int)(255*a)),"PlayStation");
        }else{
            float a=smooth01((t-4.5f)/.45f)*(1.f-smooth01((t-7.55f)/.65f));
            const char *msg="See important health and safety warnings in the Settings menu.";
            float sc=.98f;while(sc>.65f&&vita2d_pgf_text_width(font,sc,tr(msg))>890)sc-=.03f;
            centered(480,278,sc,C(255,255,255,(int)(255*a)),msg);
        }
        return;
    }
    float age=t-8.2f,m=smooth01((age-.2f)/.85f),a=smooth01(age/.35f);
    if(!shared_intro_brand){if(welcome_logo){float w=238,h=w*vita2d_texture_get_height(welcome_logo)/vita2d_texture_get_width(welcome_logo);float x=480-w/2+(52-(480-w/2))*m,y=272-h/2+(31-(272-h/2))*m;vita2d_draw_texture_tint_scale(welcome_logo,x,y,w/vita2d_texture_get_width(welcome_logo),h/vita2d_texture_get_height(welcome_logo),opacity(C(255,255,255,(int)(255*a))));}
    else {float x=400+(55-400)*m,y=280+(79-280)*m;text(x,y,1.75f,C(255,255,255,(int)(255*a)),"PS VITA");}}
    float f=smooth01((age-1.05f)/.35f);
    centered(480,252,1.05f,C(255,255,255,(int)(255*f)),"Welcome Back to PlayStation");
    centered(480,291,.80f,C(255,255,255,(int)(255*f)),"Press the X button to use the device.");
}
static void login_draw(void){
    if(!shared_intro_brand)brand_draw(1.f);
    centered(480,138,1.03f,WHITE,"Who is using this console?");
    const char *names[]={"New User",player_name,"Guest"};
    for(int i=0;i<3;i++){
        float k=profile_scale[i],sz=gfx_size(126+16*k),x=480+(i-1)*gfx_size(172)-sz/2,y=237-(sz-126)/2;
        gradient(x,y,sz,sz,C(47,141,219,200),C(12,57,134,220));
        if(i==1&&avatar_tex)fit_art(avatar_tex,x,y,sz,sz,1);else glyph(i==0?I_PLUS:I_USER,x+sz*.265f,y+sz*.265f,sz*.47f,WHITE);
        float a=ui_alpha;ui_alpha*=.8f+.2f*k;
        centered(x+sz/2,y+sz+23,.82f,WHITE,names[i]);ui_alpha=a;
        if(i==profile){outline(x,y,sz,sz+30);gradient(x,y+sz,sz,30,C(47,136,219,120),C(12,57,134,80));centered(x+sz/2,y+sz+22,.82f,WHITE,names[i]);}
    }
}
static const char *system_names[]={"Library","Capture Gallery","PlayStation Store","What's New","Internet Browser","Media Player","The Playroom","TV & Video","PlayStation Now","Create New"};
static const int system_icons[]={8,14,15,16,17,18,19,18,15,8};
static void folder_tile(int f,float x,float y,float size);
static const char *item_name(int ix){int f=folder_index(ix);return f>=0?folders[f].name:ix<count?apps[ix].name:ix-count<=SYS_CREATE_FOLDER?system_names[ix-count]:"";}
static void tile(int ix,float x,float y,float size,int active){
    x=roundf(x);y=roundf(y);size=roundf(size);
    if(ix<0||size<1)return;
    if(ix<count){
        vita2d_texture *tex=icon_for(ix);
        if(tex){box(x,y,size,size,C(19,65,139,255));float tw=vita2d_texture_get_width(tex),th=vita2d_texture_get_height(tex);
            /* Full square cards: no letterboxing; wide LiveArea fallbacks stretch. */
            if(tw>0&&th>0)vita2d_draw_texture_tint_scale(tex,x,y+ui_y,size/tw,size/th,opacity(0xffffffffu));
        }
        else {gradient(x,y,size,size,C(29,97,178,255),C(10,43,104,255));glyph(apps[ix].kind==GAMES?I_GAME:I_APP,x+size*.25f,y+size*.19f,size*.5f,WHITE);centered(x+size/2,y+size*.84f,.64,WHITE,apps[ix].id);}
        if(apps[ix].favorite){box(x+size-26,y+3,23,23,C(4,29,78,180));glyph(I_STAR,x+size-24,y+5,19,C(248,221,132,255));}
    }else if(folder_index(ix)>=0){folder_tile(folder_index(ix),x,y,size);
    }else {
        int id=ix-count;gradient(x,y,size,size,C(29,97,178,255),C(10,43,104,255));if(id==SYS_STORE&&store_tile_tex)fit_art(store_tile_tex,x,y,size,size,1);else if(id==SYS_NEWS&&news_tile_tex)fit_art(news_tile_tex,x,y,size,size,1);else if(id>=0&&id<=SYS_CREATE_FOLDER)ui_icon(system_icons[id],x+size*.17f,y+size*.17f,size*.66f);
    }
    if(active&&(ix==count+SYS_NEWS||home_collection(ix)!=-1)){
        float h=roundf(size*.22f);box(x,y+size,size,h,C(5,76,191,255));
        outline(x,y,size,size+h);
        float cx=x+size*.5f,cy=y+size+h*.47f;
        ref_button(RB_DOWN,cx-7,cy-9,14,18);
    }else if(active){
        float h=roundf(size*.22f);outline(x,y,size,size+h);
        box(x,y+size,size,h,C(5,76,191,255));
        centered(x+size/2,y+size+h*.70f,.78,WHITE,folder_index(ix)>=0?"Open":"Start");
    }
}
static void news_preview(void);
/* Friends focus preview from supplied 1152x502 crop. This API currently returns
 * actual friend names only. Never promote unverified friends to online. */
static void friends_focus_preview(void){
    float a=ui_alpha,m=smooth01(function_scale[2])*function_mix;
    if(m<.01f)return;
    ui_alpha=a*m;
    text(94,66,.84f,LIGHT,"Friends");
    if(profile!=1||friend_status!=0||friend_display_count<=0){
        centered(486,183,.85f,LIGHT,profile!=1?"Sign in to view friends":friend_status!=0?"Native data unavailable":"No friends");
        ui_alpha=a;return;
    }
    int n=friend_display_count<3?friend_display_count:3;
    for(int i=0;i<n;i++){
        float x=222,y=88+72*i+(1-m)*13;
        ui_alpha=a*m*(i==2?.40f:1.f);
        box(x,y,529,66,C(26,83,161,98));
        unsigned edge=C(186,220,255,130);
        box(x,y,529,1,edge);box(x,y+65,529,1,edge);
        box(x,y,1,66,edge);box(x+528,y,1,66,edge);
        box(x+1,y+1,64,64,C(7,28,80,110));
        ui_icon(2,x+17,y+17,31);
        text(x+74,y+23,.94f,WHITE,friend_names[i]);
        /* Presence, trophy level, avatar and rich presence are intentionally absent
         * until the relevant native interfaces are verified. */
    }
    ui_alpha=a;
}
static void home_draw(void){
    float a=ui_alpha;
    ui_alpha=a*(1.f-function_mix);if(ui_alpha>.015f)topbar();ui_alpha=a;
    /* Reference 32-34s: all eleven slots share one baseline, selected
       icon doubles in size, label below, clock remains in the corner. */
    if(function_mix>.015f){
        ui_alpha=a*function_mix;
        char clock[32];vita_local_clock(clock,sizeof clock);
        
        text(910-vita2d_pgf_text_width(font,.92f,clock),57,.92f,WHITE,clock);
        for(int i=0;i<FUNC_COUNT;i++){
            float cx=85.f+79.f*i,cy=function_y;
            float q=function_scale[i],sz=gfx_size(25.f+24.f*q);
            ui_alpha=a*function_mix*(.52f+.48f*q);
            if(i==7){
                if(profile==1&&avatar_tex)fit_art(avatar_tex,cx-sz/2,cy-sz/2,sz,sz,1);
                else glyph(I_USER,cx-sz/2,cy-sz/2,sz,LIGHT);
                presence_dot(cx-sz/2-9,cy);
            }else ui_icon(function_textures[i],cx-sz/2,cy-sz/2,sz);
            if(zone==FUNCTIONS&&i==function){
                ui_alpha=a*function_mix*smooth01(focus_age/.16f);
                float label_w=vita2d_pgf_text_width(font,.72f,tr(funcs[i]));
                float lx=fmaxf(12.f,fminf(948.f-label_w,cx-label_w/2));
                text(lx,cy+52,.72f,WHITE,funcs[i]);
            }
        }
        ui_alpha=a;
        if(zone==FUNCTIONS&&function==2)friends_focus_preview();
    }
    if(zone==DETAILS&&selected==count+SYS_NEWS){if(page_age>=.36f)news_preview();ui_alpha=a;return;}
    ui_alpha=a*(1.f-.43f*function_mix)*(1.f-function_mix*smooth01(function_scale[2]));
    vita2d_set_clip_rectangle(0,64,960,544);vita2d_enable_clipping();
    for(int i=0;i<=home_count;i++){
        float size=tile_size[i],x=72+tile_x[i]-scroll;
        if(x+size<0||x>960)continue;
        if(i==home_pos&&option_mix>.002f&&!option_library)continue;
        tile(i<home_count?home_items[i]:count,x,content_y,size,i==home_pos&&zone!=FUNCTIONS&&!folder_inline());
    }
    vita2d_disable_clipping();ui_alpha=a;
    /* Collections own their title strip; never draw the normal Home title
       over a child tile or over its Start button. */
    if(zone!=FUNCTIONS&&!(zone==HOME&&home_collection(selected)!=-1)){
        const char *name=item_name(selected);
        float sx=72+tile_x[home_pos]-scroll+tile_size[home_pos]+12;
        float sy=content_y+tile_size[home_pos]+tile_size[home_pos]*.18f;
        float scale=1.12f,avail=950-fmaxf(72,sx);
        if(avail<120){sx=72;sy=content_y+tile_size[home_pos]+gfx_size(52);avail=870;}
        float measured=vita2d_pgf_text_width(font,scale,tr(name));if(measured>avail&&measured>0)scale=fmaxf(.63f,scale*avail/measured);
        ui_alpha=a*smooth01(focus_age/.16f)*(1.f-function_mix)*(1.f-option_mix);
        vita2d_set_clip_rectangle(0,64,960,544);vita2d_enable_clipping();
        text(sx,sy,scale,WHITE,name);vita2d_disable_clipping();
        if(zone==DETAILS&&selected<count){
            float dy=content_y+tile_size[home_pos]+65;
            gradient(72,dy,816,184,C(5,26,75,150),C(5,26,75,80));
            text(91,dy+32,.96,WHITE,"Information");
            meta_draw(selected,91,dy+54,770,5,0);
        }
        ui_alpha=a;
    }
    if(zone==DETAILS&&selected==count+SYS_NEWS&&page_age>=.36f)news_preview();
    if(zone==HOME&&home_collection(selected)!=-1)folder_home_draw();

}
#include "rtl_io.h"
#include "rtl_manager.h"
/* Lock only short PS-to-LiveArea action, not power or quick-menu lock bits.
 * Release before dispatch or explicit Exit. No plugin change or kernel hook. */
static int launcher_ps_locked;
static void launcher_ps_lock(void){
    if(launcher_ps_locked)return;
    int rc=sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN_2);
    launcher_ps_locked=rc>=0;
    log_event("launcher PS lock rc=%08X active=%d",(unsigned)rc,launcher_ps_locked);flush_log();
}
static void launcher_ps_unlock(void){
    if(!launcher_ps_locked)return;
    int rc=sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN_2);
    log_event("launcher PS unlock rc=%08X",(unsigned)rc);flush_log();
    launcher_ps_locked=0;
}

static const char *settings_groups[]={"Health and safety","Network","Themes","Sound and Screen","Language","System",NULL,NULL,NULL,"Date and Time"};
/* Keep settings_group indices unchanged; presentation order is independent. */
/* Only settings with a working local action or real read-only data remain. */
#define SETTINGS_MENU_N 9
static const int settings_map[SETTINGS_MENU_N]={0,1,7,8,3,2,9,4,5};
static int settings_social_return;
static const char *settings_menu_names[SETTINGS_MENU_N]={"Health and safety","Network","Notifications","Users","Sound and Screen","Themes","Date and Time","Language","System"};
static void settings_menu_icon(int i,float x,float y){static const int sprites[]={1,4,5,6,11,12,18,19,21};settings_sprite(sprites[i],x,y,gfx_size(26));}
static float settings_list_scroll;
/* Settings reference: 1352x782 -> 960x544, footer separator y=486.
 * Keep it independent from the transient home footer and within the safe area. */
static void settings_ref_footer(void){
    box(0,486,960,1,C(157,203,255,86));
    footer_hints_draw(FOOT_SETTINGS,486,21);
    float x=750;
    if(profile==1&&avatar_tex)fit_art(avatar_tex,x,488,27,27,1);
    else glyph(I_USER,x,488,27,LIGHT);
    const char *name=profile==2?tr("Guest"):profile==0?tr("New User"):player_name;
    float scale=.80f;while(scale>.52f&&vita2d_pgf_text_width(font,scale,name)>136)scale-=.04f;
    text(x+32,507,scale,WHITE,name);
    /* No PS Plus badge without confirmed entitlement. */
}
static int settings_rows(int g){const int n[]={2,1,2,6,LANG_COUNT,6,0,0,0,1};
    return g>=0&&g<10?n[g]:0;}
static void page_title(const char *name){ui_fit_text(54,57,1.25f,852,WHITE,name);box(0,69,960,1,C(157,203,255,66));}
static void page_footer(void){box(0,480,960,1,C(157,203,255,70));user_footer(482);}
#include "gallery.h"
static void setting_line(float x,float y,float width,const char *label,const char *value,int icon){
    if(icon==24)settings_sprite(23,x+7,y+6,gfx_size(22));else if(icon>=0)ui_icon(icon,x+7,y+6,22);
    float vs=value?ui_fit_scale(value,.75f,width*.38f):0;
    float vw=value?vita2d_pgf_text_width(font,vs,tr(value)):0;
    float available=width-(icon>=0?39:13)-18-(value?vw+22:0);
    ui_fit_text(x+(icon>=0?gfx_size(39):13),y+23,.86f,fmaxf(1,available),WHITE,label);
    if(value)text(x+width-vw-16,y+23,vs,LIGHT,value);
    box(x,y+40,width,1,C(140,193,248,52));
}
static void setting_selection(float x,float y,float width){
    box(x,y,width,40,C(42,112,207,40));outline(x,y,width,40);
}
static void settings_draw(void){
    ui_fit_text(48,51,1.42f,864,WHITE,zone==SETTINGS?"Settings":settings_groups[settings_group]);box(0,62,960,1,C(157,203,255,66));settings_ref_footer();
    float x=140,base=80,w=679;
    if(zone==SETTINGS){
        float row=gfx_row();int visible=(int)(386/row);float target=fmaxf(0,fminf((SETTINGS_MENU_N-visible)*row,(setting-visible+1)*row));
        settings_list_scroll+=(target-settings_list_scroll)*(1-expf(-18.f*dt));
        float sy=base+settings_focus*row-settings_list_scroll;
        vita2d_set_clip_rectangle(137,77,830,466);vita2d_enable_clipping();
        for(int i=0;i<SETTINGS_MENU_N;i++){float y=base+i*row-settings_list_scroll;if(y+row<77||y>466)continue;settings_menu_icon(i,x+9,y+7);ui_fit_text(x+gfx_size(47),y+gfx_size(28),.90f,w-64,WHITE,settings_menu_names[i]);box(x+43,y+row-1,w-43,1,C(150,199,255,70));}
        box(x,sy,w,row-1,C(42,112,207,18));outline(x,sy,w,row-1);vita2d_disable_clipping();


    }else{
        int g=settings_group,n=settings_rows(g);x+=28.f*(1-smooth01(settings_age));
        char mv[32],sv[32],dpi[16];snprintf(dpi,sizeof dpi,"%d%%",gfx_scale);snprintf(mv,sizeof mv,"%d%%",music_volume);snprintf(sv,sizeof sv,"%d%%",sfx_volume);
        const char *labels[16]={0},*values[16]={0};
        if(g==0){labels[0]="Read the PS Vita system safety guide.";labels[1]="Stop playing if you feel unwell.";}
        else if(g==1){labels[0]="Online game info";values[0]=online_info?"On":"Off";}
        else if(g==2){labels[0]="Moving background";values[0]=dynamic_theme?"On":"Off";labels[1]="Game backgrounds";values[1]=game_art?"On":"Off";}
        else if(g==3){labels[0]="System music";values[0]=music_enabled?"On":"Off";labels[1]="Music volume";values[1]=mv;labels[2]="Sound effects";values[2]=sfx_enabled?"On":"Off";labels[3]="Effects volume";values[3]=sv;labels[4]="Interface scale (DPI)";values[4]=dpi;labels[5]="Antialiasing (restart)";values[5]=gfx_msaa?"MSAA 2x":"Off";}
        else if(g==4){for(int i=0;i<LANG_COUNT;i++){labels[i]=lang_names[i];values[i]=i==language?"✓":NULL;}}
        else if(g==9){labels[0]="Time Format";values[0]=clock_12h?"12-hour":"24-hour";}
        else {labels[0]="Refresh installed titles";labels[1]="Diagnostics";labels[2]="Limit Number of Content Items on Home Screen";values[2]=home_limit?"On":"Off";labels[3]="Credits - Tester";values[3]="OlitroxBoii134";labels[4]="Install / repair Return to Launcher";values[4]=rtl_value();labels[5]="Uninstall Return to Launcher";values[5]=rtl_state()==1?"Installed":"Off";
        }
        float row=gfx_row(),yy=base+sub_focus*row;box(x,yy,w,row-3,C(42,112,207,40));outline(x,yy,w,row-3);
        for(int i=0;i<n;i++){float y=base+i*row;setting_line(x,y,w,labels[i],values[i],24);}
    }
}
#include "native_social.h"
static void social_draw(void){
    if(ref_social_draw())return;
    const char *titles[]={"Notifications","Friends","Messages","Profile","Trophies","PlayStation Plus","Communities","Events","Party"};
    page_title(titles[social_page]);page_footer();
    if(social_page==3){
        if(avatar_tex&&profile==1)fit_art(avatar_tex,75,108,112,112,1);else glyph(I_USER,90,123,80,LIGHT);
        text(209,149,1.1f,WHITE,profile==1?player_name:profile==2?"Guest":"New User");
        presence_dot(68,164);
        text(209,184,.8f,LIGHT,"Local launcher profile");
        setting_selection(76,255+social_item*43.f,400);
        setting_line(76,255,400,"Switch User",NULL,1);
        setting_line(76,298,400,"Log Out",NULL,6);
    }else if(social_page==0||social_page==1||social_page==4||social_page==6){
        native_social_draw();
    }else{
        setting_selection(144,100,670);const int icons[]={1,2,3,-1,4,0,9,10,11};
        setting_line(144,100,670,titles[social_page],NULL,icons[social_page]);
        text(159,175,.88f,LIGHT,social_page==5?"Local profile - no subscription service":"Offline mode - no PSN service");
    }
}
static int news_items[8],news_count,install_items[8],install_count;
static void news_build(void){
    native_refresh();install_count=0;
    for(int i=0;i<count;i++)if(apps[i].installed){
        int j=install_count;while(j>0&&apps[i].installed>apps[install_items[j-1]].installed)j--;
        if(j<8){if(install_count<8)install_count++;for(int k=install_count-1;k>j;k--)install_items[k]=install_items[k-1];install_items[j]=i;}
    }
    news_count=0;for(int i=0;i<count;i++)if(!apps[i].tv_video&&(last_used(&apps[i])||apps[i].recent)){
        int j=news_count;while(j>0&&recent_order(&apps[i],&apps[news_items[j-1]])<0)j--;
        if(j>=8)continue;if(news_count<8)news_count++;
        for(int k=news_count-1;k>j;k--)news_items[k]=news_items[k-1];news_items[j]=i;
    }
}
/* What's New is a content area, not an application. Only show real records.
   Down moves focus into the activity tiles and scrolls; Up returns to the row. */
static int news_activity_count(void){return install_count+earned_count+news_count+notice_count;}
static void news_art_wanted(unsigned char *keep,int *queue,int *n){
    int first=(news_scroll/3)*3;if(first>=3)first-=3;
    for(int i=first;i<first+6&&i<news_activity_count();i++){
        int ix=-1;if(i<install_count)ix=install_items[i];else if(i>=install_count+earned_count&&i<install_count+earned_count+news_count)ix=news_items[i-install_count-earned_count];
        if(ix>=0&&ix<count&&!keep[ix]){keep[ix]=1;if(*n<24)queue[(*n)++]=ix;}
    }
}
/* UTF-8-safe word wrap, retaining complete title where it fits in two lines. */
static void news_wrap(float x,float y,float width,float scale,unsigned color,const char *value,int lines){
    const char *p=tr(value);for(int line=0;line<lines&&*p;line++){
        char b[160];size_t n=strlen(p);if(n>=sizeof b)n=sizeof b-1;
        while(n&&((unsigned char)p[n]&0xc0)==0x80)n--;memcpy(b,p,n);b[n]=0;
        while(n&&vita2d_pgf_text_width(font,scale,b)>width){do{n--;}while(n&&((unsigned char)b[n]&0xc0)==0x80);b[n]=0;}
        if(!n)break;
        if(p[n]&&line+1<lines&&p[n]!=' '){size_t cut=n;while(cut&&b[cut-1]!=' ')cut--;if(cut){n=cut;b[n]=0;}}
        if(p[n]&&line+1==lines){while(n+4>=sizeof b||(snprintf(b+n,sizeof b-n,"..."),vita2d_pgf_text_width(font,scale,b)>width)){if(!n)break;do{n--;}while(n&&((unsigned char)p[n]&0xc0)==0x80);b[n]=0;}snprintf(b+n,sizeof b-n,"...");}
        text(x,y+line*16,scale,color,b);p+=n;while(*p==' ')p++;
    }
}
static void news_preview(void){
    int n=news_activity_count();if(!n)return;
    float a=ui_alpha;ui_alpha*=smooth01(focus_age/.20f);
    int expanded=zone==DETAILS;
    float top=fmaxf(120,content_y+tile_size[home_pos]+49);
    int first=expanded?(news_scroll/3)*3:0;if(first>=3)first-=3;
    vita2d_set_clip_rectangle(0,(int)floorf(top+ui_y)-3,960,520);vita2d_enable_clipping();
    for(int i=first;i<n&&i<first+(expanded?6:3);i++){
        int k=i,ix=-1,icon=8;const char *title="",*detail="",*trophy_id=NULL;
        if(k<install_count){ix=install_items[k];title=apps[ix].name;detail="Recently installed";}
        else if((k-=install_count)<earned_count){title=earned_recent[k].title;detail=earned_recent[k].desc;icon=4;trophy_id=earned_recent[k].npid;}
        else if((k-=earned_count)<news_count){ix=news_items[k];title=apps[ix].name;detail="Recently used";}
        else {k-=news_count;title=notices[k].title;detail=notices[k].desc;icon=1;}
        float x=72+((i-first)%3)*280,y=top+((i-first)/3)*113;
        box(x,y,263,104,C(18,65,150,108));
        vita2d_texture *tex=ix>=0?icon_for(ix):trophy_id?trophy_art_texture(trophy_id):NULL;
        if(tex)fit_art(tex,x+8,y+8,80,80,1);else ui_icon(icon,x+23,y+28,44);
        news_wrap(x+98,y+29,155,.73f,WHITE,title,2);
        news_wrap(x+98,y+66,155,.60f,LIGHT,detail,2);
        if(expanded&&i==news_scroll)outline(x,y,263,104);
    }
    vita2d_disable_clipping();ui_alpha=a;
}
static void system_draw(void){
    page_title(system_names[system_page]);page_footer();
    if(system_page==SYS_NEWS){
        const char *labels[]={"Recently installed","Recently earned trophies","Recently used","Notifications"};
        for(int i=0;i<4;i++){float y=101+i*48;if(system_pos==i)setting_selection(55,y,290);setting_line(55,y,290,labels[i],NULL,i==1?4:i==3?1:8);}
        int n=system_pos==0?install_count:system_pos==1?earned_count:system_pos==2?news_count:notice_count;
        if(!n){text(370,155,.84f,LIGHT,(system_pos==1&&!earned_ok)||(system_pos==3&&!notice_ok)?"Native data unavailable":"No recent activity");return;}
        for(int i=0;i<n&&i<7;i++){float y=101+i*51;box(363,y,540,47,C(33,90,170,90));
            if(system_pos==0||system_pos==2){int ix=system_pos==0?install_items[i]:news_items[i];glyph(I_APP,375,y+9,24,WHITE);native_fit(410,y+28,475,.81f,WHITE,apps[ix].name);}
            else {NativeRow *r=system_pos==1?&earned_recent[i]:&notices[i];ui_icon(system_pos==1?4:1,375,y+9,26);native_fit(410,y+19,475,.79f,WHITE,r->title);native_fit(410,y+37,475,.62f,LIGHT,r->desc);}
        }return;
    }
    if(system_page==SYS_STORE||system_page==SYS_BROWSER||system_page==SYS_PLAYROOM)return;
    if(system_page==SYS_MEDIA){
        const char *items[]={"Browse photos and videos","Browse photos"};
        for(int i=0;i<2;i++){float y=115+i*53;if(i==system_pos)setting_selection(144,y,670);setting_line(144,y,670,items[i],NULL,18);}
    }
}
#include "offline_apps.h"
#include "easter.h"
static void list_draw(void){
    if(zone==SYSTEM_PAGE){if(system_page==SYS_STORE||system_page==SYS_BROWSER||system_page==SYS_PLAYROOM)offline_draw();else system_draw();return;}
    if(zone==GALLERY||zone==PHOTO_VIEW||zone==VIDEO_VIEW){gallery_draw();return;}
    if(zone==SETTINGS||zone==SETTINGS_SUB){settings_draw();return;}
    if(zone==SOCIAL_PAGE){social_draw();return;}
    if(zone==INFO_PAGE){page_title("Information");page_footer();if(option_app>=0&&option_app<count){text(72,111,1.1f,WHITE,apps[option_app].name);text(72,140,.8f,LIGHT,apps[option_app].id);meta_draw(option_app,72,182,810,12,info_scroll);}return;}
    if(zone==LIBRARY){page_title("Library");}else {page_title(zone==POWER_MENU?"Power":"Health and safety");page_footer();}
    if(zone==SAFETY_MENU){text(75,150,.96,WHITE,"Read the PS Vita system safety guide.");text(75,196,.96,WHITE,"Stop playing if you feel unwell.");return;}
    if(zone==POWER_MENU){const char *items[]={"Log Out","Switch User","Exit VitaOrbis"};setting_selection(144,101+power_pos*43.f,670);for(int i=0;i<3;i++)setting_line(144,101+i*43.f,670,items[i],NULL,i==2?6:1);return;}
    {
        /* Video 09:01–09:29: rail text fades, grid expands from x=295 to x=144.
           1920x1080 reference scaled to 960x544; keep right edge at x=890. */
        float collapse=smooth01(lib_collapse),gx=295.f-151.f*collapse;
        float step=(890.f-gx+4.f)/3.f,cw=step-4.f,ih=fminf(cw*.59f,gfx_size(cw*.49f)),rstep=ih+4.f;
        float a=ui_alpha;ui_alpha=a*(1.f-collapse);
        text(79,150,.75f,LIGHT,"This PS Vita");
        if(cat_focus&&!sort_open){float yy=roundf(162+lib_rail_focus*42);outline(69,yy,172,42);}
        int counts[4]={count,0,0,0};for(int f=0;f<folder_n;f++)if(folder_members(f))counts[3]++;for(int i=0;i<count;i++){if(apps[i].kind==GAMES)counts[1]++;else counts[2]++;}
        for(int i=0;i<4;i++){float y=162+i*42;char num[16];snprintf(num,sizeof num,"%d",counts[i]);text(112,y+28,.77f,WHITE,cats[folder_cat_slot(i)]);text(231-vita2d_pgf_text_width(font,.68f,num),y+28,.68f,WHITE,num);}
        ui_alpha=a;
        /* Search is not drawn as a dead control; purchased/PS Plus not shown without native entitlements. */
        box(79,157,24+129*(1-collapse),1,C(143,190,245,100));
        for(int i=0;i<4;i++){float y=162+i*42;float sz=i==folder_cat_row()?31:23;if(i==3){box(91-sz/2,y+21-sz/3,sz,sz*.65f,WHITE);box(91-sz/2,y+21-sz/3-3,sz*.44f,4,WHITE);}else library_symbol(i,91-sz/2,y+21-sz/2,sz,i==cat?WHITE:LIGHT);}
        const char *sortlabel=tr(sort_names[lib_sort]);
        /* Native reference chrome; dynamic localized label and sort action. */
        /* 09:01.5: category focus has NO tab and label x=530.
           09:04.3: grid focus has the shortcut tab and label x=549.
           Use live translucent chrome so animated waves remain visible.
           Never cover a baked-in tab with a solid blue rectangle. */
        unsigned edge=C(156,200,250,180);
        box(520,74,370,32,C(0,8,68,150));
        box(520,74,370,1,edge);box(520,105,370,1,edge);
        box(520,75,1,30,edge);box(889,75,1,30,edge);
        if(!cat_focus){
            box(521,75,17,10,C(0,13,56,210));
            box(521,85,18,1,edge);box(538,75,1,10,edge);
            /* 1 px stroke at native 960x544. */
            ref_button(RB_TRIANGLE,525,75,10,10);
        }
        text(cat_focus?530:549,95,.70f,WHITE,sortlabel);
        for(int i=0;i<6;i++){box(868+i,87+i,1,1,LIGHT);box(879-i,87+i,1,1,LIGHT);}
        float y0=125.f,scrolled=lib_scroll/LIB_STEP*rstep;
        /* Keep the focused card fully inside the clip even while the rail
           animates and the logical selection changes faster than scroll. */
        if(!cat_focus&&lib_count){
            float focus_top=(lib_pos/LIB_COLS)*rstep;
            scrolled=fmaxf(scrolled,focus_top+ih+2-(542-y0));
            scrolled=fminf(scrolled,focus_top);scrolled=fmaxf(0,scrolled);
        }
        vita2d_set_clip_rectangle((int)floorf(gx)-3,122,895,544);vita2d_enable_clipping();
        int first=(int)floorf(scrolled/rstep);if(first<0)first=0;
        for(int i=first*LIB_COLS;i<lib_count&&i<(first+LIB_ROWS+2)*LIB_COLS;i++){
            int ix=lib_items[i],col=i%LIB_COLS,row=i/LIB_COLS;
            float x=roundf(gx+col*step),y=roundf(y0+row*rstep-scrolled);
            float w=roundf(cw),h=roundf(ih);
            box(x,y,w,h,C(12,92,204,128));
            if(ix==count+SYS_CREATE_FOLDER){ref_button(RB_FOLDER,x+h*.25f,y+h*.25f,h*.5f,h*.5f);}else if(folder_index(ix)>=0){folder_tile(folder_index(ix),x,y,h);}else {vita2d_texture *t=icon_for(ix);if(t)fit_art(t,x,y,h,h,1);
            else glyph(apps[ix].kind==GAMES?I_GAME:I_APP,x+ih*.26f,y+ih*.25f,ih*.48f,LIGHT);}
            /* Wrap names into the adjacent text panel rather than truncating after one line. */
            const char *p=item_name(ix);float width=cw-ih-9,fs=.75f+collapse*.07f;
            for(int line=0;*p&&line<4&&15+line*gfx_size(16)<ih-3;line++){char buf[128];size_t n=strlen(p);if(n>127)n=127;
                while(n&&((unsigned char)p[n]&0xc0)==0x80)n--;memcpy(buf,p,n);buf[n]=0;
                while(n&&vita2d_pgf_text_width(font,fs,buf)>width){do{n--;}while(n&&((unsigned char)buf[n]&0xc0)==0x80);buf[n]=0;}
                if(!n)break;size_t cut=n;if(p[n]&&p[n]!=' '){while(cut>0&&buf[cut-1]!=' ')cut--;if(cut>0){n=cut;buf[n]=0;}}
                text(x+ih+4,y+15+line*gfx_size(16),fs,WHITE,buf);p+=n;while(*p==' ')p++;
            }
        }
        if(!cat_focus&&lib_count&&!sort_open){
            float x=roundf(gx+(lib_pos%LIB_COLS)*step);
            float y=roundf(y0+(lib_pos/LIB_COLS)*rstep-scrolled);
            float w=roundf(cw),h=roundf(ih);
            /* Border lies INSIDE its card, not over the adjacent tile. */
            box(x,y,w,2,WHITE);box(x,y+h-2,w,2,WHITE);
            box(x,y+2,2,h-4,WHITE);box(x+w-2,y+2,2,h-4,WHITE);
        }
        vita2d_disable_clipping();
        if(lib_count>LIB_COLS*3){float rows=(lib_count+LIB_COLS-1)/LIB_COLS;float visible=fminf(rows,(544-y0)/rstep);float thumb=(544-y0)*visible/rows;
            box(900,y0,1,544-y0,C(190,220,255,55));box(900,y0+fminf((544-y0)-thumb,scrolled/rstep/rows*(544-y0)),1,thumb,C(220,240,255,190));}
        if(sort_open){
            /* Dropdown shares the selector's horizontal bounds (520..890).
               Its top is the selector's bottom (106), never over the selector. */
            const float sx=520,sy=106,sw=370,sh=194;
            gradient(sx,sy,sw,sh,C(9,35,80,250),C(3,17,47,250));
            box(sx,sy,1,sh,edge);box(sx+sw-1,sy,1,sh,edge);
            box(sx,sy+sh-1,sw,1,edge);
            text(sx+13,sy+22,.75f,LIGHT,"Sort by");
            for(int i=0;i<4;i++){float yy=sy+32+i*38;
                if(i==sort_choice){box(sx+8,yy,sw-16,35,C(42,112,207,100));outline(sx+8,yy,sw-16,35);}
                text(sx+21,yy+24,.76f,WHITE,sort_names[i]);
            }
        }
    }
}
static void draw_options(void){
    if(option_mix<.002f)return;
    float a=ui_alpha;ui_alpha=option_mix;
    box(0,0,960,544,C(0,8,30,152));
    float m=smooth01(option_mix);
    if(!option_library&&home_zone(zone)&&selected<count){
        float x0=72+tile_x[home_pos]-scroll,y0=content_y,sz=tile_size[home_pos];
        ui_alpha=1.f;tile(selected,x0+(290-x0)*m,y0+(186-y0)*m,sz+(154-sz)*m,1);ui_alpha=option_mix;
    }
    float x=960-286*m;
    gradient(x,0,286,544,C(4,17,39,247),C(1,8,23,250));
    text(x+24,66,1.1f,WHITE,"Options");
    const char *rows[]={"Start",option_app>=0&&option_app<count&&apps[option_app].favorite?"Remove from favorites":"Add to favorites","Information","Classify as game","Classify as application","Automatic classification","Add to Folder","Check for Update","Update History","Health and Safety","Intellectual Property Notices","Delete","Close"};
    int top=option_pos>7?option_pos-7:0;
    for(int i=top;i<13&&i<top+8;i++){
        float y=105+(i-top)*47;
        if(i==option_pos){box(x+13,y,260,42,C(44,104,164,165));outline(x+13,y,260,42);}
        float sc=.83f;while(sc>.60f&&vita2d_pgf_text_width(font,sc,tr(rows[i]))>252)sc-=.03f;text(x+24,y+27,sc,WHITE,rows[i]);
    }
    ui_alpha=a;
}
static void move_zone(int z){
    if(zone!=z){int store_edge=system_page==SYS_STORE&&(zone==SYSTEM_PAGE||z==SYSTEM_PAGE);log_event("zone %d -> %d",zone,z);page_from=store_edge?z:zone;page_age=store_edge||(home_zone(zone)&&home_zone(z))?1.f:0.f;focus_age=0;if(store_edge){option_open=0;option_mix=0;log_event("store transition isolated %d -> %d",zone,z);}}
    if(z==LIBRARY&&zone!=LIBRARY)library_parent=zone==FUNCTIONS?FUNCTIONS:HOME;
    if(z==HOME&&zone==LOGIN){home_pos=1;news_scroll=0;footer_age=0;footer_mix=0;news_build();}
    if(z==SETTINGS_SUB){settings_item=0;sub_focus=0;settings_age=0;}
    if(z==SETTINGS&&zone!=SETTINGS_SUB&&zone!=SOCIAL_PAGE){setting=0;settings_focus=0;settings_list_scroll=0;}
    if(z!=SOCIAL_PAGE&&z!=SETTINGS)settings_social_return=0;
    if(z!=HOME&&folder_inline())folder_mode=0;
    if(z==HOME||z==FUNCTIONS)home_sync();
    if(z!=LIBRARY)sort_open=0;
    zone=z;option_open=0;if(z==WELCOME)welcome_age=page_from==LOGIN?INTRO_END:8.2f;if(z==POWER_MENU)power_pos=0;music_update();if(z==LIBRARY&&page_from!=INFO_PAGE){cat_focus=1;lib_collapse=0;cat=(cat>APPLICATIONS&&cat!=FOLDERS)?ALL:cat;rebuild_library();lib_rail_focus=folder_cat_row();lib_select_x=lib_pos%LIB_COLS;lib_select_y=lib_pos/LIB_COLS;}
}
static void launch(void){
    if(folder_index(selected)>=0){folder_open(folder_index(selected));return;}
    if(selected>=count){int k=selected-count;system_pos=0;system_page=k;
        if(k==SYS_GALLERY){media_mode=0;gallery_enter();move_zone(GALLERY);}
        else if(k==SYS_STORE||k==SYS_BROWSER){offline_enter(k);move_zone(SYSTEM_PAGE);}
        else if(k==SYS_NEWS){return;}
        else if(k==SYS_TV){if(tv_count)folder_open(TV_COLLECTION);else ref_unavailable();return;}
        else if(k==SYS_NOW){ref_unavailable();return;}
        else if(k==SYS_CREATE_FOLDER){folder_begin(-1);return;}
        else if(k==SYS_MEDIA||k==SYS_PLAYROOM){offline_enter(k);move_zone(SYSTEM_PAGE);}
        else move_zone(LIBRARY);return;}
    if(launch_pending<0){launch_pending=selected;launch_mix=0;option_open=0;}
}
/* Finish the launcher first; submit the direct AppMgr request only at
 * the final process-exit boundary. This avoids leaving a running launcher
 * during the system's close-app confirmation check. */
static int exit_launch=-1;
static char exit_launch_uri[80];
static void launch_now(void){
    if(launch_pending<0)return;selected=launch_pending;launch_pending=-1;
    if(selected<0||selected>=count)return;
    const char *tid=apps[selected].id;const char *native=ob_native_uri(tid);
    if(!strncmp(tid,"NPXS",4)&&!native){ref_unavailable();log_event("native URI unavailable id=%s",tid);if(folder_inline())home_sync();return;}
    if(!valid_id(tid)){snprintf(status,sizeof status,"Invalid title ID");return;}
    if(native)snprintf(exit_launch_uri,sizeof exit_launch_uri,"%s",native);
    else snprintf(exit_launch_uri,sizeof exit_launch_uri,"psgm:play?titleid=%.9s",tid);
    exit_launch=selected;
    log_event("direct launch preparing id=%s",tid);flush_log();
    atomic_store(&music_active,0);
    running=0; /* normal worker/audio/graphics shutdown before dispatch */
}
static void launch_at_exit(void){
    if(exit_launch<0||exit_launch>=count)return;
    App *app=&apps[exit_launch];
    unsigned old_recent=app->recent,old_counter=recent_counter;
    uint64_t old_date=app->local_launch;
    if(!app->tv_video){app->recent=++recent_counter;app->local_launch=local_date_now();save_history();}
    else log_event("TV & Video launch excluded from recent history id=%s",app->id);
    ob_save_profile();rtl_prepare(app->id);
    log_event("direct launch dispatch id=%s flags=00020000",app->id);flush_log();
    /* VitaSDK documents 0x20000 as the non-LiveArea URI launch mode.
       One request only; do not wait or run cleanup after acceptance. */
    int rc=sceAppMgrLaunchAppByUri(0x20000,exit_launch_uri);
    if(rc>=0){sceKernelExitProcess(0);return;}
    sceIoRemove(RTL_INTENT);
    if(!app->tv_video){app->recent=old_recent;app->local_launch=old_date;recent_counter=old_counter;save_history();}
    log_event("direct launch failed id=%s rc=%08X; restarting launcher",app->id,(unsigned)rc);flush_log();
    /* Resources are already shut down: reopen this SELF, not a second
       target launch that might trigger a confirmation or stale handoff. */
    sceAppMgrLoadExec("app0:eboot.bin",NULL,NULL);
    sceKernelExitProcess(0);
}
static void favorite(int ix){
    if(ix<0||ix>=count)return;
    apps[ix].favorite=!apps[ix].favorite;save_history();
    log_event("favorite id=%s value=%d",apps[ix].id,apps[ix].favorite);
    snprintf(status,sizeof status,"%s %s",apps[ix].favorite?"Favorite added:":"Favorite removed:",apps[ix].id);
}
static int clamp(int x,int n){return x<0?0:x>n?n:x;}
static void input(unsigned p){
    if(!p||launch_pending>=0||folder_ime)return;
    applied_ui_press|=p;
    if(ref_notice||ref_page){ref_input(p);return;}
    if(home_zone(zone)&&!folder_mode&&!option_open&&(p&SCE_CTRL_SELECT)){ref_open(200);return;}
    if(zone==SOCIAL_PAGE&&ref_social_input(p))return;
    if(folder_mode){folder_input(p);return;}
    if(zone==GALLERY||zone==PHOTO_VIEW||zone==VIDEO_VIEW){gallery_input(p);return;}
    if(zone==SYSTEM_PAGE){
        if(system_page==SYS_STORE||system_page==SYS_BROWSER||system_page==SYS_PLAYROOM){offline_input(p);return;}
        if(p&SCE_CTRL_CIRCLE){move_zone(HOME);return;}
        int n=system_page==SYS_NEWS?4:2;
        if(n>0){if(p&SCE_CTRL_UP&&system_pos>0)system_pos--;if(p&SCE_CTRL_DOWN&&system_pos<n-1)system_pos++;
            if(p&SCE_CTRL_CROSS){if(system_page==SYS_NEWS){if(system_pos==1||system_pos==3){social_page=system_pos==1?4:0;social_item=0;move_zone(SOCIAL_PAGE);}}
                else {media_mode=1;gallery_enter();if(system_pos==1){media_album=0;media_filter=1;}move_zone(GALLERY);}}}return;
    }
    if(zone==LIBRARY&&sort_open){if(p&(SCE_CTRL_CIRCLE|SCE_CTRL_TRIANGLE)){sort_open=0;return;}if(p&SCE_CTRL_UP)sort_choice=clamp(sort_choice-1,3);if(p&SCE_CTRL_DOWN)sort_choice=clamp(sort_choice+1,3);if(p&SCE_CTRL_CROSS){lib_sort=sort_choice;sort_open=0;home_config(1);rebuild_library();}return;}
    if(zone==LIBRARY&&!option_open&&((p&SCE_CTRL_TRIANGLE)||(!cat_focus&&lib_pos<LIB_COLS&&(p&SCE_CTRL_UP)))){sort_choice=lib_sort;sort_open=1;return;}
    if(option_open){
        if(p&(SCE_CTRL_CIRCLE|SCE_CTRL_START)){option_open=0;return;}
        if(p&SCE_CTRL_UP)option_pos=clamp(option_pos-1,12);
        if(p&SCE_CTRL_DOWN)option_pos=clamp(option_pos+1,12);
        if(p&SCE_CTRL_CROSS){option_open=0;if(option_app<0||option_app>=count)return;
            if(option_pos==0){selected=option_app;launch();}
            else if(option_pos==1){favorite(option_app);if(option_library&&cat==FAVORITES)rebuild_library();}
            else if(option_pos==2){info_parent=zone;info_scroll=0;move_zone(INFO_PAGE);}
            else if(option_pos==6){folder_begin(option_app);}
            else if(option_pos>=7&&option_pos<=11){ref_unavailable();}
            else if(option_pos>=3&&option_pos<=5){App *a=&apps[option_app];a->override=option_pos==3?GAMES:option_pos==4?APPLICATIONS:0;if(!a->override){a->kind=classify(a);classify_catalog();}else a->kind=a->override;type_overrides(1);if(option_library)rebuild_library();}
        }
        return;
    }
    if(zone==WELCOME){
        if(welcome_age>=INTRO_END&&(p&(SCE_CTRL_CROSS|SCE_CTRL_START)))move_zone(LOGIN);
        return;
    }
    if(zone==LOGIN){
        if(p&SCE_CTRL_LEFT)profile=clamp(profile-1,2);
        if(p&SCE_CTRL_RIGHT)profile=clamp(profile+1,2);
        if(p&SCE_CTRL_CROSS){if(profile==0){ref_open(102);return;}ob_save_profile();move_zone(HOME);}
        if(p&SCE_CTRL_CIRCLE)move_zone(WELCOME);
        return;
    }
    if(zone==INFO_PAGE){if(p&SCE_CTRL_CIRCLE){move_zone(info_parent);return;}if(p&SCE_CTRL_UP&&info_scroll>0)info_scroll--;if(p&SCE_CTRL_DOWN&&info_scroll<meta_line_count-12)info_scroll++;return;}
    if(zone==SOCIAL_PAGE&&social_page==6&&community_notice){if(p&(SCE_CTRL_CIRCLE|SCE_CTRL_CROSS))community_notice=0;return;}
    if(zone==DETAILS&&selected==count+SYS_NEWS){
        int n=news_activity_count();
        if((p&SCE_CTRL_CIRCLE)||((p&SCE_CTRL_UP)&&news_scroll<3)){move_zone(HOME);return;}
        if(n>0){if(p&SCE_CTRL_DOWN){if(news_scroll+3<n)news_scroll+=3;else if(news_scroll/3<(n-1)/3)news_scroll=n-1;}else if(p&SCE_CTRL_UP)news_scroll=clamp(news_scroll-3,n-1);else if((p&SCE_CTRL_LEFT)&&news_scroll%3>0)news_scroll--;else if((p&SCE_CTRL_RIGHT)&&news_scroll%3<2&&news_scroll+1<n)news_scroll++;}
        return;
    }
    if(p&SCE_CTRL_CIRCLE){if(zone==HOME)return;if(zone==LIBRARY&&!cat_focus){cat_focus=1;return;}if(zone==LIBRARY)move_zone(library_parent);else if(zone==SAFETY_MENU)move_zone(SETTINGS);else if(zone==SETTINGS_SUB)move_zone(SETTINGS);else if(zone==SOCIAL_PAGE&&settings_social_return){settings_social_return=0;move_zone(SETTINGS);}else if(zone==SETTINGS||zone==POWER_MENU||zone==SOCIAL_PAGE)move_zone(FUNCTIONS);else move_zone(HOME);return;}
    if(zone==SAFETY_MENU)return;
    if(zone==POWER_MENU){if(p&SCE_CTRL_UP)power_pos=clamp(power_pos-1,2);if(p&SCE_CTRL_DOWN)power_pos=clamp(power_pos+1,2);if(p&SCE_CTRL_CROSS){if(power_pos<2)move_zone(LOGIN);else {sceIoRemove(RTL_INTENT);running=0;}}return;}
    if(zone==SOCIAL_PAGE){
        if(social_page==3){
            if(p&SCE_CTRL_UP)social_item=0;
            if(p&SCE_CTRL_DOWN)social_item=1;
            if(p&SCE_CTRL_CROSS)move_zone(LOGIN);
        }else {int n=native_rows();if(n){if(p&SCE_CTRL_UP)social_item=clamp(social_item-1,n-1);if(p&SCE_CTRL_DOWN)social_item=clamp(social_item+1,n-1);}if(social_page==6&&(p&SCE_CTRL_CROSS))community_notice=1;}return;
    }
    if(zone==SETTINGS){
        if(p&SCE_CTRL_UP)setting=clamp(setting-1,SETTINGS_MENU_N-1);
        if(p&SCE_CTRL_DOWN)setting=clamp(setting+1,SETTINGS_MENU_N-1);
        if(p&SCE_CTRL_CROSS){int g=settings_map[setting];if(g==8){move_zone(LOGIN);return;}if(g==6||g==7){settings_social_return=1;social_page=g==6?3:0;social_item=0;ref_social_reset();if(g==7)native_read_notices();move_zone(SOCIAL_PAGE);}else{settings_group=g;move_zone(SETTINGS_SUB);}}return;
    }
    if(zone==SETTINGS_SUB){
        int g=settings_group;
        if(p&SCE_CTRL_UP)settings_item=clamp(settings_item-1,settings_rows(g)-1);
        if(p&SCE_CTRL_DOWN)settings_item=clamp(settings_item+1,settings_rows(g)-1);
        if(g==9&&(p&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT))&&!(p&SCE_CTRL_CROSS)){clock_12h=(p&SCE_CTRL_LEFT)!=0;clock_config(1);}
        if(g==3&&(settings_item==1||settings_item==3)&&(p&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT))){
            int *v=settings_item==1?&music_volume:&sfx_volume;*v=clamp(*v+((p&SCE_CTRL_RIGHT)?10:-10),100);music_save();
        }
        if(g==3&&settings_item==4&&(p&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT))&&!(p&SCE_CTRL_CROSS))gfx_step_scale((p&SCE_CTRL_RIGHT)?1:-1);
        if(p&SCE_CTRL_CROSS){
            if(g==1){online_info=!online_info;locale_save();}
            else if(g==2){if(settings_item==0)dynamic_theme=!dynamic_theme;else game_art=!game_art;save_theme();}
            else if(g==3){if(settings_item==0)music_toggle();else if(settings_item==2){sfx_enabled=!sfx_enabled;music_save();}else if(settings_item==4)gfx_step_scale(1);else if(settings_item==5){gfx_toggle_aa();snprintf(status,sizeof status,"Restart VitaOrbis to apply antialiasing");}else {int *v=settings_item==1?&music_volume:&sfx_volume;*v=*v>=100?0:*v+10;music_save();}}
            else if(g==4){language=settings_item;locale_save();}
            else if(g==9){clock_12h=!clock_12h;clock_config(1);}
            else if(g==5){if(settings_item==0){clear_icons();scan();}else if(settings_item==1)snprintf(status,sizeof status,"Send session.log and previous.log for diagnostics");else if(settings_item==2){home_limit=!home_limit;home_config(1);home_rebuild();}else if(settings_item==3){snprintf(status,sizeof status,"Special thanks to OlitroxBoii134 for testing VitaOrbis!");}else if(settings_item==4)rtl_install();else if(settings_item==5)rtl_uninstall();
            }
        }return;
    }else if(zone==LIBRARY){
        if(cat_focus){
            if((p&SCE_CTRL_RIGHT)&&lib_count){cat_focus=0;return;}
            int old=cat;
            if(p&SCE_CTRL_UP)cat=folder_cat_slot(clamp(folder_cat_row()-1,3));
            if(p&SCE_CTRL_DOWN)cat=folder_cat_slot(clamp(folder_cat_row()+1,3));
            if(cat!=old)rebuild_library();
            if((p&SCE_CTRL_CROSS)&&lib_count)cat_focus=0;
        }else if(lib_count){
            if(p&SCE_CTRL_LTRIGGER)lib_pos=0;
            if(p&SCE_CTRL_RTRIGGER)lib_pos=lib_count-1;
            if(p&SCE_CTRL_LEFT){if(lib_pos%LIB_COLS==0){cat_focus=1;return;}lib_pos--;}
            if((p&SCE_CTRL_RIGHT)&&lib_pos%LIB_COLS<LIB_COLS-1&&lib_pos+1<lib_count)lib_pos++;
            if(p&SCE_CTRL_UP)lib_pos=clamp(lib_pos-LIB_COLS,lib_count-1);
            if(p&SCE_CTRL_DOWN)lib_pos=clamp(lib_pos+LIB_COLS,lib_count-1);
            if(p&(SCE_CTRL_START)){if(lib_items[lib_pos]==count+SYS_CREATE_FOLDER){folder_begin(-1);return;}if(folder_index(lib_items[lib_pos])>=0){folder_options(folder_index(lib_items[lib_pos]));return;}option_library=1;option_app=lib_items[lib_pos];option_open=1;option_pos=0;return;}
            if((p&SCE_CTRL_CROSS)&&lib_count){selected=lib_items[lib_pos];launch();}
        }
    }else if(zone==FUNCTIONS){
        if(p&SCE_CTRL_LTRIGGER)function=0;
        if(p&SCE_CTRL_RTRIGGER)function=FUNC_COUNT-1;
        if(p&SCE_CTRL_LEFT)function=clamp(function-1,FUNC_COUNT-1);
        if(p&SCE_CTRL_RIGHT)function=clamp(function+1,FUNC_COUNT-1);
        if(p&SCE_CTRL_DOWN)move_zone(HOME);
        if(p&SCE_CTRL_CROSS){
            int page=function_pages[function];
            if(page>=0){social_page=page;social_item=0;community_notice=0;ref_social_reset();if(page==0)native_read_notices();if(page==4)native_read_trophies();move_zone(SOCIAL_PAGE);return;}
            if(function==9)move_zone(SETTINGS);
            if(function==10)move_zone(POWER_MENU);
        }
    }else{
        int old=selected;
        if(p&SCE_CTRL_LTRIGGER)home_pos=0;
        if(p&SCE_CTRL_RTRIGGER)home_pos=home_count;
        if(p&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))footer_age=.30f;
        if(p&SCE_CTRL_LEFT)home_pos=clamp(home_pos-1,home_count);
        if(p&SCE_CTRL_RIGHT)home_pos=clamp(home_pos+1,home_count);
        home_sync();
        if(old!=selected)log_event("selection id=%s",selected<count?apps[selected].id:item_name(selected));
        if((p&SCE_CTRL_START)&&folder_index(selected)>=0){folder_options(folder_index(selected));return;}
        if((p&(SCE_CTRL_START))&&selected<count){option_library=0;option_app=selected;option_open=1;option_pos=0;return;}
        if(p&SCE_CTRL_UP)move_zone(zone==DETAILS?HOME:FUNCTIONS);
        if((p&SCE_CTRL_DOWN)&&home_collection(selected)!=-1){int f=home_collection(selected);if(f==TV_COLLECTION&&!tv_count)ref_unavailable();else folder_open(f);return;}
        if((p&SCE_CTRL_DOWN)&&(selected<count||selected==count+SYS_NEWS)){if(selected==count+SYS_NEWS){news_scroll=0;}move_zone(DETAILS);return;}
        if((p&SCE_CTRL_CROSS)&&selected!=count+SYS_NEWS)launch();
    }
}
#include "folders.h"
#include "walkthrough_ui.h"
#include "touch_ui.h"
#include "battery_notice.h"
int main(void){
    sceIoMkdir(DATA,0777);sceIoMkdir(DATA "/covers",0777);sceIoMkdir(DATA "/backgrounds",0777);
    sceIoRemove(DATA "/previous.log");sceIoRename(DATA "/session.log",DATA "/previous.log");
    log_file=fopen(DATA "/session.log","w");
    if(log_file)setvbuf(log_file,NULL,_IOFBF,8192);
    log_event("VitaOrbis 00.30 boot; optional auto-start test");flush_log();
    {FILE *v=fopen(DATA "/build-version.txt","w");if(v){fputs("00.30\n",v);fclose(v);}}
    account_name_local();
    load_theme();locale_load();home_config(0);clock_config(0);gfx_load();
    log_event("graphics scale=%d msaa=%d",gfx_scale,gfx_active?2:0);flush_log();
    int rc=gfx_active?vita2d_init_advanced_with_msaa(1024*1024,SCE_GXM_MULTISAMPLE_2X):vita2d_init();if(rc<0){log_event("vita2d init rc=%08X",(unsigned)rc);return 1;}
    vita2d_set_clear_color(C(4,25,90,255));
    vita2d_set_vblank_wait(1);
    font=vita2d_load_default_pgf();if(!font){log_event("font load failed");vita2d_fini();return 1;}
    for(int i=0;i<CACHE;i++)icons[i].index=-1;
    welcome_logo=vita2d_load_PNG_file("app0:/ui/vita_logo.png");boot_logo=vita2d_load_PNG_file("app0:/ui/ps_logo.png");ui_load();load_spinner();store_skin_load();battery_assets_load();battery_load_state();
    folder_load();scan();news_build();flush_log();sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);
    rtl_cleanup();int returning=rtl_take_return(),autohome=!returning&&rtl_autoboot_home();
    uint64_t close_home_fade=returning?ticks():0;
    if(returning||autohome){home_pos=1;zone=HOME;page_from=HOME;page_age=1.f;focus_age=1.f;theme_mix=1.f;welcome_age=INTRO_END;login_sfx_due=0;home_sync();log_event("RTL %s: direct home, profile=%d",returning?"return":"autoboot configured",profile);flush_log();}
    launcher_ps_lock();
    start_loader();load_effects();avatar_start();social_start();meta_start();trophy_art_start();gallery_start();music_start();int last_music=-1,last_track=-1;
    unsigned last=0;uint64_t repeat_at=0;
    uint64_t prev=ticks(),window=prev,frame_total=0,frame_max=0,work_total=0,work_max=0;
    unsigned frames=0,slow=0,gfx_frames=0,over_budget=0,over_33=0;uint64_t prep_sum=0,draw_sum=0,gpu_sum=0,swap_sum=0,prep_max=0,draw_max=0,gpu_max=0,swap_max=0;last_flush=prev;
    while(running){
        uint64_t start=ticks(),elapsed=start-prev;prev=start;
        dt=fminf(.10f,fmaxf(.001f,elapsed/1000000.f));
        SceCtrlData pad;memset(&pad,0,sizeof pad);sceCtrlPeekBufferPositive(0,&pad,1);
        unsigned buttons=pad.buttons;
        if(pad.lx<55)buttons|=SCE_CTRL_LEFT;
        if(pad.lx>200)buttons|=SCE_CTRL_RIGHT;
        if(pad.ly<55)buttons|=SCE_CTRL_UP;
        if(pad.ly>200)buttons|=SCE_CTRL_DOWN;
        unsigned press=buttons&~last;
        if(buttons==last&&buttons){if(start>=repeat_at){press|=buttons&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_UP|SCE_CTRL_DOWN);repeat_at=start+100000;}}
        else repeat_at=start+333333;
        last=buttons;
        int osi=settings_item,oss=social_item,oz=zone,os=selected,of=function,op=profile,ot=setting,oc=cat,ol=lib_pos,ofocus=cat_focus,ovol=music_volume,oo=option_open,oop=option_pos;
        int browser_was_open=zone==SYSTEM_PAGE&&system_page==SYS_BROWSER&&browser_notice;
        int old_ref=ref_page,old_notice=ref_notice,old_ref_cursor=ref_cursor,old_ref_tab=ref_social_tab,old_rail=ref_social_rail;
        int old_folder=folder_mode,old_folder_cursor=folder_cursor,old_sort=sort_open,old_sort_choice=sort_choice,old_power=power_pos,old_system=system_pos,old_store=store_filter,old_store_focus=store_focus,old_launch=launch_pending,old_store_view=store_view,old_store_detail=store_detail,old_store_cart=store_cart_count,old_store_letter=store_letter;
        applied_ui_press=0;
        int egg_before=egg_kind;
        if(folder_ime){touch_reset();press=0;}else if(egg_kind){touch_reset();if(press&SCE_CTRL_CIRCLE)egg_finish();}else if(touch_update(press)){press=0;}else input(press);
        int browser_error_opened=zone==SYSTEM_PAGE&&system_page==SYS_BROWSER&&browser_notice&&!browser_was_open;
        if(os!=selected||of!=function||op!=profile||ol!=lib_pos||oc!=cat)focus_age=0;
        if(os!=selected||of!=function||ol!=lib_pos||old_folder_cursor!=folder_cursor||touch_home_manual)navigation_until=start+240000;
        if(launch_pending>=0){launch_mix=fminf(1.f,launch_mix+dt/.85f);}
        else launch_mix=fmaxf(0,launch_mix-dt/.22f);
        /* Sound is bound to the applied action and actual state transition,
           not raw pad input (touch invokes the same input function). */
        unsigned action=applied_ui_press;
        int changed=oz!=zone||os!=selected||of!=function||op!=profile||ot!=setting||osi!=settings_item||oss!=social_item||oc!=cat||ol!=lib_pos||ofocus!=cat_focus||ovol!=music_volume||oo!=option_open||oop!=option_pos||old_ref!=ref_page||old_ref_cursor!=ref_cursor||old_ref_tab!=ref_social_tab||old_rail!=ref_social_rail||old_folder!=folder_mode||old_folder_cursor!=folder_cursor||old_sort!=sort_open||old_sort_choice!=sort_choice||old_power!=power_pos||old_system!=system_pos||old_store!=store_filter||old_store_focus!=store_focus||old_launch!=launch_pending||old_store_view!=store_view||old_store_detail!=store_detail||old_store_cart!=store_cart_count||old_store_letter!=store_letter;
        if(egg_kind||egg_before){login_sfx_due=0;}
        else if(browser_error_opened||(!old_notice&&ref_notice)){cue(FX_NEGATIVE_DIALOG);}
        else if(oz==WELCOME&&zone==LOGIN){cue(2);login_sfx_due=0;log_event("sfx profile picker confirm cue=2");}
        else if(oz==LOGIN&&zone==HOME){
            battery_home_request=1;cue(2);login_sfx_due=start+900000ULL;
            log_event("sfx profile accepted; login cue=5 scheduled after home presentation");
        }
        else if(oz==POWER_MENU&&zone==LOGIN){cue(10);login_sfx_due=0;}
        else if((!oo&&option_open)||(!old_sort&&sort_open)){cue(8);}
        else if((oo&&!option_open)||(old_sort&&!sort_open)){
            /* Reference: a selected Options action and a dismissed panel
               have distinct sounds; the ordinary Back cue is not either. */
            if(action&SCE_CTRL_CROSS)cue(6);
            else if(action&(SCE_CTRL_CIRCLE|SCE_CTRL_START))cue(7);
            else cue(3);
        }
        else if((action&SCE_CTRL_CIRCLE)&& (changed||old_notice!=ref_notice)){cue(3);}
        else if(old_notice&&!ref_notice){cue(3);}
        else if(action&(SCE_CTRL_CROSS|SCE_CTRL_START|SCE_CTRL_TRIANGLE)){
            if(changed||oz==SETTINGS_SUB||oz==GALLERY||oz==PHOTO_VIEW||oz==VIDEO_VIEW||oz==SYSTEM_PAGE||old_folder){
                cue(2);
            }
        }
        else if(changed){
            /* The new reference matches the same cursor cue in login and home. */
            cue(1);
        }
        if(login_sfx_due){
            if(zone==WELCOME||zone==LOGIN||launch_pending>=0||egg_kind){login_sfx_due=0;}
            else if(start>=login_sfx_due){cue(5);login_sfx_due=0;log_event("sfx login cue=5 home visible");}
        }
        if(!running)break;
        battery_poll(start);
        int ms=atomic_load(&music_state),mt=atomic_load(&music_track);if(ms!=last_music||mt!=last_track){log_event("music track=%d state=%d rc=%08X volume=%d",mt,ms,(unsigned)atomic_load(&music_rc),music_volume);last_music=ms;last_track=mt;}
        avatar_poll();social_poll();meta_poll();trophy_art_poll();gallery_poll();offline_poll();store_remote_poll();sa_poll();store_remote_refresh();egg_tick();update_layout();prepare_art();
        uint64_t prep_end=ticks();
        if(dynamic_theme)scene_time+=dt;
        vita2d_start_drawing();vita2d_clear_screen();
        int store_scene=zone==SYSTEM_PAGE&&system_page==SYS_STORE;
        if(!store_scene)backdrop(scene_time);
        float art_alpha=store_scene?0.f:draw_art_layers();
        if(art_alpha>.001f){
            gradient(0,0,960,544,C(3,17,65,(int)(116*art_alpha)),C(2,9,40,(int)(150*art_alpha)));
            ribbon(scene_time,0,0,.25f*art_alpha);
        }
        /* Overlapping short fades, no blank midpoint and no extra framebuffer.
           Never change input/music state: only the temporary draw zone. */
        int actual=zone;
        if(actual==WELCOME)welcome_age+=dt;
        float m=smooth01(page_age/.36f);
        shared_intro_brand=m<1.f&&((actual==LOGIN&&page_from==WELCOME)||(actual==WELCOME&&page_from==LOGIN));
        if(m<1.f&&page_from!=actual&&!(home_zone(page_from)&&home_zone(actual))&&page_from!=PHOTO_VIEW&&page_from!=VIDEO_VIEW&&actual!=VIDEO_VIEW&&actual!=PHOTO_VIEW){
            zone=page_from;ui_alpha=1.f-m;ui_y=-16.f*m;
            if(zone==WELCOME)welcome_draw();else if(zone==LOGIN)login_draw();else if(zone==LIBRARY||zone==SETTINGS||zone==POWER_MENU||zone==SAFETY_MENU||zone==SETTINGS_SUB||zone==SOCIAL_PAGE||zone==INFO_PAGE||zone==GALLERY||zone==PHOTO_VIEW||zone==VIDEO_VIEW||zone==SYSTEM_PAGE)list_draw();else home_draw();
        }
        zone=actual;int same_home=home_zone(page_from)&&home_zone(actual);ui_alpha=actual==VIDEO_VIEW||actual==PHOTO_VIEW||same_home?1.f:m;ui_y=actual==VIDEO_VIEW||actual==PHOTO_VIEW||same_home?0.f:20.f*(1.f-m);
        if(zone==WELCOME)welcome_draw();else if(zone==LOGIN)login_draw();else if(zone==LIBRARY||zone==SETTINGS||zone==POWER_MENU||zone==SAFETY_MENU||zone==SETTINGS_SUB||zone==SOCIAL_PAGE||zone==INFO_PAGE||zone==GALLERY||zone==PHOTO_VIEW||zone==VIDEO_VIEW||zone==SYSTEM_PAGE)list_draw();else home_draw();
        ui_alpha=1.f;ui_y=0;
        if(shared_intro_brand)brand_draw(1.f);
        shared_intro_brand=0;
        if(!store_scene){draw_home_footer();draw_options();folder_draw();}ref_draw();
        if(launch_mix>0&&launch_pending>=0&&launch_pending<count){
            /* Walkthrough 13:32: dissolve home into a native title splash. */
            float p=smooth01(fminf(1.f,launch_mix/.72f)),a=ui_alpha;
            box(0,0,960,544,C(0,0,0,(int)(255*p)));
            ui_alpha=p;int bg=bg_find(launch_pending);
            if(bg>=0&&backgrounds[bg].tex)fit_art(backgrounds[bg].tex,0,0,960,544,1);
            else centered(480,282,1.25f,WHITE,apps[launch_pending].name);
            ui_alpha=a;
        }
        if(strcmp(last_status,status)){snprintf(last_status,sizeof last_status,"%s",status);status_frames=210;}
        if(status_frames>0){status_frames--;if(!store_scene&&zone!=LOGIN&&zone!=WELCOME){box(65,454,830,34,C(4,26,72,185));text(77,478,.76,LIGHT,status);}}
        egg_draw();
        battery_draw(start);
        if(close_home_fade){uint64_t age=ticks()-close_home_fade;if(age>=430000)close_home_fade=0;else{float a=1.f-smooth01(age/430000.f);box(0,0,960,544,C(24,45,135,(int)(255*a)));}}
        vita2d_end_drawing();
        if(folder_ime){vita2d_common_dialog_update();folder_ime_poll();}
        /* libvita2d resets its transient vertex pool at the next scene. */
        uint64_t draw_end=ticks();vita2d_wait_rendering_done();
        uint64_t fence_end=ticks(),work=fence_end-start;vita2d_swap_buffers();uint64_t swap_end=ticks();
        uint64_t p=prep_end-start,d=draw_end-prep_end,g=fence_end-draw_end,v=swap_end-fence_end;
        prep_sum+=p;draw_sum+=d;gpu_sum+=g;swap_sum+=v;if(p>prep_max)prep_max=p;if(d>draw_max)draw_max=d;if(g>gpu_max)gpu_max=g;if(v>swap_max)swap_max=v;
        if(gfx_trial&&++gfx_frames>=120)gfx_confirm();
        if(launch_pending>=0&&launch_mix>=1.f)launch_now();
        uint64_t frame=ticks()-start;frames++;frame_total+=frame;work_total+=work;
        if(frame>frame_max)frame_max=frame;if(work>work_max)work_max=work;if(frame>25000)slow++;if(frame>18000)over_budget++;if(frame>33333)over_33++;
        uint64_t now=ticks();if(now-window>=3000000){
            log_event("perf frames=%u fps_x10=%lu avg_frame_us=%lu max_frame_us=%lu avg_work_us=%lu max_work_us=%lu slow=%u art_loads=%u bg_loads=%u art_misses=%u art_hits=%u art_total_us=%lu art_max_us=%lu",frames,(unsigned long)(frames*10000000ULL/(now-window)),(unsigned long)(frame_total/frames),(unsigned long)frame_max,(unsigned long)(work_total/frames),(unsigned long)work_max,slow,art_loads,bg_loads,art_misses,art_hits,(unsigned long)art_us,(unsigned long)art_max_us);
            log_event("frame stages prep=%lu/%lu draw=%lu/%lu gpu_wait=%lu/%lu swap=%lu/%lu over18ms=%u over33ms=%u msaa=%d scale=%d bg_worker=%d",(unsigned long)(prep_sum/frames),(unsigned long)prep_max,(unsigned long)(draw_sum/frames),(unsigned long)draw_max,(unsigned long)(gpu_sum/frames),(unsigned long)gpu_max,(unsigned long)(swap_sum/frames),(unsigned long)swap_max,over_budget,over_33,gfx_active,gfx_scale,atomic_load(&background_state));
            prep_sum=draw_sum=gpu_sum=swap_sum=prep_max=draw_max=gpu_max=swap_max=0;over_budget=over_33=0;
            window=now;frames=slow=art_loads=bg_loads=art_misses=art_hits=0;frame_total=frame_max=work_total=work_max=art_us=art_max_us=0;
            log_event("art pipeline uploads=%u stale=%u worker_state=%d",uploads,stale_jobs,atomic_load(&loader_state));uploads=stale_jobs=0;
            log_event("background cache hits=%u transitions=%u evictions=%u front=%d next=%d",bg_cache_hits,bg_transitions,bg_evictions,bg_front,bg_next);bg_cache_hits=bg_transitions=bg_evictions=0;
        }
        if((now>=navigation_until&&now-last_flush>=1000000)||now-last_flush>=5000000){flush_log();last_flush=now;}
    }
    egg_finish();offline_shutdown();gallery_shutdown();music_shutdown();free_effects();stop_loader();trophy_art_shutdown();social_shutdown();meta_shutdown();avatar_shutdown();
    gfx_confirm();log_event("normal exit");flush_log();
    clear_icons();battery_assets_free();ui_free();if(boot_logo)vita2d_free_texture(boot_logo);if(avatar_tex)vita2d_free_texture(avatar_tex);if(welcome_logo)vita2d_free_texture(welcome_logo);vita2d_free_pgf(font);vita2d_fini();
    launcher_ps_unlock();launch_at_exit();
    if(log_file){fclose(log_file);log_file=NULL;}return 0;
}
