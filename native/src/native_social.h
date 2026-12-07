#pragma once
/* Read-only native snapshots. Never log private messages or names. */
#define SYSTEM_LIMIT 100
typedef struct {char title[160],desc[160],date[48],npid[24];int progress,earned,total,p,g,s,b;} NativeRow;
static NativeRow notices[SYSTEM_LIMIT],trophies[SYSTEM_LIMIT],earned_recent[8];
static int notice_count,trophy_count,earned_count,notice_ok,trophy_ok,earned_ok;
static int community_notice;
static char trophy_root[80];
#include "trophy_art.h"
static const char *sql_text(sqlite3_stmt *q,int c){const unsigned char *v=sqlite3_column_text(q,c);return v?(const char*)v:"";}
static int sql_number(sqlite3_stmt *q,int c){return atoi(sql_text(q,c));}
static void native_read_notices(void){
    notice_count=notice_ok=0;if(!system_sqlite_ready())return;
    sqlite3 *db=NULL;sqlite3_stmt *q=NULL;
    int rc=sqlite3_open_v2("ur0:shell/db/app.db",&db,SQLITE_OPEN_READONLY,NULL);
    if(rc==SQLITE_OK)rc=sqlite3_prepare_v2(db,"SELECT title,desc,time_updated FROM tbl_newevent WHERE del_flag=0 ORDER BY time_updated DESC LIMIT 100",-1,&q,NULL);
    if(rc==SQLITE_OK){
        while(notice_count<SYSTEM_LIMIT&&(rc=sqlite3_step(q))==SQLITE_ROW){
            if(!*sql_text(q,0)&&!*sql_text(q,1))continue;
            NativeRow *r=&notices[notice_count++];memset(r,0,sizeof *r);
            snprintf(r->title,sizeof r->title,"%s",sql_text(q,0));snprintf(r->desc,sizeof r->desc,"%s",sql_text(q,1));snprintf(r->date,sizeof r->date,"%s",sql_text(q,2));
        }
        notice_ok=rc==101||notice_count==SYSTEM_LIMIT;
    }
    if(q)sqlite3_finalize(q);if(db)sqlite3_close(db);if(!notice_ok)notice_count=0;
    log_event("native notifications ok=%d rows=%d rc=%d",notice_ok,notice_count,rc);
}
static void trophy_schema(sqlite3 *db,const char *table){
    char sql[96];snprintf(sql,sizeof sql,"PRAGMA table_info(%s)",table);
    sqlite3_stmt *q=NULL;int rc=sqlite3_prepare_v2(db,sql,-1,&q,NULL);
    if(rc==SQLITE_OK){while(sqlite3_step(q)==SQLITE_ROW)log_event("trophy schema %s column=%s",table,sql_text(q,1));}
    else log_event("trophy schema %s rc=%d",table,rc);
    if(q)sqlite3_finalize(q);
}
static sqlite3 *trophy_open(void){
    const char *paths[]={"ur0:/user/00/trophy/db/trophy_local.db","ur0:user/00/trophy/db/trophy_local.db","ux0:/user/00/trophy/db/trophy_local.db"};
    for(unsigned i=0;i<sizeof paths/sizeof paths[0];i++){
        SceIoStat st;memset(&st,0,sizeof st);int sr=sceIoGetstat(paths[i],&st);
        sqlite3 *db=NULL;int rc=sqlite3_open_v2(paths[i],&db,SQLITE_OPEN_READONLY,NULL);
        log_event("trophy db path=%s stat=%08X size=%llu open=%d",paths[i],(unsigned)sr,(unsigned long long)(sr>=0?st.st_size:0),rc);
        if(rc==SQLITE_OK&&db){snprintf(trophy_root,sizeof trophy_root,"%s",i==2?"ux0:/user/00/trophy":"ur0:/user/00/trophy");return db;}
        if(db){log_event("trophy db error=%s",sqlite3_errmsg(db));sqlite3_close(db);}
    }return NULL;
}
static void native_read_trophies(void){
    trophy_count=earned_count=trophy_ok=earned_ok=0;trophy_home_total=-1;trophy_root[0]=0;
    if(!system_sqlite_ready()){log_event("trophy sqlite init failed");return;}
    sqlite3 *db=trophy_open();if(!db)return;
    sqlite3_stmt *q=NULL;
    /* Full DB aggregate, independent of the 100-row display cap. */
    const char *totals[]={
        "SELECT COALESCE(SUM(unlocked_trophy_num),0) FROM tbl_trophy_title NOT INDEXED WHERE CAST(status AS INTEGER)=0",
        "SELECT COUNT(*) FROM tbl_trophy_flag f NOT INDEXED JOIN tbl_trophy_title t NOT INDEXED ON t.id=f.title_id WHERE CAST(f.unlocked AS INTEGER)=1 AND CAST(t.status AS INTEGER)=0"
    };
    for(int i=0;i<2;i++){
        int trc=sqlite3_prepare_v2(db,totals[i],-1,&q,NULL);
        if(trc==SQLITE_OK&&(trc=sqlite3_step(q))==SQLITE_ROW){
            const char *v=sql_text(q,0);char *end=NULL;errno=0;long long val=strtoll(v,&end,10);
            if(*v&&end&&!*end&&!errno&&val>=0)trophy_home_total=val;
        }
        if(trophy_home_total<0)log_event("trophy aggregate query=%d rc=%d error=%s",i,trc,sqlite3_errmsg(db));
        if(q)sqlite3_finalize(q);q=NULL;
        if(trophy_home_total>=0)break;
    }
    log_event("trophy aggregate available=%d total=%lld",trophy_home_total>=0,trophy_home_total);
    const char *queries[]={
        "SELECT title,progress,unlocked_trophy_num,trophy_num,unlocked_platinum_num,unlocked_gold_num,unlocked_silver_num,unlocked_bronze_num,npcommid FROM tbl_trophy_title NOT INDEXED WHERE CAST(status AS INTEGER)=0 ORDER BY title COLLATE BINARY LIMIT 100",
        "SELECT t.title,0,0,0,0,0,0,0,t.npcommid FROM tbl_trophy_title t NOT INDEXED WHERE CAST(t.status AS INTEGER)=0 ORDER BY t.title COLLATE BINARY LIMIT 100",
        "SELECT t.title,0,0,0,0,0,0,0,t.npcommid FROM tbl_trophy_title t NOT INDEXED ORDER BY t.title COLLATE BINARY LIMIT 100"
    };
    int rc=-1,mode=-1;
    for(int i=0;i<3;i++){
        rc=sqlite3_prepare_v2(db,queries[i],-1,&q,NULL);
        log_event("trophy titles prepare mode=%d rc=%d",i,rc);
        if(rc==SQLITE_OK){mode=i;break;}
        log_event("trophy titles prepare error=%s",sqlite3_errmsg(db));if(q)sqlite3_finalize(q);q=NULL;
    }
    if(mode>=0){
        while(trophy_count<SYSTEM_LIMIT&&(rc=sqlite3_step(q))==SQLITE_ROW){
            if(!*sql_text(q,0))continue;
            NativeRow *r=&trophies[trophy_count++];memset(r,0,sizeof *r);
            snprintf(r->title,sizeof r->title,"%s",sql_text(q,0));
            trophy_id_copy(r->npid,sql_text(q,8));
            if(mode==0){
                r->progress=sql_number(q,1);r->earned=sql_number(q,2);r->total=sql_number(q,3);
                r->p=sql_number(q,4);r->g=sql_number(q,5);r->s=sql_number(q,6);r->b=sql_number(q,7);
            }else r->progress=r->earned=r->total=r->p=r->g=r->s=r->b=-1;
        }
        trophy_ok=rc==101||trophy_count==SYSTEM_LIMIT;
        log_event("trophy titles step mode=%d rc=%d rows=%d",mode,rc,trophy_count);
    }
    if(q)sqlite3_finalize(q);q=NULL;if(!trophy_ok)trophy_count=0;
    if(mode!=0||!trophy_ok){trophy_schema(db,"tbl_trophy_title");trophy_schema(db,"tbl_trophy_flag");}
    const char *recent[]={
        "SELECT f.title,t.title,f.time_unlocked,t.npcommid FROM tbl_trophy_flag f NOT INDEXED JOIN tbl_trophy_title t NOT INDEXED ON t.id=f.title_id WHERE CAST(f.unlocked AS INTEGER)=1 AND CAST(t.status AS INTEGER)=0 AND f.time_unlocked IS NOT NULL AND trim(CAST(f.time_unlocked AS TEXT)) NOT IN ('','0') AND CAST(f.time_unlocked AS TEXT) NOT LIKE '0001-%' ORDER BY f.time_unlocked COLLATE BINARY DESC LIMIT 8",
        "SELECT f.title,t.title,f.time_unlocked,t.npcommid FROM tbl_trophy_flag f NOT INDEXED JOIN tbl_trophy_title t NOT INDEXED ON t.id=f.title_id WHERE CAST(f.unlocked AS INTEGER)=1 AND f.time_unlocked IS NOT NULL AND trim(CAST(f.time_unlocked AS TEXT)) NOT IN ('','0') AND CAST(f.time_unlocked AS TEXT) NOT LIKE '0001-%' ORDER BY f.time_unlocked COLLATE BINARY DESC LIMIT 8"
    };
    int recent_mode=-1;
    for(int i=0;i<2;i++){
        rc=sqlite3_prepare_v2(db,recent[i],-1,&q,NULL);log_event("trophy recent prepare mode=%d rc=%d",i,rc);
        if(rc==SQLITE_OK){recent_mode=i;break;}log_event("trophy recent prepare error=%s",sqlite3_errmsg(db));if(q)sqlite3_finalize(q);q=NULL;
    }
    if(recent_mode>=0){
        while(earned_count<8&&(rc=sqlite3_step(q))==SQLITE_ROW){
            NativeRow *r=&earned_recent[earned_count++];memset(r,0,sizeof *r);
            snprintf(r->title,sizeof r->title,"%s",sql_text(q,0));snprintf(r->desc,sizeof r->desc,"%s",sql_text(q,1));snprintf(r->date,sizeof r->date,"%s",sql_text(q,2));trophy_id_copy(r->npid,sql_text(q,3));
        }
        earned_ok=rc==101||earned_count==8;
    }else trophy_schema(db,"tbl_trophy_flag");
    if(q)sqlite3_finalize(q);sqlite3_close(db);if(!earned_ok)earned_count=0;
    log_event("native trophies ok=%d titles=%d recent_ok=%d recent=%d rc=%d",trophy_ok,trophy_count,earned_ok,earned_count,rc);flush_log();
}
static void native_refresh(void){native_read_notices();native_read_trophies();}
static void native_fit(float x,float y,float width,float scale,unsigned c,const char *value){
    char b[160];snprintf(b,sizeof b,"%s",value);
    for(size_t n=strlen(b);n&&vita2d_pgf_text_width(font,scale,b)>width;){do{n--;}while(n&&((unsigned char)b[n]&0xc0)==0x80);b[n]=0;}
    text(x,y,scale,c,b);
}
static int native_rows(void){return social_page==0?notice_count:social_page==1?friend_display_count:social_page==4?trophy_count:social_page==6?6:0;}
static void native_social_draw(void){
    int n=native_rows();
    if(social_page==6){
        const char *labels[]={"Search","My Communities","Discover Communities","Friends' Communities","Trending","Create a Community"};
        const int icons[]={1,9,9,2,10,9};
        for(int i=0;i<6;i++){float y=i==5?418:104+i*44;if(i==social_item)setting_selection(62,y,265);setting_line(62,y,265,labels[i],NULL,icons[i]);}
        centered(626,220,.87f,WHITE,language==1?"Isso ainda não está implementado":"This is not implemented yet");
        if(community_notice){box(0,70,960,410,C(0,10,40,150));gradient(170,195,620,155,C(13,61,133,255),C(3,23,70,255));centered(480,245,.91f,WHITE,language==1?"Isso ainda não está implementado":"This is not implemented yet");outline(405,285,150,40);centered(480,311,.86f,WHITE,"OK");}
        return;
    }
    int ok=social_page==0?notice_ok:social_page==1?friend_status==0:trophy_ok;
    if(social_page==1){
        setting_selection(60,100,244);setting_line(60,100,244,"All Friends",NULL,2);
        int total=atomic_load(&social_count);if(total>=0&&atomic_load(&social_ready)){char b[32];snprintf(b,sizeof b,"%d",total);text(260,123,.7f,LIGHT,b);}
    }
    float x=social_page==1?328:66,w=social_page==1?570:828;
    if(!ok&&!n){text(x+15,155,.85f,LIGHT,"Native data unavailable");return;}
    if(!n){text(x+15,155,.85f,LIGHT,social_page==0?"No notifications":social_page==1?"No friends":"No trophies");return;}
    int top=social_item<0?0:social_item>5?social_item-5:0;
    for(int i=top;i<n&&i<top+6;i++){
        float y=101+(i-top)*61;
        box(x,y,w,57,C(34,91,176,85));if(i==social_item)outline(x,y,w,57);
        vita2d_texture *cover=social_page==4?trophy_art_texture(trophies[i].npid):NULL;
        if(cover)fit_art(cover,x+5,y+4,43,49,0);else ui_icon(social_page==0?1:social_page==1?2:4,x+8,y+11,31);
        if(social_page==1){native_fit(x+53,y+34,w-70,.89f,WHITE,friend_names[i]);continue;}
        NativeRow *r=social_page==0?&notices[i]:&trophies[i];
        native_fit(x+53,y+21,social_page==0?w-70:430,.81f,WHITE,r->title);
        if(social_page==0){native_fit(x+53,y+43,w-220,.65f,LIGHT,r->desc);native_fit(x+w-155,y+43,148,.60f,LIGHT,r->date);}
        else if(r->total>=0&&r->earned>=0&&r->progress>=0){char b[96];snprintf(b,sizeof b,"%d/%d    P %d  G %d  S %d  B %d",r->earned,r->total,r->p,r->g,r->s,r->b);text(x+53,y+44,.67f,LIGHT,b);
            int progress=r->progress<0?0:r->progress>100?100:r->progress;box(x+550,y+26,200,4,C(130,181,235,100));box(x+550,y+26,2*progress,4,WHITE);snprintf(b,sizeof b,"%d%%",progress);text(x+760,y+33,.66f,WHITE,b);}
    }
}
