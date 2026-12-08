#pragma once
/* Local catalogue, based only on the supplied Store walkthrough. No commerce API. */
enum {ST_FEATURED,ST_HOT,ST_TRENDING,ST_POPULAR,ST_DEALS,ST_PERSONAL,ST_RE,ST_GENIE,ST_VUDU,ST_GAMES,ST_ADDONS,ST_MOVIES,ST_TV,ST_APPS,ST_FREE,ST_EXTRAS,ST_PLUS,ST_VR,ST_NOW,ST_VUE,ST_MUSIC,ST_VIDEO,ST_POWERS,ST_EVENTS,ST_REWARDS,ST_PREORDER,ST_LIBRARY,ST_MYVIDEOS,ST_REDEEM,ST_PAYMENT,STORE_TABS};
static const char *store_tabs[STORE_TABS]={"Featured","What's Hot","Trending","Popular","Deals","Just for You","Resident Evil","Greg the Genie","VUDU","Games","Add-Ons","Movies","TV Shows","Apps","Free","Extras","PS Plus","PS VR","PS Now","PS Vue","PS Music","PS Video","PS Originals","Live Events","Sony Rewards","My PS Now Games","Library","My Videos","Redeem Codes","Payment Methods"};
enum {SV_BROWSE,SV_CATALOG,SV_PRODUCT,SV_SEARCH,SV_CART,SV_REDEEM,SV_PAYMENT};
static int store_view,store_top,store_detail=-1,store_parent,store_gridtop,store_sort,store_popup,store_popup_pos,store_letter,store_search_col,store_query_len,store_cart_count,store_cart_pos,store_cart_parent;
static int store_cart[MAX_APPS];
static char store_query[32];
static int store_game_sub;
static const char *store_game_labels[]={"New","Pre-Orders","Popular","Deals","Genres","Catalog"};
static uint64_t store_entered,store_transition;
static float store_age(void){return (ticks()-store_entered)/1000000.f;}
static int store_loading(void){return store_age()<.65f;}
static int store_clamp(int x,int hi){return x<0?0:x>hi?(hi<0?0:hi):x;}
static int store_catalog_kind(int k){return k==ST_APPS?APPLICATIONS:GAMES;}
static int store_supported(int k){return k==ST_FEATURED||k==ST_HOT||k==ST_TRENDING||k==ST_POPULAR||k==ST_PERSONAL||k==ST_GAMES||k==ST_APPS;}
static int store_has(int ix){for(int j=0;j<store_cart_count;j++)if(store_cart[j]==ix)return 1;return 0;}
static void store_change(int v){store_view=v;store_transition=ticks();store_popup=0;}
static void store_rebuild(void){
    store_count=0;system_pos=store_gridtop=0;
    if(store_filter<store_top)store_top=store_filter;
    if(store_filter>=store_top+10)store_top=store_filter-9;
    if(!store_supported(store_filter)&&store_view!=SV_SEARCH)return;
    for(int j=0;j<count;j++){
        if(store_view==SV_SEARCH){
            if(!store_query_len)continue;
            int match=0;for(const char *p=apps[j].name;*p;p++)if(!strncasecmp(p,store_query,store_query_len)){match=1;break;}if(!match)continue;
        }else if(apps[j].kind!=store_catalog_kind(store_filter))continue;
        store_items[store_count++]=j;
    }
    /* No claims about worldwide popularity or sale prices: sort local titles. */
    for(int j=1;j<store_count;j++){int a=store_items[j],k=j;
        while(k>0){int b=store_items[k-1],cmp=name_order(&apps[a],&apps[b]);
            if(store_sort==1)cmp=-cmp;
            if(store_sort==2&&apps[a].recent!=apps[b].recent)cmp=apps[a].recent>apps[b].recent?-1:1;
            if(cmp>=0)break;store_items[k]=b;k--;}
        store_items[k]=a;
    }
}
static void store_reset(void){
    store_filter=store_focus=store_top=store_sort=store_game_sub=0;store_detail=-1;store_cart_count=store_cart_pos=0;store_query_len=store_search_col=store_letter=0;store_query[0]=0;
    store_entered=ticks();store_change(SV_BROWSE);store_rebuild();log_event("store enter local_count=%d",store_count);
}
static void store_art_wanted(unsigned char *keep,int *queue,int *n,int *wanted){
    int first=store_view==SV_CATALOG?store_gridtop:store_view==SV_BROWSE?(system_pos/6)*6:0;
    if(store_view==SV_PRODUCT&&store_detail>=0&&store_detail<count){int a=store_detail;keep[a]=1;queue[(*n)++]=a;*wanted=a;}
    if(store_view==SV_CART){for(int j=store_cart_pos>4?store_cart_pos-4:0;j<store_cart_count&&*n<8;j++){int a=store_cart[j];if(a>=0&&a<count&&!keep[a]){keep[a]=1;queue[(*n)++]=a;}}return;}
    if(store_view==SV_BROWSE||store_view==SV_CATALOG||store_view==SV_PRODUCT){
        for(int j=first;j<store_count&&j<first+9&&*n<24;j++){int a=store_items[j];if(a>=0&&a<count&&!keep[a]){keep[a]=1;queue[(*n)++]=a;}}
    }
}
static void store_footer(int back_only){
    box(0,476,960,68,C(0,0,10,235));box(0,476,960,1,C(157,203,255,66));
    if(back_only){ref_button(RB_CIRCLE,53,480,17,17);text(75,496,.75f,WHITE,"Back");}
    else {
        ref_button(RB_CROSS,55,480,16,16);text(75,496,.72f,WHITE,"Enter");
        ref_button(RB_CIRCLE,133,480,16,16);text(153,496,.72f,WHITE,"Back");
        if(store_view!=SV_CART){ref_button(RB_TRIANGLE,207,480,16,16);text(227,496,.72f,WHITE,"Menu");}
        float x=store_view==SV_CART?207:286;
        if(store_view==SV_CATALOG){box(x,481,27,13,C(130,150,180,110));text(x+4,492,.54f,WHITE,"L");text(x+31,496,.70f,WHITE,"Filter");x+=87;box(x,481,27,13,C(130,150,180,110));text(x+4,492,.54f,WHITE,"R");text(x+31,496,.70f,WHITE,"Sort");}
    }
    user_footer(474);
}
static void store_art(int a,float x,float y,float w,float h){
    box(x,y,w,h,C(4,25,76,255));if(a<0||a>=count)return;
    vita2d_texture *im=icon_for(a);if(im)fit_art(im,x,y,w,h,0);
}
static void store_card(int a,float x,float y,float w,float h,int focus,int wide){
    if(a<0||a>=count)return;
    box(x,y,w,h,focus?C(32,65,119,255):C(2,20,62,230));
    if(wide){float side=h-6;store_art(a,x+3,y+3,side,side);
        float tx=x+side+12;ui_fit_text(tx,y+23,.82f,w-side-18,WHITE,apps[a].name);
        text(tx,y+h-43,.65f,LIGHT,apps[a].kind==GAMES?"Full Game":"App");
        text(tx,y+h-27,.59f,LIGHT,"PS Vita");text(tx,y+h-9,.65f,WHITE,"Installed");
    }else{store_art(a,x,y,w,h);if(focus){box(x,y+h-24,w,24,C(0,0,12,190));ui_fit_text(x+6,y+h-7,.68f,w-12,WHITE,apps[a].name);}}
    if(focus)outline(x,y,w,h);
}
static void store_rail(void){
    gradient(0,75,225,401,C(1,25,77,180),C(0,10,36,255));
    for(int j=store_top;j<STORE_TABS&&j<store_top+10;j++){
        float y=111+(j-store_top)*35.f;int f=j==store_filter;
        if(f){box(0,y,225,34,C(177,191,215,255));box(0,y,225,2,WHITE);box(223,y,2,34,WHITE);}
        ui_fit_text(49,y+22,.80f,164,f?C(12,19,32,255):WHITE,store_tabs[j]);
    }
}
/* Geometry traced from the supplied walkthrough at 01:01 (960x540). */
static const float store_mx[]={0,315,450,315,450,630};
static const float store_my[]={123,123,123,258,258,123};
static const float store_mw[]={305,125,125,125,125,125};
static const float store_mh[]={306,125,125,125,125,125};
/* 03:20 Games Spotlight, with the original six-item left submenu. */
static const float store_gx[]={210,705,705,210,345,480};
static const float store_gy[]={68,68,203,338,338,338};
static const float store_gw[]={485,125,125,125,125,350};
static const float store_gh[]={260,125,125,125,125,125};
static int store_game_spotlight(void){return store_filter==ST_GAMES&&(store_focus==1||store_focus==4||store_focus==5);}
static void store_games_draw(void){
    text(98,150,1.24f,WHITE,"Games");text(734,46,.82f,LIGHT,"Games Spotlight");
    for(int j=0;j<6;j++){float y=202+j*45;box(74,y,126,36,C(27,75,147,210));text(83,y+24,.76f,WHITE,store_game_labels[j]);text(185,y+24,.75f,LIGHT,">");if(store_focus==5&&store_game_sub==j)outline(74,y,126,36);}
    int first=(system_pos/6)*6;
    for(int j=0;j<6&&first+j<store_count;j++)store_card(store_items[first+j],store_gx[j],store_gy[j],store_gw[j],store_gh[j],store_focus==1&&system_pos==first+j,0);
    text(900,91,.82f,LIGHT,"Quick Links");
    if(!store_count)centered(530,245,.9f,LIGHT,"No installed titles.");
}
static void store_mosaic(void){
    if(store_game_spotlight()){store_games_draw();return;}
    if(!store_supported(store_filter)){if(store_filter==ST_REDEEM){text(320,245,1.0f,WHITE,"Redeem PlayStation Network Cards and Voucher Codes");}else if(store_filter==ST_PAYMENT){text(320,245,.92f,WHITE,"Add or edit payment methods.");}return;}
    int first=(system_pos/6)*6;float x=store_focus==1||store_focus==4?38:270;
    ui_fit_text(x+11,99,1.15f,650,WHITE,store_tabs[store_filter]);
    if(!store_count){centered(610,245,.9f,LIGHT,"No installed titles.");return;}
    for(int j=0;j<6&&first+j<store_count;j++)store_card(store_items[first+j],x+store_mx[j],store_my[j],store_mw[j],store_mh[j],store_focus==1&&system_pos==first+j,0);
    float mx=x+630;if(store_focus==1||store_focus==4){box(mx,258,125,125,C(30,75,155,200));centered(mx+62,312,2.0f,WHITE,">");centered(mx+62,347,.84f,WHITE,"More");if(store_focus==4)outline(mx,258,125,125);}
}
/* Catalog grid: 01:40 and 03:40, two visible rows, original filter strip. */
static void store_grid(void){
    const char *heading=store_filter==ST_GAMES?(store_game_sub==2?"Top Games":store_game_sub==5?"Catalog":"New Games"):store_filter==ST_APPS?"Popular Apps":store_filter==ST_POPULAR?"Top Games":store_tabs[store_filter];
    text(87,112,.90f,LIGHT,"PS Vita");ui_fit_text(89,168,1.65f,510,WHITE,heading);
    if(store_count){int a=store_items[0];vita2d_texture *im=icon_for(a);box(625,60,260,126,C(4,25,76,255));if(im)fit_art(im,625,60,260,126,1);}
    box(0,206,960,36,C(1,15,56,230));box(0,206,960,1,C(160,195,255,65));box(0,241,960,1,C(160,195,255,65));
    text(99,229,.82f,WHITE,"Add Filter");text(793,229,.82f,WHITE,"Sort");
    if(store_focus==2)outline(87,206,141,36);if(store_focus==3)outline(782,206,100,36);
    for(int j=store_gridtop;j<store_count&&j<store_gridtop+6;j++){int k=j-store_gridtop;store_card(store_items[j],86+(k%3)*270,258+(k/3)*146,259,125,store_focus==1&&j==system_pos,1);}
    if(store_popup){float x=store_popup==1?87:665;box(x,242,222,store_popup==1?73:109,C(4,22,64,255));const char *opts[]={"Name: A-Z","Name: Z-A","Recently Used"};for(int j=0;j<(store_popup==1?2:3);j++){const char *label=store_popup==1?(j==0?"All":"Installed"):opts[j];if(j==store_popup_pos)box(x,242+j*36,222,35,C(130,160,210,255));text(x+12,265+j*36,.8f,WHITE,label);}}
}
/* Product hero follows the supplied 09:40 screen; metadata is local only. */
static void store_product(void){
    if(store_detail<0||store_detail>=count)return;int a=store_detail;
    gradient(0,240,960,304,C(0,0,0,0),C(0,0,0,245));
    ui_fit_text(70,342,1.35f,820,WHITE,apps[a].name);
    text(70,365,.72f,LIGHT,apps[a].kind==GAMES?"Full Game":"App");text(160,365,.72f,LIGHT,"Installed");
    box(69,391,180,39,C(26,44,71,180));outline(69,391,180,39);centered(159,416,.86f,WHITE,store_has(a)?"In Cart":"Add to Cart");
    box(70,454,820,1,C(180,190,210,100));centered(480,486,.85f,WHITE,"Details");
    ui_fit_text(70,489,.69f,340,LIGHT,apps[a].id);
}
static void store_search_draw(void){
    box(0,0,370,476,C(1,18,65,120));
    text(236,232,1.3f,LIGHT,store_query);
    for(int j=-3;j<=4;j++){int v=store_letter+j;if(v<0||v>25)continue;char c[2]={(char)('A'+v),0};float y=234+j*45;if(j==0&&store_search_col==0)box(310,y-29,42,42,C(188,206,234,255));centered(331,y,1.2f,j==0&&store_search_col==0?C(10,18,42,255):LIGHT,c);}
    if(!store_query_len){text(405,235,.95f,WHITE,"Please select a character.");return;}
    int top=system_pos>8?system_pos-8:0;
    for(int j=top;j<store_count&&j<top+10;j++){float y=105+(j-top)*33;if(store_search_col&&j==system_pos)box(409,y,530,32,C(165,188,226,255));ui_fit_text(425,y+22,.82f,505,store_search_col&&j==system_pos?C(8,18,45,255):WHITE,apps[store_items[j]].name);}
}
static void store_cart_draw(void){
    text(53,58,1.45f,WHITE,"Cart");box(0,68,960,1,C(150,190,240,65));
    text(609,112,1.23f,WHITE,"Subtotal");text(814,112,1.08f,WHITE,"$0.00");box(609,121,270,1,LIGHT);
    text(609,143,.74f,LIGHT,"Current Wallet");text(851,143,.74f,LIGHT,"—");
    box(609,152,270,35,C(2,20,62,160));centered(744,175,.72f,C(120,139,175,130),"Enter Discount Code");
    if(!store_cart_count)centered(312,238,1.12f,WHITE,"Your cart is currently empty.");
    else {int first=store_cart_pos>=5?store_cart_pos-4:0;if(store_cart_pos==store_cart_count&&first>0)first--;for(int j=first;j<store_cart_count&&j<first+5;j++)store_card(store_cart[j],72,90+(j-first)*73,490,67,j==store_cart_pos,1);}
    box(608,420,273,38,C(45,91,171,255));if(store_cart_pos==store_cart_count||!store_cart_count)outline(608,420,273,38);centered(744,445,.85f,WHITE,"Continue Shopping");
}
static void store_open_product(int a,int parent){if(a<0||a>=count)return;store_detail=a;store_parent=parent;store_change(SV_PRODUCT);log_event("store product id=%s parent=%d",apps[a].id,parent);}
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
    if(p&SCE_CTRL_CIRCLE){
        if(store_popup){store_popup=0;return;}
        if(store_view==SV_PRODUCT){store_change(store_parent);return;}
        if(store_view==SV_CART){store_change(store_cart_parent);return;}
        if(store_view==SV_SEARCH||store_view==SV_REDEEM||store_view==SV_PAYMENT){store_change(SV_BROWSE);store_focus=0;store_rebuild();return;}
        if(store_view==SV_CATALOG&&store_filter==ST_GAMES){store_change(SV_BROWSE);store_focus=5;return;}
        if(store_view==SV_CATALOG||store_focus==1||store_focus==4||store_focus==5){store_change(SV_BROWSE);store_focus=0;return;}
        move_zone(HOME);return;
    }
    if(store_loading())return;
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
    if(store_view==SV_PRODUCT){if(p&SCE_CTRL_CROSS){if(store_parent==SV_CART){store_change(SV_CART);return;}if(!store_has(store_detail)&&store_cart_count<MAX_APPS)store_cart[store_cart_count++]=store_detail;store_cart_parent=store_parent;store_cart_pos=store_cart_count;store_change(SV_CART);log_event("store cart count=%d",store_cart_count);}return;}
    if(store_view==SV_CART){if(p&SCE_CTRL_UP)store_cart_pos=store_clamp(store_cart_pos-1,store_cart_count);if(p&SCE_CTRL_DOWN)store_cart_pos=store_clamp(store_cart_pos+1,store_cart_count);if(p&SCE_CTRL_CROSS){if(store_cart_pos>=store_cart_count)store_change(store_cart_parent);else store_open_product(store_cart[store_cart_pos],SV_CART);}return;}
    if(store_view==SV_REDEEM||store_view==SV_PAYMENT){if(p&SCE_CTRL_CROSS)ref_unavailable();return;}
    if(store_view==SV_SEARCH){
        if(!store_search_col){if(p&SCE_CTRL_UP)store_letter=store_clamp(store_letter-1,25);if(p&SCE_CTRL_DOWN)store_letter=store_clamp(store_letter+1,25);
            if((p&SCE_CTRL_LEFT)&&store_query_len){store_query[--store_query_len]=0;store_rebuild();}
            if((p&SCE_CTRL_CROSS)&&store_query_len<30){store_query[store_query_len++]='A'+store_letter;store_query[store_query_len]=0;store_rebuild();}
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
    if(store_focus==4){if(p&SCE_CTRL_LEFT)store_focus=1;if(p&SCE_CTRL_CROSS){store_focus=1;store_change(SV_CATALOG);system_pos=store_gridtop=0;}return;}
    if(p&SCE_CTRL_LEFT){if(system_pos%6==0){store_focus=0;return;}system_pos--;}
    if(p&SCE_CTRL_RIGHT){if(system_pos%6==5||system_pos+1>=store_count){store_focus=4;return;}system_pos++;}
    if(p&SCE_CTRL_UP){if(system_pos%6<3){store_focus=2;return;}system_pos-=3;}
    if(p&SCE_CTRL_DOWN)system_pos=store_clamp(system_pos+3,store_count-1);
    if((p&SCE_CTRL_TRIANGLE)&&store_count){store_change(SV_CATALOG);store_gridtop=(system_pos/3)*3;return;}
    if((p&SCE_CTRL_CROSS)&&store_count)store_open_product(store_items[system_pos],SV_BROWSE);
}
static int store_touch(float x,float y){
    if(store_loading())return 1;
    if(store_view==SV_PRODUCT){if(x>=69&&x<=249&&y>=391&&y<=430)store_input(SCE_CTRL_CROSS);return 1;}
    if(store_view==SV_CART){if(x>=608&&x<=881&&y>=420&&y<=458){store_cart_pos=store_cart_count;store_input(SCE_CTRL_CROSS);}else if(x>=72&&x<=562&&y>=90&&y<455){int first=store_cart_pos>=5?store_cart_pos-4:0;if(store_cart_pos==store_cart_count&&first>0)first--;int j=first+(int)(y-90)/73;if(j<store_cart_count){store_cart_pos=j;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view==SV_SEARCH){if(x>=300&&x<=360&&y>=60&&y<=425){store_letter=store_clamp(store_letter+(int)roundf((y-220)/45.f),25);store_search_col=0;store_input(SCE_CTRL_CROSS);}else if(x>=409&&y>=105&&y<435){int j=(system_pos>8?system_pos-8:0)+(int)(y-105)/33;if(j<store_count){system_pos=j;store_search_col=1;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view==SV_CATALOG){if(store_popup){float px=store_popup==1?87:665;int j=(int)(y-242)/36;if(x>=px&&x<px+222&&y>=242&&j<(store_popup==1?2:3)){store_popup_pos=j;store_input(SCE_CTRL_CROSS);}else store_popup=0;return 1;}if(y>=206&&y<242){store_focus=x<450?2:3;store_input(SCE_CTRL_CROSS);return 1;}if(x>=86&&x<895&&y>=258&&y<476){int j=store_gridtop+(int)(y-258)/146*3+(int)(x-86)/270;if(j<store_count){system_pos=j;store_focus=1;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view!=SV_BROWSE)return 1;
    if(store_game_spotlight()&&y>=68){
        if(x>=74&&x<200&&y>=202&&y<463){int j=(int)(y-202)/45;if(j<6){store_game_sub=j;store_focus=5;store_input(SCE_CTRL_CROSS);}return 1;}
        for(int j=0;j<6;j++)if(x>=store_gx[j]&&x<store_gx[j]+store_gw[j]&&y>=store_gy[j]&&y<store_gy[j]+store_gh[j]){int k=(system_pos/6)*6+j;if(k<store_count){system_pos=k;store_focus=1;store_open_product(store_items[k],SV_BROWSE);}return 1;}
        return 1;
    }
    if(y>=21&&y<65&&x>=257&&x<465){store_focus=x<370?2:3;store_input(SCE_CTRL_CROSS);return 1;}
    if(store_focus!=1&&store_focus!=4&&x<225&&y>=111&&y<461){int j=store_top+(int)(y-111)/35;if(j<STORE_TABS){int same=j==store_filter;store_focus=0;if(!same){store_filter=j;store_rebuild();}else store_activate_rail();}return 1;}
    float sx=store_focus==1||store_focus==4?38:270;
    if((store_focus==1||store_focus==4)&&x>=sx+630&&x<sx+755&&y>=258&&y<383){store_focus=4;store_input(SCE_CTRL_CROSS);return 1;}
    for(int j=0;j<6;j++)if(x>=sx+store_mx[j]&&x<sx+store_mx[j]+store_mw[j]&&y>=store_my[j]&&y<store_my[j]+store_mh[j]){int k=(system_pos/6)*6+j;if(k<store_count){system_pos=k;store_focus=1;store_open_product(store_items[k],SV_BROWSE);}return 1;}
    return 1;
}
