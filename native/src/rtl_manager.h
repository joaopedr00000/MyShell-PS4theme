#pragma once
/* Official jimbob4000 Return to Launcher 1.2.0, MIT. Never load two return
 * plugins. Installation is explicit, with a taiHEN config backup and reboot.
 * Existing unrelated tai entries and installed binaries are retained. */
#define RTL_OLD_USER "ur0:tai/return-to-launcher.suprx"
#define RTL_OLD_KERNEL "ur0:tai/return-to-launcher-hide-livearea.skprx"
#define RTL_BETA_USER "ur0:tai/return-to-launcher-orbis.suprx"
#define RTL_BETA_KERNEL "ur0:tai/return-to-launcher-orbis.skprx"
#define RTL_USER "ur0:tai/return-to-launcher-orbis2.suprx"
#define RTL_KERNEL "ur0:tai/return-to-launcher-orbis2.skprx"
#define RTL_DIR "ux0:data/ReturnToLauncher"
#define RTL_CFG RTL_DIR "/config.txt"
#define RTL_INTENT DATA "/rtl.intent"
static int rtl_cache=-3;
#define RTL_OWNED DATA "/rtl.owned"
#define RTL_REMOVE DATA "/rtl.remove"
static int rtl_line(const char *s,size_t n,const char *name){
    while(n&&(*s==' '||*s=='\t')){s++;n--;}
    const char *c=memchr(s,'#',n);if(c)n=(size_t)(c-s);
    while(n&&isspace((unsigned char)s[n-1]))n--;
    return n==strlen(name)&&!memcmp(s,name,n);
}
static int rtl_own_old(const char *s,size_t n){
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
    int sec=0,u=0,k=0,ou=0,ok=0,bu=0,bk=0;
    for(const char *s=b;*s;){
        const char *e=strchr(s,'\n');size_t n=e?(size_t)(e-s+1):strlen(s);
        if(rtl_line(s,n,"*main"))sec=1;
        else if(rtl_line(s,n,"*KERNEL"))sec=2;
        else {
            const char *t=s;while(t<s+n&&(*t==' '||*t=='\t'))t++;
            if(t<s+n&&*t=='*')sec=0;
            else if(rtl_line(s,n,RTL_USER)){if(sec!=1)return -2;u++;}
            else if(rtl_line(s,n,RTL_KERNEL)){if(sec!=2)return -2;k++;}
            else if(rtl_line(s,n,RTL_OLD_USER)){if(sec!=1)return -2;ou++;}
            else if(rtl_line(s,n,RTL_OLD_KERNEL)){if(sec!=2)return -2;ok++;}
            else if(rtl_line(s,n,RTL_BETA_USER)){if(sec!=1)return -2;bu++;}
            else if(rtl_line(s,n,RTL_BETA_KERNEL)){if(sec!=2)return -2;bk++;}
            else if(!rtl_own_old(s,n)){
                const char *conf[]={"return-to-launcher","vdreturn","auto-launcher","autolauncher","pocketshelf_boot","autoboot","ValCover","VitaOrbisBoot"};
                for(unsigned i=0;i<sizeof conf/sizeof conf[0];i++)if(rtl_contains(s,n,conf[i]))return -2;
            }
        }
        s+=n;
    }
    if(bu||bk)return bu==1&&bk==1&&!u&&!k&&!ou&&!ok?3:-2;
    if(ou||ok)return ou==1&&ok==1&&!u&&!k?2:-2;
    if(u||k)return u==1&&k==1?1:-2;
    return 0;
}
static int rtl_state(void){
    if(rtl_cache!=-3)return rtl_cache;
    const char *p=ob_config();size_t n=0;char *b=p?ob_read(p,&n,128*1024):NULL;
    rtl_cache=b&&!memchr(b,0,n)?rtl_scan(b):-1;free(b);
    if(rtl_cache==1&&(!ob_exists(RTL_USER)||!ob_exists(RTL_KERNEL)))rtl_cache=-2;
    if(rtl_cache==2&&(!ob_exists(RTL_OLD_USER)||!ob_exists(RTL_OLD_KERNEL)))rtl_cache=-2;
    if(rtl_cache==3&&(!ob_exists(RTL_BETA_USER)||!ob_exists(RTL_BETA_KERNEL)))rtl_cache=-2;
    return rtl_cache;
}
static const char *rtl_value(void){
    int s=rtl_state();return s==1?"Installed":(s==2||s==3)?"Update":s==0?"Install":s==-1?"Config unavailable":"External / conflict";
}
static int rtl_copy(const char *src,const char *dst,size_t expected){
    size_t n=0,m=0;char *b=ob_read(src,&n,524288);
    if(!b||(expected?n!=expected:n<64)||memcmp(b,"SCE\0",4)){free(b);return 0;}
    int existed=ob_exists(dst);
    int ok=existed||ob_write(dst,b,n);
    char *v=ok?ob_read(dst,&m,524288):NULL;
    ok=v&&m==n&&!memcmp(v,b,n);free(v);free(b);
    if(!ok&&!existed)sceIoRemove(dst);
    return ok;
}
static int rtl_edit(const char *p,const char *old,size_t n,int install){
    char *out=malloc(n+256);if(!out)return 0;
    size_t used=0;int user=0,kernel=0,ok=0;
    for(const char *s=old;*s;){
        const char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        if(!rtl_own_old(s,l)&&!rtl_line(s,l,RTL_USER)&&!rtl_line(s,l,RTL_KERNEL)&&!rtl_line(s,l,RTL_OLD_USER)&&!rtl_line(s,l,RTL_OLD_KERNEL)&&!rtl_line(s,l,RTL_BETA_USER)&&!rtl_line(s,l,RTL_BETA_KERNEL)){
            memcpy(out+used,s,l);used+=l;
            const char *line=NULL;
            if(install&&!user&&rtl_line(s,l,"*main")){line=RTL_USER "\n";user=1;}
            if(install&&!kernel&&rtl_line(s,l,"*KERNEL")){line=RTL_KERNEL "\n";kernel=1;}
            if(line){if(used&&out[used-1]!='\n')out[used++]='\n';size_t k=strlen(line);memcpy(out+used,line,k);used+=k;}
        }
        s+=l;
    }
    if(used&&out[used-1]!='\n')out[used++]='\n';
    if(install&&!kernel){const char a[]="*KERNEL\n" RTL_KERNEL "\n";memcpy(out+used,a,sizeof a-1);used+=sizeof a-1;}
    if(install&&!user){const char a[]="*main\n" RTL_USER "\n";memcpy(out+used,a,sizeof a-1);used+=sizeof a-1;}
    out[used]=0;if(rtl_scan(out)!=(install?1:0))goto done;
    char bak[128],tmp[128],rb[128];snprintf(bak,sizeof bak,"%s.rtl-orbis.bak",p);
    snprintf(tmp,sizeof tmp,"%s.rtl-orbis.tmp",p);snprintf(rb,sizeof rb,"%s.rtl-orbis.rollback",p);
    /* Never overwrite previous recovery files. */
    if(ob_exists(tmp)||ob_exists(rb))goto done;
    if((!ob_exists(bak)&&!ob_write(bak,old,n))||!ob_write(tmp,out,used))goto clean;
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
/* Only modify the exact upstream pair and our former owned entries. */
static int rtl_same(const char *a,const char *b){
    size_t n=0,m=0;char *x=ob_read(a,&n,524288),*y=ob_read(b,&m,524288);
    int ok=x&&y&&n==m&&!memcmp(x,y,n);free(x);free(y);return ok;
}
static int rtl_exclusive(const char *b){
    int own=0,bad=0;
    for(const char *s=b;*s;){const char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        const char *q=s;while(q<s+l&&(*q==' '||*q=='\t'))q++;
        if((size_t)(s+l-q)>=10&&!memcmp(q,"launchers=",10)){
            if(rtl_line(q,(size_t)(s+l-q),"launchers=ORBS00001"))own++;
            else if(!rtl_line(q,(size_t)(s+l-q),"launchers="))bad=1;
        }
        if((size_t)(s+l-q)>=9&&!memcmp(q,"autoboot=",9)&&!rtl_line(q,(size_t)(s+l-q),"autoboot=")&&!rtl_line(q,(size_t)(s+l-q),"autoboot=ORBS00001"))bad=1;
        s+=l;
    }return !bad&&own<=1;
}
static int rtl_reboot(void){
    rtl_cache=-3;flush_log();int rc=scePowerRequestColdReset();if(rc>=0)running=0;return rc;
}
static void rtl_install(void){
    rtl_cache=-3;int state=rtl_state();
    if(state<0||((state==2||state==3)&&!ob_exists(RTL_OWNED))){snprintf(status,sizeof status,"Disable conflicting launcher plugins first");return;}
    const char *p=ob_config();size_t n=0,cn=0;char *old=p?ob_read(p,&n,128*1024):NULL;
    char *prior=ob_read(RTL_CFG,&cn,16384);
    if(!old||memchr(old,0,n)||(prior&&!rtl_exclusive(prior))||(ob_exists(RTL_CFG)&&!prior)){
        free(old);free(prior);snprintf(status,sizeof status,"Shared RTL settings - use official companion");return;
    }
    if(!rtl_copy("app0:/plugins/return-to-launcher.suprx",RTL_USER,0)||
       !rtl_copy("app0:/plugins/return-to-launcher-hide-livearea.skprx",RTL_KERNEL,0)){
        free(old);free(prior);snprintf(status,sizeof status,"RTL files missing or conflict");return;
    }
    sceIoMkdir(RTL_DIR,0777);
    char cfg[256];int len=snprintf(cfg,sizeof cfg,
        "enabled=1\nlaunchers=ORBS00001\nautoboot=ORBS00001\nskip_button=UP\ninput_cancels=0\nreturn_delay_ms=0\nhide_livearea=1\nps_menu=1\nlockscreen=system\n");
    if(prior&&!ob_exists(RTL_CFG ".orbis.bak")&&!ob_write(RTL_CFG ".orbis.bak",prior,cn)){free(old);free(prior);return;}
    if(len<=0||len>=(int)sizeof cfg||!ob_write(RTL_CFG,cfg,(size_t)len)||!rtl_edit(p,old,n,1)){
        if(prior)ob_write(RTL_CFG,prior,cn);else sceIoRemove(RTL_CFG);
        free(old);free(prior);snprintf(status,sizeof status,"RTL config failed; backup retained");return;
    }
    free(old);free(prior);ob_flag(RTL_OWNED);sceIoRemove(RTL_DIR "/off");
    ob_flag(DATA "/boot.disabled");sceIoRemove(DATA "/boot.launch");sceIoRemove(DATA "/boot.return");
    sceIoRemove(DATA "/cover.enable");sceIoRemove(DATA "/cover.ready");sceIoRemove(RTL_REMOVE);
    /* Old binaries may still be mapped: only deactivate now, clean after reboot. */
    ob_flag(DATA "/rtl.legacy.cleanup");
    log_event("RTL 1.2.0 registered ORBS00001, autoboot enabled; reboot required");snprintf(status,sizeof status,"Return to Launcher installed - restart required");rtl_reboot();
}
static void rtl_uninstall(void){
    rtl_cache=-3;size_t n=0,cn=0;const char *p=ob_config();
    char *old=p?ob_read(p,&n,128*1024):NULL,*cfg=ob_read(RTL_CFG,&cn,16384);
    if(rtl_state()!=1||!old||!cfg||!rtl_exclusive(cfg)||
       !rtl_same("app0:/plugins/return-to-launcher.suprx",RTL_USER)||
       !rtl_same("app0:/plugins/return-to-launcher-hide-livearea.skprx",RTL_KERNEL)){
        free(old);free(cfg);snprintf(status,sizeof status,"Shared or missing RTL - use official companion");return;}
    if(!ob_flag(RTL_REMOVE)||!rtl_edit(p,old,n,0)){
        sceIoRemove(RTL_REMOVE);free(old);free(cfg);snprintf(status,sizeof status,"RTL removal failed");return;}
    free(old);free(cfg);sceIoRemove(RTL_INTENT);
    log_event("RTL uninstalled from taiHEN; reboot required");snprintf(status,sizeof status,"Return to Launcher removed - restart required");rtl_reboot();
}
static void rtl_cleanup(void){
    /* This runs on a subsequent startup, after taiHEN entries were removed.
       Keep binaries if a different installation or a failed edit is detected. */
    int state=rtl_state();
    if(ob_exists(DATA "/rtl.legacy.cleanup")&&state==1){
        /* Do not delete potentially still mapped files; inactive entries are enough. */
        sceIoRemove(DATA "/rtl.legacy.cleanup");
    }
    if(ob_exists(RTL_REMOVE)&&state==0){
        /* Retain dormant binaries for safe reinstall; no modules are registered. */
        sceIoRemove(RTL_REMOVE);sceIoRemove(RTL_OWNED);
        /* Keep settings backup, remove exclusive config to allow reinstall. */
        size_t n=0;char *b=ob_read(RTL_CFG,&n,16384);
        if(b&&rtl_exclusive(b))sceIoRemove(RTL_CFG);free(b);
    }
}
static void rtl_prepare(const char *id){
    if((rtl_state()==1||rtl_state()==2||rtl_state()==3)&&strncmp(id,"NPXS",4))ob_flag(RTL_INTENT);
}
static void rtl_restore_profile(void){
    profile=1;FILE *f=fopen(OB_PROFILE,"rb");if(f){int p=fgetc(f);fclose(f);if(p=='1'||p=='2')profile=p-'0';}
}
static int rtl_autoboot_home(void){
    if((rtl_state()!=1&&rtl_state()!=2&&rtl_state()!=3)||ob_exists(RTL_DIR "/off"))return 0;
    size_t n=0;char *b=ob_read(RTL_CFG,&n,16384);if(!b)return 0;
    int enabled=0,target=0;
    for(const char *s=b;*s;){const char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        if(rtl_line(s,l,"enabled=1"))enabled=1;
        if(rtl_line(s,l,"autoboot=ORBS00001"))target=1;
        s+=l;
    }
    free(b);if(enabled&&target){rtl_restore_profile();return 1;}return 0;
}
static int rtl_take_return(void){
    if(!ob_exists(RTL_INTENT))return 0;
    sceIoRemove(RTL_INTENT);
    if(rtl_state()!=1&&rtl_state()!=2&&rtl_state()!=3)return 0;
    rtl_restore_profile();
    return 1;
}
