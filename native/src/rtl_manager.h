#pragma once
/* Official jimbob4000 Return to Launcher 1.2.0, MIT. Never load two return
 * plugins. Installation is explicit, with a taiHEN config backup and reboot.
 * Existing unrelated tai entries and installed binaries are retained. */
#define RTL_USER "ur0:tai/return-to-launcher.suprx"
#define RTL_KERNEL "ur0:tai/return-to-launcher-hide-livearea.skprx"
#define RTL_DIR "ux0:data/ReturnToLauncher"
#define RTL_CFG RTL_DIR "/config.txt"
#define RTL_INTENT DATA "/rtl.intent"
static int rtl_cache=-3;
static int rtl_line(const char *s,size_t n,const char *name){
    while(n&&(*s==' '||*s=='\t')){s++;n--;}
    const char *c=memchr(s,'#',n);if(c)n=(size_t)(c-s);
    while(n&&isspace((unsigned char)s[n-1]))n--;
    return n==strlen(name)&&!memcmp(s,name,n);
}
static int rtl_own_old(const char *s,size_t n){
    if(ob_own_line(s,n))return 1;
    if(rtl_line(s,n,"ur0:tai/VitaOrbisBoot.suprx")||rtl_line(s,n,"ur0:/tai/VitaOrbisBoot.suprx"))return 1;
    return rtl_line(s,n,"ur0:tai/VitaOrbis-ValCover.skprx")||rtl_line(s,n,"ur0:/tai/VitaOrbis-ValCover.skprx");
}
static int rtl_contains(const char *s,size_t n,const char *word){
    const char *c=memchr(s,'#',n);if(c)n=(size_t)(c-s);
    size_t k=strlen(word);
    for(size_t i=0;i+k<=n;i++)if(!strncasecmp(s+i,word,k))return 1;
    return 0;
}
static int rtl_scan(const char *b){
    int sec=0,u=0,k=0;
    for(const char *s=b;*s;){
        const char *e=strchr(s,'\n');size_t n=e?(size_t)(e-s+1):strlen(s);
        if(rtl_line(s,n,"*main"))sec=1;
        else if(rtl_line(s,n,"*KERNEL"))sec=2;
        else {
            const char *t=s;while(t<s+n&&(*t==' '||*t=='\t'))t++;
            if(t<s+n&&*t=='*')sec=0;
            else if(rtl_line(s,n,RTL_USER)){if(sec!=1)return -2;u++;}
            else if(rtl_line(s,n,RTL_KERNEL)){if(sec!=2)return -2;k++;}
            else if(!rtl_own_old(s,n)){
                const char *conf[]={"return-to-launcher","vdreturn","auto-launcher","autolauncher","pocketshelf_boot","autoboot","ValCover","VitaOrbisBoot"};
                for(unsigned i=0;i<sizeof conf/sizeof conf[0];i++)if(rtl_contains(s,n,conf[i]))return -2;
            }
        }
        s+=n;
    }
    if(u||k)return u==1&&k==1?1:-2;
    return 0;
}
static int rtl_state(void){
    if(rtl_cache!=-3)return rtl_cache;
    const char *p=ob_config();size_t n=0;char *b=p?ob_read(p,&n,128*1024):NULL;
    rtl_cache=b&&!memchr(b,0,n)?rtl_scan(b):-1;free(b);
    if(rtl_cache==1&&(!ob_exists(RTL_USER)||!ob_exists(RTL_KERNEL)))rtl_cache=-2;
    return rtl_cache;
}
static const char *rtl_value(void){
    int s=rtl_state();return s==1?"Installed":s==0?"Install":s==-1?"Config unavailable":"External / conflict";
}
static int rtl_copy(const char *src,const char *dst,size_t expected){
    size_t n=0,m=0;char *b=ob_read(src,&n,65536);
    if(!b||n!=expected||memcmp(b,"SCE\0",4)){free(b);return 0;}
    int existed=ob_exists(dst);
    int ok=existed||ob_write(dst,b,n);
    char *v=ok?ob_read(dst,&m,65536):NULL;
    ok=v&&m==n&&!memcmp(v,b,n);free(v);free(b);
    if(!ok&&!existed)sceIoRemove(dst);
    return ok;
}
static int rtl_edit(const char *p,const char *old,size_t n){
    char *out=malloc(n+256);if(!out)return 0;
    size_t used=0;int user=0,kernel=0,ok=0;
    for(const char *s=old;*s;){
        const char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        if(!rtl_own_old(s,l)){
            memcpy(out+used,s,l);used+=l;
            const char *line=NULL;
            if(!user&&rtl_line(s,l,"*main")){line=RTL_USER "\n";user=1;}
            if(!kernel&&rtl_line(s,l,"*KERNEL")){line=RTL_KERNEL "\n";kernel=1;}
            if(line){if(used&&out[used-1]!='\n')out[used++]='\n';size_t k=strlen(line);memcpy(out+used,line,k);used+=k;}
        }
        s+=l;
    }
    if(used&&out[used-1]!='\n')out[used++]='\n';
    if(!kernel){const char a[]="*KERNEL\n" RTL_KERNEL "\n";memcpy(out+used,a,sizeof a-1);used+=sizeof a-1;}
    if(!user){const char a[]="*main\n" RTL_USER "\n";memcpy(out+used,a,sizeof a-1);used+=sizeof a-1;}
    out[used]=0;if(rtl_scan(out)!=1)goto done;
    char bak[128],tmp[128],rb[128];snprintf(bak,sizeof bak,"%s.rtl-orbis.bak",p);
    snprintf(tmp,sizeof tmp,"%s.rtl-orbis.tmp",p);snprintf(rb,sizeof rb,"%s.rtl-orbis.rollback",p);
    /* Never overwrite previous recovery files. */
    if(ob_exists(bak)||ob_exists(tmp)||ob_exists(rb))goto done;
    if(!ob_write(bak,old,n)||!ob_write(tmp,out,used))goto clean;
    size_t m=0;char *v=ob_read(tmp,&m,128*1024+256);
    int valid=v&&m==used&&!memcmp(v,out,used);free(v);if(!valid)goto clean;
    if(sceIoRename(p,rb)<0)goto clean;
    if(sceIoRename(tmp,p)<0){sceIoRename(rb,p);goto clean;}
    sceIoRemove(rb);ok=1;
clean:
    sceIoRemove(tmp);
done:
    free(out);return ok;
}
static void rtl_install(void){
    rtl_cache=-3;
    if(rtl_state()==1){snprintf(status,sizeof status,"Use Return to Launcher app to manage plugin");return;}
    if(rtl_state()!=0){snprintf(status,sizeof status,"Disable conflicting launcher plugins first");return;}
    if(ob_exists(RTL_CFG)){snprintf(status,sizeof status,"Existing RTL settings: use official companion app");return;}
    const char *p=ob_config();size_t n=0;char *old=p?ob_read(p,&n,128*1024):NULL;
    if(!old||memchr(old,0,n)||rtl_scan(old)!=0){free(old);return;}
    int autoboot=ob_installed();
    if(!rtl_copy("app0:/plugins/return-to-launcher.suprx",RTL_USER,33630)||
       !rtl_copy("app0:/plugins/return-to-launcher-hide-livearea.skprx",RTL_KERNEL,29131)){
        free(old);snprintf(status,sizeof status,"RTL files missing or conflict");return;
    }
    sceIoMkdir(RTL_DIR,0777);
    char cfg[256];int len=snprintf(cfg,sizeof cfg,
        "enabled=1\nlaunchers=ORBS00001\nautoboot=%s\nskip_button=UP\ninput_cancels=0\nreturn_delay_ms=0\nhide_livearea=1\nps_menu=1\nlockscreen=system\n",autoboot?"ORBS00001":"");
    if(len<=0||len>=(int)sizeof cfg||!ob_write(RTL_CFG,cfg,(size_t)len)){
        sceIoRemove(RTL_CFG);free(old);snprintf(status,sizeof status,"RTL settings write failed");return;
    }
    /* Do not activate the new plugins until their config exists. */
    if(!rtl_edit(p,old,n)){sceIoRemove(RTL_CFG);free(old);snprintf(status,sizeof status,"taiHEN edit failed; backup retained");return;}
    free(old);rtl_cache=-3;ob_cached=-1;
    ob_flag(OB_DISABLED);sceIoRemove(OB_LAUNCH);sceIoRemove(OB_RETURN);
    sceIoRemove(DATA "/cover.enable");sceIoRemove(DATA "/cover.ready");
    log_event("RTL 1.2.0 installed; old VitaOrbis redirect/cover entries removed; reboot required");flush_log();
    snprintf(status,sizeof status,"Return to Launcher installed - restart required");
    int rc=scePowerRequestColdReset();if(rc>=0)running=0;
}
static void rtl_prepare(const char *id){
    if(rtl_state()==1&&strncmp(id,"NPXS",4))ob_flag(RTL_INTENT);
}
static int rtl_take_return(void){
    if(!ob_exists(RTL_INTENT))return 0;
    sceIoRemove(RTL_INTENT);
    if(rtl_state()!=1)return 0;
    FILE *f=fopen(OB_PROFILE,"rb");if(f){int p=fgetc(f);fclose(f);if(p>='0'&&p<='2')profile=p-'0';}
    return 1;
}
