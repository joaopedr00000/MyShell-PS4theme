#pragma once
/* VitaFlux gesture semantics: front touch, 10px slop, incremental deltas,
 * release-only taps, exclusive ownership during gesture. VitaOrbis adds
 * filtered velocity and bounded kinetic scrolling without UI overlays. */
enum { TD_NONE,TD_HOME,TD_FUNCTION,TD_NEWS,TD_LIBRARY,TD_GALLERY,TD_LIST,TD_STORE,TD_INFO,TD_PHOTO,TD_HOME_FOLDER };
static struct {int down,drag,axis,mode,z,sub,blocked;float sx,sy,x,y,v,carry;uint64_t stamp,began;} tg;
static int hit(float x,float y,float a,float b,float w,float h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
static void touch_reset(void){memset(&tg,0,sizeof tg);touch_home_manual=0;}
static int touch_sub(void){if(folder_mode)return 100+folder_mode;return zone==SYSTEM_PAGE?system_page:zone==SOCIAL_PAGE?social_page:zone==SETTINGS_SUB?settings_group:0;}
static void touch_home_set(float f){
    touch_home_index=fmaxf(0,fminf((float)home_count,f));home_pos=clamp((int)roundf(touch_home_index),home_count);home_sync();touch_home_manual=1;
}
static void touch_func(int i){function=clamp(i,FUNC_COUNT-1);if(zone!=FUNCTIONS)move_zone(FUNCTIONS);input(SCE_CTRL_CROSS);}
static void touch_tap(float x,float y,int held){
    if(!held&&!folder_mode&&!option_open&&!ref_notice){
        int social=!ref_page&&zone==SOCIAL_PAGE&&(social_page==0||social_page==1||social_page==6||social_page==8);
        int form=ref_page==203;
        int settings=zone==SETTINGS||zone==SETTINGS_SUB||zone==SOCIAL_PAGE||(ref_page&&!(ref_page>=200&&ref_page<=202));
        if((social||form||settings)&&y>=(social||form?476:486)&&y<530){
            unsigned action=footer_hint_hit(social&&social_page==1?FOOT_FRIENDS:social||form?FOOT_SOCIAL:FOOT_SETTINGS,x);
            if(action){input(action);return;}
        }
    }
    if(ref_touch(x,y))return;
    if(launch_pending>=0)return;
    if(!held&&!folder_mode&&!option_open&&!ref_page&&!ref_notice&&app_footer_mix>.85f&&app_footer_target()&&app_footer_selected==selected&&app_footer_age>=(app_footer_kind==1?APP_FOOTER_DELAY:.18f)&&y>=544-68*smooth01(app_footer_mix)&&y<535){
        unsigned action=footer_hint_hit(app_footer_kind==1?FOOT_APP:FOOT_FOLDER,x);if(action){input(action);return;}
    }
    if(folder_mode){if(!held)folder_touch(x,y);return;}
    if(held&&zone!=HOME&&zone!=LIBRARY)return;
    if(held&&(option_open||sort_open))return;
    if(option_open){float bx=960-286*smooth01(option_mix);if(x<bx){input(SCE_CTRL_CIRCLE);return;}int top=option_pos>7?option_pos-7:0;for(int i=top;i<13&&i<top+8;i++)if(hit(x,y,bx+13,105+(i-top)*47,260,42)){option_pos=i;input(SCE_CTRL_CROSS);return;}return;}
    if(zone==LIBRARY&&sort_open){for(int i=0;i<4;i++)if(hit(x,y,528,138+i*38,354,35)){sort_choice=i;input(SCE_CTRL_CROSS);return;}input(SCE_CTRL_CIRCLE);return;}
    if(zone==WELCOME){input(SCE_CTRL_CROSS);return;}
    if(zone==LOGIN){for(int i=0;i<3;i++)if(hit(x,y,480+(i-1)*172-72,229,144,174)){profile=i;input(SCE_CTRL_CROSS);return;}return;}
    if(zone==HOME||zone==FUNCTIONS||zone==DETAILS){
        if(zone==FUNCTIONS){if(function==2&&x>=222&&x<751&&y>=88&&y<304&&friend_status==0&&friend_display_count>0){int i=(int)((y-88)/72);if(i<friend_display_count){touch_func(2);ref_social_tab=1;ref_social_rail=0;social_item=i;}return;}for(int i=0;i<FUNC_COUNT;i++)if(hit(x,y,85+79*i-36,function_y-36,72,100)){touch_func(i);return;}}
        else if(y<64){if(x>=45&&x<91)touch_func(0);else if(x>=91&&x<143)touch_func(1);else if(x>=340&&x<401)touch_func(2);else if(x>=401&&x<630)touch_func(7);else if(x>=635&&x<745)touch_func(8);return;}
        if(zone==DETAILS&&selected==count+SYS_NEWS){
            int first=(news_scroll/3)*3;if(first>=3)first-=3;
            float top=fmaxf(120,content_y+tile_size[home_pos]+49);
            for(int i=first;i<first+6&&i<news_activity_count();i++)if(hit(x,y,72+(i-first)%3*280,top+(i-first)/3*113,263,104)){
                /* News cards are informational in the existing implementation. */
                news_scroll=i;return;
            }return;
        }
        if(zone==HOME&&home_collection(selected)!=-1&&!folder_mode&&y>=folder_child_y()&&y<folder_child_y()+110){int f=home_collection(selected),k=(int)((x-72)/105);if(x>=72&&k>=0&&k<folder_members(f)){folder_open(f);folder_cursor=k;return;}}
        if(zone==HOME&&app_footer_mix<=.001f&&footer_mix>.8f&&y>=544-64*smooth01(footer_mix)){if(x<255)input(SCE_CTRL_LTRIGGER);else if(x<480)input(SCE_CTRL_RTRIGGER);return;}
        for(int i=0;i<=home_count;i++){
            float sz=tile_size[i],tx=72+tile_x[i]-scroll;
            if(!hit(x,y,tx,content_y,sz,sz+(i==home_pos&&zone!=FUNCTIONS?sz*.22f:0)))continue;
            if(zone==FUNCTIONS)move_zone(HOME);
            int same=i==home_pos;home_pos=i;home_sync();
            if(held){if(selected<count||folder_index(selected)>=0)input(SCE_CTRL_START);}
            else if(selected==count+SYS_NEWS){if(same)input(SCE_CTRL_DOWN);}
            else if(same)input(SCE_CTRL_CROSS);
            return;
        }return;
    }
    if(zone==LIBRARY){
        if(hit(x,y,520,74,370,32)){input(SCE_CTRL_TRIANGLE);return;}
        float c=smooth01(lib_collapse),gx=295-151*c,step=(890-gx+4)/3,cw=step-4,ih=cw*.49f,rs=ih+4,sc=lib_scroll/LIB_STEP*rs;
        if(x<gx-4){for(int i=0;i<4;i++)if(hit(x,y,65,162+i*42,cat_focus?178:65,42)){cat_focus=1;int c=folder_cat_slot(i);if(cat!=c){cat=c;rebuild_library();}return;}return;}
        if(!cat_focus&&lib_count){float ft=(lib_pos/LIB_COLS)*rs;sc=fmaxf(sc,ft+ih+2-(542-125));sc=fmaxf(0,fminf(sc,ft));}
        if(y<122)return;
        int col=(int)floorf((x-gx)/step),row=(int)floorf((y-125+sc)/rs),i=row*LIB_COLS+col;
        if(col>=0&&col<LIB_COLS&&row>=0&&i<lib_count&&hit(x,y,roundf(gx+col*step),roundf(125+row*rs-sc),roundf(cw),roundf(ih))){
            int same=!cat_focus&&lib_pos==i;cat_focus=0;lib_pos=i;if(held)input(SCE_CTRL_START);else if(same)input(SCE_CTRL_CROSS);
        }return;
    }
    if(zone==SETTINGS||zone==SETTINGS_SUB){
        int n=zone==SETTINGS?SETTINGS_MENU_N:settings_rows(settings_group);
        for(int i=0;i<n;i++)if(hit(x,y,140,80+i*43-(zone==SETTINGS?settings_list_scroll:0),679,43)&&y>=77&&y<466){
            if(zone==SETTINGS){setting=i;input(SCE_CTRL_CROSS);}
            else {int same=settings_item==i;settings_item=i;
                if(settings_group!=5||i<4||same)input(SCE_CTRL_CROSS);
            }return;
        }return;
    }
    if(zone==POWER_MENU){for(int i=0;i<3;i++)if(hit(x,y,144,101+i*43,670,40)){int same=power_pos==i;power_pos=i;if(same)input(SCE_CTRL_CROSS);return;}return;}
    if(zone==SOCIAL_PAGE){
        if(social_page==6){if(community_notice){if(hit(x,y,405,285,150,40))input(SCE_CTRL_CROSS);return;}for(int i=0;i<6;i++)if(hit(x,y,62,i==5?418:104+i*44,265,40)){social_item=i;input(SCE_CTRL_CROSS);return;}}
        else if(social_page==3){for(int i=0;i<2;i++)if(hit(x,y,76,255+i*43,400,40)){int same=social_item==i;social_item=i;if(same)input(SCE_CTRL_CROSS);return;}}
        else {int n=native_rows(),top=social_item>5?social_item-5:0;for(int i=top;i<n&&i<top+6;i++)if(hit(x,y,social_page==1?328:66,101+(i-top)*61,social_page==1?570:828,57)){social_item=i;return;}}
        return;
    }
    if(zone==GALLERY){
        if(atomic_load(&media_state)==1)return;
        if(media_albums){for(int i=0;i<4;i++)if(hit(x,y,144+i%2*340,100+i/2*122,330,112)){media_album=i;input(SCE_CTRL_CROSS);return;}return;}
        for(int i=0;i<3;i++)if(hit(x,y,44,115+i*43,190,39)){media_filter=i;media_focus=1;gallery_rebuild();return;}
        if(y<100||y>=478)return;
        int col=(int)floorf((x-252)/230),row=(int)floorf((y-105+media_scroll)/116),i=row*3+col;
        if(col>=0&&col<3&&row>=0&&i<media_count&&hit(x,y,252+col*230,105+row*116-media_scroll,220,108)){media_pos=i;media_focus=1;input(SCE_CTRL_CROSS);}return;
    }
    if(zone==PHOTO_VIEW||zone==VIDEO_VIEW){
        if(hit(x,y,49,476,122,31)&&!media_panel&&!media_information&&media_overlay>0){input(SCE_CTRL_TRIANGLE);return;}
        if(media_panel){int n=zone==VIDEO_VIEW?3:2;for(int i=0;i<n;i++)if(hit(x,y,480-n*36+i*72,501,64,34)){media_panel_pos=i;input(SCE_CTRL_CROSS);return;}}
        if(zone==VIDEO_VIEW&&media_panel&&hit(x,y,52,477,856,24)&&!mj_active){float f=fmaxf(0,fminf(1,(x-52)/856));if(lv.active&&lv.duration)lv_seek((uint64_t)(f*lv.duration));else if(movie_valid&&movie_started_manual&&movie_duration)sceAvPlayerJumpToTime(movie,(uint64_t)(f*movie_duration));return;}
        input(SCE_CTRL_START);return;
    }
    if(zone==SYSTEM_PAGE){
        if(system_page==SYS_STORE){if(store_loading())return;if(hit(x,y,257,21,94,31)){store_focus=2;input(SCE_CTRL_CROSS);return;}if(hit(x,y,374,21,70,31)){store_focus=3;return;}for(int i=store_top;i<STORE_TABS&&i<store_top+11;i++)if(hit(x,y,0,100+(i-store_top)*38,225,35)){store_focus=0;store_filter=i;store_rebuild();return;}}
        else if(system_page==SYS_BROWSER){if(browser_notice){if(hit(x,y,409,307,142,34))input(SCE_CTRL_CROSS);return;}if(hit(x,y,18,83,924,31)){browser_focus=0;input(SCE_CTRL_CROSS);return;}for(int i=0;i<5;i++)if(hit(x,y,72+i*124,151,118,36)){browser_focus=i+1;input(SCE_CTRL_CROSS);return;}if(hit(x,y,51,366,164,42)){browser_focus=6;input(SCE_CTRL_CROSS);return;}}
        else if(system_page==SYS_PLAYROOM){if(y<68&&x>=680)input(SCE_CTRL_RTRIGGER);else if(y>=470){if(x<290)input(SCE_CTRL_LTRIGGER);else if(x<490)input(SCE_CTRL_CROSS);else if(x<730)input(SCE_CTRL_TRIANGLE);else input(SCE_CTRL_CIRCLE);}else{cam_x=clamp((int)x,910);cam_y=clamp((int)y,440);input(SCE_CTRL_CROSS);}}
        else if(system_page==SYS_MEDIA){for(int i=0;i<2;i++)if(hit(x,y,144,115+i*53,670,40)){system_pos=i;input(SCE_CTRL_CROSS);return;}}
    }
}
static int touch_mode(float x,float y,int axis){
    if(ref_page||ref_notice)return TD_NONE;
    if(folder_inline()&&x>=24&&axis==1)return TD_HOME_FOLDER;
    if(folder_mode||option_open||sort_open||x<24)return TD_NONE;
    if(zone==HOME){if(axis==1&&y>=64&&y<465)return TD_HOME;return TD_NONE;}
    if(zone==FUNCTIONS)return axis==1?TD_FUNCTION:TD_NONE;
    if(zone==DETAILS&&selected==count+SYS_NEWS)return TD_NEWS;
    if(zone==LIBRARY)return x>=295-151*smooth01(lib_collapse)-3&&y>=122?TD_LIBRARY:TD_NONE;
    if(zone==GALLERY&&!media_albums&&atomic_load(&media_state)!=1)return TD_GALLERY;
    if(zone==SOCIAL_PAGE&&(social_page==0||social_page==1||social_page==4)&&axis==2)return TD_LIST;
    if(zone==SYSTEM_PAGE&&system_page==SYS_STORE&&!store_loading()&&x<225&&axis==2)return TD_STORE;
    if(zone==INFO_PAGE&&axis==2)return TD_INFO;
    if(zone==PHOTO_VIEW&&axis==1&&!media_panel&&!media_information)return TD_PHOTO;
    return TD_NONE;
}
static float touch_stride(int mode){return mode==TD_HOME?108:mode==TD_HOME_FOLDER?105:mode==TD_FUNCTION?79:mode==TD_NEWS?(tg.axis==1?220:108):mode==TD_LIBRARY?(tg.axis==1?155:112):mode==TD_GALLERY?(tg.axis==1?200:116):mode==TD_LIST?61:mode==TD_STORE?38:mode==TD_INFO?24:180;}
static void touch_delta(float d){
    if(tg.mode==TD_HOME){touch_home_set(touch_home_index-d/touch_stride(TD_HOME));return;}
    if(!tg.mode)return;
    tg.carry-=d;float step=touch_stride(tg.mode);
    for(int k=0;k<8&&fabsf(tg.carry)>=step;k++){
        int dir=tg.carry>0?1:-1;tg.carry-=dir*step;
        if(tg.mode==TD_HOME_FOLDER){int n=folder_members(folder_current);if(n)folder_cursor=clamp(folder_cursor+dir,n-1);}
        else if(tg.mode==TD_FUNCTION)function=clamp(function+dir,FUNC_COUNT-1);
        else if(tg.mode==TD_NEWS){int n=news_activity_count();if(n)news_scroll=clamp(news_scroll+dir*(tg.axis==1?1:3),n-1);}
        else if(tg.mode==TD_LIBRARY&&lib_count){cat_focus=0;lib_pos=clamp(lib_pos+dir*(tg.axis==1?1:LIB_COLS),lib_count-1);}
        else if(tg.mode==TD_GALLERY&&media_count){media_focus=1;media_pos=clamp(media_pos+dir*(tg.axis==1?1:3),media_count-1);}
        else if(tg.mode==TD_LIST){int n=native_rows();if(n)social_item=clamp(social_item+dir,n-1);}
        else if(tg.mode==TD_STORE){store_focus=0;int old=store_filter;store_filter=clamp(store_filter+dir,STORE_TABS-1);if(old!=store_filter)store_rebuild();}
        else if(tg.mode==TD_INFO)info_scroll=clamp(info_scroll+dir,meta_line_count>12?meta_line_count-12:0);
        else if(tg.mode==TD_PHOTO){input(dir>0?SCE_CTRL_RIGHT:SCE_CTRL_LEFT);tg.carry=0;break;}
    }
}
static int touch_update(unsigned press){
    SceTouchData data={0};int rc=sceTouchPeek(SCE_TOUCH_PORT_FRONT,&data,1);
    int down=rc>0&&data.reportNum>0;uint64_t now=ticks();
    if(launch_pending>=0){touch_reset();return down;}
    if(press&&!tg.down&&!down){touch_reset();return 0;}
    if(down){
        float x=data.report[0].x*960.f/1920.f,y=data.report[0].y*544.f/1088.f;
        if(!tg.down){int was_moving=fabsf(tg.v)>35;touch_reset();tg.down=1;tg.blocked=was_moving||data.reportNum!=1;tg.sx=tg.x=x;tg.sy=tg.y=y;tg.stamp=tg.began=now;tg.z=zone;tg.sub=touch_sub();return 1;}
        if(data.reportNum!=1||tg.z!=zone||tg.sub!=touch_sub()){tg.blocked=1;tg.drag=1;tg.v=0;touch_home_manual=0;return 1;}
        float dx=x-tg.x,dy=y-tg.y,sec=fmaxf(.001f,fminf(.10f,(now-tg.stamp)/1000000.f));
        if(!tg.drag&&!tg.blocked&&(fabsf(x-tg.sx)>10||fabsf(y-tg.sy)>10)){
            tg.drag=1;tg.axis=fabsf(x-tg.sx)>=fabsf(y-tg.sy)?1:2;tg.mode=touch_mode(tg.sx,tg.sy,tg.axis);
            if(tg.mode==TD_HOME)touch_home_set(home_pos);
            dx=x-tg.sx;dy=y-tg.sy;
        }
        if(tg.drag&&!tg.blocked){float d=tg.axis==1?dx:dy;float v=fmaxf(-3000,fminf(3000,d/sec));float mix=1-expf(-sec*18);tg.v+=(v-tg.v)*mix;touch_delta(d);}
        tg.x=x;tg.y=y;tg.stamp=now;return 1;
    }
    if(tg.down){
        tg.down=0;
        if(tg.z!=zone||tg.sub!=touch_sub()||tg.blocked){touch_reset();return 1;}
        if(!tg.drag){float x=tg.sx,y=tg.sy;int held=now-tg.began>=600000;touch_reset();touch_tap(x,y,held);return 1;}
        if(!tg.mode){
            if(folder_mode&&tg.axis==2){if(tg.y-tg.sy>40)folder_input(SCE_CTRL_UP);else if(tg.y-tg.sy<-40)folder_input(SCE_CTRL_DOWN);touch_reset();return 1;}
            if(tg.sx<24&&tg.x-tg.sx>85&&tg.axis==1){touch_reset();input(SCE_CTRL_CIRCLE);return 1;}
            float dy=tg.y-tg.sy;
            if(fabsf(dy)>65&&tg.axis==2){if(zone==HOME)input(dy>0?SCE_CTRL_UP:SCE_CTRL_DOWN);else if(zone==FUNCTIONS&&dy<0)input(SCE_CTRL_DOWN);}
            touch_reset();return 1;
        }
        if(now-tg.stamp>100000||tg.mode==TD_PHOTO)tg.v=0;
        if(fabsf(tg.v)<55)touch_reset();return 1;
    }
    if(tg.mode&&fabsf(tg.v)>=35&&tg.z==zone&&tg.sub==touch_sub()){
        float sec=fminf(.05f,dt);touch_delta(tg.v*sec);tg.v*=expf(-5.5f*sec);return 1;
    }
    touch_reset();return 0;
}
