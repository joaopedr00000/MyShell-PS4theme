#pragma once
#define OB_PROFILE DATA "/boot.profile"
static int ob_exists(const char *p){SceIoStat st;return sceIoGetstat(p,&st)>=0;}
static int ob_flag(const char *p){FILE *f=fopen(p,"wb");if(!f)return 0;int ok=fputc('1',f)!=EOF;return fclose(f)==0&&ok;}
static const char *ob_config(void){
    if(ob_exists("ux0:tai/config.txt"))return "ux0:tai/config.txt";
    if(ob_exists("ur0:tai/config.txt"))return "ur0:tai/config.txt";
    return NULL;
}
static char *ob_read(const char *p,size_t *len,size_t max){
    FILE *f=fopen(p,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long n=ftell(f);
    if(n<=0||(size_t)n>max||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    char *b=malloc(n+1);if(!b){fclose(f);return NULL;}
    int ok=fread(b,1,n,f)==(size_t)n;fclose(f);if(!ok){free(b);return NULL;}b[n]=0;*len=n;return b;
}
static int ob_write(const char *p,const void *b,size_t n){
    FILE *f=fopen(p,"wb");if(!f)return 0;int ok=fwrite(b,1,n,f)==n;return fclose(f)==0&&ok;
}
static const char *ob_native_uri(const char *id){
    static const char *const map[][2]={
        {"NPXS10000","near:"},{"NPXS10001","pspy:"},{"NPXS10002","psns:"},{"NPXS10003","wbapp0:"},
        {"NPXS10004","photo:"},{"NPXS10009","music:"},{"NPXS10010","video:"},
        {"NPXS10014","psnmsg:"},{"NPXS10015","settings_dlg:"},{"NPXS10016","settings_dlg:"},{"NPXS10090","wbapp0:"}
    };for(unsigned j=0;j<sizeof map/sizeof map[0];j++)if(!strcmp(id,map[j][0]))return map[j][1];return NULL;
}
static void ob_save_profile(void){char b='0'+profile;ob_write(OB_PROFILE,&b,1);}
