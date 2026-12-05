#pragma once
/* Static local PlayStation homepage mock. Address selection triggers the joke; no network, URL input, credentials,
 * external app, cookies, navigation history or dynamic site content. */
static int browser_focus,browser_notice;
static const char *browser_jokes[]={
    "Okay, this isn't a PS4 yet!",
    "Ok, isso aqui ainda não é um PS4!",
    "Vale, ¡esto todavía no es una PS4!",
    "D'accord, ce n'est pas encore une PS4 !",
    "Ok, questa non è ancora una PS4!",
    "Okay, das ist noch keine PS4!"
};
static const char *browser_local(const char *en,const char *pt){return language==1?pt:en;}
static void browser_reset(void){browser_focus=0;browser_notice=0;}
static void browser_border(float x,float y,float w,float h,unsigned color){
    box(x,y,w,2,color);box(x,y+h-2,w,2,color);box(x,y,2,h,color);box(x+w-2,y,2,h,color);
}
static void browser_draw(void){
    const unsigned ink=C(30,33,38,255),blue=C(0,112,204,255),muted=C(93,103,115,255),light=C(244,246,248,255);
    const char *nav_en[]={"Games","Hardware","Services","News","Support"};
    const char *nav_pt[]={"Jogos","Hardware","Serviços","Notícias","Suporte"};
    page_title("Internet Browser");
    text(786,57,.65f,LIGHT,browser_local("Offline preview","Prévia offline"));
    box(0,74,960,470,light);
    /* Browser chrome. The displayed URL is decorative, never fetched. */
    box(0,74,960,48,C(222,228,235,255));
    box(18,83,924,31,WHITE);
    text(31,104,.72f,ink,"https://www.playstation.com/");
    text(710,104,.65f,muted,browser_local("X: Enter URL","X: Digitar endereço"));
    if(browser_focus==0)browser_border(18,83,924,31,blue);
    /* Familiar corporate strip and PlayStation navigation. */
    box(0,122,960,21,C(0,0,0,255));text(884,138,.64f,WHITE,"SONY");
    box(0,143,960,52,WHITE);
    box(20,153,34,32,blue);
    if(boot_logo)fit_art(boot_logo,24,156,26,25,0);else text(25,176,.66f,WHITE,"PS");
    for(int i=0;i<5;i++){
        float x=72+i*124;
        text(x+9,176,.79f,ink,language==1?nav_pt[i]:nav_en[i]);
        if(browser_focus==i+1)browser_border(x,151,118,36,blue);
    }
    /* Deliberately static, evergreen hero rather than a dated campaign. */
    gradient(0,195,960,244,C(10,29,74,255),C(0,79,158,255));
    if(boot_logo)fit_art(boot_logo,639,223,220,169,0);
    text(52,249,.91f,WHITE,"PlayStation");
    text(52,301,1.70f,WHITE,"Play Has No Limits");
    text(54,342,.91f,WHITE,browser_local("Discover the world of PlayStation.","Descubra o mundo PlayStation."));
    box(54,369,158,36,WHITE);centered(133,393,.80f,blue,browser_local("Explore","Explorar"));
    if(browser_focus==6)browser_border(51,366,164,42,C(108,197,255,255));
    box(0,439,960,105,WHITE);
    centered(480,471,1.06f,ink,browser_local("Welcome to PlayStation","Bem-vindo ao PlayStation"));
    centered(480,500,.79f,muted,browser_local("Games, consoles and accessories","Jogos, consoles e acessórios"));
    centered(480,529,.59f,muted,browser_local("Static unofficial simulation - VitaOrbis","Simulação estática não oficial - VitaOrbis"));
    if(browser_notice){
        box(0,74,960,470,C(0,0,0,150));
        box(180,201,600,159,C(13,33,72,255));
        browser_border(180,201,600,159,C(168,205,255,255));
        int lang=language>=0&&language<6?language:0;
        centered(480,251,1.04f,WHITE,browser_jokes[lang]);
        centered(480,285,.75f,LIGHT,browser_local("Just a little offline simulation.","É só uma pequena simulação offline."));
        box(409,307,142,34,C(29,86,163,255));browser_border(409,307,142,34,WHITE);
        centered(480,330,.83f,WHITE,"OK");
    }
}
static void browser_input(unsigned p){
    if(browser_notice){if(p&(SCE_CTRL_CROSS|SCE_CTRL_CIRCLE))browser_notice=0;return;}
    if(p&SCE_CTRL_CIRCLE){move_zone(HOME);return;}
    if(p&SCE_CTRL_UP)browser_focus=0;
    if(p&SCE_CTRL_DOWN)browser_focus=browser_focus==0?1:6;
    if(p&SCE_CTRL_LEFT&&browser_focus>0)browser_focus--;
    if(p&SCE_CTRL_RIGHT&&browser_focus<6)browser_focus++;
    if((p&SCE_CTRL_CROSS)&&browser_focus==0){
        browser_notice=1;
        log_event("offline browser address entry attempted");flush_log();
        egg_try(1,0);
        return;
    }
    if(p&(SCE_CTRL_CROSS|SCE_CTRL_TRIANGLE|SCE_CTRL_SQUARE|SCE_CTRL_SELECT|SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){
        browser_notice=1;
        log_event("offline browser navigation blocked");flush_log();
    }
}
