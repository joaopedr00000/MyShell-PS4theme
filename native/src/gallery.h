#pragma once
/* Read-only local media; bounded scan and CPU decode worker, render-thread textures.
 * Native AvPlayer API: https://docs.vitasdk.org/group__SceAvPlayer.html */
#define MEDIA_MAX 2048
#define MEDIA_THUMBS 12
typedef struct {char path[384];int type,album;uint64_t bytes;} MediaEntry;
static MediaEntry media[MEDIA_MAX];
static int media_n,media_limit_hit,media_album,media_filter,media_focus,media_pos,media_count,media_items[MEDIA_MAX],media_open=-1,media_albums=1;
static int media_top,media_information,media_panel,media_panel_pos;static float media_scroll,media_overlay;
static atomic_int media_state,media_stop;
static SceUID media_thread=-1;
static ArtJob media_job;
static int media_request=-1,media_full,media_wanted=-1,media_completed=-1;
static vita2d_texture *media_photo;
static struct {int ix,stamp;vita2d_texture *tex;} media_thumbs[MEDIA_THUMBS];
static int media_stamp,media_video_pending=-1;
static char media_photo_mount[16];static int media_photo_mounted;
static int lv_thumbnail(const char *path,uint64_t size,ArtJob *job);
static int media_type(const char *p){const char *e=strrchr(p,'.');if(!e)return 0;
    if(!strcasecmp(e,".jpg")||!strcasecmp(e,".jpeg")||!strcasecmp(e,".png"))return 1;
    if(!strcasecmp(e,".mp4")||!strcasecmp(e,".m4v")||!strcasecmp(e,".avi"))return 2;return 0;}
