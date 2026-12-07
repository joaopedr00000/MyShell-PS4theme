#pragma once
/* Local H.264/AAC engine derived from ThePurpleChat MP4 player and TwitchonVita's
   direct codec design. Read only moov + individual samples; no AvPlayer dependency.
   Included by gallery.h; render and transport remain in the existing gallery. */
#include "local_mp4.h"
#include <psp2/videodec.h>
#include <psp2/audiodec.h>

static struct {
    mp4_video m; FILE *f; char path[384]; uint64_t size;
    SceAvcdecCtrl dec; SceAvcdecQueryDecoderInfo q; SceAvcdecDecoderInfo di;
    SceUID fb_id, out_id, audio_thread; void *fb,*out;
    vita2d_texture *tex; unsigned char *sample,*au; size_t sample_cap,au_cap;
    uint64_t *pts,*apts,anchor,position,duration; int index,target,w,h,aw,ah;
    int active,lib,decoder,has_frame,paused,ended,error,drained,thumbnail;
    atomic_int stop_audio,audio_pause,audio_seek,audio_rc;
} lv;
static int lv_read(FILE *f,uint64_t off,void *buf,size_t n){
    if(off>0x7fffffffULL||n>0x7fffffffULL-off)return 0;
    return fseek(f,(long)off,SEEK_SET)==0&&fread(buf,1,n,f)==n;
}
static uint32_t lv_be32(const unsigned char *b){return ((uint32_t)b[0]<<24)|((uint32_t)b[1]<<16)|((uint32_t)b[2]<<8)|b[3];}
static int lv_index(void){
    unsigned char hdr[16];uint64_t off=0;
    while(off+8<=lv.size){
        if(!lv_read(lv.f,off,hdr,8))return 0;
        uint64_t len=lv_be32(hdr);unsigned hs=8;
        if(len==1){if(!lv_read(lv.f,off+8,hdr+8,8))return 0;len=((uint64_t)lv_be32(hdr+8)<<32)|lv_be32(hdr+12);hs=16;}
        else if(!len)len=lv.size-off;
        if(len<hs||len>lv.size-off)return 0;
        if(!memcmp(hdr+4,"moov",4)){
            if(len>16*1024*1024)return 0;unsigned char *buf=malloc((size_t)len);if(!buf)return 0;
            int rc=lv_read(lv.f,off,buf,(size_t)len)?mp4_parse(buf,(int)len,&lv.m):-1;free(buf);
            log_event("local MP4 demux rc=%d video=%d audio=%d size=%llu",rc,lv.m.num_samples,lv.m.num_audio_samples,(unsigned long long)lv.size);
            return rc==0;
        }off+=len;
    }return 0;
}
static void *lv_phys(size_t n,SceUID *id){
    *id=-1;if(!n||n>64*1024*1024)return NULL;n=(n+0xfffff)&~(size_t)0xfffff;
    *id=sceKernelAllocMemBlock("orbisLocalAV",SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW,n,NULL);
    void *p=NULL;if(*id<0)return NULL;if(sceKernelGetMemBlockBase(*id,&p)<0){sceKernelFreeMemBlock(*id);*id=-1;return NULL;}return p;
}
static uint64_t *lv_times(const mp4_sample *s,int n,unsigned scale,unsigned fallback){
    if(n<1||!scale)return NULL;uint64_t *a=calloc((size_t)n+1,sizeof(*a));if(!a)return NULL;
    uint64_t t=0;for(int i=0;i<n;i++){t+=s[i].duration?s[i].duration:fallback;a[i+1]=t*1000/scale;if(a[i+1]<=a[i])a[i+1]=a[i]+1;}return a;
}
static int lv_find(uint64_t *t,int n,uint64_t pos){int lo=0,hi=n;while(lo+1<hi){int mid=lo+(hi-lo)/2;if(t[mid]<=pos)lo=mid;else hi=mid;}return lo;}
static int lv_audio(SceSize n,void *arg){
    (void)n;(void)arg;int rc=0,port=-1,lib=0,dec=0,i=0,grain=0;
    FILE *f=fopen(lv.path,"rb");unsigned char *es=malloc(65536);short *pcm=malloc(16384);
    SceAudiodecCtrl c={0};SceAudiodecInfo info={0};SceAudiodecInitParam ip={0};
    int ch=lv.m.audio_channels,rate=lv.m.audio_rate;
    if(!f||!es||!pcm||ch<1||ch>2||rate<8000||rate>48000){rc=-1;goto done;}
    rc=sceSysmoduleLoadModule(SCE_SYSMODULE_AUDIOCODEC);if(rc<0)goto done;
    ip.aac.size=sizeof(SceAudiodecInitStreamParam);ip.aac.totalStreams=1;
    rc=sceAudiodecInitLibrary(SCE_AUDIODEC_TYPE_AAC,&ip);if(rc<0)goto done;lib=1;
    info.aac.size=sizeof(SceAudiodecInfoAac);info.aac.isAdts=0;info.aac.ch=ch;info.aac.samplingRate=rate;
    info.aac.isSbr=lv.m.asc_len>0&&(lv.m.asc[0]>>3)==5;
    c.size=sizeof(c);c.wordLength=SCE_AUDIODEC_WORD_LENGTH_16BITS;c.maxEsSize=65536;c.maxPcmSize=16384;c.pInfo=&info;
    rc=sceAudiodecCreateDecoder(&c,SCE_AUDIODEC_TYPE_AAC);if(rc<0)goto done;dec=1;
    while(!atomic_load(&lv.stop_audio)){
        int seek=atomic_exchange(&lv.audio_seek,-1);if(seek>=0){i=seek;sceAudiodecClearContext(&c);}
        if(atomic_load(&lv.audio_pause)||i>=lv.m.num_audio_samples){sceKernelDelayThread(5000);continue;}
        mp4_sample *s=&lv.m.audio_samples[i++];if(!s->size||s->size>65536||(uint64_t)s->offset+s->size>lv.size||!lv_read(f,s->offset,es,s->size))continue;
        c.pEs=es;c.inputEsSize=s->size;c.pPcm=pcm;c.outputPcmSize=0;rc=sceAudiodecDecode(&c);if(rc<0){atomic_store(&lv.audio_rc,rc);continue;}
        unsigned frames=c.outputPcmSize/(2*ch);if(!frames||frames>4096||frames%64)continue;
        if(port<0||grain!=(int)frames){if(port>=0)sceAudioOutReleasePort(port);grain=frames;port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,grain,rate,ch==2?SCE_AUDIO_OUT_MODE_STEREO:SCE_AUDIO_OUT_MODE_MONO);if(port<0)port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,grain,rate,ch==2?SCE_AUDIO_OUT_MODE_STEREO:SCE_AUDIO_OUT_MODE_MONO);if(port<0){rc=port;goto done;}}
        rc=sceAudioOutOutput(port,pcm);if(rc<0)atomic_store(&lv.audio_rc,rc);
    }
