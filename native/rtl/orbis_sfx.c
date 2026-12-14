/* Optional user-provided effects. Signed 16-bit LE, 48 kHz, mono.
 * Separate voice port so no blocking I/O in the tracking thread. */
#include <psp2/audioout.h>
static volatile int osfx_next;
static SceUID osfx_thread=-1;
static short osfx_buffer[1024] __attribute__((aligned(64)));
static const char *const osfx_names[]={0,"05.pcm","07.pcm","08.pcm","09.pcm","13.pcm","40.pcm","41.pcm","35.pcm"};
static SceUID osfx_open(int n){
  char path[128];sceClibSnprintf(path,sizeof(path),"ux0:data/ReturnToLauncher/orbis-sfx/%s",osfx_names[n]);
  SceUID f=sceIoOpen(path,SCE_O_RDONLY,0);
  if(f<0){sceClibSnprintf(path,sizeof(path),"ux0:app/ORBS00001/plugins/orbis-sfx/%s",osfx_names[n]);f=sceIoOpen(path,SCE_O_RDONLY,0);}
  return f;
}
static int osfx_worker(SceSize a,void *b){
  (void)a;(void)b;
  while(g_run){
    int n=__atomic_exchange_n(&osfx_next,0,__ATOMIC_ACQ_REL);
    if(n<1||n>8){sceKernelDelayThread(10000);continue;}
    SceUID f=osfx_open(n);if(f<0)continue;
    int port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_VOICE,1024,48000,SCE_AUDIO_OUT_MODE_MONO);
    if(port<0){sceIoClose(f);continue;}
    if(rtlMenuLayer(6,port,0,NULL)<0){sceAudioOutReleasePort(port);sceIoClose(f);continue;}
    int vol[2]={32768,32768};sceAudioOutSetVolume(port,3,vol);
    for(int i=0;i<64&&g_run&&!__atomic_load_n(&osfx_next,__ATOMIC_ACQUIRE);i++){
      int got=sceIoRead(f,osfx_buffer,sizeof(osfx_buffer));if(got<=0||(got&1))break;
      if(got<(int)sizeof(osfx_buffer))sceClibMemset((char*)osfx_buffer+got,0,sizeof(osfx_buffer)-got);
      if(sceAudioOutOutput(port,osfx_buffer)<0)break;
    }
    /* Drain last submitted block before releasing; no indefinite wait. */
    sceKernelDelayThread(22000);rtlMenuLayer(6,-1,0,NULL);sceAudioOutReleasePort(port);sceIoClose(f);
  }
  return 0;
}
static void osfx_queue(int n){
  if(n<1||n>8)return;
  if(osfx_thread<0){
    osfx_thread=sceKernelCreateThread("orbisMenuSfx",osfx_worker,0x10000110,0x10000,0,0,NULL);
    if(osfx_thread<0)return;
    if(sceKernelStartThread(osfx_thread,0,NULL)<0){sceKernelDeleteThread(osfx_thread);osfx_thread=-1;return;}
  }
  __atomic_store_n(&osfx_next,n,__ATOMIC_RELEASE);
}
static void osfx_stop(void){
  if(osfx_thread>=0){sceKernelWaitThreadEnd(osfx_thread,NULL,NULL);sceKernelDeleteThread(osfx_thread);osfx_thread=-1;}
}
