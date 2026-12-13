#pragma once
/* Remote icon cache: separate render-thread texture ownership, one cancellable
 * network worker, bounded image size; never use a catalog icon as a wallpaper. */
#define SA_DIR SR_DIR "/icons"
#define SA_SLOTS 16
typedef struct {int index;uint64_t last;vita2d_texture *tex;} StoreArtSlot;
static StoreArtSlot sa_slots[SA_SLOTS];
static unsigned char sa_state[SR_MAX];
static int sa_index=-1;
static SceUID sa_thread=-1;
static atomic_int sa_done,sa_cancel;
static int sa_icon_name(const char *s){
    if(strlen(s)!=68||strcmp(s+64,".png"))return 0;
    for(int j=0;j<64;j++)if(!isxdigit((unsigned char)s[j]))return 0;return 1;
}
static int sa_verify(const char *path,const char *name){
    size_t n=0;unsigned char *p=(unsigned char*)read_bounded(path,512*1024,&n);
    if(!p)return 0;
    int ok=n>=33&&!memcmp(p,"\x89PNG\r\n\x1a\n",8)&&!memcmp(p+12,"IHDR",4);
    if(ok){uint32_t w=sr_be(p+16),h=sr_be(p+20);ok=w>0&&h>0&&w<=512&&h<=512;}
    if(ok){unsigned char d[32];char hex[65];SHA256(p,n,d);for(int i=0;i<32;i++)snprintf(hex+2*i,3,"%02x",d[i]);ok=!strncasecmp(hex,name,64);}
    free(p);return ok;
}
static void sa_path(int idx,char *p,size_t n){snprintf(p,n,SA_DIR "/%s",sr_entries[idx].icon);}
static int sa_worker(SceSize n,void *arg){
    (void)n;(void)arg;int i=sa_index;char url[180],path[160],tmp[180];
    sa_path(i,path,sizeof path);snprintf(tmp,sizeof tmp,"%s.tmp",path);
    snprintf(url,sizeof url,"https://drdecki.github.io/VitaHomebrewDB/icons/%s",sr_entries[i].icon);
    int rc=fetch_resource(url,tmp,&sa_cancel,512*1024,0);
    int ok=rc==0&&sa_verify(tmp,sr_entries[i].icon)&&sceIoRename(tmp,path)>=0;
    if(!ok)sceIoRemove(tmp);
    atomic_store(&sa_done,ok?1:2);return 0;
}
static void sa_poll(void){
    int d=atomic_load(&sa_done);if(sa_thread<0||!d)return;
    sceKernelWaitThreadEnd(sa_thread,NULL,NULL);sceKernelDeleteThread(sa_thread);sa_thread=-1;
    if(sa_index>=0&&sa_index<SR_MAX)sa_state[sa_index]=d==1?2:3;
    sa_index=-1;
}
static vita2d_texture *sa_get(int a){
    if(!sr_remote(a)||!sr_catalog_ready)return NULL;int i=a-SR_BASE;uint64_t now=ticks();
    for(int k=0;k<SA_SLOTS;k++)if(sa_slots[k].tex&&sa_slots[k].index==i){sa_slots[k].last=now;return sa_slots[k].tex;}
    if(!sa_icon_name(sr_entries[i].icon)){sa_state[i]=3;return NULL;}
    char path[160];sa_path(i,path,sizeof path);
    if(!sa_state[i]){if(sa_verify(path,sr_entries[i].icon))sa_state[i]=2;
        else if(sa_thread<0&&!sr_busy()){sceIoMkdir(SR_DIR,0777);sceIoMkdir(SA_DIR,0777);sceIoRemove(path);sa_index=i;atomic_store(&sa_cancel,0);atomic_store(&sa_done,0);sa_thread=start_worker("orbisStoreIcon",sa_worker);if(sa_thread>=0)sa_state[i]=1;else sa_state[i]=3;}}
    if(sa_state[i]!=2)return NULL;
    int slot=-1;for(int k=0;k<SA_SLOTS;k++){if(!sa_slots[k].tex){slot=k;break;}if(now-sa_slots[k].last>150000&&(slot<0||sa_slots[k].last<sa_slots[slot].last))slot=k;}
    if(slot<0)return NULL;
    if(sa_slots[slot].tex)vita2d_free_texture(sa_slots[slot].tex);
    vita2d_texture *t=vita2d_load_PNG_file(path);sa_slots[slot]=(StoreArtSlot){i,now,t};
    if(t)vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);else sa_state[i]=3;
    return t;
}
static void sa_shutdown(void){
    atomic_store(&sa_cancel,1);
    if(sa_thread>=0){sceKernelWaitThreadEnd(sa_thread,NULL,NULL);sceKernelDeleteThread(sa_thread);sa_thread=-1;}
    for(int k=0;k<SA_SLOTS;k++)if(sa_slots[k].tex){vita2d_free_texture(sa_slots[k].tex);sa_slots[k].tex=NULL;}
}
