#pragma once
/* Fictional offline web. No HTTP, credentials, purchases or arbitrary URLs. */
#define WEB_SITES 9
#define WEB_TABS 3
#define WEB_HISTORY 16
typedef struct {const char *name,*url,*tag,*desc;unsigned color;} WebSite;
static const WebSite web_sites[WEB_SITES]={
 {"Orbis Net","orbis.invalid","DIRECTORY","Your offline internet.",C(30,85,169,255)},
 {"Gooble","gooble.invalid","SEARCH","Find pages in the local web.",C(66,133,244,255)},
 {"LifeBoard","lifeboard.invalid","SOCIAL","The city, one post at a time.",C(45,87,150,255)},
 {"ClipTube","cliptube.invalid","VIDEO","Discover the local media gallery.",C(202,35,48,255)},
 {"Daily Wireframe","dailywireframe.invalid","NEWS","Fictional headlines from Orbis City.",C(30,35,44,255)},
 {"MarketBay","marketbay.invalid","MARKET","Browse imaginary products.",C(238,148,29,255)},
 {"WikiSphere","wikisphere.invalid","ENCYCLOPEDIA","Explore local articles.",C(73,79,89,255)},
 {"PixelGram","pixelgram.invalid","PHOTOS","A fictional photography feed.",C(162,55,128,255)},
 {"Arcade Hub","arcadehub.invalid","GAMES","A guide to Vita homebrew.",C(27,115,92,255)}
};
static const char *web_cards[WEB_SITES][3]={
 {"Explore websites","Featured pages","Local guide"},
 {"News and articles","Games and homebrew","Pictures and videos"},
 {"Mira: A new day in Orbis City","Kai: Handheld games never die","Nova: Offline is underrated"},
 {"Capture Gallery","Media Player","Video diagnostics"},
 {"Orbis City opens a new arcade","Handheld festival announced","Local library goes digital"},
 {"Retro handheld concept","Blue headphones concept","Pocket camera concept"},
 {"The handheld console","The offline web","Homebrew software"},
 {"City skyline study","Blue waves study","Night arcade study"},
 {"Library and collections","Homebrew games","About VitaOrbis"}
};
static const char *web_articles[WEB_SITES][3]={
 {"Choose a site from the directory.","Explore the fictional city without a network.","All pages live inside VitaOrbis."},
 {"Try the news portal and encyclopedia.","Discover the game catalog and local library.","Explore the local photo and media collections."},
 {"Mira (fictional): The streets are quiet this morning.","Kai (fictional): I spent the evening collecting retro games.","Nova (fictional): A little local web can be fun."},
 {"Open your own photos and videos with Capture Gallery.","Media Player contains the integrated player.","Use the sample clips to compare the two video paths."},
 {"Fictional report: a retro arcade opens near the city square.","Fictional report: players gather for a handheld festival.","Fictional report: the city's archive can now be read offline."},
 {"Concept item: a pocket console with a blue shell. Not for sale.","Concept item: headphones for fictional commuters. Not for sale.","Concept item: a tiny camera. Not for sale."},
 {"Handheld consoles are portable systems for playing games.","An offline web stores all pages locally rather than on servers.","Homebrew is independently created software for a platform."},
 {"A stylized illustration of the fictional city's skyline.","A study of blue curves inspired by the console theme.","An imaginary arcade lit by neon signs."},
 {"The VitaOrbis Library organizes installed titles by type.","Independent developers create games, ports and utilities.","VitaOrbis is an experimental launcher for the PS Vita."}
};
typedef struct {int site,article,focus,history[WEB_HISTORY],len,pos;} WebTab;
static WebTab web_tabs[WEB_TABS];
static int browser_tab;
static void browser_reset(void){memset(web_tabs,0,sizeof web_tabs);browser_tab=0;for(int i=0;i<WEB_TABS;i++){web_tabs[i].article=-1;web_tabs[i].len=1;}}
static void web_go(WebTab *t,int id){if(id<0||id>=WEB_SITES)return;if(id!=t->site){t->len=t->pos+1;if(t->len>=WEB_HISTORY){memmove(t->history,t->history+1,(WEB_HISTORY-1)*sizeof(int));t->len=WEB_HISTORY-1;}t->history[t->len++]=id;t->pos=t->len-1;}t->site=id;t->article=-1;t->focus=0;}
static void web_back(WebTab *t){if(t->article>=0){t->article=-1;return;}if(t->pos>0){t->site=t->history[--t->pos];t->focus=0;}else move_zone(HOME);}
static void web_text(float x,float y,float width,float sc,unsigned col,const char *str){char b[256];snprintf(b,sizeof b,"%s",str);size_t n=strlen(b);while(n&&vita2d_pgf_text_width(font,sc,b)>width){do{n--;}while(n&&((unsigned char)b[n]&0xc0)==0x80);b[n]=0;}text(x,y,sc,col,b);}
static void web_art(int style,float x,float y,float w,float h){
    unsigned colors[]={C(30,65,126,255),C(42,130,159,255),C(101,52,145,255)};
    gradient(x,y,w,h,colors[style%3],C(10,22,47,255));
    for(int i=0;i<7;i++){float bh=h*(.18f+.60f*(.5f+.5f*sinf(i*2.3f+style)));box(x+i*w/7+3,y+h-bh,w/7-6,bh,C(12,30,63,170));}
    if(style==1){for(int i=0;i<4;i++)box(x+12,y+12+i*13,w-24,2,C(108,207,243,125));}
}
static void browser_draw(void){
    WebTab *t=&web_tabs[browser_tab];const WebSite *site=&web_sites[t->site];unsigned ink=C(31,44,63,255),muted=C(88,102,122,255);
    page_title("Internet Browser");text(780,57,.68,LIGHT,"OFFLINE / FICTIONAL");
    box(0,74,960,470,C(240,243,247,255));
    for(int i=0;i<WEB_TABS;i++){float x=24+i*304;box(x,78,300,31,i==browser_tab?C(255,255,255,255):C(193,207,226,255));web_text(x+10,99,280,.76,ink,web_sites[web_tabs[i].site].name);}
    box(24,114,912,34,C(255,255,255,255));char url[128];snprintf(url,sizeof url,"local://%s%s",site->url,t->article>=0?"/article":"");text(40,137,.79,ink,url);
    if(t->site==0){
        text(34,185,1.18,ink,"Orbis Net");text(34,211,.73,muted,"Choose a fictional website");
        for(int i=1;i<WEB_SITES;i++){int j=i-1;float x=34+(j%4)*225,y=230+(j/4)*115;box(x,y,214,104,C(255,255,255,255));box(x,y,214,29,web_sites[i].color);web_text(x+10,y+21,198,.81,WHITE,web_sites[i].name);web_text(x+10,y+54,198,.67,ink,web_sites[i].tag);web_text(x+10,y+79,198,.61,muted,web_sites[i].desc);if(t->focus==j)outline(x,y,214,104);}
    }else{
        box(24,154,912,44,site->color);text(40,184,1.12,WHITE,site->name);text(750,181,.65,WHITE,site->tag);
        if(t->article>=0){int j=t->article;text(44,231,.95,ink,web_cards[t->site][j]);web_art(j,44,248,340,180);
            const char *p=web_articles[t->site][j];for(int line=0;*p&&line<4;line++){char b[120];size_t n=0,last=0;while(p[n]&&n<sizeof b-1){b[n]=p[n];n++;b[n]=0;if(vita2d_pgf_text_width(font,.82,b)>510){n--;break;}if(p[n-1]==' ')last=n;}if(p[n]&&last)n=last;if(!n)break;b[n]=0;text(405,273+line*24,.82,ink,b);p+=n;while(*p==' ')p++;}text(405,421,.71,muted,"Local fictional content");}
        else if(t->site==1){
            centered(480,250,1.7,site->color,"Gooble");box(196,270,568,42,C(255,255,255,255));text(212,297,.83,muted,"Explore the local web");
            for(int j=0;j<3;j++){float x=80+j*270;box(x,338,256,68,C(255,255,255,255));web_text(x+12,375,232,.78,ink,web_cards[t->site][j]);if(t->focus==j)outline(x,338,256,68);}
        }else if(t->site==2||t->site==4||t->site==6){
            for(int j=0;j<3;j++){float y=211+j*88;box(34,y,892,81,C(255,255,255,255));box(44,y+10,56,56,site->color);centered(72,y+47,1.15,WHITE,j==0?"1":j==1?"2":"3");web_text(114,y+30,790,.91,ink,web_cards[t->site][j]);web_text(114,y+57,790,.72,muted,web_articles[t->site][j]);if(t->focus==j)outline(34,y,892,81);}
        }else{
            for(int j=0;j<3;j++){float x=34+j*298;box(x,215,284,245,C(255,255,255,255));web_art(j,x+8,223,268,155);web_text(x+10,408,264,.81,ink,web_cards[t->site][j]);web_text(x+10,438,264,.65,muted,t->site==5?"Concept - not for sale":t->site==7?"Fictional artwork":"Open local page");if(t->focus==j)outline(x,215,284,245);}
        }
    }
    box(0,478,960,66,C(222,230,240,255));text(29,507,.70,ink,"L/R: Tabs   X: Open   Circle: Back   Triangle: Home   Square: Forward");
    text(29,532,.64,muted,"No internet, accounts, purchases or real messages.");
}
static void browser_input(unsigned p){
    if(p&SCE_CTRL_LTRIGGER)browser_tab=(browser_tab+WEB_TABS-1)%WEB_TABS;
    if(p&SCE_CTRL_RTRIGGER)browser_tab=(browser_tab+1)%WEB_TABS;
    WebTab *t=&web_tabs[browser_tab];
    if(p&SCE_CTRL_CIRCLE){web_back(t);return;}
    if(p&SCE_CTRL_TRIANGLE){web_go(t,0);return;}
    if(p&SCE_CTRL_SQUARE){if(t->pos+1<t->len){t->site=t->history[++t->pos];t->article=-1;t->focus=0;}return;}
    if(t->article>=0)return;
    int max=t->site==0?7:2;
    if(p&SCE_CTRL_LEFT&&t->focus>0)t->focus--;
    if(p&SCE_CTRL_RIGHT&&t->focus<max)t->focus++;
    int step=t->site==0?4:1;
    if(p&SCE_CTRL_UP&&t->focus>=step)t->focus-=step;
    if(p&SCE_CTRL_DOWN&&t->focus+step<=max)t->focus+=step;
    if(p&SCE_CTRL_CROSS){
        if(t->site==0)web_go(t,t->focus+1);
        else if(t->site==1){const int links[]={4,8,7};web_go(t,links[t->focus]);}
        else t->article=t->focus;
    }
}
