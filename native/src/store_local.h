#pragma once
/* Local catalogue, based only on the supplied Store walkthrough. No commerce API. */
enum {ST_FEATURED,ST_HOT,ST_TRENDING,ST_POPULAR,ST_DEALS,ST_PERSONAL,ST_RE,ST_GENIE,ST_VUDU,ST_GAMES,ST_ADDONS,ST_MOVIES,ST_TV,ST_APPS,ST_FREE,ST_EXTRAS,ST_PLUS,ST_VR,ST_NOW,ST_VUE,ST_MUSIC,ST_VIDEO,ST_POWERS,ST_REWARDS,ST_PREORDER,ST_LIBRARY,ST_MYVIDEOS,ST_REDEEM,ST_PAYMENT,STORE_TABS};
static const char *store_tabs[STORE_TABS]={"Featured","What's Hot","Trending","Popular","Deals","Just for You","Resident Evil","Greg the Genie","VUDU","Games","Add-Ons","Movies","TV Shows","Apps","Free","Extras","PS Plus","PS VR","PS Now","PS Vue","PS Music","PS Video","Powers","Sony Rewards","My Pre-Orders","Library","My Videos","Redeem Codes","Payment Methods"};
enum {SV_BROWSE,SV_CATALOG,SV_PRODUCT,SV_SEARCH,SV_CART,SV_REDEEM,SV_PAYMENT};
static int store_view,store_top,store_detail=-1,store_parent,store_gridtop,store_sort,store_popup,store_popup_pos,store_letter,store_search_col,store_query_len,store_cart_count,store_cart_pos,store_cart_parent;
static int store_cart[MAX_APPS];
static char store_query[32];
static uint64_t store_entered,store_transition;
static float store_age(void){return (ticks()-store_entered)/1000000.f;}
static int store_loading(void){return store_age()<5.8f;}
static int store_clamp(int x,int hi){return x<0?0:x>hi?(hi<0?0:hi):x;}
static int store_catalog_kind(int k){return k==ST_APPS?APPLICATIONS:GAMES;}
static int store_supported(int k){return k==ST_FEATURED||k==ST_HOT||k==ST_TRENDING||k==ST_POPULAR||k==ST_PERSONAL||k==ST_GAMES||k==ST_APPS;}
static int store_has(int ix){for(int j=0;j<store_cart_count;j++)if(store_cart[j]==ix)return 1;return 0;}
static void store_change(int v){store_view=v;store_transition=ticks();store_popup=0;}
static void store_rebuild(void){
    store_count=0;system_pos=store_gridtop=0;
    if(store_filter<store_top)store_top=store_filter;
    if(store_filter>=store_top+11)store_top=store_filter-10;
    if(!store_supported(store_filter)&&store_view!=SV_SEARCH)return;
    for(int j=0;j<count;j++){
        if(store_view==SV_SEARCH){
            if(!store_query_len||strncasecmp(apps[j].name,store_query,store_query_len))continue;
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
    store_filter=store_focus=store_top=store_sort=0;store_detail=-1;store_cart_count=store_cart_pos=0;store_query_len=store_search_col=store_letter=0;store_query[0]=0;
    store_entered=ticks();store_change(SV_BROWSE);store_rebuild();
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
    box(0,476,960,68,C(0,0,10,225));box(0,476,960,1,C(157,203,255,66));
    if(back_only){ref_button(RB_CIRCLE,53,480,17,17);text(75,496,.75f,WHITE,"Back");}
    else footer_hints_draw(FOOT_SETTINGS,476,20);
    user_footer(474);
}
static void store_art(int a,float x,float y,float w,float h){
    box(x,y,w,h,C(4,25,76,255));if(a<0||a>=count)return;
    vita2d_texture *im=icon_for(a);if(im)fit_art(im,x,y,w,h,0);
}
static void store_card(int a,float x,float y,float w,float h,int focus,int wide){
    if(a<0||a>=count)return;
    box(x,y,w,h,focus?C(87,112,161,255):C(2,20,62,230));
    if(wide){store_art(a,x+2,y+2,h-4,h-4);ui_fit_text(x+h+5,y+22,.77f,w-h-10,WHITE,apps[a].name);text(x+h+5,y+44,.62f,LIGHT,apps[a].kind==GAMES?"Full Game":"Apps");text(x+h+5,y+h-8,.64f,WHITE,"Installed");}
    else {store_art(a,x+2,y+2,w-4,h-26);box(x,y+h-24,w,24,C(0,0,12,190));ui_fit_text(x+6,y+h-7,.68f,w-12,WHITE,apps[a].name);}
    if(focus)outline(x,y,w,h);
}
static void store_rail(void){
    gradient(0,0,225,120,C(0,23,102,255),C(0,43,150,255));gradient(0,120,225,424,C(0,17,76,255),C(0,0,37,255));
    for(int j=store_top;j<STORE_TABS&&j<store_top+11;j++){
        float y=86+(j-store_top)*35.f;int f=j==store_filter;
        if(f){box(0,y,225,34,C(177,191,215,255));box(0,y,225,1,WHITE);}
        ui_fit_text(49,y+22,.80f,164,f?C(12,19,32,255):WHITE,store_tabs[j]);
    }
    box(222,86,1,385,C(190,215,255,65));box(222,86+store_top*385.f/STORE_TABS,2,385*11.f/STORE_TABS,LIGHT);
}
static void store_mosaic(void){
    if(!store_supported(store_filter)){if(store_filter==ST_REDEEM){text(320,245,1.0f,WHITE,"Redeem PlayStation Network Cards and Voucher Codes");}else if(store_filter==ST_PAYMENT){text(320,245,.92f,WHITE,"Add or edit payment methods.");}return;}
    if(!store_count)return;
    int first=(system_pos/6)*6;float x=store_focus==1||store_focus==4?38:267;
    ui_fit_text(x,91,1.05f,650,WHITE,store_tabs[store_filter]);
    /* One large tile, two stacked tiles, and three lower tiles: 01:04 / 03:20. */
    const float xx[]={0,304,304,0,152,304},yy[]={112,112,224,338,338,338},ww[]={298,146,146,146,146,146},hh[]={220,106,108,120,120,120};
    for(int j=0;j<6&&first+j<store_count;j++)store_card(store_items[first+j],x+xx[j],yy[j],ww[j],hh[j],store_focus==1&&system_pos==first+j,0);
    float mx=x+456;if(mx+130<=960&&store_focus!=0){box(mx,112,130,220,C(30,75,155,200));centered(mx+65,222,2.4f,WHITE,">");centered(mx+65,263,.84f,WHITE,"More");if(store_focus==4)outline(mx,112,130,220);}
}
static void store_grid(void){
    ui_fit_text(85,100,1.3f,560,WHITE,store_filter==ST_GAMES?"New Games":store_filter==ST_APPS?"Popular Apps":store_tabs[store_filter]);
    if(store_count)store_art(store_items[0],700,60,170,78);
    box(0,148,960,35,C(1,15,56,230));
    text(85,170,.82f,WHITE,"Add Filter");text(797,170,.82f,WHITE,"Sort");
    if(store_focus==2)outline(72,149,170,32);if(store_focus==3)outline(767,149,121,32);
    for(int j=store_gridtop;j<store_count&&j<store_gridtop+9;j++){int k=j-store_gridtop;store_card(store_items[j],82+(k%3)*267,195+(k/3)*90,260,84,store_focus==1&&j==system_pos,1);}
    if(store_count>9)box(895,195+(store_gridtop/3)*250.f/((store_count+2)/3),2,72,LIGHT);
    if(store_popup){float x=store_popup==1?82:665;box(x,183,222,store_popup==1?73:109,C(4,22,64,255));const char *opts[]={"Name: A-Z","Name: Z-A","Recently Used"};for(int j=0;j<(store_popup==1?2:3);j++){const char *label=store_popup==1?(j==0?"All":"Installed"):opts[j];if(j==store_popup_pos)box(x,183+j*36,222,35,C(130,160,210,255));text(x+12,206+j*36,.8f,WHITE,label);}}
}
static void store_product(void){
    if(store_detail<0||store_detail>=count)return;int a=store_detail;
    store_art(a,78,103,216,216);ui_fit_text(347,124,1.25f,540,WHITE,apps[a].name);
    text(347,153,.77f,LIGHT,apps[a].kind==GAMES?"Full Game":"Apps");text(794,150,.79f,LIGHT,"Overview");
    box(347,178,488,104,C(1,18,62,180));text(362,204,.82f,WHITE,"Installed");ui_fit_text(362,231,.76f,450,LIGHT,apps[a].id);
    box(78,330,216,38,C(45,91,171,255));outline(78,330,216,38);centered(186,355,.85f,WHITE,store_has(a)?"In Cart":"Add to Cart");
    text(347,342,.86f,LIGHT,"Recommendations");
    int k=0;for(int j=0;j<store_count&&k<3;j++)if(store_items[j]!=a){store_card(store_items[j],347+k*180,360,174,100,0,1);k++;}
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
    text(53,55,1.3f,WHITE,"Cart");box(0,65,960,1,C(150,190,240,65));text(630,100,1.05f,WHITE,"Subtotal");text(835,100,.88f,WHITE,"$0.00");box(630,112,270,1,LIGHT);
    if(!store_cart_count)centered(340,245,1.0f,WHITE,"Your cart is currently empty.");
    else {int first=store_cart_pos>=5?store_cart_pos-4:0;if(store_cart_pos==store_cart_count&&first>0)first--;for(int j=first;j<store_cart_count&&j<first+5;j++)store_card(store_cart[j],72,90+(j-first)*73,490,67,j==store_cart_pos,1);}
    box(630,390,270,39,C(45,91,171,255));if(store_cart_pos==store_cart_count||!store_cart_count)outline(630,390,270,39);centered(765,415,.85f,WHITE,"Continue Shopping");
}
static void store_open_product(int a,int parent){if(a<0||a>=count)return;store_detail=a;store_parent=parent;store_change(SV_PRODUCT);}
static void store_open_cart(void){store_cart_parent=store_view;store_cart_pos=store_cart_count;store_change(SV_CART);}
static void store_open_search(void){store_query_len=store_search_col=store_letter=0;store_query[0]=0;store_change(SV_SEARCH);store_rebuild();}
static void store_activate_rail(void){
    if(store_filter==ST_LIBRARY){move_zone(LIBRARY);return;}
    if(store_filter==ST_REDEEM){store_change(SV_REDEEM);return;}
    if(store_filter==ST_PAYMENT){store_change(SV_PAYMENT);return;}
    if(store_supported(store_filter)&&store_count){store_focus=1;return;}
    ref_unavailable();
}
static void store_input(unsigned p){
    if(p&SCE_CTRL_CIRCLE){
        if(store_popup){store_popup=0;return;}
        if(store_view==SV_PRODUCT){store_change(store_parent);return;}
        if(store_view==SV_CART){store_change(store_cart_parent);return;}
        if(store_view==SV_SEARCH||store_view==SV_REDEEM||store_view==SV_PAYMENT){store_change(SV_BROWSE);store_focus=0;store_rebuild();return;}
        if(store_view==SV_CATALOG||store_focus==1||store_focus==4){store_change(SV_BROWSE);store_focus=0;return;}
        move_zone(HOME);return;
    }
    if(store_loading())return;
    if(store_view==SV_PRODUCT){if(p&SCE_CTRL_CROSS){if(store_parent==SV_CART){store_change(SV_CART);return;}if(!store_has(store_detail)&&store_cart_count<MAX_APPS)store_cart[store_cart_count++]=store_detail;store_cart_parent=store_parent;store_cart_pos=store_cart_count;store_change(SV_CART);}return;}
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
        if(store_popup){if(p&SCE_CTRL_UP)store_popup_pos=store_clamp(store_popup_pos-1,store_popup==1?1:2);if(p&SCE_CTRL_DOWN)store_popup_pos=store_clamp(store_popup_pos+1,store_popup==1?1:2);if(p&SCE_CTRL_CROSS){if(store_popup==2){store_sort=store_popup_pos;store_rebuild();}store_popup=0;store_focus=1;}return;}
        if(store_focus>=2){if(p&SCE_CTRL_LEFT)store_focus=2;if(p&SCE_CTRL_RIGHT)store_focus=3;if(p&SCE_CTRL_DOWN)store_focus=1;if(p&SCE_CTRL_CROSS){store_popup=store_focus==2?1:2;store_popup_pos=0;}return;}
        if(p&SCE_CTRL_LEFT)system_pos=store_clamp(system_pos-1,store_count-1);if(p&SCE_CTRL_RIGHT)system_pos=store_clamp(system_pos+1,store_count-1);
        if(p&SCE_CTRL_UP){if(system_pos<3){store_focus=2;return;}system_pos-=3;}if(p&SCE_CTRL_DOWN)system_pos=store_clamp(system_pos+3,store_count-1);
        if(system_pos<store_gridtop)store_gridtop=(system_pos/3)*3;if(system_pos>=store_gridtop+9)store_gridtop=(system_pos/3-2)*3;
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
    if(store_view==SV_PRODUCT){if(x>=78&&x<=294&&y>=330&&y<=368)store_input(SCE_CTRL_CROSS);return 1;}
    if(store_view==SV_CART){if(x>=630&&x<=900&&y>=390&&y<=429){store_cart_pos=store_cart_count;store_input(SCE_CTRL_CROSS);}else if(x>=72&&x<=562&&y>=90&&y<455){int first=store_cart_pos>=5?store_cart_pos-4:0;if(store_cart_pos==store_cart_count&&first>0)first--;int j=first+(int)(y-90)/73;if(j<store_cart_count){store_cart_pos=j;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view==SV_SEARCH){if(x>=300&&x<=360&&y>=60&&y<=425){store_letter=store_clamp(store_letter+(int)roundf((y-220)/45.f),25);store_search_col=0;store_input(SCE_CTRL_CROSS);}else if(x>=409&&y>=105&&y<435){int j=(system_pos>8?system_pos-8:0)+(int)(y-105)/33;if(j<store_count){system_pos=j;store_search_col=1;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view==SV_CATALOG){if(store_popup){float px=store_popup==1?82:665;int j=(int)(y-183)/36;if(x>=px&&x<px+222&&y>=183&&j<(store_popup==1?2:3)){store_popup_pos=j;store_input(SCE_CTRL_CROSS);}else store_popup=0;return 1;}if(y>=148&&y<183){store_focus=x<450?2:3;store_input(SCE_CTRL_CROSS);return 1;}if(x>=82&&x<883&&y>=195&&y<465){int j=store_gridtop+(int)(y-195)/90*3+(int)(x-82)/267;if(j<store_count){system_pos=j;store_focus=1;store_input(SCE_CTRL_CROSS);}}return 1;}
    if(store_view!=SV_BROWSE)return 1;
    if(y>=21&&y<65&&x>=257&&x<465){store_focus=x<370?2:3;store_input(SCE_CTRL_CROSS);return 1;}
    if(store_focus!=1&&store_focus!=4&&x<225&&y>=86&&y<471){int j=store_top+(int)(y-86)/35;if(j<STORE_TABS){int same=j==store_filter;store_focus=0;if(!same){store_filter=j;store_rebuild();}else store_activate_rail();}return 1;}
    float sx=store_focus==1||store_focus==4?38:267;const float xx[]={0,304,304,0,152,304},yy[]={112,112,224,338,338,338},ww[]={298,146,146,146,146,146},hh[]={220,106,108,120,120,120};
    if(x>=sx+456&&x<sx+586&&y>=112&&y<332){store_focus=4;store_input(SCE_CTRL_CROSS);return 1;}
    for(int j=0;j<6;j++)if(x>=sx+xx[j]&&x<sx+xx[j]+ww[j]&&y>=yy[j]&&y<yy[j]+hh[j]){int k=(system_pos/6)*6+j;if(k<store_count){system_pos=k;store_focus=1;store_open_product(store_items[k],SV_BROWSE);}return 1;}
    return 1;
}
