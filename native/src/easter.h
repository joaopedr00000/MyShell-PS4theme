#pragma once
/* Private optional local animation assets. No MP4/AvPlayer, no OS restart.
   ORB1: LE width,height,fps,count, then each length + zlib RGBA frame. */
static FILE *egg_file;
static vita2d_texture *egg_tex;
static unsigned char *egg_raw,*egg_zip;
static uint32_t egg_w,egg_h,egg_fps,egg_count,egg_frame;
static size_t egg_bytes,egg_cap;
static uint64_t egg_at,egg_seed;
static int egg_forced;
static int egg_read32(FILE *f,uint32_t *v){unsigned char b[4];if(fread(b,1,4,f)!=4)return 0;*v=u32(b);return 1;}
static void egg_close_frames(void){
    if(egg_file){fclose(egg_file);egg_file=NULL;}
    if(egg_tex){vita2d_wait_rendering_done();vita2d_free_texture(egg_tex);egg_tex=NULL;}
    free(egg_raw);egg_raw=NULL;free(egg_zip);egg_zip=NULL;egg_frame=0;
}
static int egg_open_frames(const char *path){
    egg_close_frames();egg_file=fopen(path,"rb");if(!egg_file)return 0;
    unsigned char m[4];if(fread(m,1,4,egg_file)!=4||memcmp(m,"ORB1",4)||!egg_read32(egg_file,&egg_w)||!egg_read32(egg_file,&egg_h)||!egg_read32(egg_file,&egg_fps)||!egg_read32(egg_file,&egg_count)||!egg_w||egg_w>640||!egg_h||egg_h>480||!egg_fps||egg_fps>30||!egg_count||egg_count>900)goto fail;
    egg_bytes=(size_t)egg_w*egg_h*4;egg_cap=compressBound(egg_bytes);egg_raw=malloc(egg_bytes);egg_zip=malloc(egg_cap);egg_tex=vita2d_create_empty_texture(egg_w,egg_h);
    if(!egg_raw||!egg_zip||!egg_tex)goto fail;
    vita2d_texture_set_filters(egg_tex,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);return 1;
fail:egg_close_frames();return 0;
}
static int egg_next_frame(int upload){
    uint32_t n;if(!egg_file||egg_frame>=egg_count||!egg_read32(egg_file,&n)||!n||n>egg_cap||fread(egg_zip,1,n,egg_file)!=n)return 0;
    egg_frame++;
    if(!upload)return 1;
    uLongf out=egg_bytes;if(uncompress(egg_raw,&out,egg_zip,n)!=Z_OK||out!=egg_bytes)return 0;
    vita2d_wait_rendering_done();unsigned char *p=vita2d_texture_get_datap(egg_tex);unsigned stride=vita2d_texture_get_stride(egg_tex);
    if(!p||stride<egg_w*4)return 0;for(unsigned y=0;y<egg_h;y++)memcpy(p+y*stride,egg_raw+(size_t)y*egg_w*4,egg_w*4);return 1;
}
static const char *egg_marker(int k){return k==1?DATA "/.browser-seen":DATA "/.psn-seen";}
static int egg_mark(int k){FILE *f=fopen(egg_marker(k),"wb");if(!f)return 0;int ok=fputc('1',f)!=EOF;return fclose(f)==0&&ok;}
static int egg_exists(const char *p){SceIoStat st;return sceIoGetstat(p,&st)>=0&&st.st_size>0;}
static unsigned egg_random(void){if(!egg_seed)egg_seed=ticks()^((uint64_t)time(NULL)<<21)^0x9e3779b97f4a7c15ULL;egg_seed^=egg_seed<<13;egg_seed^=egg_seed>>7;egg_seed^=egg_seed<<17;return (unsigned)(egg_seed>>16);}
static void egg_finish(void){
    if(!egg_kind)return;int k=egg_kind;egg_close_frames();egg_kind=egg_stage=0;atomic_store(&sfx_event,0);
    if(k==2){browser_notice=0;move_zone(HOME);}else music_update();
    log_event("offline sequence finished kind=%d",k);flush_log();
}
static int egg_clip(int stage){
    const char *p=stage==2?"app0:/extras/startup.orb":"app0:/extras/error.orb";
    if(!egg_open_frames(p)||!egg_next_frame(1))return 0;
    egg_stage=stage;egg_at=ticks();atomic_store(&sfx_event,0);atomic_store(&music_active,stage==2?4:3);return 1;
}
static int egg_try(int k,int force){
    if(egg_kind||!egg_exists("app0:/extras/error.orb")||!egg_exists("app0:/extras/error.ogg")||(k==2&&(!egg_exists("app0:/extras/startup.orb")||!egg_exists("app0:/extras/startup.ogg"))))return 0;
    if(!force&&(egg_exists(egg_marker(k))||egg_random()%100u>=(k==1?1u:2u)))return 0;
    egg_kind=k;egg_forced=force;egg_stage=0;egg_at=ticks();atomic_store(&sfx_event,0);atomic_store(&music_active,0);
    if(k==1&&!egg_clip(1)){egg_finish();return 0;}
    if(!force&&!egg_mark(k)){egg_finish();return 0;}log_event("offline sequence start kind=%d test=%d",k,force);flush_log();return 1;
}
static void egg_tick(void){
    if(!egg_kind)return;
    uint64_t elapsed=ticks()-egg_at;
    if(!egg_stage){if(elapsed>=2200000&&!egg_clip(1))egg_finish();return;}
    uint64_t target=elapsed*egg_fps/1000000;
    if(target>=egg_count){
        if(egg_kind==2&&egg_stage==1){if(!egg_clip(2))egg_finish();}else egg_finish();return;
    }
    /* Keep work bounded, drop late frames, upload only the newest one. */
    unsigned limit=egg_frame+8;if(target>=limit)target=limit-1;
    while(egg_frame<=target)if(!egg_next_frame(egg_frame==target)){egg_finish();return;}
}
static void egg_draw(void){
    if(!egg_kind)return;
    if(egg_kind==1){
        if(egg_tex)fit_art(egg_tex,0,0,960,544,0);
    }else{
        box(0,0,960,544,C(0,0,0,255));
        if(!egg_stage){
            centered(480,220,1.0f,WHITE,"Searching PlayStation Network...");
            int n=(int)((ticks()-egg_at)/140000)%4;
            if(loading_tex[n])fit_art(loading_tex[n],450,260,60,60,0);
            else centered(480,300,.9f,WHITE,"Please wait...");
        }else if(egg_tex){
            if(egg_stage==1){box(0,0,960,544,C(0,0,70,255));}
            fit_art(egg_tex,0,0,960,544,0);
        }
    }
}
