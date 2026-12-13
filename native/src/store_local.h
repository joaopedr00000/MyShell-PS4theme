#pragma once
/* Existing PS4-inspired layout; homebrew backend is separate. */
#include "store_remote.h"
#include "store_art.h"
enum {ST_FEATURED,ST_HOT,ST_TRENDING,ST_POPULAR,ST_DEALS,ST_PERSONAL,ST_RE,ST_GENIE,ST_VUDU,ST_GAMES,ST_ADDONS,ST_MOVIES,ST_TV,ST_APPS,ST_FREE,ST_EXTRAS,ST_PLUS,ST_VR,ST_NOW,ST_VUE,ST_MUSIC,ST_VIDEO,ST_POWERS,ST_EVENTS,ST_REWARDS,ST_PREORDER,ST_LIBRARY,ST_MYVIDEOS,ST_REDEEM,ST_PAYMENT,STORE_TABS};
static const char *store_tabs[STORE_TABS]={"Featured","What's Hot","Trending","Popular","Deals","Just for You","Resident Evil","Greg the Genie","VUDU","Games","Add-Ons","Movies","TV Shows","Apps","Free","Extras","PS Plus","PS VR","PS Now","PS Vue","PS Music","PS Video","PS Originals","Live Events","Sony Rewards","My PS Now Games","Library","My Videos","Redeem Codes","Payment Methods"};
enum {SV_BROWSE,SV_CATALOG,SV_PRODUCT,SV_SEARCH,SV_CART,SV_REDEEM,SV_PAYMENT};
static int store_view,store_top,store_detail=-1,store_parent,store_gridtop,store_sort,store_popup,store_popup_pos,store_letter,store_search_col,store_query_len,store_cart_count,store_cart_pos,store_cart_parent;
static int store_cart[MAX_APPS];
static char store_query[32];
static int store_game_sub,store_product_panel;
static float store_product_slide;
static uint64_t store_product_at;
static const char *store_game_labels[]={"New","Pre-Orders","Popular","Deals","Genres","Catalog"};
static uint64_t store_entered,store_transition;
/* Store-only motion state. Logical navigation never depends on frame rate.
 * Values are sampled once per rendered frame; reversals start at the
 * interpolated position instead of jumping to an endpoint. */
typedef struct {float from,to;uint64_t at;} StoreMotion;
static StoreMotion store_rail_motion,store_scroll_motion;
static int store_anim_view=-1,store_anim_filter=-1,store_anim_spot=-1,store_anim_shelf=-1;
static uint64_t store_anim_at;
static float store_draw_rail=1.f,store_draw_row=0.f,store_draw_fade=1.f;
static float store_motion_value(const StoreMotion *m,uint64_t now,float duration){
    float t=(float)(now-m->at)/(duration*1000000.f);
    return m->from+(m->to-m->from)*smooth01(fminf(1.f,fmaxf(0.f,t)));
}
static void store_motion_set(StoreMotion *m,float target,uint64_t now,float duration,int snap){
    if(snap){m->from=m->to=target;m->at=now;return;}
    if(m->to==target)return;
    m->from=store_motion_value(m,now,duration);m->to=target;m->at=now;
}
static int store_has_rail(void){return store_view==SV_BROWSE&&store_focus!=1&&store_focus!=4&&store_focus!=5;}
static void store_anim_reset(void){
    store_anim_view=store_anim_filter=store_anim_spot=store_anim_shelf=-1;
    store_anim_at=0;
    store_draw_rail=1.f;store_draw_row=0.f;store_draw_fade=1.f;
    store_rail_motion=(StoreMotion){1.f,1.f,0};
    store_scroll_motion=(StoreMotion){0.f,0.f,0};
}
static void store_anim_update(void){
    uint64_t now=ticks();
    int spot=store_view==SV_BROWSE&&store_filter==ST_GAMES&&(store_focus==1||store_focus==4||store_focus==5);
    int shelf=store_view==SV_BROWSE?(store_filter==ST_FEATURED?system_pos:system_pos/(spot?6:5)):0;
    int first=store_anim_view<0;
    int page=first||store_anim_view!=store_view;
    int content=page||store_anim_filter!=store_filter||store_anim_spot!=spot||store_anim_shelf!=shelf;
    if(content){store_anim_at=now;store_anim_view=store_view;store_anim_filter=store_filter;store_anim_spot=spot;store_anim_shelf=shelf;}
    store_motion_set(&store_rail_motion,store_has_rail()?1.f:0.f,now,.32f,page);
    store_motion_set(&store_scroll_motion,store_gridtop/3.f,now,.24f,page||store_view!=SV_CATALOG);
    store_draw_rail=store_motion_value(&store_rail_motion,now,.32f);
    store_draw_row=store_motion_value(&store_scroll_motion,now,.24f);
    store_draw_fade=smooth01(fminf(1.f,(now-store_anim_at)/260000.f));
}
static int store_anim_touch_busy(void){
    return store_draw_fade<.98f||fabsf(store_draw_rail-store_rail_motion.to)>.01f||fabsf(store_draw_row-store_scroll_motion.to)>.01f;
}
/* Optional private reference assets, generated from the reviewed HTML.
 * Never use the recorded products, account, prices or covers at runtime. */
