#pragma once
/* Physical framebuffer and layout coordinates stay 960x544. Scale PGF metrics
 * and draws together; default is bit-for-bit the original scale. */
static int gfx_scale=100, gfx_msaa=0, gfx_active=0, gfx_trial=0;
#define GFX_CFG DATA "/graphics.cfg"
#define GFX_TRIAL DATA "/graphics.pending"
static float gfx_factor(void){return gfx_scale/100.f;}
static float gfx_font_scale(float s){return s*gfx_factor();}
static float gfx_size(float s){return s*gfx_factor();}
static float gfx_row(void){return gfx_size(43.f);}
#define vita2d_pgf_draw_text(f,x,y,c,s,t) vita2d_pgf_draw_text((f),(x),(y),(c),gfx_font_scale(s),(t))
#define vita2d_pgf_text_width(f,s,t) vita2d_pgf_text_width((f),gfx_font_scale(s),(t))
#define vita2d_pgf_text_height(f,s,t) vita2d_pgf_text_height((f),gfx_font_scale(s),(t))
#define vita2d_pgf_text_dimensions(f,s,t,w,h) vita2d_pgf_text_dimensions((f),gfx_font_scale(s),(t),(w),(h))
static int gfx_save(void){
    FILE *f=fopen(GFX_CFG,"w");if(!f)return 0;
    int ok=fprintf(f,"%d %d\n",gfx_scale,gfx_msaa)>0;
    return fclose(f)==0&&ok;
}
static void gfx_load(void){
    FILE *f=fopen(GFX_CFG,"r");
    if(f){int s,m;if(fscanf(f,"%d %d",&s,&m)==2){if(s==100||s==105||s==110)gfx_scale=s;gfx_msaa=m==1;}fclose(f);}
    SceIoStat st;
    if(sceIoGetstat(GFX_TRIAL,&st)>=0){
        /* Previous enhanced startup did not complete. Do not retry GXM in
         * the same process after a potentially partial initialization. */
        gfx_msaa=0;if(gfx_save())sceIoRemove(GFX_TRIAL);
    }
    if(gfx_msaa){
        f=fopen(GFX_TRIAL,"w");
        if(f){int ok=fputc('1',f)!=EOF;ok=fclose(f)==0&&ok;gfx_active=gfx_trial=ok;}
        if(!gfx_active)gfx_msaa=0;
    }
}
static void gfx_confirm(void){if(gfx_trial){sceIoRemove(GFX_TRIAL);gfx_trial=0;}}
static void gfx_step_scale(int dir){
    int old=gfx_scale;
    gfx_scale=dir>0?(gfx_scale==110?100:gfx_scale+5):(gfx_scale==100?110:gfx_scale-5);
    if(!gfx_save())gfx_scale=old;
}
static void gfx_toggle_aa(void){
    int old=gfx_msaa;gfx_msaa=!gfx_msaa;if(!gfx_save())gfx_msaa=old;
}
