#pragma once
/* Actual 24x14 battery ink mask from the supplied 25.0s PS4 frame.
 * The three bar regions are erased for lower charges; outline stays original. */
static const char *const battery_ink[14]={"000000000000000000000000","000beeefeeeeeeeeeeeeeed0","000ce41111111111111129e0","000ce10000000000000007e0","166de15eee16eed07eee07e0","6effe15eee16ffe07efe07e0","6effe15eee16eee07efd07e0","6effe15fee16eee07efd07e0","6eeee15fee16eee07eed07e0","012ce15fee06eee07eed07e0","000de10000000000000007e0","000ceb9aaaaaaaa99aaaace0","0008dedddddddddddddddda0","000000000000000000000000"};
static vita2d_texture *battery_icons[4];
static void battery_assets_load(void){
    unsigned char rgba[24*14*4];
    for(int n=0;n<4;n++){
        for(int y=0;y<14;y++)for(int x=0;x<24;x++){
            char c=battery_ink[y][x];unsigned a=c<='9'?c-'0':c-'a'+10;
            if(y>=4&&y<=9&&((n<3&&x>=16&&x<=19)||(n<2&&x>=11&&x<=14)||(n<1&&x>=6&&x<=9)))a=0;
            int q=(y*24+x)*4;rgba[q]=rgba[q+1]=rgba[q+2]=255;rgba[q+3]=a*17;
        }
        ArtJob j={0};j.w=24;j.h=14;j.pixels=rgba;battery_icons[n]=upload_art(&j);
    }
}
static void battery_assets_free(void){for(int n=0;n<4;n++)if(battery_icons[n]){vita2d_free_texture(battery_icons[n]);battery_icons[n]=NULL;}}
static int battery_percent=-1,battery_power=-1,battery_charging=-1;
static int battery_seen20,battery_seen15,battery_pending,battery_card,battery_home_request;
static uint64_t battery_next,battery_started;
static int battery_bars(int p){return p>66?3:p>33?2:p>0?1:0;}
static void battery_icon(float x,float y,float scale,unsigned ink){
    if(battery_percent<0)return;
    int bars=battery_bars(battery_percent);
    if(battery_icons[bars])vita2d_draw_texture_tint_scale(battery_icons[bars],x,y+ui_y,scale,scale,opacity(ink));
}
static void battery_load_state(void){
    FILE *f=fopen(DATA "/battery-alerts.cfg","r");if(f){int a,b;if(fscanf(f,"%d %d",&a,&b)==2){battery_seen20=a==1;battery_seen15=b==1;}fclose(f);}
}
static void battery_save_state(void){
    FILE *f=fopen(DATA "/battery-alerts.tmp","w");if(!f)return;
    int ok=fprintf(f,"%d %d\n",battery_seen20,battery_seen15)>0;if(fclose(f))ok=0;
    if(ok){sceIoRemove(DATA "/battery-alerts.cfg");sceIoRename(DATA "/battery-alerts.tmp",DATA "/battery-alerts.cfg");}
    else sceIoRemove(DATA "/battery-alerts.tmp");
}
static int battery_can_show(void){return zone!=WELCOME&&zone!=LOGIN&&!folder_ime&&!egg_kind&&launch_pending<0&&!ref_notice;}
static void battery_poll(uint64_t now){
    if(now>=battery_next||battery_home_request){
        battery_next=now+1000000ULL;
        int p=scePowerGetBatteryLifePercent(),power=scePowerIsPowerOnline(),charging=scePowerIsBatteryCharging();
        if(p>=0&&p<=100){
            int old20=battery_seen20,old15=battery_seen15;
            if(p>25)battery_seen20=0;
            if(p>20)battery_seen15=0;
            /* Never invent charge or alert on an unknown power state. */
            int external=(power>0||charging>0);
            if(power>=0&&charging>=0&&!external){
                if(p<=15&&!battery_seen15){battery_pending=2;}
                else if(p<=20&&!battery_seen20&&battery_pending<2){battery_pending=1;}
            }
            if(external&&battery_pending==2)battery_pending=0;
            if(battery_power>=0&&power>=0&&battery_power!=power&&battery_pending<2)battery_pending=1;
            if(battery_home_request&&battery_pending<2)battery_pending=1;
            battery_percent=p;battery_power=power;battery_charging=charging;battery_home_request=0;
            if(old20!=battery_seen20||old15!=battery_seen15)battery_save_state();
        }else {battery_percent=-1;battery_home_request=0;}
    }
    if(battery_card&&now-battery_started>=4100000ULL)battery_card=0;
    if(!battery_can_show())return;
    if(battery_percent<0)return;
    /* A critical alert may preempt a normal card; repeated reads do not restart it. */
    if(battery_pending&&(battery_card==0||battery_pending>battery_card)){
        battery_card=battery_pending;battery_pending=0;battery_started=now;
        int old20=battery_seen20,old15=battery_seen15;
        if(battery_power==0&&battery_charging==0&&battery_percent<=20)battery_seen20=1;
        if(battery_card==2&&battery_percent<=15)battery_seen15=1;
        if(old20!=battery_seen20||old15!=battery_seen15)battery_save_state();
        log_event("battery card=%d percent=%d power=%d charging=%d",battery_card,battery_percent,battery_power,battery_charging);
    }
}
static void battery_draw(uint64_t now){
    if(!battery_card||battery_percent<0||!battery_can_show())return;
    float age=(now-battery_started)/1000000.f;
    if(age>=4.1f)return;
    float a=ui_alpha,dy=ui_y;
    float enter=smooth01(fminf(1.f,age/.16f)),leave=1.f-smooth01(fmaxf(0.f,(age-3.85f)/.25f));
    ui_alpha=a*enter*leave;ui_y=dy;
    const unsigned black=C(18,18,20,255),white=C(255,255,255,255);
    float y=68;
    if(battery_card==2){
        /* Original low-battery banner: white horizontal toast, system tile, black text. */
        const char *msg="Device battery level low.";
        float sc=.80f,w=fmaxf(240.f,vita2d_pgf_text_width(font,sc,tr(msg))+70.f);
        if(w>690){w=690;sc=.67f;}
        float x=-w*(1-enter);
        box(x+3,y+3,w,40,C(0,0,0,70));box(x,y,w,40,white);
        if(news_tile_tex)fit_art(news_tile_tex,x+30,y+8,24,24,1);
        else battery_icon(x+30,y+13,1,black);
        text(x+62,y+25,sc,black,msg);
    }else{
        /* Reference frame 25.0s: x0..159, y68..133; grey user strip, white body. */
        float w=159.f,x=-w*(1-enter);
        box(x+3,y+3,w,66,C(0,0,0,68));box(x,y,w,29,C(132,131,133,255));box(x,y+29,w,37,white);
        const char *name=profile==2?tr("Guest"):profile==0?tr("New User"):player_name;
        float sc=.72f;while(sc>.48f&&vita2d_pgf_text_width(font,sc,name)>123)sc-=.04f;
        float namew=vita2d_pgf_text_width(font,sc,name),nx=x+w-12-namew;
        if(profile==1&&avatar_tex)fit_art(avatar_tex,nx-23,y+7,17,17,1);
        else glyph(I_USER,nx-23,y+7,17,white);
        text(nx,y+20,sc,white,name);
        char num[12];snprintf(num,sizeof num,"%d%%",battery_percent);
        float ns=.66f,nw=vita2d_pgf_text_width(font,ns,num);
        float ds=.66f;while(ds>.48f&&vita2d_pgf_text_width(font,ds,tr("Device"))>w-nw-45)ds-=.04f;
        float dw=vita2d_pgf_text_width(font,ds,tr("Device")),total=dw+nw+36,bx=x+(w-total)/2;
        text(bx,y+52,ds,black,"Device");
        battery_icon(bx+dw+6,y+40,1.f,black);
        text(bx+dw+36,y+52,ns,black,num);
        if(battery_charging>0){/* Show charging by alternating the fill opacity, not by changing the reading. */
            float pulse=.5f+.5f*sinf(age*5.f);ui_alpha=a*enter*leave*(.35f+.65f*pulse);battery_icon(bx+dw+6,y+40,1.f,black);
        }
    }
    ui_alpha=a;ui_y=dy;
}