static vita2d_texture *store_blue_tex,*store_hot_tex,*store_rail_tex,*store_icons_tex;
static int store_skin_loaded;
enum {SK_LOGO,SK_SEARCH,SK_CART,SK_X,SK_O,SK_TRI,SK_OPT};
static const int store_skin_rect[][4]={{0,0,17,23},{20,0,18,19},{40,0,19,19},{62,0,18,18},{82,0,18,18},{102,0,19,18},{124,0,38,15}};
static void store_skin_load(void){
    if(store_skin_loaded)return;store_skin_loaded=1;
    store_blue_tex=vita2d_load_PNG_file("app0:/ui/store/blue.png");
    store_hot_tex=vita2d_load_PNG_file("app0:/ui/store/hot.png");
    store_rail_tex=vita2d_load_PNG_file("app0:/ui/store/rail.png");
    store_icons_tex=vita2d_load_PNG_file("app0:/ui/store/icons.png");
    vita2d_texture *ts[]={store_blue_tex,store_hot_tex,store_rail_tex,store_icons_tex};
    for(int i=0;i<4;i++)if(ts[i])vita2d_texture_set_filters(ts[i],SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    log_event("store reference skin loaded blue=%d hot=%d rail=%d icons=%d",!!store_blue_tex,!!store_hot_tex,!!store_rail_tex,!!store_icons_tex);
}
static void store_skin_free(void){
    if(store_blue_tex)vita2d_free_texture(store_blue_tex);if(store_hot_tex)vita2d_free_texture(store_hot_tex);
    if(store_rail_tex)vita2d_free_texture(store_rail_tex);if(store_icons_tex)vita2d_free_texture(store_icons_tex);
    store_blue_tex=store_hot_tex=store_rail_tex=store_icons_tex=NULL;store_skin_loaded=0;
}
static int store_skin_icon(int id,float x,float y,float w,float h){
    if(!store_icons_tex)return 0;const int *p=store_skin_rect[id];
    vita2d_draw_texture_tint_part_scale(store_icons_tex,x,y+ui_y,p[0],p[1],p[2],p[3],w/p[2],h/p[3],opacity(0xffffffffu));return 1;
}
static void store_hint(int id,int fallback,float x,float y,float w,float h){
    if(!store_skin_icon(id,x,y,w,h))ref_button(fallback,x,y,w,h);
}
/* Reference is 1920x1080. All layout coordinates use the 960x540
 * half-size canvas; center that canvas in the Vita's 960x544 display.
 * Font scale is derived from the measured advance of the reference labels,
 * not the launcher PGF scale (which differs between firmwares). */
#define STORE_VIEW_H 540
#define STORE_TOP_PAD 2
#define STORE_RAIL_W 225
#define STORE_FOOT_Y 473
#define STORE_MOSAIC_X 270
#define STORE_MOSAIC_Y 122
static float store_font(const char *sample,float pixels){
    float w=vita2d_pgf_text_width(font,1.f,sample);
    return w>0?pixels/w:1.f;
}
static void store_label(float x,float y,const char *s,const char *sample,float pixels,float maxw,unsigned c){
    float sc=store_font(sample,pixels);
    float w=vita2d_pgf_text_width(font,sc,tr(s));
    if(w>maxw&&maxw>0)sc*=maxw/w;
    text(x,y,sc,c,s);
}
static void store_center(float x,float y,const char *s,const char *sample,float pixels,float maxw,unsigned c){
    float sc=store_font(sample,pixels),w=vita2d_pgf_text_width(font,sc,tr(s));
    if(w>maxw&&maxw>0){sc*=maxw/w;w=maxw;}
    text(x-w*.5f,y,sc,c,s);
}
static float store_age(void){return (ticks()-store_entered)/1000000.f;}
/* Restore original Store entry timing (pre-catalog VitaOrbis). */
#define STORE_LOAD_SECONDS 5.8f
#define STORE_HEADER_SECONDS 3.7f
#define STORE_ENTRY_FADE_SECONDS .28f
static int store_loading(void){return store_age()<STORE_LOAD_SECONDS;}
static int store_clamp(int x,int hi){return x<0?0:x>hi?(hi<0?0:hi):x;}
static int store_catalog_kind(int k){return k==ST_APPS?APPLICATIONS:GAMES;}
/* Keep the global classification unchanged. If no commercial games are
 * installed, show the local non-system library rather than a blank shop. */
static int store_candidate(int j,int fallback){
    const App *a=sr_app(j);
    if(store_filter==ST_APPS)return a->kind==APPLICATIONS||a->kind==HOMEBREW;
    if(!strcmp(a->id,"ORBS00001")||!strncmp(a->id,"NPXS",4))return 0;
    if(store_filter==ST_GAMES)return a->kind==GAMES||(fallback&&a->kind==HOMEBREW);
    return a->kind==GAMES||a->kind==HOMEBREW||(fallback&&a->kind==APPLICATIONS);
}
static float store_rail_y(int j){
    return (store_filter==ST_FEATURED?146.f:111.f)+(j-store_top)*35.f+
        ((store_top<9&&j>=9)?35.f:0.f);
}
static int store_supported(int k){return k==ST_FEATURED||k==ST_HOT||k==ST_TRENDING||k==ST_POPULAR||k==ST_PERSONAL||k==ST_GAMES||k==ST_APPS;}
static int store_has(int ix){for(int j=0;j<store_cart_count;j++)if(store_cart[j]==ix)return 1;return 0;}
static void store_change(int v){store_view=v;store_transition=ticks();store_popup=0;}
static int store_cmp_remote(const void *aa,const void *bb){int a=*(const int*)aa,b=*(const int*)bb;const App *x=sr_app(a),*y=sr_app(b);if(store_sort==2&&x->recent!=y->recent)return x->recent>y->recent?-1:1;int cmp=name_order(x,y);return store_sort==1?-cmp:cmp;}
static void store_rebuild(void){
    store_count=0;system_pos=store_gridtop=0;
    if(store_filter<store_top)store_top=store_filter;
    while(store_top<store_filter&&store_rail_y(store_filter)+35>STORE_FOOT_Y)store_top++;
    if(store_filter<9)store_top=0;
    if(!store_supported(store_filter)&&store_view!=SV_SEARCH)return;
    int games=0,homebrew=0,apps_n=0;
    for(int j=0;j<count;j++){if(apps[j].kind==GAMES)games++;else if(apps[j].kind==HOMEBREW)homebrew++;else if(apps[j].kind==APPLICATIONS)apps_n++;}
    int fallback=games==0;
    for(int idx=0;idx<count+(sr_catalog_ready?sr_count:0)&&store_count<MAX_APPS+SR_MAX;idx++){
        int j=idx<count?idx:SR_BASE+idx-count;
        if(!sr_remote(j)&&sr_catalog_ready&&apps[j].homebrew){int dup=0;for(int k=0;k<sr_count;k++)if(!strcmp(apps[j].id,sr_entries[k].app.id)){dup=1;break;}if(dup)continue;}
        if(store_view==SV_SEARCH){
            if(!store_query_len)continue;
            int match=0;for(const char *p=sr_app(j)->name;*p;p++)if(!strncasecmp(p,store_query,store_query_len)){match=1;break;}if(!match)continue;
        }else if(!store_candidate(j,fallback))continue;
        store_items[store_count++]=j;
    }
    qsort(store_items,store_count,sizeof store_items[0],store_cmp_remote);
    log_event("store rebuild filter=%d view=%d installed=%d games=%d homebrew=%d apps=%d results=%d fallback=%d",store_filter,store_view,count,games,homebrew,apps_n,store_count,fallback);
}
static void store_reset(void){
    store_skin_load();store_filter=store_focus=store_top=store_sort=store_game_sub=0;store_detail=-1;store_cart_count=store_cart_pos=0;store_query_len=store_search_col=store_letter=0;store_query[0]=0;
    if(!sr_catalog_ready&&!sr_busy()&&sr_thread<0)sr_start(-1);
    store_anim_reset();store_entered=ticks();store_change(SV_BROWSE);store_rebuild();log_event("store enter local_count=%d",store_count);
}
static void store_art_wanted(unsigned char *keep,int *queue,int *n,int *wanted){
    int first=store_view==SV_CATALOG?store_gridtop:store_view==SV_BROWSE?(system_pos/(store_filter==ST_GAMES?6:5))*(store_filter==ST_GAMES?6:5):0;
    if(store_view==SV_BROWSE&&store_filter==ST_FEATURED&&store_count){int a=store_items[store_clamp(system_pos,store_count-1)];if(a>=0&&a<count){keep[a]=1;queue[(*n)++]=a;*wanted=a;}}
    if(store_view==SV_PRODUCT&&store_detail>=0&&store_detail<count){int a=store_detail;keep[a]=1;queue[(*n)++]=a;*wanted=a;}
    if(store_view==SV_CART){for(int j=store_cart_pos>4?store_cart_pos-4:0;j<store_cart_count&&*n<8;j++){int a=store_cart[j];if(a>=0&&a<count&&!keep[a]){keep[a]=1;queue[(*n)++]=a;}}return;}
    if(store_view==SV_BROWSE||store_view==SV_CATALOG||store_view==SV_PRODUCT){
        for(int j=first;j<store_count&&j<first+12&&*n<24;j++){int a=store_items[j];if(a>=0&&a<count&&!keep[a]){keep[a]=1;queue[(*n)++]=a;}}
    }
}
/* Reference coordinates are mapped to the 960x544 framebuffer. */
static void store_footer(int back_only){
    box(0,STORE_FOOT_Y,960,67,C(0,0,7,245));box(0,STORE_FOOT_Y,960,1,C(130,140,162,90));
    if(back_only){store_hint(SK_O,RB_CIRCLE,55,477,18,18);text(76,492,.72f,LIGHT,"Back");return;}
    store_hint(SK_X,RB_CROSS,55,478,16,16);store_label(74,492,"Enter","Enter",35,55,LIGHT);
    store_hint(SK_O,RB_CIRCLE,132,478,16,16);store_label(151,492,"Back","Back",30,48,LIGHT);
    if(store_view!=SV_CART){store_hint(SK_TRI,RB_TRIANGLE,205,478,16,16);store_label(225,492,"Menu","Menu",39,55,LIGHT);}
    float ox=285;
    if(store_view==SV_CATALOG){text(285,492,.68f,LIGHT,"L2 Filter");text(371,492,.68f,LIGHT,"R2 Sort");ox=450;}
    if(store_view!=SV_CART){ref_button(RB_START,ox,480,36,13);centered(ox+18,490,.46f,WHITE,"START");store_label(ox+39,492,"Health / Privacy / Terms","Health / Privacy / Terms",164,690-ox-39,LIGHT);}
    if(profile==1&&avatar_tex)fit_art(avatar_tex,710,476,24,24,1);else glyph(I_USER,710,476,24,LIGHT);
    const char *name=profile==2?"Guest":profile==0?"New User":player_name;
    store_label(739,492,name,"Enter",35,185,LIGHT);
}
static vita2d_texture *store_icon(int a){
    int local=sr_local(a);vita2d_texture *im=local>=0&&local<count?icon_for(local):NULL;
    return im?im:sa_get(a);
}
static void store_art(int a,float x,float y,float w,float h){
    box(x,y,w,h,C(4,25,76,255));if(!sr_valid(a))return;
    vita2d_texture *im=store_icon(a);if(im)fit_art(im,x,y,w,h,1);else{glyph(I_GAME,x+w*.5f-12,y+h*.5f-20,24,LIGHT);ui_fit_text(x+6,y+h-8,.64f,w-12,WHITE,sr_app(a)->name);}
}
static void store_card(int a,float x,float y,float w,float h,int focus,int wide){
    if(!sr_valid(a))return;
    box(x,y,w,h,focus?C(32,65,119,255):C(2,20,62,230));
    if(wide){float side=h-6;store_art(a,x+3,y+3,side,side);
        float tx=x+side+12;store_label(tx,y+22,sr_app(a)->name,"Featured",65,w-side-18,LIGHT);
        text(tx,y+h-43,.65f,LIGHT,sr_app(a)->kind==GAMES?"Full Game":"App");
        text(tx,y+h-27,.59f,LIGHT,"PS Vita");text(tx,y+h-9,.65f,WHITE,sr_installed(a)?"Installed":"Download");
    }else{store_art(a,x,y,w,h);if(focus){box(x,y+h-24,w,24,C(0,0,12,190));ui_fit_text(x+6,y+h-7,.68f,w-12,WHITE,sr_app(a)->name);}}
    if(focus)outline(x,y,w,h);
}
/* No scrollbar in the reference; separator follows the VUDU group. */
static void store_rail(void){
    float x=-STORE_RAIL_W*(1.f-store_draw_rail);
    if(store_draw_rail<=.001f)return;
    if(store_filter==ST_FEATURED)box(x,0,225,544,C(0,0,0,225));
    else if(store_rail_tex)fit_art(store_rail_tex,x,0,225,544,1);
    else {gradient(x,0,225,120,C(2,23,65,255),C(4,49,130,255));gradient(x,120,225,424,C(3,19,53,255),C(1,10,39,255));}
    for(int j=store_top;j<STORE_TABS;j++){
        float y=store_rail_y(j);if(y>=473)break;
        if(j==9&&store_top<9)box(x+49,y-17,156,1,C(176,190,220,100));
        int f=j==store_filter;
        if(f){gradient(x,y,225,34,C(170,182,201,255),C(149,160,180,255));box(x,y,225,1,WHITE);box(x,y+32,225,2,C(210,223,240,230));box(x+223,y,2,34,C(230,240,255,220));}
        store_label(x+49,y+22,store_tabs[j],"Featured",65,166,f?C(10,21,36,255):C(228,233,242,255));
    }
}
/* 01:01: x=270,585,720; y=123,258. Next shelf starts at x=900. */
static const float store_mx[]={0,315,450,315,450};
static const float store_my[]={STORE_MOSAIC_Y,STORE_MOSAIC_Y,STORE_MOSAIC_Y,257,257};
static const float store_mw[]={305,125,125,125,125};
static const float store_mh[]={305,125,125,125,125};
static void store_featured(void){
    int a=store_count?store_items[store_clamp(system_pos,store_count-1)]:-1;
    if(!sr_valid(a)){centered(590,260,.92f,LIGHT,"No matching titles.");return;}
    int local_bg=sr_local(a);int slot=local_bg>=0&&local_bg<count?bg_find(local_bg):-1;float x=216.f*store_draw_rail;
    if(slot>=0&&backgrounds[slot].tex)fit_art(backgrounds[slot].tex,x,0,960-x,STORE_FOOT_Y,1);
    else {vita2d_texture *im=store_icon(a);/* Do not blow up a 128px icon to a 744px banner. */if(im)fit_art(im,x+35,65,400,350,0);else store_art(a,x+35,65,350,350);}
    gradient(x,270,960-x,203,C(0,0,0,0),C(0,0,0,224));
    store_label(x+35,440,sr_app(a)->name,"What’s Hot",118,960-x-70,WHITE);
    if(store_focus==1)outline(x+25,76,410,391);
}

/* 03:20 Games Spotlight, with the original six-item left submenu. */
static const float store_gx[]={210,705,705,210,345,480};
static const float store_gy[]={68,68,203,338,338,338};
static const float store_gw[]={485,125,125,125,125,350};
static const float store_gh[]={260,125,125,125,125,125};
static int store_game_spotlight(void){return store_filter==ST_GAMES&&(store_focus==1||store_focus==4||store_focus==5);}
static void store_games_draw(void){
    store_label(98,150,"Games","Games",76,105,LIGHT);store_label(734,46,"Games Spotlight","Games Spotlight",139,180,LIGHT);
    for(int j=0;j<6;j++){float y=202+j*45;box(74,y,126,36,C(27,75,147,210));store_label(83,y+24,store_game_labels[j],"Featured",65,99,LIGHT);text(185,y+24,.75f,LIGHT,">");if(store_focus==5&&store_game_sub==j)outline(74,y,126,36);}
    int first=(system_pos/6)*6;
    for(int j=0;j<6&&first+j<store_count;j++)store_card(store_items[first+j],store_gx[j],store_gy[j],store_gw[j],store_gh[j],store_focus==1&&system_pos==first+j,0);
    text(900,91,.82f,LIGHT,"Quick Links");
    if(!store_count)centered(530,245,.9f,LIGHT,"No matching titles.");
}
static void store_mosaic(void){
    if(store_game_spotlight()){store_games_draw();return;}
    if(store_filter==ST_FEATURED){store_featured();return;}
    if(!store_supported(store_filter)){if(store_filter==ST_REDEEM){ui_fit_text(290,245,.90f,650,WHITE,"Redeem PlayStation Network Cards and Voucher Codes");}else if(store_filter==ST_PAYMENT){text(320,245,.92f,WHITE,"Add or edit payment methods.");}return;}
    int first=(system_pos/5)*5;float x=38.f+(STORE_MOSAIC_X-38.f)*store_draw_rail;
    store_label(x+12,98,store_tabs[store_filter],"What’s Hot",118,610,C(218,231,250,255));
    if(!store_count){centered(610,245,.9f,LIGHT,"No matching titles.");return;}
    for(int j=0;j<5&&first+j<store_count;j++)store_card(store_items[first+j],x+store_mx[j],store_my[j],store_mw[j],store_mh[j],store_focus==1&&system_pos==first+j,0);
    float next=x+630;
    if(first+5<store_count){
        store_label(next+10,96,"New Games","New Games",91,150,LIGHT);
        for(int j=0;j<2&&first+5+j<store_count;j++)store_card(store_items[first+5+j],next,122+j*180,160,170,store_focus==4&&j==0,0);
    }else if(store_focus==1||store_focus==4){box(next,123,125,125,C(30,75,155,200));centered(next+62,177,2.0f,WHITE,">");centered(next+62,212,.84f,WHITE,"More");if(store_focus==4)outline(next,123,125,125);}
}
/* Catalog grid: 01:40 and 03:40, two visible rows, original filter strip. */
static void store_grid(void){
    const char *heading=store_filter==ST_GAMES?(store_game_sub==2?"Top Games":store_game_sub==5?"Catalog":"New Games"):store_filter==ST_APPS?"Popular Apps":store_filter==ST_POPULAR?"Top Games":store_tabs[store_filter];
    store_label(87,115,"PS Vita","PS Vita",84,110,LIGHT);store_label(89,167,heading,"Top Games",183,510,C(218,231,250,255));
    if(store_count){int a=store_items[0];vita2d_texture *im=store_icon(a);box(625,60,260,126,C(4,25,76,255));if(im)fit_art(im,625,60,260,126,1);}
    box(0,206,960,36,C(1,15,56,230));box(0,206,960,1,C(160,195,255,65));box(0,241,960,1,C(160,195,255,65));
    store_label(99,229,"Add Filter","Add Filter",72,115,LIGHT);store_label(793,229,"Sort","Sort",30,70,LIGHT);
    if(store_focus==2)outline(87,206,141,36);if(store_focus==3)outline(782,206,100,36);
    vita2d_set_clip_rectangle(0,242+STORE_TOP_PAD,960,STORE_FOOT_Y+STORE_TOP_PAD);vita2d_enable_clipping();
    int row=(int)floorf(store_draw_row);
    int start=row*3,end=(row+3)*3;
    for(int j=start;j<store_count&&j<end;j++){
        float y=258.f+(j/3-store_draw_row)*146.f;
        if(y+125.f<=242.f||y>=STORE_FOOT_Y)continue;
        store_card(store_items[j],86+(j%3)*270,y,259,125,store_focus==1&&j==system_pos,1);
    }
    vita2d_set_clip_rectangle(0,STORE_TOP_PAD,960,STORE_TOP_PAD+STORE_VIEW_H);vita2d_enable_clipping();
    if(store_popup){float x=store_popup==1?87:665;box(x,242,222,store_popup==1?73:109,C(4,22,64,255));const char *opts[]={"Name: A-Z","Name: Z-A","Recently Used"};for(int j=0;j<(store_popup==1?2:3);j++){const char *label=store_popup==1?(j==0?"All":"Installed"):opts[j];if(j==store_popup_pos)box(x,242+j*36,222,35,C(130,160,210,255));text(x+12,265+j*36,.8f,WHITE,label);}}
}
/* 09:36-09:49: black title reveal, hero fade, slim white download
 * rectangle, metadata line, fixed bottom details/required-space strip.
 * The reference never actually downloads; phase labels use real job state. */
#define SP_X 70.f
#define SP_Y 390.f
#define SP_W 112.f
#define SP_H 36.f
static float store_product_age(void){return (ticks()-store_product_at)/1000000.f;}
static void store_product_wrap(float x,float y,float w,const char *p,int maxlines){
    for(int row=0;*p&&row<maxlines;row++){
        char line[256];size_t n=strlen(p);if(n>=sizeof line)n=sizeof line-1;
        while(n&&((unsigned char)p[n]&0xc0)==0x80)n--;
        memcpy(line,p,n);line[n]=0;
        while(n&&vita2d_pgf_text_width(font,.77f,line)>w){do{n--;}while(n&&((unsigned char)line[n]&0xc0)==0x80);line[n]=0;}
        if(!n)break;
        if(p[n]&&p[n]!=' '){size_t cut=n;while(cut&&line[cut-1]!=' ')cut--;if(cut){n=cut;line[n]=0;}}
        text(x,y+row*gfx_size(22),.77f,WHITE,line);p+=n;while(*p==' ')p++;
    }
}
static void store_product(void){
    if(!sr_valid(store_detail))return;int a=store_detail;
    float age=store_product_age(),alpha=ui_alpha,sy=ui_y;
    ui_alpha=1.f;box(0,0,960,540,C(0,0,0,255));
    float hero=smooth01((age-.25f)/.58f);
    int local=sr_local(a),slot=local>=0&&local<count?bg_find(local):-1;
    vita2d_texture *im=store_icon(a);
    ui_alpha=hero;
    if(slot>=0&&backgrounds[slot].tex)fit_art(backgrounds[slot].tex,0,0,960,540,1);
    else{gradient(0,0,960,540,C(11,37,84,255),C(2,7,18,255));if(im)fit_art(im,330,35,300,290,0);}
    gradient(0,235,960,305,C(0,0,0,0),C(0,0,0,248));
    ui_alpha=smooth01((age-.05f)/.35f);
    float target=store_product_panel?1.f:0.f;store_product_slide+=(target-store_product_slide)*(1-expf(-14.f*dt));
    if(fabsf(target-store_product_slide)<.002f)store_product_slide=target;
    float offset=540*store_product_slide;ui_y=sy-offset;
    ui_fit_text(70,342,1.23f,820,WHITE,sr_app(a)->name);
    ui_alpha=smooth01((age-.42f)/.42f);
    StoreRemote *r=sr_remote(a)?&sr_entries[a-SR_BASE]:NULL;
    char line[192];if(r)snprintf(line,sizeof line,"PS Vita  |  %s  |  %s",r->author,r->version);else snprintf(line,sizeof line,"PS Vita  |  %s",sr_app(a)->id);
    ui_fit_text(70,365,.65f,820,LIGHT,line);
    ui_alpha=smooth01((age-.85f)/.24f);
    float bw=gfx_size(SP_W),bh=gfx_size(SP_H);
    int phase=r&&sr_job==a-SR_BASE?atomic_load(&sr_state):SR_IDLE;
    const char *label=sr_installed(a)?"Installed":phase==SR_DOWN?"Downloading":phase==SR_VERIFY?"Verifying":phase==SR_EXTRACT?"Extracting":phase==SR_PROMOTE?"Installing":phase==SR_FAIL?"Retry":r?"Download":"Installed";
    box(SP_X,SP_Y,bw,bh,C(55,58,64,160));outline(SP_X,SP_Y,bw,bh);centered(SP_X+bw/2,SP_Y+bh*.69f,ui_fit_scale(label,.73f,bw-8),WHITE,label);
    if(phase==SR_DOWN&&r){float f=fminf(1.f,atomic_load(&sr_bytes)/(float)r->size);box(70,435,220,4,C(90,90,90,180));box(70,435,220*f,4,WHITE);snprintf(line,sizeof line,"%.1f / %.1f MB (%d%%)",atomic_load(&sr_bytes)/1048576.f,r->size/1048576.f,(int)(f*100));ui_fit_text(310,440,.68f,530,LIGHT,line);}
    else if(phase==SR_FAIL){snprintf(line,sizeof line,"Error 0x%08X",(unsigned)atomic_load(&sr_rc));text(310,420,.68f,LIGHT,line);}
    else if(r&&r->req[0])ui_fit_text(310,420,.70f,560,LIGHT,r->req);
    box(70,454,820,1,C(180,190,210,100));
    text(70,482,.67f,LIGHT,r?"Homebrew":"PS Vita");ui_fit_text(70,502,.60f,240,LIGHT,sr_app(a)->id);
    centered(480,487,.78f,WHITE,"Details");ref_button(RB_DOWN,473,494,14,16);
    if(r){glyph(I_APP,854,464,22,LIGHT);snprintf(line,sizeof line,"%.1f MB",r->size/1048576.f);ui_fit_text(770,506,.65f,120,LIGHT,line);}
    /* Second panel slides in from below, leaving the same hero artwork in place. */
    ui_y=sy+540-offset;
    if(store_product_slide>.001f){
        ui_alpha=1.f;box(0,0,960,540,C(0,0,0,178));
        if(im)fit_art(im,70,20,50,50,0);
        ui_fit_text(132,43,.87f,750,WHITE,sr_app(a)->name);
        if(r)ui_fit_text(132,62,.62f,750,LIGHT,r->version);
        centered(480,101,.78f,WHITE,"Details");
        box(70,122,610,330,C(20,20,25,165));outline(70,122,610,330);
        text(86,151,.73f,LIGHT,r?"Homebrew":"PS Vita");
        if(r){ui_fit_text(86,179,.74f,575,WHITE,r->author);store_product_wrap(86,213,575,r->desc[0]?r->desc:sr_app(a)->name,6);if(r->req[0])store_product_wrap(86,377,575,r->req,3);snprintf(line,sizeof line,"%.1f MB",r->size/1048576.f);text(710,151,.71f,LIGHT,line);}
        else ui_fit_text(86,213,.77f,575,WHITE,sr_app(a)->id);
        box(70,470,820,1,C(180,190,210,100));centered(480,499,.76f,WHITE,"Back");ref_button(RB_CIRCLE,445,508,16,16);
    }
    ui_y=sy;ui_alpha=alpha;
}
static const char store_letters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static void store_search_draw(void){
    box(0,0,370,476,C(1,18,65,120));
    text(236,232,1.3f,LIGHT,store_query);
    for(int j=-3;j<=4;j++){int v=store_letter+j;if(v<0||v>35)continue;char c[2]={store_letters[v],0};float y=234+j*45;if(j==0&&store_search_col==0)box(310,y-29,42,42,C(188,206,234,255));centered(331,y,1.2f,j==0&&store_search_col==0?C(10,18,42,255):LIGHT,c);}
    if(!store_query_len){text(405,235,.95f,WHITE,"Please select a character.");return;}
    int top=system_pos>8?system_pos-8:0;
    for(int j=top;j<store_count&&j<top+10;j++){float y=105+(j-top)*33;if(store_search_col&&j==system_pos)box(409,y,530,32,C(165,188,226,255));ui_fit_text(425,y+22,.82f,505,store_search_col&&j==system_pos?C(8,18,45,255):WHITE,sr_app(store_items[j])->name);}
}
static void store_cart_draw(void){
    store_label(53,58,"Cart","Cart",54,140,LIGHT);box(0,68,960,1,C(150,190,240,65));
    store_label(609,112,"Subtotal","Subtotal",93,150,LIGHT);store_label(814,112,"$0.00","$0.00",66,85,LIGHT);box(609,121,270,1,LIGHT);
    text(609,143,.74f,LIGHT,"Current Wallet");text(851,143,.74f,LIGHT,"—");
    box(609,152,270,35,C(2,20,62,160));centered(744,175,.72f,C(120,139,175,130),"Enter Discount Code");
    if(!store_cart_count)store_center(312,238,"Your cart is currently empty.","Your cart is currently empty.",310,500,WHITE);
    else {int first=store_cart_pos>=5?store_cart_pos-4:0;if(store_cart_pos==store_cart_count&&first>0)first--;for(int j=first;j<store_cart_count&&j<first+5;j++)store_card(store_cart[j],72,90+(j-first)*73,490,67,j==store_cart_pos,1);}
    box(608,420,273,38,C(45,91,171,255));if(store_cart_pos==store_cart_count||!store_cart_count)outline(608,420,273,38);store_center(744,445,"Continue Shopping","Continue Shopping",134,245,WHITE);
}
static void store_open_product(int a,int parent){if(!sr_valid(a))return;store_detail=a;store_parent=parent;store_product_panel=0;store_product_slide=0;store_product_at=ticks();store_change(SV_PRODUCT);log_event("store product id=%s parent=%d",sr_app(a)->id,parent);}
static void store_open_cart(void){store_cart_parent=store_view;store_cart_pos=store_cart_count;store_change(SV_CART);}
static void store_open_search(void){store_query_len=store_search_col=store_letter=0;store_query[0]=0;store_change(SV_SEARCH);store_rebuild();}
static void store_activate_rail(void){
    if(store_filter==ST_LIBRARY){move_zone(LIBRARY);return;}
    if(store_filter==ST_REDEEM){store_change(SV_REDEEM);return;}
    if(store_filter==ST_PAYMENT){store_change(SV_PAYMENT);return;}
    if(store_filter==ST_GAMES){store_focus=5;return;}
    if(store_supported(store_filter)&&store_count){store_focus=1;return;}
    ref_unavailable();
}
static void store_input(unsigned p){
    if(sr_busy()&&(p&SCE_CTRL_CIRCLE)){if(atomic_load(&sr_state)<SR_PROMOTE)atomic_store(&sr_cancel,1);return;}
    if(p&SCE_CTRL_CIRCLE){
        if(store_popup){store_popup=0;return;}
        if(store_view==SV_PRODUCT){if(store_product_panel){store_product_panel=0;return;}store_change(store_parent);return;}
        if(store_view==SV_CART){store_change(store_cart_parent);return;}
        if(store_view==SV_SEARCH||store_view==SV_REDEEM||store_view==SV_PAYMENT){store_change(SV_BROWSE);store_focus=0;store_rebuild();return;}
        if(store_view==SV_CATALOG&&store_filter==ST_GAMES){store_change(SV_BROWSE);store_focus=5;return;}
        if(store_view==SV_CATALOG||store_focus==1||store_focus==4||store_focus==5){store_change(SV_BROWSE);store_focus=0;return;}
        move_zone(HOME);return;
    }
    if(store_loading())return;
    if(p&SCE_CTRL_START){ref_unavailable();return;}
    if((p&SCE_CTRL_TRIANGLE)&&(store_view==SV_BROWSE||store_view==SV_CATALOG)){store_change(SV_BROWSE);store_focus=0;return;}
    if(store_view==SV_BROWSE&&store_game_spotlight()){
        if(store_focus==5){
            if(p&SCE_CTRL_UP)store_game_sub=store_clamp(store_game_sub-1,5);
            if(p&SCE_CTRL_DOWN)store_game_sub=store_clamp(store_game_sub+1,5);
            if(p&SCE_CTRL_LEFT)store_focus=0;
            if((p&SCE_CTRL_RIGHT)&&store_count){store_focus=1;return;}
            if(p&SCE_CTRL_CROSS){if(store_game_sub==0||store_game_sub==2||store_game_sub==5){store_focus=1;store_change(SV_CATALOG);system_pos=store_gridtop=0;}else ref_unavailable();}return;
        }
        int k=system_pos%6,first=system_pos-k;
        const int left[]={-1,0,0,-1,3,4},right[]={1,-1,-1,4,5,-1},up[]={0,1,1,0,0,2},down[]={3,2,5,3,4,5};
        int v=k;
        if(p&SCE_CTRL_LEFT){if(left[k]<0){store_focus=5;return;}v=left[k];}
        if(p&SCE_CTRL_RIGHT){if(right[k]<0){if(first+6<store_count){system_pos=first+6;return;}}else v=right[k];}
        if(p&SCE_CTRL_UP)v=up[k];if(p&SCE_CTRL_DOWN)v=down[k];
        if(first+v<store_count)system_pos=first+v;
        if((p&SCE_CTRL_CROSS)&&store_count)store_open_product(store_items[system_pos],SV_BROWSE);
        return;
    }
    if(store_view==SV_PRODUCT){if(p&SCE_CTRL_DOWN){store_product_panel=1;return;}if(p&SCE_CTRL_UP){store_product_panel=0;return;}if(store_product_panel||store_product_age()<1.08f)return;if(sr_remote(store_detail)){if((p&SCE_CTRL_CROSS)&&!sr_busy()&&sr_thread<0){if(sr_installed(store_detail)){snprintf(status,sizeof status,"Already installed; update disabled in first test");return;}sr_start(store_detail-SR_BASE);}return;}if(p&SCE_CTRL_CROSS){if(store_parent==SV_CART){store_change(SV_CART);return;}if(!store_has(store_detail)&&store_cart_count<MAX_APPS)store_cart[store_cart_count++]=store_detail;store_cart_parent=store_parent;store_cart_pos=store_cart_count;store_change(SV_CART);log_event("store cart count=%d",store_cart_count);}return;}
    if(store_view==SV_CART){if(p&SCE_CTRL_UP)store_cart_pos=store_clamp(store_cart_pos-1,store_cart_count);if(p&SCE_CTRL_DOWN)store_cart_pos=store_clamp(store_cart_pos+1,store_cart_count);if(p&SCE_CTRL_CROSS){if(store_cart_pos>=store_cart_count)store_change(store_cart_parent);else store_open_product(store_cart[store_cart_pos],SV_CART);}return;}
    if(store_view==SV_REDEEM||store_view==SV_PAYMENT){if(p&SCE_CTRL_CROSS)ref_unavailable();return;}
    if(store_view==SV_SEARCH){
        if(!store_search_col){if(p&SCE_CTRL_UP)store_letter=store_clamp(store_letter-1,35);if(p&SCE_CTRL_DOWN)store_letter=store_clamp(store_letter+1,35);
            if((p&SCE_CTRL_LEFT)&&store_query_len){store_query[--store_query_len]=0;store_rebuild();}
            if((p&SCE_CTRL_CROSS)&&store_query_len<30){store_query[store_query_len++]=store_letters[store_letter];store_query[store_query_len]=0;store_rebuild();}
            if((p&SCE_CTRL_RIGHT)&&store_count)store_search_col=1;
        }else{if(p&SCE_CTRL_LEFT)store_search_col=0;if(p&SCE_CTRL_UP)system_pos=store_clamp(system_pos-1,store_count-1);if(p&SCE_CTRL_DOWN)system_pos=store_clamp(system_pos+1,store_count-1);if((p&SCE_CTRL_CROSS)&&store_count){if(!egg_try(2,0))store_open_product(store_items[system_pos],SV_SEARCH);}}
        return;
    }
    if(store_view==SV_CATALOG){
        if(p&SCE_CTRL_LTRIGGER){store_focus=2;store_popup=1;store_popup_pos=0;return;}if(p&SCE_CTRL_RTRIGGER){store_focus=3;store_popup=2;store_popup_pos=store_sort;return;}
        if(store_popup){if(p&SCE_CTRL_UP)store_popup_pos=store_clamp(store_popup_pos-1,store_popup==1?1:2);if(p&SCE_CTRL_DOWN)store_popup_pos=store_clamp(store_popup_pos+1,store_popup==1?1:2);if(p&SCE_CTRL_CROSS){if(store_popup==2){store_sort=store_popup_pos;store_rebuild();}store_popup=0;store_focus=1;}return;}
        if(store_focus>=2){if(p&SCE_CTRL_LEFT)store_focus=2;if(p&SCE_CTRL_RIGHT)store_focus=3;if(p&SCE_CTRL_DOWN)store_focus=1;if(p&SCE_CTRL_CROSS){store_popup=store_focus==2?1:2;store_popup_pos=0;}return;}
        if(p&SCE_CTRL_LEFT)system_pos=store_clamp(system_pos-1,store_count-1);if(p&SCE_CTRL_RIGHT)system_pos=store_clamp(system_pos+1,store_count-1);
        if(p&SCE_CTRL_UP){if(system_pos<3){store_focus=2;return;}system_pos-=3;}if(p&SCE_CTRL_DOWN)system_pos=store_clamp(system_pos+3,store_count-1);
        if(system_pos<store_gridtop)store_gridtop=(system_pos/3)*3;if(system_pos>=store_gridtop+6)store_gridtop=(system_pos/3-1)*3;
        if((p&SCE_CTRL_CROSS)&&store_count)store_open_product(store_items[system_pos],SV_CATALOG);return;
    }
    if(store_focus==2||store_focus==3){if(p&SCE_CTRL_LEFT)store_focus=2;if(p&SCE_CTRL_RIGHT)store_focus=3;if(p&SCE_CTRL_DOWN)store_focus=0;if(p&SCE_CTRL_CROSS){if(store_focus==2){if(!egg_try(2,0))store_open_search();}else store_open_cart();}return;}
    if(!store_focus){
        int old=store_filter;if(p&SCE_CTRL_UP){if(!store_filter){store_focus=2;return;}store_filter--;}if(p&SCE_CTRL_DOWN)store_filter=store_clamp(store_filter+1,STORE_TABS-1);
        if(old!=store_filter){store_rebuild();store_transition=ticks();}
        if(p&(SCE_CTRL_CROSS|SCE_CTRL_RIGHT))store_activate_rail();return;
    }
    if(store_filter==ST_FEATURED){
        if(p&SCE_CTRL_LEFT){store_focus=0;return;}
        if(p&SCE_CTRL_RIGHT)system_pos=store_clamp(system_pos+1,store_count-1);
        if(p&SCE_CTRL_UP){store_focus=2;return;}
        if((p&SCE_CTRL_CROSS)&&store_count)store_open_product(store_items[system_pos],SV_BROWSE);
        return;
    }
    if(store_focus==4){if(p&SCE_CTRL_LEFT)store_focus=1;if(p&SCE_CTRL_CROSS){store_focus=1;store_change(SV_CATALOG);system_pos=store_gridtop=0;}if((p&SCE_CTRL_RIGHT)&&((system_pos/5)*5+5)<store_count){system_pos=(system_pos/5)*5+5;store_focus=1;}return;}
    int first=(system_pos/5)*5,k=system_pos%5,v=k;
    const int left[]={-1,0,1,0,3},right[]={1,2,-1,4,-1},up[]={-1,-1,-1,1,2},down[]={0,3,4,3,4};
    if(p&SCE_CTRL_LEFT){if(left[k]<0){store_focus=0;return;}v=left[k];}
    if(p&SCE_CTRL_RIGHT){if(right[k]<0||first+right[k]>=store_count){store_focus=4;return;}v=right[k];}
    if(p&SCE_CTRL_UP){if(up[k]<0){store_focus=2;return;}v=up[k];}
    if(p&SCE_CTRL_DOWN)v=down[k];
    if(first+v<store_count)system_pos=first+v;
    if((p&SCE_CTRL_TRIANGLE)&&store_count){store_change(SV_CATALOG);store_gridtop=(system_pos/3)*3;return;}
    if((p&SCE_CTRL_CROSS)&&store_count)store_open_product(store_items[system_pos],SV_BROWSE);
}
static int store_touch(float x,float y){
    if(store_loading()||store_anim_touch_busy())return 1;
    y-=STORE_TOP_PAD; /* identical viewport transform for input */
    if(y<0||y>=STORE_VIEW_H)return 1;
    if(store_view==SV_PRODUCT){if(store_product_panel){if(y>=470)store_input(SCE_CTRL_CIRCLE);return 1;}if(y>=454&&x>=350&&x<=610)store_input(SCE_CTRL_DOWN);else if(x>=SP_X&&x<=SP_X+gfx_size(SP_W)&&y>=SP_Y&&y<=SP_Y+gfx_size(SP_H))store_input(SCE_CTRL_CROSS);return 1;}
    if(store_view==SV_CART){if(x>=608&&x<=881&&y>=420&&y<=458){store_cart_pos=store_cart_count;store_input(SCE_CTRL_CROSS);}else if(x>=72&&x<=562&&y>=90&&y<455){int first=store_cart_pos>=5?store_cart_pos-4:0;if(store_cart_pos==store_cart_count&&first>0)first--;int j=first+(int)(y-90)/73;if(j<store_cart_count){store_cart_pos=j;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view==SV_SEARCH){if(x>=300&&x<=360&&y>=60&&y<=425){store_letter=store_clamp(store_letter+(int)roundf((y-220)/45.f),35);store_search_col=0;store_input(SCE_CTRL_CROSS);}else if(x>=409&&y>=105&&y<435){int j=(system_pos>8?system_pos-8:0)+(int)(y-105)/33;if(j<store_count){system_pos=j;store_search_col=1;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view==SV_CATALOG){if(store_popup){float px=store_popup==1?87:665;int j=(int)(y-242)/36;if(x>=px&&x<px+222&&y>=242&&j<(store_popup==1?2:3)){store_popup_pos=j;store_input(SCE_CTRL_CROSS);}else store_popup=0;return 1;}if(y>=206&&y<242){store_focus=x<450?2:3;store_input(SCE_CTRL_CROSS);return 1;}if(x>=86&&x<895&&y>=258&&y<476){int j=store_gridtop+(int)(y-258)/146*3+(int)(x-86)/270;if(j<store_count){system_pos=j;store_focus=1;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view!=SV_BROWSE)return 1;
    if(store_game_spotlight()&&y>=68){
        if(x>=74&&x<200&&y>=202&&y<463){int j=(int)(y-202)/45;if(j<6){store_game_sub=j;store_focus=5;store_input(SCE_CTRL_CROSS);}return 1;}
        for(int j=0;j<6;j++)if(x>=store_gx[j]&&x<store_gx[j]+store_gw[j]&&y>=store_gy[j]&&y<store_gy[j]+store_gh[j]){int k=(system_pos/6)*6+j;if(k<store_count){system_pos=k;store_focus=1;store_open_product(store_items[k],SV_BROWSE);}return 1;}
        return 1;
    }
    if(y>=21&&y<65&&x>=257&&x<465){store_focus=x<370?2:3;store_input(SCE_CTRL_CROSS);return 1;}
    if(store_focus!=1&&store_focus!=4&&x<225&&y<473){for(int j=store_top;j<STORE_TABS;j++){float ry=store_rail_y(j);if(y>=ry&&y<ry+34){int same=j==store_filter;store_focus=0;if(!same){store_filter=j;store_rebuild();}else store_activate_rail();break;}}return 1;}
    if(store_filter==ST_FEATURED){if(store_count&&x>=225&&y>=70&&y<473){store_focus=1;store_open_product(store_items[store_clamp(system_pos,store_count-1)],SV_BROWSE);}return 1;}
    float sx=store_focus==1||store_focus==4?38:270;
    if(x>=sx+630&&x<sx+790&&y>=123&&y<473){store_focus=4;store_input(SCE_CTRL_CROSS);return 1;}
    for(int j=0;j<5;j++)if(x>=sx+store_mx[j]&&x<sx+store_mx[j]+store_mw[j]&&y>=store_my[j]&&y<store_my[j]+store_mh[j]){int k=(system_pos/5)*5+j;if(k<store_count){system_pos=k;store_focus=1;store_open_product(store_items[k],SV_BROWSE);}return 1;}
    return 1;
}

static void store_remote_poll(void){
    int phase=atomic_load(&sr_state);
    if(sr_thread<0||(phase!=SR_DONE&&phase!=SR_FAIL))return;
    sceKernelWaitThreadEnd(sr_thread,NULL,NULL);sceKernelDeleteThread(sr_thread);sr_thread=-1;
    int rc=atomic_load(&sr_rc);
    log_event("store job=%d rc=%08X entries=%d bytes=%d",sr_job,(unsigned)rc,sr_count,atomic_load(&sr_bytes));flush_log();
    if(sr_job<0){sr_catalog_ready=rc==0;sr_catalog_error=rc;if(zone==SYSTEM_PAGE&&system_page==SYS_STORE&&store_view!=SV_PRODUCT&&store_view!=SV_CART)store_rebuild();}
    else if(!rc){/* Do not invalidate local catalog indices while product is open.
                    Refresh on leaving Store or through Settings. */
        snprintf(status,sizeof status,"Installed - refresh library on exit");}
}
static int sr_refresh_pending;
static void store_remote_refresh(void){
    if(sr_job>=0&&atomic_load(&sr_state)==SR_DONE)sr_refresh_pending=1;
    if(sr_refresh_pending&&zone!=SYSTEM_PAGE&&!sr_busy()){sr_refresh_pending=0;atomic_store(&sr_state,SR_IDLE);clear_icons();scan();news_build();}
}
