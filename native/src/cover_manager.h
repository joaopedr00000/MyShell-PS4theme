#pragma once
/* Installer for the exact externally supplied ValCover v1.3.0 binary.
 * Use an owned pathname; never replace or remove another installation. */
#define VC_FILE "ur0:tai/VitaOrbis-ValCover.skprx"
#define VC_ASSET "app0:/plugins/ValCover.skprx"
#define VC_ENABLE DATA "/cover.enable"
#define VC_READY DATA "/cover.ready"
static int vc_own_line(const char *s,size_t n){
    while(n&&(*s==' '||*s=='\t')){s++;n--;}
    const char *c=memchr(s,'#',n);if(c)n=(size_t)(c-s);
    while(n&&(s[n-1]=='\r'||s[n-1]=='\n'||s[n-1]==' '||s[n-1]=='\t'))n--;
    return (n==strlen(VC_FILE)&&!memcmp(s,VC_FILE,n))||
        (n==strlen("ur0:/tai/VitaOrbis-ValCover.skprx")&&!memcmp(s,"ur0:/tai/VitaOrbis-ValCover.skprx",n));
}
static int vc_config_state(void){
    const char *p=ob_config();size_t n=0;char *b=p?ob_read(p,&n,128*1024):NULL;
    if(!b||memchr(b,0,n)){free(b);return -1;}
    int own=0,foreign=0,kernel=0;
    for(char *s=b;*s;){
        char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        char *t=s;while(*t==' '||*t=='\t')t++;
        if(*t=='*'){size_t k=0;while(t[k]&&t[k]!='\n'&&t[k]!='\r'&&t[k]!=' '&&t[k]!='\t'&&t[k]!='#')k++;kernel=k==7&&!memcmp(t,"*KERNEL",7);}
        else if(*t!='#'&&*t!='\n'&&*t!='\r'){
            if(vc_own_line(s,l)){if(kernel)own++;else foreign=1;}
            else for(char *q=t;q<s+l&&*q!='#';q++)if((size_t)(s+l-q)>=8&&!strncasecmp(q,"ValCover",8)){foreign=1;break;}
        }
        s+=l;
    }
    free(b);return foreign||own>1?-2:own;
}
static int vc_edit_config(int install){
    const char *p=ob_config();if(!p)return 0;
    size_t n=0;char *old=ob_read(p,&n,128*1024);
    if(!old||memchr(old,0,n)){free(old);return 0;}
    char *out=malloc(n+128);if(!out){free(old);return 0;}
    size_t used=0;int added=0;
    for(char *s=old;*s;){
        char *e=strchr(s,'\n');size_t l=e?(size_t)(e-s+1):strlen(s);
        if(!vc_own_line(s,l)){
            memcpy(out+used,s,l);used+=l;
            char *t=s;while(*t==' '||*t=='\t')t++;
            size_t k=0;while(t+k<s+l&&t[k]!='\n'&&t[k]!='\r'&&t[k]!=' '&&t[k]!='\t'&&t[k]!='#')k++;
            if(install&&!added&&k==7&&!memcmp(t,"*KERNEL",7)){
                if(used&&out[used-1]!='\n')out[used++]='\n';
                const char line[]=VC_FILE "\n";memcpy(out+used,line,sizeof line-1);used+=sizeof line-1;added=1;
            }
        }
        s+=l;
    }
    if(install&&!added){if(used&&out[used-1]!='\n')out[used++]='\n';const char tail[]="*KERNEL\n" VC_FILE "\n";memcpy(out+used,tail,sizeof tail-1);used+=sizeof tail-1;}
    char backup[128],tmp[128],rollback[128];
    snprintf(backup,sizeof backup,"%s.valcover.bak",p);
    snprintf(tmp,sizeof tmp,"%s.valcover.tmp",p);
    snprintf(rollback,sizeof rollback,"%s.valcover.rollback",p);
    int ok=0;
    if(ob_exists(rollback)||ob_exists(tmp)){free(old);free(out);return 0;}
    if(!ob_exists(backup)&&!ob_write(backup,old,n))goto done;
    if(!ob_write(tmp,out,used))goto done;
    size_t vn=0;char *v=ob_read(tmp,&vn,128*1024+128);
    int verified=v&&vn==used&&!memcmp(v,out,used);free(v);if(!verified)goto done;
    if(sceIoRename(p,rollback)<0)goto done;
    if(sceIoRename(tmp,p)<0){sceIoRename(rollback,p);goto done;}
    sceIoRemove(rollback);ok=1;
done:
    sceIoRemove(tmp);free(old);free(out);return ok;
}
static int vc_boot_current(void){
    size_t an=0,bn=0;char *a=ob_read("app0:/plugins/VitaOrbisBoot.suprx",&an,2*1024*1024);
    char *b=ob_read(OB_PLUGIN,&bn,2*1024*1024);
    int ok=ob_installed()&&a&&b&&an==bn&&!memcmp(a,b,an);
    free(a);free(b);return ok;
}
static const char *vc_setting_probe(void){
    int state=vc_config_state();
    if(state==-2)return "External / conflict";
    if(state<0)return "Config unavailable";
    if(state==0)return "Not installed";
    if(!ob_exists(VC_FILE))return "File missing";
    if(!vc_present())return "Restart required";
    return vc_enabled()?"On":"Off";
}
static uint64_t vc_probe_at=0;
static const char *vc_probe_value=NULL;
static const char *vc_setting_value(void){
    uint64_t now=sceKernelGetProcessTimeWide();
    if(!vc_probe_value||now-vc_probe_at>=1000000){vc_probe_value=vc_setting_probe();vc_probe_at=now;}
    return vc_probe_value;
}
static void vc_change(void){
    vc_probe_value=NULL;
    int state=vc_config_state();
    if(state<0){snprintf(status,sizeof status,"ValCover config conflict or unavailable");return;}
    if(state==0){
        if(vc_present()){snprintf(status,sizeof status,"Remove external ValCover and reboot first");return;}
        if(ob_conflict()){snprintf(status,sizeof status,"Disable other launcher plugins first");return;}
        if(!vc_boot_current()){snprintf(status,sizeof status,"Install/update auto-start plugin first");return;}
        size_t n=0;char *b=ob_read(VC_ASSET,&n,65536);
        if(!b||n!=18428||memcmp(b,"SCE\0",4)){free(b);snprintf(status,sizeof status,"Invalid bundled ValCover");return;}
        int existed=ob_exists(VC_FILE),ok=0;
        if(existed){size_t m=0;char *a=ob_read(VC_FILE,&m,65536);ok=a&&m==n&&!memcmp(a,b,n);free(a);}
        else if(ob_write(VC_FILE,b,n)){size_t m=0;char *a=ob_read(VC_FILE,&m,65536);ok=a&&m==n&&!memcmp(a,b,n);free(a);}
        free(b);
        if(!ok){if(!existed)sceIoRemove(VC_FILE);snprintf(status,sizeof status,"ValCover copy failed or existing file differs");return;}
        sceIoRemove(VC_READY);
        if(!vc_edit_config(1)){snprintf(status,sizeof status,"ValCover config edit failed; binary retained for recovery");return;}
        if(!ob_flag(VC_ENABLE)){snprintf(status,sizeof status,"Installed but disabled; reboot required");return;}
        log_event("ValCover installed; restart required");
    }else{
        sceIoRemove(VC_ENABLE);sceIoRemove(VC_READY);vc_hide();
        if(ob_exists(VC_ENABLE)){snprintf(status,sizeof status,"Cannot disable ValCover");return;}
        if(!vc_edit_config(0)){snprintf(status,sizeof status,"ValCover disabled; config edit failed");return;}
        /* Keep the on-disk binary until after reboot: never unload the running kernel module. */
        log_event("ValCover removed from active taiHEN config; restart required");
    }
    flush_log();
    snprintf(status,sizeof status,"Restarting console (ValCover)");
    int rc=scePowerRequestColdReset();
    if(rc<0){snprintf(status,sizeof status,"Restart manually (%08X)",(unsigned)rc);return;}
    running=0;
}
