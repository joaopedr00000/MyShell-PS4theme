#pragma once
/* Only our plugin's entry is edited. Keep backup; no kernel hooks. */
#define OB_PLUGIN "ur0:tai/VitaOrbisBoot.suprx"
#define OB_DISABLED DATA "/boot.disabled"
#define OB_EXIT DATA "/boot.exit"
#define OB_RETURN DATA "/boot.return"
#define OB_PROFILE DATA "/boot.profile"
#define OB_LAUNCH DATA "/boot.launch"
#define OB_PS DATA "/boot.ps"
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
static int ob_own_line(const char *s,size_t n){
    while(n&&(*s==' '||*s=='\t')){s++;n--;}while(n&&(s[n-1]=='\r'||s[n-1]=='\n'||s[n-1]==' '||s[n-1]=='\t'))n--;
    const char *a="ur0:tai/VitaOrbisBoot.suprx",*b="ur0:/tai/VitaOrbisBoot.suprx";
    return (n==strlen(a)&&!memcmp(s,a,n))||(n==strlen(b)&&!memcmp(s,b,n));
}
static int ob_cached=-1;
static int ob_installed(void){
    if(ob_cached>=0)return ob_cached;
    const char *p=ob_config();size_t n=0;char *b=p?ob_read(p,&n,128*1024):NULL;int ok=0;
    if(b){for(char *s=b;*s;){char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);if(ob_own_line(s,l)){ok=1;break;}s+=l;}free(b);}return ob_cached=ok&&ob_exists(OB_PLUGIN);
}
static int ob_edit(int install){
    const char *path=ob_config();if(!path)return 0;
    size_t n=0;char *old=ob_read(path,&n,128*1024);if(!old||memchr(old,0,n)){free(old);return 0;}
    char *out=malloc(n+128);if(!out){free(old);return 0;}size_t used=0;int inserted=0;
    for(char *s=old;*s;){char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        if(!ob_own_line(s,l)){memcpy(out+used,s,l);used+=l;
            size_t t=l;while(t&&(s[t-1]=='\n'||s[t-1]=='\r'||s[t-1]==' '||s[t-1]=='\t'))t--;
            if(install&&!inserted&&t==5&&!memcmp(s,"*main",5)){
                if(used&&out[used-1]!='\n')out[used++]='\n';
                const char line[]=OB_PLUGIN "\n";memcpy(out+used,line,sizeof line-1);used+=sizeof line-1;inserted=1;
            }}s+=l;
    }
    if(install&&!inserted){if(used&&out[used-1]!='\n')out[used++]='\n';const char tail[]="*main\n" OB_PLUGIN "\n";memcpy(out+used,tail,sizeof tail-1);used+=sizeof tail-1;}
    char backup[128],tmp[128],rollback[128];snprintf(backup,sizeof backup,"%s.vitaorbis.bak",path);snprintf(tmp,sizeof tmp,"%s.vitaorbis.tmp",path);snprintf(rollback,sizeof rollback,"%s.vitaorbis.rollback",path);
    int ok=0;
    /* Never replace a previous recovery file. */
    if(ob_exists(rollback))goto done;
    if(!ob_exists(backup)&&!ob_write(backup,old,n))goto done;
    if(!ob_write(tmp,out,used))goto done;
    size_t checkn=0;char *check=ob_read(tmp,&checkn,128*1024+128);int verified=check&&checkn==used&&!memcmp(check,out,used);free(check);if(!verified)goto done;
    if(sceIoRename(path,rollback)<0)goto done;
    if(sceIoRename(tmp,path)<0){sceIoRename(rollback,path);goto done;}
    sceIoRemove(rollback);ok=1;
done:
    sceIoRemove(tmp);free(old);free(out);return ok;
}
/* Do not install a second redirect plugin alongside the original. Leave
 * the user's taiHEN config and third-party modules untouched on conflict. */