static const char *media_name(int ix){const char *p=strrchr(media[ix].path,'/');return p?p+1:media[ix].path;}
static void media_scan(const char *root,int album,int depth){
    if(depth>9||atomic_load(&media_stop)||media_n>=MEDIA_MAX)return;
    SceUID d=sceIoDopen(root);if(d<0){if(depth<2)log_event("gallery directory open root=%s rc=%08X",root,(unsigned)d);return;}
    int before=media_n,entries=0,readrc=0;SceIoDirent e;
    for(;;){memset(&e,0,sizeof e);if(atomic_load(&media_stop)||(readrc=sceIoDread(d,&e))<=0)break;entries++;
        if(media_n>=MEDIA_MAX){media_limit_hit=1;break;}
        if(e.d_name[0]=='.'||strchr(e.d_name,'/')||strchr(e.d_name,':'))continue;
        char p[384];int n=snprintf(p,sizeof p,"%s%s%s",root,root[strlen(root)-1]=='/'||root[strlen(root)-1]==':'?"":"/",e.d_name);if(n<0||n>=(int)sizeof p)continue;
        int a=album;if(!strcasecmp(e.d_name,"SCREENSHOT"))a=1;else if(!strcasecmp(e.d_name,"CAMERA"))a=2;
        if(SCE_S_ISDIR(e.d_stat.st_mode)){media_scan(p,a,depth+1);continue;}
        int t=media_type(p);if(t&&SCE_S_ISREG(e.d_stat.st_mode)&&e.d_stat.st_size>0){
            MediaEntry *m=&media[media_n++];snprintf(m->path,sizeof m->path,"%s",p);m->type=t;m->album=t==2?3:a;m->bytes=e.d_stat.st_size;
        }
    }sceIoDclose(d);if(depth<2)log_event("gallery directory root=%s entries=%d added=%d read=%08X",root,entries,media_n-before,(unsigned)readrc);
}
static int media_cmp(const void *a,const void *b){return strcasecmp(((const MediaEntry*)a)->path,((const MediaEntry*)b)->path);}
static int gallery_worker(SceSize n,void *arg){
    (void)n;(void)arg;
    while(!atomic_load(&media_stop)){
        int st=atomic_load(&media_state);
        if(st==1){media_n=media_limit_hit=0;
            const char *roots[]={"ux0:picture","ux0:video","uma0:picture","uma0:video","imc0:picture","imc0:video",DATA "/media"};
            for(unsigned i=0;i<sizeof roots/sizeof roots[0]&&!atomic_load(&media_stop);i++){
                int before=media_n;media_scan(roots[i],0,0);
                if(i==0&&media_n==before){
                    if(!media_photo_mounted){memset(media_photo_mount,0,sizeof media_photo_mount);int rc=sceAppMgrAppDataMount(100,media_photo_mount);log_event("gallery photo mount rc=%08X mount=%s",(unsigned)rc,media_photo_mount);if(rc>=0&&media_photo_mount[0])media_photo_mounted=1;}
                    if(media_photo_mounted)media_scan(media_photo_mount,0,0);
                    if(media_n==before)media_scan("photo0:",0,0);
                }
                if(media_n==before&&i<6){char alt[64];snprintf(alt,sizeof alt,"%.4s/%s",roots[i],roots[i]+4);media_scan(alt,0,0);}
            }
            qsort(media,media_n,sizeof media[0],media_cmp);atomic_store(&media_state,2);
        }else if(st==3){
            memset(&media_job,0,sizeof media_job);media_job.bg=1;
            if(media_request>=0&&media_request<media_n){MediaEntry *e=&media[media_request];if(e->type==2){const char *ext=strrchr(e->path,'.');if(!media_full&&ext&&strcasecmp(ext,".avi"))lv_thumbnail(e->path,e->bytes,&media_job);}else load_art_cpu(e->path,&media_job);}
            if(media_job.pixels&&!media_full){unsigned w=media_job.w,h=media_job.h,m=w>h?w:h;
                if(m>192){unsigned nw=w*192/m,nh=h*192/m;if(!nw)nw=1;if(!nh)nh=1;
                    unsigned char *p=malloc(nw*nh*4);if(p){for(unsigned y=0;y<nh;y++)for(unsigned x=0;x<nw;x++)memcpy(p+((size_t)y*nw+x)*4,media_job.pixels+((size_t)(y*h/nh)*w+x*w/nw)*4,4);free(media_job.pixels);media_job.pixels=p;media_job.w=nw;media_job.h=nh;}
                    else{free(media_job.pixels);media_job.pixels=NULL;}}
            }atomic_store(&media_state,4);
        }else sceKernelDelayThread(20000);
    }return 0;
}
static void gallery_clear(void){
    if(media_photo){vita2d_free_texture(media_photo);media_photo=NULL;}
    for(int i=0;i<MEDIA_THUMBS;i++){if(media_thumbs[i].tex)vita2d_free_texture(media_thumbs[i].tex);media_thumbs[i].tex=NULL;media_thumbs[i].ix=-1;}
}
static void gallery_rebuild(void){
    media_count=0;media_pos=media_top=0;media_scroll=0;
    for(int i=0;i<media_n;i++)if((!media_album||media[i].album==media_album)&&(!media_filter||media[i].type==media_filter))media_items[media_count++]=i;
}
static void gallery_start(void){sceIoMkdir(DATA "/media",0777);gallery_clear();media_thread=start_worker("orbisGallery",gallery_worker);}
static void gallery_enter(void){
    media_albums=1;media_album=media_filter=media_focus=media_pos=0;media_open=-1;media_wanted=-1;
    if(atomic_load(&media_state)==0&&media_thread>=0){gallery_clear();media_count=0;atomic_store(&media_state,1);}
}
static int thumb_slot(int ix){for(int i=0;i<MEDIA_THUMBS;i++)if(media_thumbs[i].ix==ix)return i;return -1;}
static void media_queue(int ix,int full){if(atomic_load(&media_state)!=0||ix<0||ix>=media_n)return;media_request=ix;media_full=full;atomic_store(&media_state,3);}
/* Native hardware video. Texture buffers allocated in GPU-mapped CDRAM,
 * retained by AvPlayer until close; frame descriptor is never freed as a vita2d texture. */
