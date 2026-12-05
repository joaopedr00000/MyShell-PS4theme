#pragma once
/* Offline browser/store; camera only while Playroom is visible. */
#include "browser.h"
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
/* Store-only layout, based on the supplied PS4 footage at 05:44 and 06:07.
   Focus: 0 side rail, 1 catalog, 2 Search, 3 Cart. No remote services. */
static const char *store_tabs[]={"Featured","What's Hot","Deals","PS Plus","PS Now","Games","Add-Ons","Applications","Homebrew"};
#define STORE_TABS 9
static void store_rebuild(void){
    store_count=0;system_pos=0;
    if(store_filter==2||store_filter==3||store_filter==4||store_filter==6)return;
    for(int i=0;i<count;i++)if(store_filter==5?apps[i].kind==GAMES:store_filter==7?apps[i].kind==APPLICATIONS:store_filter==8?apps[i].homebrew:1)store_items[store_count++]=i;
}
static void offline_enter(int k){if(k==SYS_STORE){store_filter=store_focus=0;store_rebuild();}else if(k==SYS_BROWSER){browser_reset();}else if(k==SYS_PLAYROOM){cam_device=0;cam_effect=0;cam_x=480;cam_y=255;camera_open();}}
static void offline_draw(void){
    if(system_page==SYS_STORE){
        gradient(0,0,960,70,C(2,11,45,240),C(2,11,45,0));
        ui_icon(15,47,28,20);text(73,45,.90f,WHITE,"PlayStation Store");
        text(270,45,.88f,WHITE,"Search");text(386,45,.88f,WHITE,"Cart");
        if(store_focus==2)outline(252,22,102,32);
        if(store_focus==3)outline(373,22,80,32);
        int rail=store_focus==0;
        if(rail){
            box(0,82,225,462,C(2,7,39,220));
            for(int i=0;i<STORE_TABS;i++){float y=145+i*38.f;
                if(i==store_filter)box(0,y,223,32,C(203,216,234,255));
                text(49,y+22,.78f,i==store_filter?C(12,24,45,255):WHITE,store_tabs[i]);}
        }
        float start=rail?239.f:100.f,sz=rail?169.f:194.f,step=sz+9.f;
        text(start,93,.86f,WHITE,store_filter==0?"New Games":store_tabs[store_filter]);
        if(store_focus==3){text(105,151,.85f,LIGHT,"Your cart is empty.");return;}
        if(!store_count){text(start,150,.82f,LIGHT,"No content available offline.");return;}
        int first=(system_pos/8)*8;
        for(int i=first;i<store_count&&i<first+8;i++){
            int ix=store_items[i];float x=start+((i-first)%4)*step,y=113+((i-first)/4)*(sz+9.f);
            box(x,y,sz,sz,C(13,64,140,210));vita2d_texture *t=icon_for(ix);if(t)fit_art(t,x,y,sz,sz,1);else ui_icon(15,x+sz*.25f,y+sz*.20f,sz*.5f);
            gradient(x,y+sz-38,sz,38,C(0,0,0,0),C(0,0,0,210));
            char name[128];snprintf(name,sizeof name,"%s",apps[ix].name);while(strlen(name)>0&&vita2d_pgf_text_width(font,.68f,name)>sz-12){size_t n=strlen(name);do{n--;}while(n&&((unsigned char)name[n]&0xc0)==0x80);name[n]=0;}
            text(x+6,y+sz-9,.68f,WHITE,name);
            if(store_focus==1&&i==system_pos)outline(x,y,sz,sz);
        }
        text(785,45,.60f,LIGHT,"Offline catalog");return;
    }
    if(system_page==SYS_BROWSER){browser_draw();return;}
    box(0,0,960,544,C(0,0,0,255));if(cam_tex)fit_art(cam_tex,0,0,960,544,1);
    else {char b[80];snprintf(b,sizeof b,"Camera: %08X",(unsigned)cam_rc);centered(480,266,1,WHITE,b);}
    if(loading_tex[cam_symbol%4])fit_art(loading_tex[cam_symbol%4],cam_x-35,cam_y-35,70,70,0);else ui_icon(19,cam_x-35,cam_y-35,70);
    gradient(0,0,960,68,C(0,0,0,190),C(0,0,0,0));text(30,42,1.1,WHITE,"The Playroom");text(710,42,.78,WHITE,cam_device?"Rear camera":"Front camera");
    gradient(0,470,960,74,C(0,0,0,0),C(0,0,0,220));centered(480,520,.77,WHITE,"L/R: Camera   X: Symbol   Triangle: Effect   Circle: Back");
}
static void offline_input(unsigned p){
    if(system_page==SYS_BROWSER){browser_input(p);return;}
    if(p&SCE_CTRL_CIRCLE){if(system_page==SYS_PLAYROOM)camera_close();move_zone(HOME);return;}
    if(system_page==SYS_STORE){
        if(store_focus>=2){
            if(p&SCE_CTRL_LEFT)store_focus=2;
            if(p&SCE_CTRL_RIGHT)store_focus=3;
            if(p&SCE_CTRL_DOWN){store_focus=0;return;}
            if((p&SCE_CTRL_CROSS)&&store_focus==2){if(!egg_try(2,0)){snprintf(status,sizeof status,"Search unavailable offline");cue(FX_NEGATIVE_DIALOG);}}
            return;
        }
        if(!store_focus){
            int old=store_filter;
            if(p&SCE_CTRL_UP){if(store_filter==0){store_focus=2;return;}store_filter--;}
            if((p&SCE_CTRL_DOWN)&&store_filter<STORE_TABS-1)store_filter++;
            if(old!=store_filter)store_rebuild();
            if(store_count&&(p&(SCE_CTRL_RIGHT|SCE_CTRL_CROSS)))store_focus=1;
        }else{
            if(p&SCE_CTRL_LEFT){if(system_pos%4==0){store_focus=0;return;}system_pos--;}
            if((p&SCE_CTRL_RIGHT)&&system_pos+1<store_count)system_pos++;
            if(p&SCE_CTRL_UP){if(system_pos%8<4){store_focus=2;return;}system_pos-=4;}
            if((p&SCE_CTRL_DOWN)&&system_pos+4<store_count)system_pos+=4;
            if((p&SCE_CTRL_CROSS)&&store_count){option_app=store_items[system_pos];info_parent=SYSTEM_PAGE;info_scroll=0;move_zone(INFO_PAGE);}
        }return;
    }
    else {if(p&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){camera_close();cam_device=1-cam_device;camera_open();}if(p&SCE_CTRL_TRIANGLE){cam_effect=(cam_effect+1)%4;if(cam_opened)sceCameraSetEffect(cam_device,cam_effect);}if(p&SCE_CTRL_CROSS)cam_symbol++;
        if(p&SCE_CTRL_LEFT&&cam_x>50)cam_x-=20;if(p&SCE_CTRL_RIGHT&&cam_x<910)cam_x+=20;if(p&SCE_CTRL_UP&&cam_y>80)cam_y-=20;if(p&SCE_CTRL_DOWN&&cam_y<440)cam_y+=20;}
}
