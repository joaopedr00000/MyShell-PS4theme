#pragma once
/* Optional external ValCover syscall ABI (Fanatiikon, Vita Auto Launcher).
 * No kernel hook is implemented or installed here. A missing module must
 * never be called through a weak import. Only opt in after installing
 * the upstream plugin and rebooting. */
#ifdef ORBIS_VALCOVER
#include <psp2/vshbridge.h>
int valCoverSetShell(void);
int valCoverShow(unsigned int ms);
int valCoverHide(void);
int valCoverWatch(int pid);
static int vc_present(void){
    int found[2]={0,0};
    return _vshKernelSearchModuleByName("ValCover",found)>=0;
}
static int vc_flag(const char *p){
    SceIoStat st;
    return sceIoGetstat(p,&st)>=0;
}
static int vc_enabled(void){
    return vc_present() && vc_flag("ux0:/data/VitaOrbis/cover.enable") &&
        !vc_flag("ux0:/data/VitaOrbis/boot.disabled") &&
        !vc_flag("ux0:/data/VitaAutoLauncher/nocover");
}
static void vc_hide(void){if(vc_present())valCoverHide();}
#else
static int vc_present(void){return 0;}
static int vc_enabled(void){return 0;}
static void vc_hide(void){}
#endif
