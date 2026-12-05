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
static int catalog_file(Meta *m,const char *path){
    size_t n=0;char *data=read_bounded(path,4*1024*1024,&n);if(!data)return 0;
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
static int catalog_lookup(Meta *m){
    if(catalog_file(m,DATA "/metadata/catalog.json"))return 1;
    if(catalog_file(m,"app0:/metadata/catalog.json"))return 1;
    return 0;
}
static int evidence_game(const char *kind,const char *extract){
    char evidence[1024];snprintf(evidence,sizeof evidence,"%s %s",kind,extract);
    for(char *p=evidence;*p;p++)if((unsigned char)*p<128)*p=tolower((unsigned char)*p);
    const char *keys[]={"video game","videogame","videojuego","jogo eletrônico","jogo eletrónico","jogo de vídeo","jeu vidéo","videogioco","videospiel","computerspiel","software","homebrew","emulator","emulador","émulateur","emulatore"};
    for(unsigned i=0;i<sizeof keys/sizeof keys[0];i++)if(strstr(evidence,keys[i]))return 1;
    return 0;
}
static void url_encode(const char *s,char *out,size_t cap){
    size_t n=0;for(const unsigned char *p=(const unsigned char*)s;*p&&n+4<cap;p++){
        if(*p<128&&isalnum(*p))out[n++]=(char)*p;else{snprintf(out+n,4,"%%%02X",*p);n+=3;}
    }out[n]=0;
}
static const char *member(const char *p,const char *end,const char *key,const char **last){
    p=skip_ws(p,end);if(p>=end||*p!='{')return NULL;p++;
    while((p=skip_ws(p,end))<end&&*p!='}'){
        if(*p==','){p++;continue;}if(*p!='"')break;
        const char *q=skip_str(p,end);size_t k=strlen(key);int hit=(size_t)(q-p)==k+2&&!memcmp(p+1,key,k);
        p=skip_ws(q,end);if(p>=end||*p++!=':')break;p=skip_ws(p,end);
        q=skip_val(p,end);if(q<=p)break;if(hit){*last=q;return p;}p=q;
    }return NULL;
}
static int action_lookup(Meta *m,int lang,int suffix){
    char query[180],encoded[544],url[960];snprintf(query,sizeof query,"%s%s",m->name,suffix?" (video game)":"");url_encode(query,encoded,sizeof encoded);
    snprintf(url,sizeof url,"https://%s.wikipedia.org/w/api.php?action=query&format=json&formatversion=2&prop=extracts%%7Cpageprops&ppprop=disambiguation&exintro=1&explaintext=1&exchars=700&redirects=1&titles=%s",lang_codes[lang],encoded);
    int rc=fetch_resource(url,DATA "/metadata/wiki.tmp",&meta_stop,96*1024,0);m->rc=rc;if(rc)return 0;
    size_t n=0;char *b=read_bounded(DATA "/metadata/wiki.tmp",96*1024,&n);sceIoRemove(DATA "/metadata/wiki.tmp");if(!b)return 0;
    const char *e=b+n,*qe,*pe,*q=member(b,e,"query",&qe);int ok=0;
    if(q){const char *p=member(q,qe,"pages",&pe);if(p&&*p=='['){
        p=skip_ws(p+1,pe);const char *end=skip_val(p,pe),*ignored;char title[256],extract[768];
        if(p<end&&*p=='{'&&!member(p,end,"missing",&ignored)&&!member(p,end,"pageprops",&ignored)){
            field(p,end,"title",title,sizeof title);field(p,end,"extract",extract,sizeof extract);
            int match=name_equal(title,query)||name_equal(title,m->name);
            if(!match){const char *re,*rr=member(q,qe,"redirects",&re);if(rr&&*rr=='['){rr=skip_ws(rr+1,re);const char *r_end=skip_val(rr,re);char from[256],to[256];field(rr,r_end,"from",from,sizeof from);field(rr,r_end,"to",to,sizeof to);match=name_equal(from,query)&&name_equal(to,title);}}
            if(match&&extract[0]&&evidence_game("",extract)){clean_desc(extract);snprintf(m->desc,sizeof m->desc,"%s",extract);m->source=10+lang;ok=1;}
        }
    }}free(b);return ok;
}
static int steam_lookup(Meta *m){
    char encoded[512],url[900];url_encode(m->name,encoded,sizeof encoded);
    const char *languages[]={"english","brazilian","spanish","french","italian","german"};
    snprintf(url,sizeof url,"https://store.steampowered.com/api/storesearch/?term=%s&l=%s&cc=us",encoded,languages[m->lang]);
    int rc=fetch_resource(url,DATA "/metadata/steam.tmp",&meta_stop,96*1024,0);m->rc=rc;if(rc)return 0;
    size_t n=0;char *b=read_bounded(DATA "/metadata/steam.tmp",96*1024,&n);sceIoRemove(DATA "/metadata/steam.tmp");if(!b)return 0;
    const char *e=b+n,*ie,*p=member(b,e,"items",&ie);unsigned appid=0,matches=0;
    if(p&&*p=='[')for(p++;p<ie;){p=skip_ws(p,ie);if(p>=ie||*p==']')break;if(*p==','){p++;continue;}const char *end=skip_val(p,ie);if(end<=p)break;char name[256];field(p,end,"name",name,sizeof name);
        if(name_equal(name,m->name)){const char *de,*d=member(p,end,"id",&de);if(d&&d<de&&isdigit((unsigned char)*d)){unsigned id=(unsigned)strtoul(d,NULL,10);if(id){appid=id;matches++;}}}p=end;}
    free(b);if(matches!=1||atomic_load(&meta_stop))return 0;
    snprintf(url,sizeof url,"https://store.steampowered.com/api/appdetails?appids=%u&l=%s&cc=us",appid,languages[m->lang]);
    rc=fetch_resource(url,DATA "/metadata/steam.tmp",&meta_stop,256*1024,0);m->rc=rc;if(rc)return 0;
    b=read_bounded(DATA "/metadata/steam.tmp",256*1024,&n);sceIoRemove(DATA "/metadata/steam.tmp");if(!b)return 0;
    char key[24],name[256],type[32],desc[768];snprintf(key,sizeof key,"%u",appid);const char *ae,*de,*a=member(b,b+n,key,&ae),*d=a?member(a,ae,"data",&de):NULL;int ok=0;
    if(d){field(d,de,"name",name,sizeof name);field(d,de,"type",type,sizeof type);field(d,de,"short_description",desc,sizeof desc);if(!strcmp(type,"game")&&name_equal(name,m->name)&&desc[0]){clean_desc(desc);snprintf(m->desc,sizeof m->desc,"%s",desc);m->source=30;ok=1;}}
    free(b);return ok;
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
        if(buf){char *nl=strchr(buf,'\n');if(nl){*nl=0;int v=atoi(buf);if(v==1||v==2||v==30||(v>=10&&v<10+LANG_COUNT)){m->source=v;snprintf(m->desc,sizeof m->desc,"%s",nl+1);}}free(buf);}
        if(!m->source)catalog_lookup(m);
        while(!m->source&&avatar_thread>=0&&!atomic_load(&avatar_result)&&!atomic_load(&meta_stop))sceKernelDelayThread(50000);
        if(!m->source&&!atomic_load(&meta_stop)){
            if(!action_lookup(m,m->lang,0)&&!atomic_load(&meta_stop)){
                if(m->lang!=0)action_lookup(m,0,0);
                if(!m->source&&!atomic_load(&meta_stop))action_lookup(m,0,1);
                if(!m->source&&!atomic_load(&meta_stop))wiki_lookup(m,0,0);
                if(!m->source&&!atomic_load(&meta_stop))steam_lookup(m);
            }
            if(m->source&&m->desc[0]){FILE *f=fopen(path,"w");if(f){fprintf(f,"%d\n%s",m->source,m->desc);fclose(f);}}
        }
        atomic_store(&meta_state,2);
    }return 0;
}
static void meta_start(void){sceIoMkdir(DATA "/metadata",0777);meta_thread=start_worker("orbisMetadata",meta_worker);}
static void meta_poll(void){
    if(atomic_load(&meta_state)==2){meta_view=meta_job;log_event("metadata id=%s lang=%d source=%d rc=%08X http_stage=%d http_rc=%08X",meta_view.id,meta_view.lang,meta_view.source,(unsigned)meta_view.rc,atomic_load(&meta_net_stage),(unsigned)atomic_load(&meta_net_rc));atomic_store(&meta_state,0);meta_retry=ticks()+30000000;}
    if(zone!=DETAILS||selected>=count||!online_info||meta_thread<0||atomic_load(&meta_state)!=0||focus_age<.45f)return;
    if(!strcmp(meta_view.id,apps[selected].id)&&meta_view.lang==language&&(meta_view.source||ticks()<meta_retry))return;
    memset(&meta_job,0,sizeof meta_job);snprintf(meta_job.id,sizeof meta_job.id,"%s",apps[selected].id);snprintf(meta_job.name,sizeof meta_job.name,"%s",apps[selected].name);meta_job.lang=language;atomic_store(&meta_state,1);
}
static void meta_shutdown(void){atomic_store(&meta_stop,1);if(meta_thread>=0){sceKernelWaitThreadEnd(meta_thread,NULL,NULL);sceKernelDeleteThread(meta_thread);meta_thread=-1;}}
static void meta_draw(int ix,float x,float y,float width){
    if(!online_info){text(x,y,.75,LIGHT,"Online info disabled.");text(x,y+22,.65,WHITE,apps[ix].id);return;}
    if(meta_thread<0){text(x,y,.75,LIGHT,"No online description available.");text(x,y+22,.65,WHITE,apps[ix].id);return;}
    if(strcmp(meta_view.id,apps[ix].id)||meta_view.lang!=language||atomic_load(&meta_state)==1){text(x,y,.75,LIGHT,"Searching for game information...");text(x,y+22,.65,WHITE,apps[ix].id);return;}
    if(!meta_view.source||!meta_view.desc[0]){text(x,y,.75,LIGHT,"No online description available.");text(x,y+22,.65,LIGHT,apps[ix].id);return;}
    const char *p=meta_view.desc;for(int line=0;line<2&&*p;line++){
        char b[256];size_t n=0,last=0;while(p[n]&&n+4<sizeof b){size_t step=1;unsigned char c=p[n];if(c>=0xc0&&c<0xe0)step=2;else if(c>=0xe0&&c<0xf0)step=3;else if(c>=0xf0)step=4;if(strlen(p+n)<step)break;memcpy(b+n,p+n,step);n+=step;b[n]=0;if(vita2d_pgf_text_width(font,.73f,b)>width){n-=step;break;}if(p[n-1]==' ')last=n;}
        if(p[n]&&last)n=last;if(!n)break;b[n]=0;text(x,y+line*19,.73,WHITE,b);p+=n;while(*p==' ')p++;
    }
    char source[128];if(meta_view.source<10)snprintf(source,sizeof source,"VitaHomebrewDB · %s",meta_view.source==1?"Title ID":"Name");else if(meta_view.source==30)snprintf(source,sizeof source,"Steam (PC edition; name match)");else snprintf(source,sizeof source,"Wikipedia (%s) · CC BY-SA",lang_codes[meta_view.source-10]);
    text(x,y+43,.58,LIGHT,source);
}
