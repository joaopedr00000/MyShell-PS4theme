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
#include "store_local.h"
static void offline_shutdown(void){camera_close();store_skin_free();}
static void offline_enter(int k){if(k==SYS_STORE)store_reset();else if(k==SYS_BROWSER)browser_reset();else if(k==SYS_PLAYROOM){cam_device=0;cam_effect=0;cam_x=480;cam_y=255;camera_open();}}
/* Dedicated Store blue background, traced from the 01:01 reference.
 * Draw wide, curved ribbons as vertex strips, not the launcher theme. */
static void store_wave(float shift,float width,unsigned inner){
    enum{N=49};
    vita2d_color_vertex *v=vita2d_pool_memalign(N*2*sizeof(*v),sizeof(float));if(!v)return;
    for(int i=0;i<N;i++){
        float x=i*20.f, d=(x-765.f)/555.f;
        float y=30.f+156.f*d*d+shift+ui_y;
        v[i*2]=(vita2d_color_vertex){x,y,.5f,opacity(inner)};
        v[i*2+1]=(vita2d_color_vertex){x,y+width,.5f,opacity(C(13,75,181,0))};
    }
    vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLE_STRIP,v,N*2);
}
static void store_background(void){
    vita2d_texture *skin=(store_view==SV_BROWSE&&store_filter!=ST_FEATURED&&!store_game_spotlight()&&store_hot_tex)?store_hot_tex:store_blue_tex;
    if(skin){float w=vita2d_texture_get_width(skin),h=vita2d_texture_get_height(skin);if(w>0&&h>0){vita2d_draw_texture_tint_part_scale(skin,0,ui_y,0,0,w,h,960/w,STORE_VIEW_H/h,opacity(0xffffffffu));return;}}
    gradient(0,0,960,94,C(2,16,47,255),C(5,58,150,255));
    gradient(0,94,960,450,C(5,58,150,255),C(4,27,111,255));
    store_wave(0,48,C(9,116,202,105));store_wave(37,35,C(25,109,182,110));
    store_wave(58,48,C(2,35,158,95));
}
static void store_header(void){
    if(!store_skin_icon(SK_LOGO,48,27,17,23)){
        /* Do not render the logo from the full launcher tile. */
        if(ui_tex[15])fit_art(ui_tex[15],48,27,17,23,0);
        else {box(50,33,14,17,C(21,147,202,255));}
    }
    store_label(71,45,"PlayStation®Store","PlayStation®Store",145,174,C(169,187,213,255));
    if(!store_skin_icon(SK_SEARCH,255,29,18,19)){
        Glyph g={.x=257,.y=29+ui_y,.k=.73f,.color=opacity(LIGHT)};
        arc(&g,9,9,7,0,6.2831853f,20);stroke(&g,14,14,22,22);
        if(g.n){vita2d_color_vertex *v=vita2d_pool_memalign(g.n*sizeof(*v),sizeof(float));if(v){memcpy(v,g.v,g.n*sizeof(*v));vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,v,g.n);}}
    }
    store_label(277,45,"Search","Search",55,91,C(169,187,213,255));
    if(!store_skin_icon(SK_CART,373,29,19,19)){
        Glyph cart={.x=374,.y=29+ui_y,.k=.70f,.color=opacity(LIGHT)};
        float p[]={1,2,4,2,7,16,19,16,22,6,5,6};poly(&cart,p,6,0);arc(&cart,9,20,1.5f,0,6.2831853f,10);arc(&cart,19,20,1.5f,0,6.2831853f,10);stroke(&cart,7,11,21,11);
        if(cart.n){vita2d_color_vertex *v=vita2d_pool_memalign(cart.n*sizeof(*v),sizeof(float));if(v){memcpy(v,cart.v,cart.n*sizeof(*v));vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,v,cart.n);}}
    }
    store_label(396,45,"Cart","Cart",33,112,C(169,187,213,255));
    if(store_view==SV_BROWSE&&store_focus==2&&!store_loading())outline(252,24,116,28);
    if(store_view==SV_BROWSE&&store_focus==3&&!store_loading())outline(370,24,105,28);
}
static void store_wait(float age){
    pss_spinner_draw(age);
    text(460,277,.82f,WHITE,"Please wait...");
    box(0,476,960,1,C(157,203,255,66));ref_button(RB_CIRCLE,53,480,17,17);text(75,496,.75f,WHITE,"Back");user_footer(474);
}
static void offline_draw(void){
    if(system_page==SYS_STORE){
        float age=store_age();
        float a=ui_alpha,sy=ui_y;ui_alpha=1.f;ui_y=0.f;box(0,0,960,544,C(0,0,0,255));ui_y=STORE_TOP_PAD;vita2d_set_clip_rectangle(0,STORE_TOP_PAD,960,STORE_TOP_PAD+STORE_VIEW_H);vita2d_enable_clipping();
        store_background();
        if(store_loading()){
            if(age>=STORE_HEADER_SECONDS)store_header();
            store_wait(age);
            vita2d_disable_clipping();ui_alpha=a;ui_y=sy;return;
        }
        /* Fade only the store content over the already-present background.
           Do not bring the home scene back or block the render/input loop. */
        ui_alpha=smooth01((age-STORE_LOAD_SECONDS)/STORE_ENTRY_FADE_SECONDS);
        if(store_view==SV_BROWSE){store_mosaic();if(store_focus!=1&&store_focus!=4&&store_focus!=5)store_rail();}
        else if(store_view==SV_CATALOG)store_grid();
        else if(store_view==SV_PRODUCT)store_product();
        else if(store_view==SV_SEARCH)store_search_draw();
        else if(store_view==SV_CART)store_cart_draw();
        else if(store_view==SV_REDEEM){page_title("Redeem Codes");centered(480,225,.86f,WHITE,"Redeem PlayStation Network Cards and Voucher Codes");box(345,250,270,32,C(0,17,55,255));outline(345,250,270,32);}
        else if(store_view==SV_PAYMENT){page_title("Payment Methods");centered(480,240,.9f,WHITE,"Add or edit payment methods.");}
        ui_alpha=1.f;
        if(store_view==SV_BROWSE||store_view==SV_SEARCH||store_view==SV_CATALOG)store_header();
        if(store_view!=SV_PRODUCT)store_footer(0);vita2d_disable_clipping();ui_alpha=a;ui_y=sy;return;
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
    if(system_page==SYS_STORE){store_input(p);return;}
    if(p&SCE_CTRL_CIRCLE){if(system_page==SYS_PLAYROOM)camera_close();move_zone(HOME);return;}
    else {if(p&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){camera_close();cam_device=1-cam_device;camera_open();}if(p&SCE_CTRL_TRIANGLE){cam_effect=(cam_effect+1)%4;if(cam_opened)sceCameraSetEffect(cam_device,cam_effect);}if(p&SCE_CTRL_CROSS)cam_symbol++;
        if(p&SCE_CTRL_LEFT&&cam_x>50)cam_x-=20;if(p&SCE_CTRL_RIGHT&&cam_x<910)cam_x+=20;if(p&SCE_CTRL_UP&&cam_y>80)cam_y-=20;if(p&SCE_CTRL_DOWN&&cam_y<440)cam_y+=20;}
}
