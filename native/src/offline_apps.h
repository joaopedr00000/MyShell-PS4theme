#pragma once
/* Offline browser/store; camera only while Playroom is visible. */
static int browser_tab,browser_page[3],browser_focus;
static int cam_device=0,cam_effect,cam_opened,cam_rc;
static SceUID cam_mem=-1,cam_thread=-1;
static unsigned char *cam_base;
static unsigned char cam_stage[320*240*4];
static atomic_int cam_stop,cam_ready,cam_read_rc;
static vita2d_texture *cam_tex;
static int cam_symbol,cam_x=480,cam_y=255;
static void camera_close(void){
    atomic_store(&cam_stop,1);
    if(cam_opened)sceCameraStop(cam_device);
    if(cam_thread>=0){sceKernelWaitThreadEnd(cam_thread,NULL,NULL);sceKernelDeleteThread(cam_thread);cam_thread=-1;}
    if(cam_opened){sceCameraClose(cam_device);cam_opened=0;}
    if(cam_mem>=0){sceKernelFreeMemBlock(cam_mem);cam_mem=-1;}cam_base=NULL;
    if(cam_tex){vita2d_wait_rendering_done();vita2d_free_texture(cam_tex);cam_tex=NULL;}
    atomic_store(&cam_ready,0);
}
static int camera_worker(SceSize n,void *arg){
    (void)n;(void)arg;
    while(!atomic_load(&cam_stop)){
        SceCameraRead rd={0};rd.size=sizeof rd;rd.mode=0;
        int rc=sceCameraRead(cam_device,&rd);atomic_store(&cam_read_rc,rc);
        if(rc>=0&&!atomic_load(&cam_ready)&&!atomic_load(&cam_stop)){memcpy(cam_stage,cam_base,sizeof cam_stage);atomic_store(&cam_ready,1);}
        if(rc<0)sceKernelDelayThread(20000);
    }return 0;
}
static void camera_open(void){
    camera_close();cam_rc=0;cam_mem=sceKernelAllocMemBlock("orbisCamera",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,512*1024,NULL);
    if(cam_mem<0){cam_rc=cam_mem;return;}
    if((cam_rc=sceKernelGetMemBlockBase(cam_mem,(void**)&cam_base))<0){camera_close();return;}
    SceCameraInfo ci={0};ci.size=sizeof ci;ci.format=SCE_CAMERA_FORMAT_ABGR;ci.resolution=SCE_CAMERA_RESOLUTION_320_240;ci.framerate=SCE_CAMERA_FRAMERATE_30_FPS;ci.sizeIBase=320*240*4;ci.pIBase=cam_base;ci.pitch=0;
    cam_rc=sceCameraOpen(cam_device,&ci);log_event("playroom camera open device=%d rc=%08X",cam_device,(unsigned)cam_rc);
    if(cam_rc<0){camera_close();return;}cam_opened=1;
    cam_rc=sceCameraStart(cam_device);log_event("playroom camera start rc=%08X",(unsigned)cam_rc);flush_log();
    if(cam_rc<0){camera_close();return;}
    sceCameraSetEffect(cam_device,cam_effect);if(cam_device==SCE_CAMERA_DEVICE_FRONT)sceCameraSetReverse(cam_device,SCE_CAMERA_REVERSE_MIRROR);
    cam_tex=vita2d_create_empty_texture(320,240);if(!cam_tex){cam_rc=-1;camera_close();return;}
    atomic_store(&cam_stop,0);atomic_store(&cam_ready,0);cam_thread=start_worker("orbisCamera",camera_worker);
    if(cam_thread<0){cam_rc=cam_thread;camera_close();}
}
static void offline_poll(void){
    if(zone!=SYSTEM_PAGE||system_page!=SYS_PLAYROOM){if(cam_opened)camera_close();return;}
    if(cam_tex&&atomic_load(&cam_ready)){
        unsigned char *dst=vita2d_texture_get_datap(cam_tex);unsigned stride=vita2d_texture_get_stride(cam_tex);
        if(dst&&stride>=1280)for(int y=0;y<240;y++)memcpy(dst+y*stride,cam_stage+y*1280,1280);
        atomic_store(&cam_ready,0);
    }
}
static void offline_shutdown(void){camera_close();}
static void store_rebuild(void){store_count=0;system_pos=0;for(int i=0;i<count;i++)if(!store_filter||(store_filter==3?apps[i].homebrew:apps[i].kind==store_filter))store_items[store_count++]=i;}
static void offline_enter(int k){if(k==SYS_STORE){store_filter=store_focus=0;store_rebuild();}else if(k==SYS_BROWSER){browser_tab=browser_focus=0;memset(browser_page,0,sizeof browser_page);}else if(k==SYS_PLAYROOM){cam_device=0;cam_effect=0;cam_x=480;cam_y=255;camera_open();}}
static const char *browser_titles[]={"Start Page","VitaOrbis","Help"};
static const char *browser_urls[]={"local://start","local://vitaorbis","local://help"};
static void offline_draw(void){
    if(system_page==SYS_STORE){
        page_title("PlayStation Store");page_footer();text(740,57,.75,LIGHT,"Offline catalog");
        const char *filters[]={"All","Games","Applications","Homebrew"};
        for(int i=0;i<4;i++){float y=112+i*48;box(40,y,184,43,C(8,35,94,155));text(52,y+27,.86,WHITE,filters[i]);if(i==store_filter){if(!store_focus)outline(40,y,184,43);else box(40,y,3,43,WHITE);}}
        text(248,99,.76,LIGHT,"Installed content");int first=(system_pos/9)*9;
        for(int i=first;i<store_count&&i<first+9;i++){int ix=store_items[i];float x=248+((i-first)%3)*232,y=112+((i-first)/3)*116;
            box(x,y,224,108,C(10,55,130,170));vita2d_texture *t=icon_for(ix);if(t)fit_art(t,x+4,y+4,98,98,1);else ui_icon(15,x+12,y+15,78);
            char name[128];snprintf(name,sizeof name,"%s",apps[ix].name);while(strlen(name)>0&&vita2d_pgf_text_width(font,.65f,name)>113){size_t n=strlen(name);do{n--;}while(n&&((unsigned char)name[n]&0xc0)==0x80);name[n]=0;}
            text(x+110,y+30,.65,WHITE,name);text(x+110,y+70,.58,LIGHT,"Installed");if(store_focus&&i==system_pos)outline(x,y,224,108);
        }if(!store_count)text(270,150,.85,LIGHT,"No titles in this category.");return;
    }
    if(system_page==SYS_BROWSER){
        int p=browser_page[browser_tab];page_title("Internet Browser");box(0,74,960,470,C(240,243,247,255));
        for(int i=0;i<3;i++){float x=30+i*295;box(x,78,290,34,i==browser_tab?C(215,223,235,255):C(178,193,214,255));text(x+12,101,.77,C(25,46,77,255),browser_titles[browser_page[i]]);}
        box(28,119,904,42,C(255,255,255,255));text(42,146,.86,C(34,58,89,255),browser_urls[p]);
        text(52,209,1.22,C(24,45,75,255),browser_titles[p]);
        text(52,254,.9,C(37,59,89,255),p==0?"Offline browser":p==1?"VitaOrbis local start page":"Local pages only - no internet access");
        for(int j=0;j<3;j++){float y=290+j*47;box(52,y,440,41,C(219,229,242,255));text(68,y+26,.84,C(30,56,95,255),browser_titles[j]);if(browser_focus==j)outline(52,y,440,41);}
        text(52,510,.72,C(34,58,89,255),"L/R: Tabs   X: Open   Circle: Back");return;
    }
    box(0,0,960,544,C(0,0,0,255));if(cam_tex)fit_art(cam_tex,0,0,960,544,1);
    else {char b[80];snprintf(b,sizeof b,"Camera: %08X",(unsigned)cam_rc);centered(480,266,1,WHITE,b);}
    if(loading_tex[cam_symbol%4])fit_art(loading_tex[cam_symbol%4],cam_x-35,cam_y-35,70,70,0);else ui_icon(19,cam_x-35,cam_y-35,70);
    gradient(0,0,960,68,C(0,0,0,190),C(0,0,0,0));text(30,42,1.1,WHITE,"The Playroom");text(710,42,.78,WHITE,cam_device?"Rear camera":"Front camera");
    gradient(0,470,960,74,C(0,0,0,0),C(0,0,0,220));centered(480,520,.77,WHITE,"L/R: Camera   X: Symbol   Triangle: Effect   Circle: Back");
}
static void offline_input(unsigned p){
    if(p&SCE_CTRL_CIRCLE){if(system_page==SYS_PLAYROOM)camera_close();move_zone(HOME);return;}
    if(system_page==SYS_STORE){if(!store_focus){int old=store_filter;if(p&SCE_CTRL_UP&&store_filter>0)store_filter--;if(p&SCE_CTRL_DOWN&&store_filter<3)store_filter++;if(old!=store_filter)store_rebuild();if(store_count&&(p&(SCE_CTRL_RIGHT|SCE_CTRL_CROSS)))store_focus=1;}else{
        if(p&SCE_CTRL_LEFT){if(system_pos%3==0){store_focus=0;return;}system_pos--;}
        if((p&SCE_CTRL_RIGHT)&&system_pos+1<store_count)system_pos++;if((p&SCE_CTRL_UP)&&system_pos>=3)system_pos-=3;if((p&SCE_CTRL_DOWN)&&system_pos+3<store_count)system_pos+=3;
        if((p&SCE_CTRL_CROSS)&&store_count){option_app=store_items[system_pos];info_parent=SYSTEM_PAGE;info_scroll=0;move_zone(INFO_PAGE);}
    }}else if(system_page==SYS_BROWSER){if(p&SCE_CTRL_LTRIGGER)browser_tab=(browser_tab+2)%3;if(p&SCE_CTRL_RTRIGGER)browser_tab=(browser_tab+1)%3;if(p&SCE_CTRL_UP)browser_focus=(browser_focus+2)%3;if(p&SCE_CTRL_DOWN)browser_focus=(browser_focus+1)%3;if(p&SCE_CTRL_CROSS)browser_page[browser_tab]=browser_focus;}
    else {if(p&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){camera_close();cam_device=1-cam_device;camera_open();}if(p&SCE_CTRL_TRIANGLE){cam_effect=(cam_effect+1)%4;if(cam_opened)sceCameraSetEffect(cam_device,cam_effect);}if(p&SCE_CTRL_CROSS)cam_symbol++;
        if(p&SCE_CTRL_LEFT&&cam_x>50)cam_x-=20;if(p&SCE_CTRL_RIGHT&&cam_x<910)cam_x+=20;if(p&SCE_CTRL_UP&&cam_y>80)cam_y-=20;if(p&SCE_CTRL_DOWN&&cam_y<440)cam_y+=20;}
}
