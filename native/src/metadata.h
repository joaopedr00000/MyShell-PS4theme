#pragma once
typedef struct {char id[10],name[128],desc[768];int lang,source,rc;} Meta;
static Meta meta_job,meta_view;
static atomic_int meta_state,meta_stop;
static SceUID meta_thread=-1;
static uint64_t meta_retry;
static const char *skip_ws(const char *p,const char *end){while(p<end&&isspace((unsigned char)*p))p++;return p;}
static const char *skip_str(const char *p,const char *end){
    if(p>=end||*p!='"')return p;
    for(++p;p<end;){if(*p=='"')return p+1;if(*p=='\\'&&p+1<end)p+=2;else p++;}return end;
}
static const char *skip_val(const char *p,const char *end){
    p=skip_ws(p,end);if(p>=end)return p;if(*p=='"')return skip_str(p,end);
    if(*p=='{'||*p=='['){int depth=0;for(;p<end;){if(*p=='"'){p=skip_str(p,end);continue;}if(*p=='{'||*p=='[')depth++;else if(*p=='}'||*p==']'){if(--depth==0)return p+1;}p++;}return end;}
    while(p<end&&*p!=','&&*p!='}'&&*p!=']'&&!isspace((unsigned char)*p))p++;return p;
}
static unsigned hex4(const char *p){unsigned v=0;for(int i=0;i<4;i++){int c=p[i],n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;if(n<0)return 0xfffd;v=(v<<4)|n;}return v;}
static void json_string(const char *p,const char *end,char *out,size_t cap){
    size_t n=0;if(!cap)return;out[0]=0;if(p>=end||*p!='"')return;
    for(++p;p<end&&*p!='"'&&n+4<cap;){
        unsigned c=(unsigned char)*p++;
        if(c=='\\'&&p<end){c=(unsigned char)*p++;if(c=='u'&&end-p>=4){c=hex4(p);p+=4;if(c>=0xd800&&c<=0xdbff&&end-p>=6&&p[0]=='\\'&&p[1]=='u'){unsigned lo=hex4(p+2);if(lo>=0xdc00&&lo<=0xdfff){c=0x10000+((c-0xd800)<<10)+lo-0xdc00;p+=6;}}if(c>=0xd800&&c<=0xdfff)c=0xfffd;if(c>=0x10000){out[n++]=0xf0|(c>>18);out[n++]=0x80|((c>>12)&63);out[n++]=0x80|((c>>6)&63);out[n++]=0x80|(c&63);continue;}if(c>=0x800){out[n++]=0xe0|(c>>12);out[n++]=0x80|((c>>6)&63);out[n++]=0x80|(c&63);continue;}if(c>=0x80){out[n++]=0xc0|(c>>6);out[n++]=0x80|(c&63);continue;}}else if(c=='n'||c=='r'||c=='t'||c=='b'||c=='f')c=' ';}
        if(c>=32)out[n++]=(char)c;
    }
    size_t good=0;while(good<n){unsigned char c=out[good];size_t z=c<128?1:c>=0xc2&&c<0xe0?2:c>=0xe0&&c<0xf0?3:c>=0xf0&&c<=0xf4?4:0;if(!z||good+z>n)break;int ok=1;for(size_t j=1;j<z;j++)if(((unsigned char)out[good+j]&0xc0)!=0x80)ok=0;if(!ok)break;good+=z;}out[good]=0;
}
static int field(const char *p,const char *end,const char *key,char *out,size_t cap){
    if(cap)out[0]=0;p=skip_ws(p,end);if(p>=end||*p!='{')return 0;p++;
    while((p=skip_ws(p,end))<end&&*p!='}'){
        if(*p==','){p++;continue;}if(*p!='"')break;
        const char *q=skip_str(p,end);size_t k=strlen(key);int hit=(size_t)(q-p)==k+2&&!memcmp(p+1,key,k);
        p=skip_ws(q,end);if(p>=end||*p++!=':')break;p=skip_ws(p,end);
        if(hit){if(p<end&&*p=='"'){json_string(p,end,out,cap);return out[0]!=0;}return 0;}
        q=skip_val(p,end);if(q<=p)break;p=q;
    }return 0;
}
static char *read_bounded(const char *path,size_t max,size_t *len){
    FILE *f=fopen(path,"rb");if(!f)return NULL;if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}
    long n=ftell(f);rewind(f);if(n<=0||(size_t)n>max){fclose(f);return NULL;}
    char *p=malloc(n+1);if(!p||fread(p,1,n,f)!=(size_t)n){free(p);fclose(f);return NULL;}fclose(f);p[n]=0;*len=n;return p;
}
static void normalized(const char *s,char *out,size_t cap){
    size_t n=0;for(;*s&&n+1<cap;s++){unsigned c=(unsigned char)*s;if(c<128&&isalnum(c))out[n++]=(char)tolower(c);else if(c>=128)out[n++]=(char)c;}out[n]=0;
}
static int name_equal(const char *a,const char *b){char x[256],y[256];normalized(a,x,sizeof x);normalized(b,y,sizeof y);return *x&&!strcmp(x,y);}
static void clean_desc(char *s){size_t n=0;int space=0,tag=0;for(size_t i=0;s[i];i++){unsigned char c=s[i];if(c=='<'){tag=1;continue;}if(tag){if(c=='>')tag=0;continue;}if(c<32||isspace(c)){space=1;continue;}if(space&&n)s[n++]=' ';space=0;s[n++]=c;}s[n]=0;}
static int catalog_attempt;
static int catalog_lookup(Meta *m){
    const char *path=DATA "/metadata/catalog.json";size_t n=0;char *data=read_bounded(path,4*1024*1024,&n);
    if(!data&&!catalog_attempt&&!atomic_load(&meta_stop)){catalog_attempt=1;int rc=fetch_resource("https://drdecki.github.io/VitaHomebrewDB/apps.json",DATA "/metadata/catalog.tmp",&meta_stop,4*1024*1024,0);
        if(rc==0){sceIoRename(DATA "/metadata/catalog.tmp",path);data=read_bounded(path,4*1024*1024,&n);}sceIoRemove(DATA "/metadata/catalog.tmp");}
    if(!data)return 0;
    const char *end=data+n,*p=skip_ws(data,end);char exact[768]="",byname[768]="",both[768]="";int ids=0,names=0,bothn=0;
    if(p<end&&*p=='[')for(p++;p<end&&!atomic_load(&meta_stop);){
        p=skip_ws(p,end);if(p>=end||*p==']')break;if(*p==','){p++;continue;}if(*p!='{')break;
        const char *q=skip_val(p,end);if(q<=p)break;
        char id[32],name[256],desc[768];
        field(p,q,"titleid",id,sizeof id);field(p,q,"name",name,sizeof name);
        int idok=!strcasecmp(id,m->id),nameok=name_equal(name,m->name);
        if(idok||nameok){field(p,q,"description",desc,sizeof desc);if(!desc[0])field(p,q,"long_description",desc,sizeof desc);clean_desc(desc);if(desc[0]){
            if(idok){ids++;snprintf(exact,sizeof exact,"%s",desc);}if(nameok){names++;snprintf(byname,sizeof byname,"%s",desc);}if(idok&&nameok){bothn++;snprintf(both,sizeof both,"%s",desc);}
        }}p=q;
    }
    free(data);const char *d=bothn==1?both:ids==1?exact:names==1?byname:NULL;
    if(!d)return 0;snprintf(m->desc,sizeof m->desc,"%s",d);m->source=bothn==1||ids==1?1:2;return 1;
}
static int wiki_lookup(Meta *m,int lang,int suffix){
    char encoded[512],url[850],title[256],kind[256],extract[768];size_t n=0;
    char query[180];snprintf(query,sizeof query,"%s%s",m->name,suffix?" (video game)":"");
    for(const unsigned char *p=(const unsigned char*)query;*p&&n+4<sizeof encoded;p++){if(isalnum(*p)&&*p<128)encoded[n++]=(char)*p;else{snprintf(encoded+n,4,"%%%02X",*p);n+=3;}}encoded[n]=0;
    snprintf(url,sizeof url,"https://%s.wikipedia.org/api/rest_v1/page/summary/%s",lang_codes[lang],encoded);
    int rc=fetch_resource(url,DATA "/metadata/wiki.tmp",&meta_stop,96*1024,0);m->rc=rc;if(rc)return 0;
    char *buf=read_bounded(DATA "/metadata/wiki.tmp",96*1024,&n);sceIoRemove(DATA "/metadata/wiki.tmp");if(!buf)return 0;
    char type[64];field(buf,buf+n,"type",type,sizeof type);field(buf,buf+n,"title",title,sizeof title);field(buf,buf+n,"description",kind,sizeof kind);field(buf,buf+n,"extract",extract,sizeof extract);free(buf);
    if(strcmp(type,"standard")||!extract[0]||(!name_equal(title,query)&&!name_equal(title,m->name)))return 0;
    /* Exact title alone is not sufficient: require software/game category evidence. */
    char evidence[1024];snprintf(evidence,sizeof evidence,"%s %s",kind,extract);for(char *p=evidence;*p;p++)if((unsigned char)*p<128)*p=tolower((unsigned char)*p);
    const char *keys[]={"video game","videogame","videojuego","jogo eletrônico","jogo eletrónico","jogo de vídeo","jeu vidéo","videogioco","videospiel","computerspiel","software","homebrew","emulator","emulador","émulateur","emulatore"};
    int ok=0;for(unsigned i=0;i<sizeof keys/sizeof keys[0];i++)if(strstr(evidence,keys[i]))ok=1;
    if(!ok)return 0;clean_desc(extract);snprintf(m->desc,sizeof m->desc,"%s",extract);m->source=10+lang;return 1;
}
static int meta_worker(SceSize n,void *arg){
    (void)n;(void)arg;
    while(!atomic_load(&meta_stop)){
        if(atomic_load(&meta_state)!=1){sceKernelDelayThread(20000);continue;}
        Meta *m=&meta_job;char path[160];snprintf(path,sizeof path,DATA "/metadata/%.9s-%s.txt",m->id,lang_codes[m->lang]);
        size_t len=0;char *buf=read_bounded(path,1024,&len);
        if(buf){char *nl=strchr(buf,'\n');if(nl){*nl=0;int v=atoi(buf);if(v==1||v==2||(v>=10&&v<10+LANG_COUNT)){m->source=v;snprintf(m->desc,sizeof m->desc,"%s",nl+1);}}free(buf);}
        while(!m->source&&avatar_thread>=0&&!atomic_load(&avatar_result)&&!atomic_load(&meta_stop))sceKernelDelayThread(50000);
        if(!m->source&&!atomic_load(&meta_stop)){
            if(!catalog_lookup(m)&&!atomic_load(&meta_stop)){if(!wiki_lookup(m,m->lang,0)&&!atomic_load(&meta_stop)&&m->lang!=0)wiki_lookup(m,0,0);if(!m->source&&!atomic_load(&meta_stop))wiki_lookup(m,0,1);}
            if(m->source&&m->desc[0]){FILE *f=fopen(path,"w");if(f){fprintf(f,"%d\n%s",m->source,m->desc);fclose(f);}}
        }
        atomic_store(&meta_state,2);
    }return 0;
}
static void meta_start(void){sceIoMkdir(DATA "/metadata",0777);meta_thread=start_worker("orbisMetadata",meta_worker);}
static void meta_poll(void){
    if(atomic_load(&meta_state)==2){meta_view=meta_job;log_event("metadata id=%s lang=%d source=%d rc=%08X",meta_view.id,meta_view.lang,meta_view.source,(unsigned)meta_view.rc);atomic_store(&meta_state,0);meta_retry=ticks()+30000000;}
    if(zone!=DETAILS||selected>=count||!online_info||meta_thread<0||atomic_load(&meta_state)!=0||focus_age<.45f)return;
    if(!strcmp(meta_view.id,apps[selected].id)&&meta_view.lang==language&&(meta_view.source||ticks()<meta_retry))return;
    memset(&meta_job,0,sizeof meta_job);snprintf(meta_job.id,sizeof meta_job.id,"%s",apps[selected].id);snprintf(meta_job.name,sizeof meta_job.name,"%s",apps[selected].name);meta_job.lang=language;atomic_store(&meta_state,1);
}
static void meta_shutdown(void){atomic_store(&meta_stop,1);if(meta_thread>=0){sceKernelWaitThreadEnd(meta_thread,NULL,NULL);sceKernelDeleteThread(meta_thread);meta_thread=-1;}}
static void meta_draw(int ix,float x,float y,float width){
    if(!online_info){text(x,y,.75,LIGHT,"Online info disabled.");return;}
    if(meta_thread<0){text(x,y,.75,LIGHT,"No online description available.");return;}
    if(strcmp(meta_view.id,apps[ix].id)||meta_view.lang!=language||atomic_load(&meta_state)==1){text(x,y,.75,LIGHT,"Searching for game information...");return;}
    if(!meta_view.source||!meta_view.desc[0]){text(x,y,.75,LIGHT,"No online description available.");text(x,y+22,.65,LIGHT,apps[ix].id);return;}
    const char *p=meta_view.desc;for(int line=0;line<2&&*p;line++){
        char b[256];size_t n=0,last=0;while(p[n]&&n+4<sizeof b){size_t step=1;unsigned char c=p[n];if(c>=0xc0&&c<0xe0)step=2;else if(c>=0xe0&&c<0xf0)step=3;else if(c>=0xf0)step=4;if(strlen(p+n)<step)break;memcpy(b+n,p+n,step);n+=step;b[n]=0;if(vita2d_pgf_text_width(font,.73f,b)>width){n-=step;break;}if(p[n-1]==' ')last=n;}
        if(p[n]&&last)n=last;if(!n)break;b[n]=0;text(x,y+line*19,.73,WHITE,b);p+=n;while(*p==' ')p++;
    }
    char source[128];if(meta_view.source<10)snprintf(source,sizeof source,"VitaHomebrewDB · %s",meta_view.source==1?"Title ID":"Name");else snprintf(source,sizeof source,"Wikipedia (%s) · CC BY-SA",lang_codes[meta_view.source-10]);
    text(x,y+43,.58,LIGHT,source);
}
