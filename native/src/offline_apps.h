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
/* Supplied 11.4s clip, 3.9/7.5/10.8s: loading, header, rail.
 * No live catalog, no game artwork, no fabricated cart or account. */
static const char *store_tabs[]={"Featured","What's Hot","Deals","PS Plus","PS Now","Games","Add-Ons"};
#define STORE_TABS 7
static const int store_rows[]={146,181,216,355,390,460,495};
static int store_top;
static uint64_t store_entered;
static float store_age(void){return (ticks()-store_entered)/1000000.f;}
static int store_loading(void){return store_age()<5.8f;}
static void store_rebuild(void){store_count=0;system_pos=0;if(store_filter<store_top)store_top=store_filter;if(store_filter>=store_top+11)store_top=store_filter-10;}
static void offline_enter(int k){if(k==SYS_STORE){store_filter=store_focus=store_top=0;store_entered=ticks();store_rebuild();}else if(k==SYS_BROWSER){browser_reset();}else if(k==SYS_PLAYROOM){cam_device=0;cam_effect=0;cam_x=480;cam_y=255;camera_open();}}
static void store_header(void){
    if(store_loading())gradient(0,0,960,80,C(0,0,15,240),C(0,0,30,0));
    else gradient(225,0,735,80,C(0,0,15,240),C(0,0,30,0));
    ui_icon(15,49,27,17);text(71,45,.89f,WHITE,"PlayStation™Store");
    Glyph g={.x=264,.y=30+ui_y,.k=.70f,.color=opacity(WHITE)};
    arc(&g,9,9,7,0,6.2831853f,20);stroke(&g,14,14,22,22);
    if(g.n){vita2d_color_vertex *v=vita2d_pool_memalign(g.n*sizeof(*v),sizeof(float));if(v){memcpy(v,g.v,g.n*sizeof(*v));vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,v,g.n);}}
    text(285,45,.89f,WHITE,"Search");
    Glyph cart={.x=380,.y=29+ui_y,.k=.70f,.color=opacity(WHITE)};
    float p[]={1,2,4,2,7,16,19,16,22,6,5,6};poly(&cart,p,6,0);arc(&cart,9,20,1.5f,0,6.2831853f,10);arc(&cart,19,20,1.5f,0,6.2831853f,10);stroke(&cart,7,11,21,11);
    if(cart.n){vita2d_color_vertex *v=vita2d_pool_memalign(cart.n*sizeof(*v),sizeof(float));if(v){memcpy(v,cart.v,cart.n*sizeof(*v));vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,v,cart.n);}}
    text(403,45,.89f,WHITE,"Cart");
    if(store_focus==2&&!store_loading())outline(257,21,94,31);
    if(store_focus==3&&!store_loading())outline(374,21,70,31);
}
static void store_wait(float age){
    /* 2x2 PlayStation symbols pulse in place; native texture if present. */
    for(int i=0;i<4;i++){float pulse=.5f+.5f*sinf(age*7.f-i*1.55f),sz=7+7*pulse;
        int shape=(i+(int)(age*2))%4;float x=418+(i%2)*17-sz/2,y=262+(i/2)*17-sz/2;
        if(loading_tex[shape])fit_art(loading_tex[shape],x,y,sz,sz,0);
        else ref_button(shape==0?RB_SQUARE:shape==1?RB_TRIANGLE:shape==2?RB_CROSS:RB_CIRCLE,x,y,sz,sz);
    }
    text(460,277,.82f,WHITE,"Please wait...");
    box(0,476,960,1,C(157,203,255,66));ref_button(RB_CIRCLE,53,480,17,17);text(75,496,.75f,WHITE,"Back");user_footer(474);
}
static void offline_draw(void){
    if(system_page==SYS_STORE){
        float age=store_age();
        if(age<5.8f){if(age>=3.7f)store_header();store_wait(age);return;}
        float a=ui_alpha;ui_alpha*=smooth01((age-5.8f)/.28f);
        /* Measured from the user's 10.8s reference at 960x540.
           Opaque navy rail, not a transparent near-black overlay. */
        gradient(0,0,225,75,C(0,23,102,255),C(0,51,180,255));
        gradient(0,75,225,71,C(0,51,180,255),C(0,24,110,255));
        gradient(0,146,225,54,C(0,16,89,255),C(0,5,58,255));
        gradient(0,200,225,40,C(0,5,58,255),C(0,2,53,255));
        gradient(0,240,225,304,C(0,2,53,255),C(0,0,51,255));
        ui_alpha=a;store_header();
        ui_alpha=a*smooth01((age-5.8f)/.28f);
        for(int i=store_top;i<STORE_TABS&&i<store_top+11;i++){
            float y=100+(i-store_top)*38;int focus=i==store_filter&&store_focus==0;
            if(focus){gradient(0,y,225,35,C(175,191,226,255),C(171,189,217,255));box(0,y,225,1,WHITE);box(0,y+34,225,1,C(219,236,255,255));}
            text(49,y+23,.80f,focus?C(12,19,32,255):WHITE,store_tabs[i]);
        }
        box(222,100,1,418,C(190,215,255,75));box(222,100+store_top*418.f/STORE_TABS,2,418*11.f/STORE_TABS,LIGHT);
        ui_alpha=a;return;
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
        if(store_loading())return;
        if(store_focus>=2){
            if(p&SCE_CTRL_LEFT)store_focus=2;
            if(p&SCE_CTRL_RIGHT)store_focus=3;
            if(p&SCE_CTRL_DOWN){store_focus=0;return;}
            if((p&SCE_CTRL_CROSS)&&store_focus==3){ref_unavailable();return;}if((p&SCE_CTRL_CROSS)&&store_focus==2){if(!egg_try(2,0)){ref_unavailable();cue(FX_NEGATIVE_DIALOG);}}
            return;
        }
        if(!store_focus){
            int old=store_filter;
            if(p&SCE_CTRL_UP){if(store_filter==0){store_focus=2;return;}store_filter--;}
            if((p&SCE_CTRL_DOWN)&&store_filter<STORE_TABS-1)store_filter++;
            if(old!=store_filter)store_rebuild();
            if(store_count&&(p&(SCE_CTRL_RIGHT|SCE_CTRL_CROSS)))store_focus=1;else if(p&SCE_CTRL_CROSS)ref_unavailable();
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
