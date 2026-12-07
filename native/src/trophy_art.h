#pragma once
/* Exact trophy-set artwork only. Local files first; PSRay public set lookup,
   then the verified Sony CDN icon. No account name, token or trophy data sent. */
#define TROPHY_ART_CACHE 12
#define TROPHY_ART_ATTEMPTS 512
static struct {char id[24];vita2d_texture *tex;unsigned stamp;} trophy_art_cache[TROPHY_ART_CACHE];
static struct {char id[24];uint64_t retry;int ready;} trophy_attempts[TROPHY_ART_ATTEMPTS];
static unsigned trophy_art_stamp;
static atomic_int trophy_art_stop,trophy_art_state;
static SceUID trophy_art_thread=-1;
static struct {char id[24],root[80];int online;ArtJob art;int rc;} trophy_art_job;
static void trophy_id_copy(char *out,const char *in){
    out[0]=0;size_t n=strlen(in);if(n!=9&&n!=12)return;
    if(strncmp(in,"NPWR",4))return;
    for(size_t i=4;i<9;i++)if(!isdigit((unsigned char)in[i]))return;
    if(n==12&&(in[9]!='_'||!isdigit((unsigned char)in[10])||!isdigit((unsigned char)in[11])))return;
    snprintf(out,24,"%s",in);
}
static void trophy_canonical(const char *id,char *out){snprintf(out,24,"%s%s",id,strlen(id)==9?"_00":"");}
static int trophy_cache_slot(const char *id){for(int i=0;i<TROPHY_ART_CACHE;i++)if(trophy_art_cache[i].tex&&!strcmp(id,trophy_art_cache[i].id))return i;return -1;}
static vita2d_texture *trophy_art_texture(const char *id){
    int slot=trophy_cache_slot(id);if(slot<0)return NULL;trophy_art_cache[slot].stamp=++trophy_art_stamp;return trophy_art_cache[slot].tex;
}
static int trophy_try_image(const char *path){return load_art_cpu(path,&trophy_art_job.art);}
static int trophy_url_valid(const char *u,const char *canonical){
    const char *prefix[]={"https://image.api.playstation.com/trophy/np/","https://trophy01.np.community.playstation.net/trophy/np/","https://psnobj.prod.dl.playstation.net/psnobj/"};
    const char *p=NULL;for(unsigned i=0;i<sizeof prefix/sizeof prefix[0];i++)if(!strncmp(u,prefix[i],strlen(prefix[i]))){p=u+strlen(prefix[i]);break;}
    if(!p||strncmp(p,canonical,strlen(canonical))||(p[strlen(canonical)]!='_'&&p[strlen(canonical)]!='/'))return 0;
    if(strstr(p,"..")||!strchr(p,'/'))return 0;
    for(;*p;p++)if(!isalnum((unsigned char)*p)&&!strchr("/._-",*p))return 0;
    return 1;
}
static int trophy_remote_url(const char *id,char *url,size_t cap){
    char canonical[24],encoded[80],query[200];trophy_canonical(id,canonical);url_encode(canonical,encoded,sizeof encoded);
    snprintf(query,sizeof query,"https://api.psray.net/trophies?q=%s&per_page=10&lang=en",encoded);
    int rc=fetch_resource(query,DATA "/trophy-art/lookup.tmp",&trophy_art_stop,128*1024,0);if(rc)return rc;
    size_t len=0;char *buf=read_bounded(DATA "/trophy-art/lookup.tmp",128*1024,&len);sceIoRemove(DATA "/trophy-art/lookup.tmp");if(!buf)return -31;
    const char *end=buf+len,*last=NULL,*p=member(buf,end,"data",&last);int ok=0;
    if(p&&p<last&&*p=='['){for(p++;p<last;){p=skip_ws(p,last);if(p>=last||*p==']')break;if(*p==','){p++;continue;}const char *q=skip_val(p,last);if(q<=p)break;
        char found[32],img[640];field(p,q,"np_communication_id",found,sizeof found);field(p,q,"icon_url",img,sizeof img);
        if(!strcmp(found,canonical)&&trophy_url_valid(img,canonical)){snprintf(url,cap,"%s",img);ok=1;break;}p=q;
    }}free(buf);return ok?0:-32;
}
static void trophy_art_load(void){
    char path[272],canonical[24],url[640],cache[272];const char *id=trophy_art_job.id;
    trophy_canonical(id,canonical);
    snprintf(cache,sizeof cache,DATA "/trophy-art/%s.png",canonical);
    if(trophy_try_image(cache)){trophy_art_job.rc=1;return;}
    snprintf(cache,sizeof cache,DATA "/trophy-art/%s.jpg",canonical);
    if(trophy_try_image(cache)){trophy_art_job.rc=1;return;}
    const char *variants[]={id,canonical};
    const char *files[]={"conf/ICON0.PNG","ICON0.PNG","conf/icon0.png","icon0.png"};
    for(int i=0;i<2;i++)for(int j=0;j<4;j++){
        snprintf(path,sizeof path,"%s/data/%s/%s",trophy_art_job.root,variants[i],files[j]);
        if(trophy_try_image(path)){trophy_art_job.rc=2;return;}
    }
    if(!trophy_art_job.online){trophy_art_job.rc=-33;return;}
    int rc=trophy_remote_url(id,url,sizeof url);if(rc){trophy_art_job.rc=rc;return;}
    snprintf(path,sizeof path,DATA "/trophy-art/%s.tmp.png",canonical);
    rc=fetch_resource(url,path,&trophy_art_stop,2*1024*1024,0);
    if(rc){trophy_art_job.rc=rc;return;}
    unsigned char sig[8]={0};FILE *f=fopen(path,"rb");if(f){fread(sig,1,sizeof sig,f);fclose(f);}
    if(sig[0]==0xff&&sig[1]==0xd8){char jpg[272];snprintf(jpg,sizeof jpg,DATA "/trophy-art/%s.tmp.jpg",canonical);sceIoRemove(jpg);if(sceIoRename(path,jpg)==0)snprintf(path,sizeof path,"%s",jpg);}
    snprintf(cache,sizeof cache,DATA "/trophy-art/%s.%s",canonical,sig[0]==0xff&&sig[1]==0xd8?"jpg":"png");
    if(!trophy_try_image(path)){log_event("trophy image decode failed magic=%02x%02x%02x%02x",sig[0],sig[1],sig[2],sig[3]);sceIoRemove(path);trophy_art_job.rc=-34;return;}
    /* Decode successfully before publishing cache. */
    sceIoRemove(cache);if(sceIoRename(path,cache)<0)sceIoRemove(path);
    trophy_art_job.rc=3;
}
static int trophy_art_worker(SceSize n,void *arg){
    (void)n;(void)arg;
    while(!atomic_load(&trophy_art_stop)){
        if(atomic_load(&trophy_art_state)!=1){sceKernelDelayThread(20000);continue;}
        trophy_art_load();atomic_store(&trophy_art_state,2);
    }return 0;
}
static void trophy_art_start(void){
    sceIoMkdir(DATA "/trophy-art",0777);trophy_art_thread=start_worker("orbisTrophyArt",trophy_art_worker);
}
static int trophy_attempt(const char *id){
    int free_slot=-1;for(int i=0;i<TROPHY_ART_ATTEMPTS;i++){if(!strcmp(trophy_attempts[i].id,id))return i;if(!trophy_attempts[i].id[0]&&free_slot<0)free_slot=i;}
    if(free_slot>=0){snprintf(trophy_attempts[free_slot].id,24,"%s",id);return free_slot;}return -1;
}
static int trophy_art_queue(const char *id,int visible){
    if(!*id||!trophy_root[0]||trophy_art_thread<0||atomic_load(&trophy_art_state)!=0||trophy_cache_slot(id)>=0)return 0;
    int slot=trophy_attempt(id);if(slot<0)return 0;
    if(ticks()<trophy_attempts[slot].retry||(!visible&&trophy_attempts[slot].ready))return 0;
    memset(&trophy_art_job,0,sizeof trophy_art_job);snprintf(trophy_art_job.id,24,"%s",id);snprintf(trophy_art_job.root,80,"%s",trophy_root);trophy_art_job.online=online_info;
    atomic_store(&trophy_art_state,1);return 1;
}
static void trophy_art_poll(void){
    if(atomic_load(&trophy_art_state)==2){
        int attempt=trophy_attempt(trophy_art_job.id),rc=trophy_art_job.rc;
        if(attempt>=0){trophy_attempts[attempt].ready=rc>0;trophy_attempts[attempt].retry=ticks()+(rc>0?0:600000000ULL);}
        if(rc>0&&trophy_art_job.art.pixels){
            int slot=-1;for(int i=0;i<TROPHY_ART_CACHE;i++){if(!trophy_art_cache[i].tex){slot=i;break;}if(slot<0||trophy_art_cache[i].stamp<trophy_art_cache[slot].stamp)slot=i;}
            if(slot>=0){
                vita2d_wait_rendering_done();if(trophy_art_cache[slot].tex)vita2d_free_texture(trophy_art_cache[slot].tex);
                trophy_art_cache[slot].tex=upload_art(&trophy_art_job.art);snprintf(trophy_art_cache[slot].id,24,"%s",trophy_art_job.id);trophy_art_cache[slot].stamp=++trophy_art_stamp;
            }
        }
        log_event("trophy artwork npid=%s result=%d",trophy_art_job.id,rc);free(trophy_art_job.art.pixels);trophy_art_job.art.pixels=NULL;
        atomic_store(&trophy_art_state,0);
    }
    if(atomic_load(&trophy_art_state)!=0||profile!=1||zone==VIDEO_VIEW||zone==PHOTO_VIEW)return;
    if(zone==SOCIAL_PAGE&&social_page==4){int top=social_item>5?social_item-5:0;for(int i=top;i<trophy_count&&i<top+6;i++)if(trophy_art_queue(trophies[i].npid,1))return;}
    if(zone==DETAILS&&selected==count+SYS_NEWS){for(int i=0;i<earned_count;i++)if(trophy_art_queue(earned_recent[i].npid,1))return;}
    /* Prefetch every known set, one job at a time, on idle home/social screens. */
    if(zone!=HOME&&zone!=SOCIAL_PAGE)return;
    for(int i=0;i<trophy_count;i++)if(trophy_art_queue(trophies[i].npid,0))return;
}
static void trophy_art_shutdown(void){
    atomic_store(&trophy_art_stop,1);
    if(trophy_art_thread>=0){sceKernelWaitThreadEnd(trophy_art_thread,NULL,NULL);sceKernelDeleteThread(trophy_art_thread);trophy_art_thread=-1;}
    free(trophy_art_job.art.pixels);trophy_art_job.art.pixels=NULL;
    vita2d_wait_rendering_done();for(int i=0;i<TROPHY_ART_CACHE;i++)if(trophy_art_cache[i].tex)vita2d_free_texture(trophy_art_cache[i].tex);
}