static int ob_conflict(void){
    const char *path=ob_config();size_t len=0;
    char *b=path?ob_read(path,&len,128*1024):NULL;if(!b)return 0;
    int found=0;
    const char *names[]={"return-to-launcher","vdreturn","auto-launcher","autolauncher","pocketshelf_boot","autoboot"};
    for(char *p=b;*p&&!found;){
        char *end=strchr(p,'\n');if(end)*end=0;
        char *line=p;while(*line==' '||*line=='\t')line++;
        if(*line&&*line!='#'&&*line!='*'){
            char *comment=strchr(line,'#');if(comment)*comment=0;
            if(!ob_own_line(line,strlen(line))){
                for(unsigned k=0;k<sizeof names/sizeof names[0]&&!found;k++)
                    for(char *q=line;*q;q++)if(!strncasecmp(q,names[k],strlen(names[k]))){found=1;break;}
            }
        }
        if(!end)break;p=end+1;
    }
    free(b);return found;
}
static void ob_change(int install){
    if(install&&ob_conflict()){snprintf(status,sizeof status,"Disable other launcher plugins first");log_event("boot plugin install blocked: conflicting redirect plugin");return;}
    /* Disable immediately even if config edit or reboot fails. */
    if(!ob_flag(OB_DISABLED)){snprintf(status,sizeof status,"Cannot write plugin safety flag");return;}
    if(install){
        size_t n=0;char *b=ob_read("app0:/plugins/VitaOrbisBoot.suprx",&n,2*1024*1024);
        if(!b||n<64){free(b);snprintf(status,sizeof status,"Plugin missing from this VPK");return;}
        if(ob_exists(OB_PLUGIN)){
            size_t oldn=0;char *old=ob_read(OB_PLUGIN,&oldn,2*1024*1024);
            int same=old&&oldn==n&&!memcmp(b,old,n);
            if(!same){
                const char *tmp=OB_PLUGIN ".new",*backup=OB_PLUGIN ".previous";
                int ok=old&&oldn>=64&&ob_write(tmp,b,n);
                size_t vn=0;char *v=ok?ob_read(tmp,&vn,2*1024*1024):NULL;
                ok=v&&vn==n&&!memcmp(v,b,n);free(v);
                if(ok&&!ob_exists(backup))ok=ob_write(backup,old,oldn);
                if(ok){
                    /* Do not remove the running module; replace only on-disk file. */
                    const char *rollback=OB_PLUGIN ".rollback";
                    if(ob_exists(rollback))ok=0;
                    else if(sceIoRename(OB_PLUGIN,rollback)<0)ok=0;
                    else if(sceIoRename(tmp,OB_PLUGIN)<0){sceIoRename(rollback,OB_PLUGIN);ok=0;}
                    else sceIoRemove(rollback);
                }
                sceIoRemove(tmp);
                if(!ok){free(old);free(b);snprintf(status,sizeof status,"Plugin copy failed");return;}
                log_event("boot plugin upgraded; reboot required");
            }
            free(old);
        }else if(!ob_write(OB_PLUGIN,b,n)){free(b);sceIoRemove(OB_PLUGIN);snprintf(status,sizeof status,"Plugin copy failed");return;}
        free(b);
    }
    ob_cached=-1;
    if(!ob_edit(install)){snprintf(status,sizeof status,"taiHEN config edit failed; plugin disabled");return;}
    sceIoRemove(OB_LAUNCH);
    if(install){sceIoRemove(OB_EXIT);sceIoRemove(OB_RETURN);sceIoRemove(OB_DISABLED);if(ob_exists(OB_DISABLED)){snprintf(status,sizeof status,"Plugin remains disabled");return;}}
    else {sceIoRemove(OB_PLUGIN);sceIoRemove(OB_EXIT);sceIoRemove(OB_RETURN);sceIoRemove(OB_PS);}
    log_event("boot plugin %s; restart requested",install?"installed":"removed");flush_log();
    int rc=scePowerRequestColdReset();if(rc<0){snprintf(status,sizeof status,"Restart manually (%08X)",(unsigned)rc);return;}
    running=0;
}
static int ob_ps_state=-1;
static int ob_ps_enabled(void){if(ob_ps_state<0)ob_ps_state=ob_exists(OB_PS);return ob_ps_state;}
static void ob_toggle_ps(void){
    if(!ob_installed()){snprintf(status,sizeof status,"Install auto-start plugin first");return;}
    int want=!ob_exists(OB_PS);
    if(want){if(!ob_flag(OB_PS)){snprintf(status,sizeof status,"Cannot enable PS shortcut");return;}}
    else {sceIoRemove(OB_PS);if(ob_exists(OB_PS)){snprintf(status,sizeof status,"Cannot disable PS shortcut");return;}}
    ob_ps_state=want;
    snprintf(status,sizeof status,"%s",want?"PS shortcut enabled (experimental)":"PS shortcut disabled");
}
static const char *ob_native_uri(const char *id){
    static const char *const map[][2]={
        {"NPXS10000","near:"},{"NPXS10001","pspy:"},{"NPXS10002","psns:"},{"NPXS10003","wbapp0:"},
        {"NPXS10004","photo:"},{"NPXS10009","music:"},{"NPXS10010","video:"},
        {"NPXS10014","psnmsg:"},{"NPXS10015","settings_dlg:"},{"NPXS10016","settings_dlg:"},{"NPXS10090","wbapp0:"}
    };for(unsigned j=0;j<sizeof map/sizeof map[0];j++)if(!strcmp(id,map[j][0]))return map[j][1];return NULL;
}
static void ob_save_profile(void){char b='0'+profile;ob_write(OB_PROFILE,&b,1);}
static void ob_prepare_launch(const char *tid){if(ob_installed()&&!ob_exists(OB_DISABLED)){if(!ob_write(OB_LAUNCH,tid,9))log_event("boot launch intent write failed");}}
static int ob_take_return(void){
    if(!ob_exists(OB_RETURN))return 0;sceIoRemove(OB_RETURN);
    FILE *f=fopen(OB_PROFILE,"rb");if(f){int p=fgetc(f);fclose(f);if(p>='0'&&p<='2')profile=p-'0';}return 1;
}