done:
    if(port>=0)sceAudioOutReleasePort(port);if(dec)sceAudiodecDeleteDecoder(&c);if(lib)sceAudiodecTermLibrary(SCE_AUDIODEC_TYPE_AAC);
    if(f)fclose(f);free(es);free(pcm);atomic_store(&lv.audio_rc,rc);return 0;
}
static void lv_close(void){
    if(!lv.active)return;atomic_store(&lv.stop_audio,1);
    if(lv.audio_thread>=0){sceKernelWaitThreadEnd(lv.audio_thread,NULL,NULL);sceKernelDeleteThread(lv.audio_thread);}
    if(lv.tex){vita2d_wait_rendering_done();vita2d_free_texture(lv.tex);}
    if(lv.decoder)sceAvcdecDeleteDecoder(&lv.dec);if(lv.lib)sceVideodecTermLibrary(SCE_VIDEODEC_TYPE_HW_AVCDEC);
    if(lv.fb_id>=0)sceKernelFreeMemBlock(lv.fb_id);if(lv.out_id>=0)sceKernelFreeMemBlock(lv.out_id);
    if(lv.f)fclose(lv.f);free(lv.sample);free(lv.au);free(lv.pts);free(lv.apts);mp4_free(&lv.m);
    log_event("local MP4 closed audio_rc=%08X",(unsigned)atomic_load(&lv.audio_rc));memset(&lv,0,sizeof lv);
}
static int lv_open_mode(const char *path,uint64_t size,int thumbnail){
    lv_close();memset(&lv,0,sizeof lv);lv.active=1;lv.fb_id=lv.out_id=lv.audio_thread=-1;lv.target=-1;lv.size=size;lv.thumbnail=thumbnail;
    snprintf(lv.path,sizeof lv.path,"%s",path);lv.f=fopen(path,"rb");int rc=-1;
    if(!lv.f||size>0x7fffffffULL||!lv_index()||!lv.m.sps||!lv.m.pps||lv.m.nal_length_size<1||lv.m.nal_length_size>4)goto fail;
    lv.w=lv.m.width;lv.h=lv.m.height;if(lv.w<16||lv.h<16||lv.w>1920||lv.h>1088)goto fail;
    lv.aw=(lv.w+15)&~15;lv.ah=(lv.h+15)&~15;
    unsigned max=0;for(int i=0;i<lv.m.num_samples;i++){mp4_sample *s=&lv.m.samples[i];if(!s->size||(uint64_t)s->offset+s->size>size)goto fail;if(s->size>max)max=s->size;}
    if(!max||max>4*1024*1024)goto fail;lv.sample_cap=max;lv.au_cap=(size_t)max*5+lv.m.sps_len+lv.m.pps_len+8;
    lv.sample=malloc(max);lv.au=malloc(lv.au_cap);lv.pts=lv_times(lv.m.samples,lv.m.num_samples,lv.m.timescale,lv.m.timescale/25);
    if(!lv.sample||!lv.au||!lv.pts)goto fail;lv.duration=lv.pts[lv.m.num_samples];
    rc=sceSysmoduleLoadModule(SCE_SYSMODULE_AVCDEC);if(rc<0)goto fail;
    SceVideodecQueryInitInfoHwAvcdec init={0};init.size=sizeof init;init.horizontal=lv.aw;init.vertical=lv.ah;init.numOfRefFrames=4;init.numOfStreams=1;
    rc=sceVideodecInitLibrary(SCE_VIDEODEC_TYPE_HW_AVCDEC,&init);if(rc<0)goto fail;lv.lib=1;
    lv.q.horizontal=lv.aw;lv.q.vertical=lv.ah;lv.q.numOfRefFrames=4;
    rc=sceAvcdecQueryDecoderMemSize(SCE_VIDEODEC_TYPE_HW_AVCDEC,&lv.q,&lv.di);if(rc<0)goto fail;
    lv.fb=lv_phys(lv.di.frameMemSize,&lv.fb_id);lv.out=lv_phys((size_t)lv.aw*lv.ah*4,&lv.out_id);if(!lv.fb||!lv.out)goto fail;
    lv.dec.frameBuf.pBuf=lv.fb;lv.dec.frameBuf.size=lv.di.frameMemSize;rc=sceAvcdecCreateDecoder(SCE_VIDEODEC_TYPE_HW_AVCDEC,&lv.dec,&lv.q);if(rc<0)goto fail;lv.decoder=1;
    if(thumbnail)return 1;
    lv.tex=vita2d_create_empty_texture(lv.w,lv.h);if(!lv.tex)goto fail;vita2d_texture_set_filters(lv.tex,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    atomic_store(&lv.stop_audio,0);atomic_store(&lv.audio_pause,1);atomic_store(&lv.audio_seek,-1);
    if(lv.m.has_audio){lv.apts=lv_times(lv.m.audio_samples,lv.m.num_audio_samples,lv.m.audio_timescale,1024);if(lv.apts)lv.audio_thread=start_worker("orbisLocalAudio",lv_audio);}
    lv.anchor=ticks()/1000;log_event("local AVC ready %dx%d aligned=%dx%d duration=%llu audio=%d/%d",lv.w,lv.h,lv.aw,lv.ah,(unsigned long long)lv.duration,lv.m.audio_channels,lv.m.audio_rate);flush_log();return 1;
fail:
    log_event("local AVC open failed rc=%08X",(unsigned)rc);flush_log();lv_close();return 0;
}
static int lv_open(const char *path,uint64_t size){return lv_open_mode(path,size,0);}
static int lv_decode(int index){
    mp4_sample *s=&lv.m.samples[index];if(!lv_read(lv.f,s->offset,lv.sample,s->size))return -1;
    size_t pos=0,off=0;unsigned nal=lv.m.nal_length_size;
    if(index==0||s->keyframe){const unsigned char code[]={0,0,0,1};memcpy(lv.au+pos,code,4);pos+=4;memcpy(lv.au+pos,lv.m.sps,lv.m.sps_len);pos+=lv.m.sps_len;memcpy(lv.au+pos,code,4);pos+=4;memcpy(lv.au+pos,lv.m.pps,lv.m.pps_len);pos+=lv.m.pps_len;}
    while(off+nal<=s->size){uint32_t len=0;for(unsigned j=0;j<nal;j++)len=(len<<8)|lv.sample[off++];if(!len||len>s->size-off||pos+4+len>lv.au_cap)return -1;lv.au[pos++]=0;lv.au[pos++]=0;lv.au[pos++]=0;lv.au[pos++]=1;memcpy(lv.au+pos,lv.sample+off,len);pos+=len;off+=len;}
    if(off!=s->size||!pos)return -1;
    SceAvcdecAu au={0};au.es.pBuf=lv.au;au.es.size=pos;au.pts.upper=au.pts.lower=au.dts.upper=au.dts.lower=0xffffffffu;
    SceAvcdecPicture pic={0};pic.size=sizeof pic;pic.frame.pixelType=SCE_AVCDEC_PIXELFORMAT_RGBA8888;pic.frame.framePitch=lv.aw;pic.frame.frameWidth=lv.aw;pic.frame.frameHeight=lv.ah;pic.frame.opt.rgba.alpha=255;pic.frame.pPicture[0]=lv.out;
    SceAvcdecPicture *pp=&pic;SceAvcdecArrayPicture arr={0};arr.numOfElm=1;arr.pPicture=&pp;
    int rc=sceAvcdecDecode(&lv.dec,&au,&arr);if(index<4)log_event("local AVC sample=%d rc=%08X frames=%d",index,(unsigned)rc,arr.numOfOutput);
    if(rc<0)return -1;if(!arr.numOfOutput)return 0;
    if(lv.thumbnail)return 1;
    vita2d_wait_rendering_done();unsigned char *dst=vita2d_texture_get_datap(lv.tex);unsigned stride=vita2d_texture_get_stride(lv.tex);if(!dst||stride<(unsigned)lv.w*4)return -1;
    for(int y=0;y<lv.h;y++)memcpy(dst+(size_t)y*stride,(unsigned char*)lv.out+(size_t)y*lv.aw*4,(size_t)lv.w*4);
    if(!lv.has_frame){log_event("local AVC first frame %dx%d",lv.w,lv.h);flush_log();lv.has_frame=1;lv.anchor=ticks()/1000-lv.position;if(lv.target<0)atomic_store(&lv.audio_pause,lv.paused);}
    return 1;
}
static void lv_poll(void){
    if(!lv.active||lv.ended)return;uint64_t now=ticks()/1000;
    uint64_t want=lv.has_frame?now-lv.anchor:lv.pts[lv.index<lv.m.num_samples?lv.index:lv.m.num_samples];
    for(int budget=0;budget<2&&lv.index<lv.m.num_samples;budget++){
        if(lv.target<0&&(lv.paused||(lv.has_frame&&lv.pts[lv.index]>want)))break;
        int i=lv.index++;int rc=lv_decode(i);if(rc<0){log_event("local AVC decode failure sample=%d",i);lv.error=lv.ended=1;atomic_store(&lv.audio_pause,1);return;}
        if(lv.target>=0){if(i>=lv.target){lv.target=-1;lv.anchor=ticks()/1000-lv.position;atomic_store(&lv.audio_pause,lv.paused);break;}}
        else lv.position=lv.pts[i];
    }
    if(lv.index>=lv.m.num_samples&&(lv.target>=0||!lv.has_frame||want>=lv.duration)){lv.error=!lv.has_frame;lv.ended=1;lv.position=lv.duration;atomic_store(&lv.audio_pause,1);}
}
static void lv_seek(uint64_t pos){
    if(!lv.active||!lv.decoder||!lv.duration)return;if(pos>=lv.duration)pos=lv.duration-1;
    atomic_store(&lv.audio_pause,1);int dest=lv_find(lv.pts,lv.m.num_samples,pos),key=dest;
    while(key>0&&!lv.m.samples[key].keyframe)key--;
    sceAvcdecDeleteDecoder(&lv.dec);lv.decoder=0;memset(&lv.dec,0,sizeof lv.dec);lv.dec.frameBuf.pBuf=lv.fb;lv.dec.frameBuf.size=lv.di.frameMemSize;
    int rc=sceAvcdecCreateDecoder(SCE_VIDEODEC_TYPE_HW_AVCDEC,&lv.dec,&lv.q);if(rc<0){lv.error=lv.ended=1;return;}
    lv.decoder=1;lv.index=key;lv.target=dest;lv.position=pos;lv.ended=lv.error=0;
    if(lv.apts)atomic_store(&lv.audio_seek,lv_find(lv.apts,lv.m.num_audio_samples,pos));
}
static void lv_input(unsigned p){
    if(p&SCE_CTRL_CROSS){if(lv.ended){lv.paused=0;lv_seek(0);}else {lv.paused=!lv.paused;lv.anchor=ticks()/1000-lv.position;atomic_store(&lv.audio_pause,lv.paused||lv.target>=0||!lv.has_frame);}}
    if(p&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT|SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER)){uint64_t jump=(p&(SCE_CTRL_LTRIGGER|SCE_CTRL_RTRIGGER))?30000:10000;uint64_t to=(p&(SCE_CTRL_LEFT|SCE_CTRL_LTRIGGER))?(lv.position>jump?lv.position-jump:0):lv.position+jump;lv_seek(to);}
}

/* CPU-only small preview; caller serializes this with normal playback. */
static int lv_thumbnail(const char *path,uint64_t size,ArtJob *job){
    if(!lv_open_mode(path,size,1))return 0;
    int ok=0,limit=lv.m.num_samples<48?lv.m.num_samples:48;
    uint64_t until=ticks()+600000;
    for(int i=0;i<limit&&!atomic_load(&media_stop)&&ticks()<until;i++){
        int rc=lv_decode(i);if(rc<0)break;if(!rc)continue;
        unsigned w=lv.w,h=lv.h,m=w>h?w:h,nw=w*192/m,nh=h*192/m;
        if(!nw)nw=1;if(!nh)nh=1;
        unsigned char *p=malloc((size_t)nw*nh*4);if(!p)break;
        for(unsigned y=0;y<nh;y++)for(unsigned x=0;x<nw;x++){
            size_t dst=((size_t)y*nw+x)*4,src=((size_t)(y*h/nh)*lv.aw+x*w/nw)*4;
            memcpy(p+dst,(unsigned char*)lv.out+src,4);p[dst+3]=255;
        }
        job->pixels=p;job->w=nw;job->h=nh;ok=1;break;
    }
    lv_close();return ok;
}
