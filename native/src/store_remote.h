#pragma once
#include <curl/curl.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <psp2/net/netctl.h>
#include <psp2/promoterutil.h>
#if __has_include(<minizip/unzip.h>)
#include <minizip/unzip.h>
#else
#include <unzip.h>
#endif
/* Catalog independent from installed library. No PSN credentials or retail PKGs. */
#define SR_MAX 4096
#define SR_BASE MAX_APPS
#define SR_DIR DATA "/store"
#define SR_CAT SR_DIR "/apps.json"
#define SR_VPK SR_DIR "/download.vpk"
#define SR_STAGE "ux0:data/VitaOrbisStoreStage"
#define SR_LIMIT (512u*1024u*1024u)
typedef struct {App app;char url[512],author[80],version[40],hash[40],desc[256],req[160],icon[80];unsigned size;} StoreRemote;
static StoreRemote *sr_entries;
static int sr_count,sr_job=-1,sr_catalog_ready,sr_catalog_error;
static SceUID sr_thread=-1;
static atomic_int sr_state,sr_cancel,sr_bytes,sr_total,sr_rc;
enum {SR_IDLE,SR_CATALOG,SR_DOWN,SR_VERIFY,SR_EXTRACT,SR_PROMOTE,SR_DONE,SR_FAIL};
static int sr_remote(int a){return a>=SR_BASE&&a-SR_BASE<sr_count;}
static App *sr_app(int a){return sr_remote(a)?&sr_entries[a-SR_BASE].app:&apps[a];}
static int sr_valid(int a){return (a>=0&&a<count)||sr_remote(a);}
static int sr_local(int a){return sr_remote(a)?find_app(sr_app(a)->id):a;}
static int sr_installed(int a){if(sr_local(a)>=0&&sr_local(a)<count)return 1;if(!sr_remote(a))return 0;char path[128];SceIoStat st;snprintf(path,sizeof path,"ux0:app/%s/sce_sys/param.sfo",sr_app(a)->id);return sceIoGetstat(path,&st)>=0;}
static int sr_url(const char *u){
    size_t n=strlen(u);
    return n>4&&n<508&&!strncmp(u,"https://github.com/",19)&&strstr(u,"/releases/download/")&&!strcasecmp(u+n-4,".vpk")&&!strchr(u,'?')&&!strchr(u,'#');
}
static size_t sr_write(char *p,size_t a,size_t b,void *ctx){
    size_t n=a*b;FILE *f=ctx;int old=atomic_load(&sr_bytes),lim=atomic_load(&sr_total);
    if(atomic_load(&sr_cancel)||n>(size_t)(lim-old))return 0;
    size_t k=fwrite(p,1,n,f);atomic_fetch_add(&sr_bytes,(int)k);return k;
}
static int sr_progress(void *ctx,curl_off_t total,curl_off_t now,curl_off_t ut,curl_off_t un){
    (void)ctx;(void)total;(void)now;(void)ut;(void)un;return atomic_load(&sr_cancel);
}
static int sr_fetch(const char *url,const char *path,unsigned limit){
    int rc=-100,net=0,ctl=0;void *mem=NULL;CURL *c=NULL;FILE *f=NULL;long code=0;
    while(atomic_flag_test_and_set(&http_lock)){if(atomic_load(&sr_cancel))return -101;sceKernelDelayThread(20000);}
    atomic_store(&sr_bytes,0);atomic_store(&sr_total,(int)limit);
    mem=malloc(1024*1024);if(!mem)goto end;
    if(sceSysmoduleLoadModule(SCE_SYSMODULE_NET)<0)goto end;
    SceNetInitParam np={0};np.memory=mem;np.size=1024*1024;
    if(sceNetInit(&np)<0)goto end;net=1;
    if(sceNetCtlInit()>=0)ctl=1;
    c=curl_easy_init();if(!c)goto end;
    f=fopen(path,"wb");if(!f)goto end;
    curl_easy_setopt(c,CURLOPT_URL,url);
    curl_easy_setopt(c,CURLOPT_USERAGENT,"VitaOrbis homebrew store/0.1");
    curl_easy_setopt(c,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(c,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(c,CURLOPT_CAINFO,"app0:/metadata/store-ca.pem");
    curl_easy_setopt(c,CURLOPT_PROTOCOLS_STR,"https");
    curl_easy_setopt(c,CURLOPT_REDIR_PROTOCOLS_STR,"https");
    curl_easy_setopt(c,CURLOPT_FOLLOWLOCATION,1L);
    curl_easy_setopt(c,CURLOPT_MAXREDIRS,5L);
    curl_easy_setopt(c,CURLOPT_CONNECTTIMEOUT,15L);
    curl_easy_setopt(c,CURLOPT_TIMEOUT,1800L);
    curl_easy_setopt(c,CURLOPT_LOW_SPEED_LIMIT,512L);
    curl_easy_setopt(c,CURLOPT_LOW_SPEED_TIME,30L);
    curl_easy_setopt(c,CURLOPT_FAILONERROR,1L);
    curl_easy_setopt(c,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,sr_write);
    curl_easy_setopt(c,CURLOPT_WRITEDATA,f);
    curl_easy_setopt(c,CURLOPT_NOPROGRESS,0L);
    curl_easy_setopt(c,CURLOPT_XFERINFOFUNCTION,sr_progress);
    CURLcode cr=curl_easy_perform(c);curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&code);
    rc=cr==CURLE_OK&&code==200&&atomic_load(&sr_bytes)>0?0:-200-(int)cr;
end:
    if(f&&fclose(f))rc=-102;
    if(c)curl_easy_cleanup(c);if(ctl)sceNetCtlTerm();if(net)sceNetTerm();free(mem);
    atomic_flag_clear(&http_lock);if(rc)sceIoRemove(path);return rc;
}
static int sr_parse(const char *path){
    size_t n=0;char *data=read_bounded(path,8*1024*1024,&n);if(!data)return 0;
    StoreRemote *entries=calloc(SR_MAX,sizeof(*entries));if(!entries){free(data);return 0;}
    int used=0;const char *e=data+n,*p=skip_ws(data,e);
    if(p<e&&*p=='[')for(p++;p<e&&used<SR_MAX&&!atomic_load(&sr_cancel);){
        p=skip_ws(p,e);if(p>=e||*p==']')break;if(*p==','){p++;continue;}if(*p!='{')break;
        const char *q=skip_val(p,e);if(q<=p)break;
        StoreRemote x={0};char id[32],type[16],sz[32];
        field(p,q,"titleid",id,sizeof id);field(p,q,"type",type,sizeof type);
        field(p,q,"name",x.app.name,sizeof x.app.name);field(p,q,"url",x.url,sizeof x.url);
        field(p,q,"author",x.author,sizeof x.author);field(p,q,"version",x.version,sizeof x.version);
        field(p,q,"hash",x.hash,sizeof x.hash);field(p,q,"description",x.desc,sizeof x.desc);
        field(p,q,"requirements",x.req,sizeof x.req);field(p,q,"icon",x.icon,sizeof x.icon);
        field(p,q,"size",sz,sizeof sz);unsigned long long size=strtoull(sz,NULL,10);
        int goodhash=strlen(x.hash)==32;for(const char *k=x.hash;*k;k++)if(!isxdigit((unsigned char)*k))goodhash=0;
        if(valid_id(id)&&strlen(id)==9&&strncmp(id,"NPXS",4)&&strncmp(id,"PCSA",4)&&strncmp(id,"PCSB",4)&&strncmp(id,"PCSE",4)&&strncmp(id,"PCSG",4)&&strcmp(id,ID)&&x.app.name[0]&&sr_url(x.url)&&goodhash&&size>0&&size<=SR_LIMIT){
            int duplicate=0;for(int j=0;j<used;j++)if(!strcmp(entries[j].app.id,id)){duplicate=1;break;}
            if(!duplicate){memcpy(x.app.id,id,10);x.app.homebrew=1;x.app.kind=(!strcmp(type,"1")||!strcmp(type,"2"))?GAMES:APPLICATIONS;x.size=(unsigned)size;entries[used++]=x;}
        }
        p=q;
    }
    free(data);if(!used){free(entries);return 0;}
    sr_entries=entries;sr_count=used;return 1;
}
static int sr_hash(const StoreRemote *x){
    FILE *f=fopen(SR_VPK,"rb");if(!f)return 0;
    EVP_MD_CTX *ctx=EVP_MD_CTX_new();unsigned char digest[EVP_MAX_MD_SIZE],buf[8192];unsigned dn=0;size_t n;uint64_t total=0;
    int ok=ctx&&EVP_DigestInit_ex(ctx,EVP_md5(),NULL)==1;
    while(ok&&(n=fread(buf,1,sizeof buf,f))){total+=n;ok=EVP_DigestUpdate(ctx,buf,n)==1&&!atomic_load(&sr_cancel);}
    ok=ok&&!ferror(f)&&total==x->size&&EVP_DigestFinal_ex(ctx,digest,&dn)==1&&dn==16;
    if(ctx)EVP_MD_CTX_free(ctx);fclose(f);char hex[33];if(!ok)return 0;
    for(int j=0;j<16;j++)snprintf(hex+2*j,3,"%02x",digest[j]);return !strcasecmp(hex,x->hash);
}
static int sr_exists(const char *p){SceIoStat st;return sceIoGetstat(p,&st)>=0;}
static int sr_clean(const char *path,int depth){
    if(depth>16)return 0;SceIoStat st;if(sceIoGetstat(path,&st)<0)return 1;
    if(!SCE_S_ISDIR(st.st_mode))return sceIoRemove(path)>=0;
    SceUID d=sceIoDopen(path);if(d<0)return 0;SceIoDirent ent;int ok=1,rc;
    while((memset(&ent,0,sizeof ent),(rc=sceIoDread(d,&ent)))>0){if(!strcmp(ent.d_name,".")||!strcmp(ent.d_name,".."))continue;
        char p[512];int n=snprintf(p,sizeof p,"%s/%s",path,ent.d_name);if(n<0||n>=sizeof p||!sr_clean(p,depth+1)){ok=0;break;}}
    sceIoDclose(d);return ok&&rc>=0&&sceIoRmdir(path)>=0;
}
static int sr_safe_name(const char *s){
    if(!*s||*s=='/'||strchr(s,'\\')||strchr(s,':'))return 0;
    int depth=0;for(const char *p=s;*p;){const char *q=strchr(p,'/');size_t n=q?(size_t)(q-p):strlen(p);
        if(!n||n>127||++depth>15||(n==1&&*p=='.')||(n==2&&!memcmp(p,"..",2)))return 0;
        for(size_t j=0;j<n;j++)if((unsigned char)p[j]<32)return 0;
        if(!q)break;p=q+1;
    }return 1;
}
static int sr_parents(char *p){
    for(char *s=p+strlen(SR_STAGE)+1;*s;s++)if(*s=='/'){*s=0;int rc=sceIoMkdir(p,0777);if(rc<0&&!sr_exists(p)){*s='/';return 0;}*s='/';}return 1;
}
static int sr_space(uint64_t need){uint64_t cap=0,freeb=0;return sceAppMgrGetDevInfo("ux0:",&cap,&freeb)>=0&&freeb>=need+16u*1024u*1024u;}
static int sr_extract(void){
    if(sr_exists(SR_STAGE)||sceIoMkdir(SR_STAGE,0777)<0)return 0;
    unzFile z=unzOpen(SR_VPK);if(!z)return 0;
    int rc=unzGoToFirstFile(z),ok=1,files=0;uint64_t total=0;unsigned char buf[8192];
    while(rc==UNZ_OK&&ok&&!atomic_load(&sr_cancel)){
        unz_file_info info;char name[256],path[512];
        if(unzGetCurrentFileInfo(z,&info,name,sizeof name,NULL,0,NULL,0)!=UNZ_OK||info.size_filename>=sizeof name||++files>12000){ok=0;break;}
        name[info.size_filename]=0;
        if(strlen(name)!=info.size_filename||!sr_safe_name(name)||((info.external_fa>>16)&0170000)==0120000||info.flag&1){ok=0;break;}
        total+=info.uncompressed_size;if(total>2ull*SR_LIMIT||!sr_space(info.uncompressed_size)){ok=0;break;}
        int n=snprintf(path,sizeof path,SR_STAGE "/%s",name);if(n<0||n>=sizeof path||!sr_parents(path)){ok=0;break;}
        if(name[strlen(name)-1]=='/'){rc=unzGoToNextFile(z);continue;}
        if(sr_exists(path)||unzOpenCurrentFile(z)!=UNZ_OK){ok=0;break;}
        FILE *f=fopen(path,"wb");int k=0;uint64_t written=0;if(!f)ok=0;
        while(ok&&(k=unzReadCurrentFile(z,buf,sizeof buf))>0){written+=k;if(written>info.uncompressed_size||fwrite(buf,1,k,f)!=(size_t)k||atomic_load(&sr_cancel))ok=0;}
        if(f&&fclose(f))ok=0;
        if(unzCloseCurrentFile(z)!=UNZ_OK||k<0||written!=info.uncompressed_size)ok=0;
        rc=unzGoToNextFile(z);
    }
    unzClose(z);return ok&&rc==UNZ_END_OF_LIST_OF_FILE&&files>0&&!atomic_load(&sr_cancel);
}
static uint32_t sr_be(const unsigned char *p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static void sr_head_hash(const unsigned char *p,size_t n,unsigned char *out){
    unsigned char d[20],b[64]={0},r[20];SHA1(p,n,d);
    memcpy(b,d+4,8);memcpy(b+8,d+4,8);memcpy(b+16,d+12,4);
    b[20]=d[16];b[21]=d[1];b[22]=d[2];b[23]=d[3];memcpy(b+24,b+16,8);
    SHA1(b,64,r);memcpy(out,r,16);
}
static int sr_head(const char *id){
    /* Use the console-generated header of our own installed homebrew,
       not a bundled Sony retail header or a third-party GPL template. */
    size_t n=0;unsigned char *b=(unsigned char*)read_bounded("app0:/sce_sys/package/head.bin",16384,&n);
    if(!b)b=(unsigned char*)read_bounded("ux0:app/" ID "/sce_sys/package/head.bin",16384,&n);
    if(!b||n<0x100||memcmp(b,"\x7fPKG",4)){free(b);return 0;}
    uint32_t a=sr_be(b+0xd0),off=sr_be(b+8),len=sr_be(b+0x10),out=sr_be(b+0xd4),end=sr_be(b+0xe8);
    if(a>n-16||off>n||len<64||len>n-off||out>n-16||end>n-16){free(b);return 0;}
    memset(b+0x30,0,48);snprintf((char*)b+0x30,48,"EP9000-%s_00-0000000000000000",id);
    sr_head_hash(b,a,b+a);sr_head_hash(b+off,len-64,b+out);sr_head_hash(b,end,b+end);
    sceIoMkdir(SR_STAGE "/sce_sys/package",0777);
    FILE *f=fopen(SR_STAGE "/sce_sys/package/head.bin","wb");int ok=f&&fwrite(b,1,n,f)==n;if(f&&fclose(f))ok=0;free(b);return ok;
}
static int sr_promote(const char *id){
    char actual[32],cat[32],cid[64];const char *sfo=SR_STAGE "/sce_sys/param.sfo";
    if(!read_sfo(sfo,"TITLE_ID",actual,sizeof actual)||strcmp(id,actual)||!sr_exists(SR_STAGE "/eboot.bin"))return -301;
    /* No retail package or license fabrication. Require homebrew category. */
    if(!read_sfo(sfo,"CATEGORY",cat,sizeof cat)||strcmp(cat,"gd"))return -302;
    if(read_sfo(sfo,"CONTENT_ID",cid,sizeof cid)&&cid[0]&&strncmp(cid,"EP9000-",7))return -303;
    if(!sr_head(id))return -304;
    int paf=0,mod=0,init=0,rc=-305,st=1,result=-1;
    if(sceSysmoduleIsLoadedInternal(SCE_SYSMODULE_INTERNAL_PAF)<0){
        uint32_t args[]={0x400000,0xea60,0x40000,0,0,0};int32_t res=0;SceSysmoduleOpt opt={0};opt.result=&res;
        rc=sceSysmoduleLoadModuleInternalWithArg(SCE_SYSMODULE_INTERNAL_PAF,sizeof args,args,&opt);if(rc<0)goto done;paf=1;
    }
    if(sceSysmoduleIsLoadedInternal(SCE_SYSMODULE_INTERNAL_PROMOTER_UTIL)<0){rc=sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_PROMOTER_UTIL);if(rc<0)goto done;mod=1;}
    rc=scePromoterUtilityInit();if(rc<0)goto done;init=1;
    rc=scePromoterUtilityPromotePkg(SR_STAGE,0);if(rc<0)goto done;
    /* Never cancel a pending promotion; wait until the utility is idle. */
    do{sceKernelDelayThread(20000);rc=scePromoterUtilityGetState(&st);}while(rc>=0&&st);
    if(rc>=0){rc=scePromoterUtilityGetResult(&result);if(rc>=0)rc=result;}
done:
    if(init)scePromoterUtilityExit();if(mod)sceSysmoduleUnloadModuleInternal(SCE_SYSMODULE_INTERNAL_PROMOTER_UTIL);
    if(paf){SceSysmoduleOpt opt={0};sceSysmoduleUnloadModuleInternalWithArg(SCE_SYSMODULE_INTERNAL_PAF,0,NULL,&opt);}
    char installed[128];snprintf(installed,sizeof installed,"ux0:app/%s/sce_sys/param.sfo",id);
    return rc>=0&&sr_exists(installed)&&!sr_exists(SR_STAGE)?0:rc<0?rc:-306;
}
static int sr_worker(SceSize n,void *arg){
    (void)n;(void)arg;int rc=0;
    if(sr_job<0){
        rc=sr_fetch("https://drdecki.github.io/VitaHomebrewDB/apps.json",SR_CAT ".tmp",8*1024*1024);
        if(!rc&&sr_parse(SR_CAT ".tmp")){sceIoRemove(SR_CAT);sceIoRename(SR_CAT ".tmp",SR_CAT);}
        else {sceIoRemove(SR_CAT ".tmp");if(sr_parse(SR_CAT))rc=0;else rc=-310;}
    }else{
        const StoreRemote *x=&sr_entries[sr_job];
        rc=sr_exists(SR_STAGE)?-315:sr_space((uint64_t)x->size*2)?sr_fetch(x->url,SR_VPK,x->size):-314;
        if(!rc){atomic_store(&sr_state,SR_VERIFY);if(!sr_hash(x))rc=-311;}
        if(!rc){atomic_store(&sr_state,SR_EXTRACT);if(!sr_extract())rc=-312;}
        if(!rc&&!atomic_load(&sr_cancel)){atomic_store(&sr_state,SR_PROMOTE);rc=sr_promote(x->app.id);}
        else if(!rc)rc=-313;
        if(atomic_load(&sr_state)==SR_EXTRACT||rc==0)sr_clean(SR_STAGE,0);
        if(!rc)sceIoRemove(SR_VPK);
    }
    atomic_store(&sr_rc,rc);atomic_store(&sr_state,rc?SR_FAIL:SR_DONE);return 0;
}
static int sr_start(int job){
    if(sr_thread>=0)return 0;
    sceIoMkdir(SR_DIR,0777);sr_job=job;atomic_store(&sr_cancel,0);atomic_store(&sr_rc,0);
    atomic_store(&sr_state,job<0?SR_CATALOG:SR_DOWN);sr_thread=start_worker("orbisStore",sr_worker);
    if(sr_thread<0){atomic_store(&sr_rc,sr_thread);atomic_store(&sr_state,SR_FAIL);return 0;}return 1;
}
static int sr_busy(void){int s=atomic_load(&sr_state);return s>=SR_CATALOG&&s<=SR_PROMOTE;}
static void sr_shutdown(void){
    atomic_store(&sr_cancel,1);
    if(sr_thread>=0){sceKernelWaitThreadEnd(sr_thread,NULL,NULL);sceKernelDeleteThread(sr_thread);sr_thread=-1;}
    free(sr_entries);sr_entries=NULL;sr_count=0;
}