#include "mjpeg.h"
#include "local_video.h"
static SceAvPlayerHandle movie;
static int movie_valid,movie_module_loaded;
static vita2d_texture movie_tex;
static SceUID movie_audio=-1;
static atomic_int movie_stop,movie_audio_rc;
extern int sceAvPlayerStreamCount(SceAvPlayerHandle);
extern int sceAvPlayerEnableStream(SceAvPlayerHandle,uint32_t);
static int movie_has_frame,movie_paused,movie_ended,movie_started_manual,movie_auto,movie_error;
static uint64_t movie_next_probe,movie_next_log;
static atomic_int movie_event,movie_event_count,movie_ready,movie_allocs,movie_alloc_fail;
static int movie_last_event,movie_streams,movie_retry_used;
/* READY is event 2 in the native AvPlayer event protocol. Keep callbacks nonblocking. */
static void movie_event_cb(void *p,int32_t event,int32_t source,void *data){(void)p;(void)source;(void)data;atomic_store(&movie_event,event);atomic_fetch_add(&movie_event_count,1);if(event==2)atomic_store(&movie_ready,1);}
static SceUID movie_fd=-1;static char movie_path[384];static uint64_t movie_file_size;static int movie_test;static atomic_int movie_reads;
static int movie_file_open(void *p,const char *name){(void)p;(void)name;if(movie_fd>=0)sceIoClose(movie_fd);movie_fd=sceIoOpen(movie_path,SCE_O_RDONLY,0);return movie_fd<0?movie_fd:0;}
static int movie_file_close(void *p){(void)p;if(movie_fd>=0){sceIoClose(movie_fd);movie_fd=-1;}return 0;}
static uint64_t movie_file_length(void *p){(void)p;return movie_file_size;}
static int movie_file_read(void *p,uint8_t *buf,uint64_t pos,uint32_t len){(void)p;if(movie_fd<0||pos>=movie_file_size)return 0;if(len>movie_file_size-pos)len=(uint32_t)(movie_file_size-pos);if(sceIoLseek(movie_fd,pos,SCE_SEEK_SET)<0)return -1;int rc=sceIoRead(movie_fd,buf,len);atomic_fetch_add(&movie_reads,1);return rc;}
static uint32_t movie_w,movie_h;
static uint64_t movie_started,movie_last,movie_duration;
static void *movie_alloc(void *arg,uint32_t align,uint32_t size){(void)arg;if(align<sizeof(void*))align=sizeof(void*);return memalign(align,size);}
static void movie_free(void *arg,void *p){(void)arg;free(p);}
static void *movie_alloc_frame(void *arg,uint32_t align,uint32_t size){
    (void)arg;if(!size||size>32*1024*1024||align>0x40000)return NULL;
    size=(size+0x3ffff)&~0x3ffffu;
    SceUID uid=sceKernelAllocMemBlock("orbisVideo",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,size,NULL);
    if(uid<0){atomic_fetch_add(&movie_alloc_fail,1);return NULL;}void *p=NULL;
    if(sceKernelGetMemBlockBase(uid,&p)<0||sceGxmMapMemory(p,size,SCE_GXM_MEMORY_ATTRIB_READ|SCE_GXM_MEMORY_ATTRIB_WRITE)<0){sceKernelFreeMemBlock(uid);atomic_fetch_add(&movie_alloc_fail,1);return NULL;}
    atomic_fetch_add(&movie_allocs,1);return p;
}
static void movie_free_frame(void *arg,void *p){(void)arg;if(!p)return;SceUID uid=sceKernelFindMemBlockByAddr(p,0);sceGxmUnmapMemory(p);if(uid>=0)sceKernelFreeMemBlock(uid);}
static int movie_audio_worker(SceSize n,void *arg){
    (void)n;(void)arg;int port=-1,rate=0,ch=0,samples=0;
    while(!atomic_load(&movie_stop)){
        SceAvPlayerFrameInfo f={0};
        if(!sceAvPlayerGetAudioData(movie,&f)){sceKernelDelayThread(5000);continue;}
        int c=f.details.audio.channelCount,r=f.details.audio.sampleRate;
        if(!f.pData||(c!=1&&c!=2)||r<8000||r>48000)continue;
        int num=f.details.audio.size/(2*c);if(num<64||num>8192||num%64)continue;
        if(port<0||rate!=r||ch!=c||samples!=num){
            if(port>=0)sceAudioOutReleasePort(port);
            port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,num,r,c==2?SCE_AUDIO_OUT_MODE_STEREO:SCE_AUDIO_OUT_MODE_MONO);
            if(port<0)port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,num,r,c==2?SCE_AUDIO_OUT_MODE_STEREO:SCE_AUDIO_OUT_MODE_MONO);
            if(port<0){atomic_store(&movie_audio_rc,port);sceKernelDelayThread(20000);continue;}rate=r;ch=c;samples=num;
        }
        int rc=sceAudioOutOutput(port,f.pData);if(rc<0)atomic_store(&movie_audio_rc,rc);
    }if(port>=0)sceAudioOutReleasePort(port);return 0;
}
static void movie_close(void){
    lv_close();mj_close();atomic_store(&movie_stop,1);
    if(movie_audio>=0){sceKernelWaitThreadEnd(movie_audio,NULL,NULL);sceKernelDeleteThread(movie_audio);movie_audio=-1;}
    if(movie_valid){vita2d_wait_rendering_done();int stop=sceAvPlayerStop(movie);int close=sceAvPlayerClose(movie);log_event("gallery video close stop=%08X close=%08X audio_rc=%08X",(unsigned)stop,(unsigned)close,(unsigned)atomic_load(&movie_audio_rc));movie_valid=0;movie=0;}
    movie_file_close(NULL);movie_has_frame=movie_paused=movie_ended=movie_started_manual=movie_error=0;
}
static int movie_start(int ix){
    movie_close();atomic_store(&music_active,0);atomic_store(&sfx_event,0);
    const char *path=movie_test?"app0:/media-test/sample.mp4":media[ix].path;SceIoStat st;if(sceIoGetstat(path,&st)<0||st.st_size<=0){log_event("gallery media stat failed");return 0;}
    const char *ext=strrchr(path,'.');if(ext&&!strcasecmp(ext,".avi")){int ok=mj_open(path);log_event("gallery MJPEG open=%d",ok);return ok;}
    snprintf(movie_path,sizeof movie_path,"%s",path);movie_file_size=st.st_size;atomic_store(&movie_reads,0);
    /* Direct MP4 pipeline is the default, AvPlayer remains a fallback. */
    if(movie_auto==1){sceKernelDelayThread(50000);clear_icons();if(lv_open(path,st.st_size))return 1;log_event("local AVC unavailable, falling back to AvPlayer");}
    /* Let the BGM worker release its audio port before video audio starts. */
    sceKernelDelayThread(50000);
    int rc=0;if(!movie_module_loaded){rc=sceSysmoduleLoadModule(SCE_SYSMODULE_AVPLAYER);if(rc<0){log_event("gallery AV module rc=%08X",(unsigned)rc);music_update();return 0;}movie_module_loaded=1;}
    clear_icons(); /* free launcher art VRAM before decoder allocates frames */
    SceAvPlayerInitData p={0};
    p.memoryReplacement.allocate=movie_alloc;p.memoryReplacement.deallocate=movie_free;
    p.memoryReplacement.allocateTexture=movie_alloc_frame;p.memoryReplacement.deallocateTexture=movie_free_frame;
    p.basePriority=125;p.numOutputVideoFrameBuffers=4;p.autoStart=movie_auto==1?SCE_TRUE:SCE_FALSE;
    p.debugLevel=3;p.eventReplacement.objectPointer=&movie;p.eventReplacement.eventCallback=movie_event_cb;
    if(movie_auto==2){p.fileReplacement.objectPointer=&movie;p.fileReplacement.open=movie_file_open;p.fileReplacement.close=movie_file_close;p.fileReplacement.readOffset=movie_file_read;p.fileReplacement.size=movie_file_length;}
    atomic_store(&movie_event,0);atomic_store(&movie_event_count,0);atomic_store(&movie_ready,0);atomic_store(&movie_allocs,0);atomic_store(&movie_alloc_fail,0);movie_last_event=0;movie_streams=-1;movie_next_log=0;
    movie=sceAvPlayerInit(&p);
    /* Hardware log shows changing 0x815xxxxx values: signed int is an
       opaque pointer-like handle. Verify mapped memory for negative handles,
       rather than rejecting the sign bit or accepting arbitrary error codes. */
    uint32_t raw=(uint32_t)movie;
    SceUID block=raw>=0x81000000u&&raw<0xa0000000u&&!(raw&3)?sceKernelFindMemBlockByAddr((void*)(uintptr_t)raw,0):-1;
    movie_valid=movie>0||(block>=0&&raw>=0x81000000u);
    log_event("gallery AV init handle=%08X mapped=%08X valid=%d auto=%d",raw,(unsigned)block,movie_valid,movie_auto);flush_log();
    if(!movie_valid){movie=0;music_update();return 0;}
    log_event("gallery AV opening media bytes=%llu",(unsigned long long)movie_file_size);
    rc=sceAvPlayerAddSource(movie,movie_path);log_event("gallery AV add source rc=%08X",(unsigned)rc);if(rc<0){log_event("gallery AV source rc=%08X",(unsigned)rc);movie_close();music_update();return 0;}
    sceAvPlayerSetLooping(movie,SCE_FALSE);memset(&movie_tex,0,sizeof movie_tex);
    movie_started=movie_last=ticks();movie_next_probe=0;movie_duration=0;atomic_store(&movie_stop,0);atomic_store(&movie_audio_rc,0);
    if(movie_auto==1){movie_started_manual=1;movie_audio=start_worker("orbisVideoAudio",movie_audio_worker);}return 1;
}
static void movie_poll(void){
    if(lv.active){lv_poll();return;}
    if(mj_active){mj_poll();return;}
    if(!movie_valid||movie_ended)return;
    uint64_t now=ticks();int ev=atomic_load(&movie_event_count);
    if(ev!=movie_last_event||now>=movie_next_log){
        movie_last_event=ev;movie_next_log=now+1000000;
        movie_streams=sceAvPlayerStreamCount(movie);
        log_event("gallery AV state mode=%d event=%d events=%d ready=%d streams=%d active=%d reads=%d alloc=%d alloc_fail=%d ms=%llu",movie_auto,atomic_load(&movie_event),ev,atomic_load(&movie_ready),movie_streams,sceAvPlayerIsActive(movie),atomic_load(&movie_reads),atomic_load(&movie_allocs),atomic_load(&movie_alloc_fail),(unsigned long long)(now-movie_started)/1000);flush_log();
    }
    if(!movie_started_manual){
        if(now>=movie_next_probe){
            movie_next_probe=now+250000;
            int n=sceAvPlayerStreamCount(movie);
            if(n>0&&n<=32&&(atomic_load(&movie_ready)||now-movie_started>500000)){
                int video=0,audio=0;
                for(int i=0;i<n;i++){SceAvPlayerStreamInfo info={0};int rc=sceAvPlayerGetStreamInfo(movie,i,&info);
                    log_event("gallery stream %d info=%08X type=%u",i,(unsigned)rc,info.type);
                    if(rc<0)continue;
                    if((info.type==SCE_AVPLAYER_VIDEO&&!video)||(info.type==SCE_AVPLAYER_AUDIO&&!audio)){
                        rc=sceAvPlayerEnableStream(movie,i);log_event("gallery stream %d enable=%08X",i,(unsigned)rc);
                        if(rc>=0){if(info.type==SCE_AVPLAYER_VIDEO){video=1;movie_duration=info.duration;}else audio=1;}
                    }
                }
                if(video){int rc=sceAvPlayerStart(movie);log_event("gallery manual start rc=%08X streams=%d",(unsigned)rc,n);flush_log();if(rc>=0){movie_started_manual=1;movie_started=now;movie_audio=start_worker("orbisVideoAudio",movie_audio_worker);}}
            }
        }
        if(!movie_started_manual){
            if(now-movie_started>8000000){log_event("gallery manual startup timeout reads=%d",atomic_load(&movie_reads));flush_log();movie_ended=movie_error=1;}
            return;
        }
    }
    SceAvPlayerFrameInfo f={0};
    vita2d_wait_rendering_done();
    if(!movie_paused&&sceAvPlayerGetVideoData(movie,&f)&&f.pData&&f.details.video.width>0&&f.details.video.height>0&&f.details.video.width<=1920&&f.details.video.height<=1088){
        movie_w=f.details.video.width;movie_h=f.details.video.height;
        if(sceGxmTextureInitLinear(&movie_tex.gxm_tex,f.pData,SCE_GXM_TEXTURE_FORMAT_YVU420P2_CSC1,movie_w,movie_h,0)>=0){
            vita2d_texture_set_filters(&movie_tex,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
            if(!movie_has_frame){log_event("gallery AV first frame %ux%u",movie_w,movie_h);flush_log();}movie_has_frame=1;movie_last=ticks();
        }
    }
    if(!movie_duration)for(int i=0;i<8;i++){SceAvPlayerStreamInfo info={0};if(sceAvPlayerGetStreamInfo(movie,i,&info)<0)break;if(info.type==SCE_AVPLAYER_VIDEO){movie_duration=info.duration;break;}}
    if(!movie_paused&&((!movie_has_frame&&ticks()-movie_started>8000000)||(movie_has_frame&&!sceAvPlayerIsActive(movie)&&ticks()-movie_last>500000))){movie_error=!movie_has_frame;movie_ended=1;atomic_store(&movie_stop,1);movie_has_frame=0;log_event("gallery playback end error=%d",movie_error);flush_log();}
}
static void gallery_poll(void){
    int st=atomic_load(&media_state);
    if(st==2){gallery_rebuild();atomic_store(&media_state,0);log_event("gallery indexed=%d capped=%d",media_n,media_limit_hit);}
    else if(st==4){
        if(media_full){if(zone==PHOTO_VIEW&&media_request==media_wanted){if(media_photo)vita2d_free_texture(media_photo);media_photo=upload_art(&media_job);media_completed=media_request;}}
        else if(zone==GALLERY&&!media_albums){int slot=0;for(int i=0;i<MEDIA_THUMBS;i++){if(media_thumbs[i].ix<0){slot=i;break;}if(media_thumbs[i].stamp<media_thumbs[slot].stamp)slot=i;}
            if(media_thumbs[slot].tex)vita2d_free_texture(media_thumbs[slot].tex);media_thumbs[slot].tex=upload_art(&media_job);media_thumbs[slot].ix=media_request;media_thumbs[slot].stamp=++media_stamp;}
        free(media_job.pixels);media_job.pixels=NULL;atomic_store(&media_state,0);
    }
    if(zone==GALLERY&&!media_albums){
        int row=media_pos/3;if(row<media_top)media_top=row;if(row>=media_top+3)media_top=row-2;
        media_scroll+=(media_top*116.f-media_scroll)*(1-expf(-18*dt));
        if(atomic_load(&media_state)==0)for(int i=media_top*3;i<media_count&&i<(media_top+4)*3;i++){int ix=media_items[i];if(thumb_slot(ix)<0){media_queue(ix,0);break;}}
    }else if(zone==PHOTO_VIEW&&media_wanted>=0&&atomic_load(&media_state)==0&&media_completed!=media_wanted)media_queue(media_wanted,1);
    if(zone==VIDEO_VIEW&&media_video_pending>=0&&atomic_load(&media_state)!=3){int ix=media_video_pending;media_video_pending=-1;if(!movie_start(ix))movie_error=movie_ended=1;}
    if(zone==VIDEO_VIEW&&media_video_pending<0){movie_poll();if(movie_error&&!movie_retry_used&&movie_auto==1&&!mj_active){movie_retry_used=1;movie_auto=0;log_event("gallery automatic fallback to event-driven mode");if(!movie_start(media_open))movie_error=movie_ended=1;}}
    if(media_overlay>0)media_overlay=fmaxf(0,media_overlay-dt);
}
static void gallery_open(int ix){
    media_open=ix;media_overlay=3.f;media_information=media_panel=media_panel_pos=0;movie_test=0;
    if(media[ix].type==1){if(media_photo){vita2d_free_texture(media_photo);media_photo=NULL;}media_completed=-1;media_wanted=ix;if(atomic_load(&media_state)==0)media_queue(ix,1);move_zone(PHOTO_VIEW);}
    else {movie_auto=1;movie_retry_used=0;if(atomic_load(&media_state)==3){media_video_pending=ix;move_zone(VIDEO_VIEW);return;}int ok=movie_start(ix);move_zone(VIDEO_VIEW);if(!ok){movie_ended=movie_error=1;media_overlay=3;}}
}
static void gallery_test(int software){movie_test=1;media_open=-1;media_overlay=3;movie_auto=1;movie_retry_used=software;int ok;if(software){movie_close();ok=mj_open("app0:/media-test/sample.avi");log_event("gallery independent MJPEG test open=%d",ok);flush_log();}else ok=movie_start(-1);move_zone(VIDEO_VIEW);if(!ok)movie_error=movie_ended=1;}
static void gallery_input(unsigned p){
    if(zone==PHOTO_VIEW||zone==VIDEO_VIEW){
        if(p&SCE_CTRL_TRIANGLE){media_information=!media_information;media_panel=0;media_overlay=0;return;}
        if(p&SCE_CTRL_START){media_panel=!media_panel;media_information=0;media_panel_pos=0;media_overlay=0;return;}
        if((p&SCE_CTRL_CIRCLE)&&(media_information||media_panel)){media_information=media_panel=0;return;}
        if(media_panel){
            int max=zone==VIDEO_VIEW?2:1;
            if(p&SCE_CTRL_LEFT)media_panel_pos=media_panel_pos>0?media_panel_pos-1:0;
            if(p&SCE_CTRL_RIGHT)media_panel_pos=media_panel_pos<max?media_panel_pos+1:max;
            if(!(p&SCE_CTRL_CROSS))return;
            p=zone==VIDEO_VIEW?(media_panel_pos==0?SCE_CTRL_LEFT:media_panel_pos==1?SCE_CTRL_CROSS:SCE_CTRL_RIGHT):(media_panel_pos==0?SCE_CTRL_LEFT:SCE_CTRL_RIGHT);
        }
    }
    if(zone==VIDEO_VIEW){
        if(media_video_pending>=0){if(p&SCE_CTRL_CIRCLE){media_video_pending=-1;move_zone(GALLERY);}return;}
        if(p&SCE_CTRL_CIRCLE){movie_close();move_zone(movie_test?SYSTEM_PAGE:GALLERY);movie_test=0;return;}
        if(lv.active){lv_input(p);return;}
        if(mj_active){mj_input(p);return;}
        if(p&SCE_CTRL_SQUARE){if(movie_test){movie_close();if(mj_open("app0:/media-test/sample.avi")){media_overlay=3;}else {movie_ended=movie_error=1;}}return;}

        if(movie_ended){if(p&SCE_CTRL_CROSS){movie_retry_used=1;if(!movie_start(media_open))movie_ended=movie_error=1;}return;}
        if(!movie_started_manual)return;
        if(p&SCE_CTRL_CROSS){int rc=movie_paused?sceAvPlayerResume(movie):sceAvPlayerPause(movie);if(rc>=0)movie_paused=!movie_paused;}
        if(p&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){
            uint64_t cur=sceAvPlayerCurrentTime(movie),jump=(p&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))?30000:10000;
            uint64_t to=(p&(SCE_CTRL_LEFT|SCE_CTRL_LTRIGGER))?(cur>jump?cur-jump:0):cur+jump;
            if(movie_duration&&to>=movie_duration)to=movie_duration>1000?movie_duration-1000:0;
            sceAvPlayerJumpToTime(movie,to);
        }return;
    }
    if(zone==PHOTO_VIEW){
        if(p&SCE_CTRL_CIRCLE){media_wanted=-1;move_zone(GALLERY);return;}
        if(p&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){
            int dir=p&(SCE_CTRL_LEFT|SCE_CTRL_LTRIGGER)?-1:1;for(int i=media_pos+dir;i>=0&&i<media_count;i+=dir)if(media[media_items[i]].type==1){media_pos=i;gallery_open(media_items[i]);break;}
        }return;
    }
    if(p&SCE_CTRL_CIRCLE){if(!media_albums){media_albums=1;media_focus=0;return;}move_zone(media_mode?SYSTEM_PAGE:HOME);return;}
    
    if(atomic_load(&media_state)==1)return;
    if(media_albums){
        if(p&SCE_CTRL_LEFT&&media_album>0)media_album--;if(p&SCE_CTRL_RIGHT&&media_album<3)media_album++;
        if(p&SCE_CTRL_UP)media_album=media_album>=2?media_album-2:media_album;
        if(p&SCE_CTRL_DOWN)media_album=media_album<2?media_album+2:media_album;
        if(p&SCE_CTRL_CROSS){media_albums=0;media_filter=0;media_focus=1;gallery_rebuild();}
        if((p&SCE_CTRL_TRIANGLE)&&atomic_load(&media_state)==0){gallery_clear();atomic_store(&media_state,1);}
        return;
    }
    if(!media_focus){int old=media_filter;if(p&SCE_CTRL_UP&&media_filter>0)media_filter--;if(p&SCE_CTRL_DOWN&&media_filter<2)media_filter++;if(old!=media_filter)gallery_rebuild();if(p&(SCE_CTRL_RIGHT|SCE_CTRL_CROSS))media_focus=1;return;}
    if(!media_count){if(p&SCE_CTRL_LEFT)media_focus=0;return;}
    if(p&SCE_CTRL_LEFT){if(media_pos%3==0){media_focus=0;return;}media_pos--;}
    if(p&SCE_CTRL_RIGHT&&media_pos%3<2&&media_pos+1<media_count)media_pos++;
    if(p&SCE_CTRL_UP&&media_pos>=3)media_pos-=3;
    if(p&SCE_CTRL_DOWN&&media_pos+3<media_count)media_pos+=3;
    if(p&SCE_CTRL_LTRIGGER)media_pos=0;if(p&SCE_CTRL_RTRIGGER)media_pos=media_count-1;
    if(p&SCE_CTRL_CROSS)gallery_open(media_items[media_pos]);
}
static void media_label(float x,float y,float w,const char *s){char b[128];snprintf(b,sizeof b,"%s",s);size_t n=strlen(b);while(n&&vita2d_pgf_text_width(font,.67f,b)>w){do{n--;}while(n&&((unsigned char)b[n]&0xc0)==0x80);b[n]=0;}text(x,y,.67f,WHITE,b);}
static void gallery_draw(void){
    const char *albums[]={"All","Screenshots","Camera","Video Clips"};
    if(zone==PHOTO_VIEW||zone==VIDEO_VIEW){
        box(0,0,960,544,C(0,0,0,255));
        if(zone==PHOTO_VIEW){if(media_photo)fit_art(media_photo,0,0,960,544,0);else centered(480,270,.9f,WHITE,atomic_load(&media_state)!=0?"Please wait...":"Image not supported");}
        else if(media_video_pending>=0){centered(480,270,.9f,WHITE,"Please wait...");return;}
        else if(lv.active){if(lv.has_frame)fit_art(lv.tex,0,0,960,544,0);else centered(480,270,.9f,WHITE,lv.error?"Cannot play this video.":"Please wait...");}
        else if(mj_active){mj_draw();}
        else if(movie_has_frame){float k=fminf(960.f/movie_w,544.f/movie_h);vita2d_draw_texture_scale(&movie_tex,(960-movie_w*k)/2,(544-movie_h*k)/2,k,k);}
        else centered(480,270,.9f,WHITE,movie_error?"Cannot play this video.":movie_ended?"Playback ended":"Please wait...");
        /* Reference 08:27–08:29, lower-left Information hint. No debug mode labels. */
        if(media_overlay>0&&!media_information&&!media_panel){
            float a=ui_alpha;ui_alpha*=fminf(1.f,media_overlay*3.f);
            float hintw=28+vita2d_pgf_text_width(font,.84f,tr("Information"))+12;box(49,476,hintw,31,C(0,0,0,178));ref_button(RB_TRIANGLE,56,483,16,16);text(77,497,.84f,WHITE,"Information");ui_alpha=a;
        }
        if(media_information||media_panel){
            gradient(0,428,960,116,C(0,0,0,0),C(0,0,0,224));
            if(media_information&&media_open>=0){
                media_label(52,458,856,media_name(media_open));
                char b[80];snprintf(b,sizeof b,"%.2f MB",media[media_open].bytes/1048576.0);text(52,479,.73f,LIGHT,b);
            }
            if(zone==VIDEO_VIEW&&!mj_active&&(lv.active||(movie_valid&&movie_started_manual))){
                uint64_t cur=lv.active?lv.position:sceAvPlayerCurrentTime(movie),dur=lv.active?lv.duration:movie_duration;
                float progress=dur?fminf(1.f,(float)cur/dur):0;
                box(52,491,856,3,C(255,255,255,90));box(52,491,856*progress,3,WHITE);
                char b[64];snprintf(b,sizeof b,"%02u:%02u / %02u:%02u",(unsigned)(cur/60000),(unsigned)(cur/1000%60),(unsigned)(dur/60000),(unsigned)(dur/1000%60));text(52,515,.73f,WHITE,b);
            }
            if(media_panel){
                int paused=lv.active?(lv.paused||lv.ended):mj_active?(mj_paused||mj_end):(movie_paused||movie_ended);
                const char *video[]={"<<",paused?">":"II",">>"},*photo[]={"<",">"};
                int n=zone==VIDEO_VIEW?3:2;
                for(int i=0;i<n;i++){float x=480-n*36+i*72;box(x,501,64,34,C(15,24,38,190));if(i==media_panel_pos)outline(x,501,64,34);centered(x+32,524,.92f,WHITE,zone==VIDEO_VIEW?video[i]:photo[i]);}
            }
        }return;
    }
    page_title(media_albums?(media_mode?"Media Player":"Capture Gallery"):albums[media_album]);page_footer();
    if(media_thread<0){text(75,130,.85,WHITE,"Media unavailable");return;}
    if(atomic_load(&media_state)==1){centered(480,265,.85,WHITE,"Please wait...");return;}
    if(media_albums){
        for(int i=0;i<4;i++){float x=144+(i%2)*340,y=100+(i/2)*122;int n=0;for(int j=0;j<media_n;j++)if(!i||media[j].album==i)n++;
            box(x,y,330,112,C(25,93,184,140));ui_icon(14,x+12,y+13,86);text(x+112,y+44,.95,WHITE,albums[i]);char b[32];snprintf(b,sizeof b,"%d",n);text(x+112,y+75,.8,LIGHT,b);if(i==media_album)outline(x,y,330,112);
        }if(media_limit_hit)text(144,420,.74,LIGHT,"Media scan limit reached");return;
    }
    const char *filters[]={"All","Photos","Video Clips"};
    for(int i=0;i<3;i++){float y=115+i*43;box(44,y,190,39,C(17,73,156,i==media_filter?135:40));text(59,y+26,.83,WHITE,filters[i]);if(!media_focus&&i==media_filter)outline(44,y,190,39);}
    vita2d_set_clip_rectangle(249,100,948,478);vita2d_enable_clipping();
    int first=(int)(media_scroll/116.f);
    for(int i=first*3;i<media_count&&i<(first+4)*3;i++){
        int ix=media_items[i];float x=252+(i%3)*230,y=105+(i/3)*116-media_scroll;
        box(x,y,220,108,C(13,56,128,170));int slot=thumb_slot(ix);
        if(slot>=0&&media_thumbs[slot].tex){fit_art(media_thumbs[slot].tex,x+2,y+2,216,82,1);media_thumbs[slot].stamp=++media_stamp;}
        else ui_icon(14,x+75,y+10,70);
        if(media[ix].type==2)text(x+8,y+20,.65,WHITE,"Video");
        media_label(x+6,y+101,208,media_name(ix));if(media_focus&&i==media_pos)outline(x,y,220,108);
    }vita2d_disable_clipping();if(!media_count)text(270,155,.88,LIGHT,"No media found");
}
static void gallery_shutdown(void){atomic_store(&media_stop,1);if(media_thread>=0){sceKernelWaitThreadEnd(media_thread,NULL,NULL);sceKernelDeleteThread(media_thread);}movie_close();if(movie_module_loaded){sceSysmoduleUnloadModule(SCE_SYSMODULE_AVPLAYER);movie_module_loaded=0;}free(media_job.pixels);media_job.pixels=NULL;gallery_clear();}
