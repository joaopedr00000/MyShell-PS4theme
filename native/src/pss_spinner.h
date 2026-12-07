#pragma once
/* Original uncircled spinner glyphs; 16x16 alpha masks from the video at 4.4s. */
static const unsigned char pss_masks[4][128]={{0,0,0,0,0,0,0,0,4,170,170,170,170,170,169,0,5,220,221,221,220,205,218,0,5,211,0,0,0,0,187,0,5,211,0,0,0,0,171,0,5,212,0,0,0,0,172,0,4,212,0,0,0,0,187,0,4,212,0,0,0,0,172,0,4,212,0,0,0,0,187,0,4,212,0,0,0,0,172,0,4,211,0,0,0,0,188,0,3,212,0,0,17,17,188,0,3,221,238,238,239,239,252,0,3,135,136,136,152,136,135,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,3,0,0,0,0,0,0,0,28,32,0,0,0,0,0,0,141,160,0,0,0,0,0,2,221,229,0,0,0,0,0,9,194,189,16,0,0,0,0,77,112,78,144,0,0,0,0,188,0,26,210,0,0,0,4,230,0,2,218,0,0,0,12,192,0,0,126,80,0,0,126,64,16,0,28,193,0,2,235,0,0,0,5,215,0,10,228,17,17,16,0,189,32,78,255,255,255,255,255,253,144,71,102,103,135,119,102,102,97,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,0,0,0,0,0,0,33,0,0,0,0,80,0,1,202,0,0,0,8,248,0,0,141,161,0,0,143,194,0,0,8,219,16,7,220,16,0,0,0,141,177,126,177,0,0,0,0,8,222,236,16,0,0,0,0,0,190,227,0,0,0,0,0,6,238,235,16,0,0,0,0,125,194,142,177,0,0,0,6,220,32,8,236,16,0,0,93,177,0,0,142,177,0,2,204,32,0,0,8,233,0,0,34,0,0,0,0,97,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
{0,0,0,1,16,0,0,0,0,0,59,238,237,129,0,0,0,8,238,169,157,237,48,0,0,126,194,0,0,126,193,0,3,236,16,0,0,6,232,0,8,228,0,0,0,0,173,16,10,193,0,0,0,0,110,48,11,192,0,0,0,0,78,64,10,192,0,0,0,0,125,48,8,212,0,0,0,0,157,32,3,219,0,0,0,4,234,0,0,142,162,0,0,78,211,0,0,9,238,166,141,237,64,0,0,0,91,238,237,145,0,0,0,0,0,2,48,0,0,0,0,0,0,0,0,0,0,0}};
static vita2d_texture *pss_spinner[4];
static void pss_spinner_load(void){
    unsigned char rgba[1024];
    for(int k=0;k<4;k++){
        for(int i=0;i<256;i++){unsigned a=(pss_masks[k][i/2]>>(i%2?0:4))&15;rgba[4*i]=rgba[4*i+1]=rgba[4*i+2]=255;rgba[4*i+3]=a*17;}
        ArtJob j={0};j.w=j.h=16;j.pixels=rgba;pss_spinner[k]=upload_art(&j);
        if(pss_spinner[k])vita2d_texture_set_filters(pss_spinner[k],SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    }
    log_event("PSS spinner masks=%d%d%d%d",!!pss_spinner[0],!!pss_spinner[1],!!pss_spinner[2],!!pss_spinner[3]);
}
static void pss_spinner_free(void){for(int i=0;i<4;i++)if(pss_spinner[i]){vita2d_free_texture(pss_spinner[i]);pss_spinner[i]=NULL;}}
static void pss_spinner_draw(float age){
    static const float offsets[]={0.f,.15f,.31f,.48f};
    for(int i=0;i<4;i++){
        float t=age-offsets[i],scale=1.f,rad=0.f;int shape=i;
        if(t<=0)continue;
        if(t<.46f){float p=smooth01(t/.46f);scale=p;rad=(1-p)*1.5707963f;}
        else if(t>=1.65f){
            float elapsed=t-1.65f;int cycle=(int)(elapsed/2.2f);
            float p=fmodf(elapsed,2.2f);
            if(i==1&&cycle%2)shape=2;
            if(p<.55f){float q=smooth01(p/.55f);scale=1-q;rad=q*1.5707963f;}
            else if(p<1.05f){float q=smooth01((p-.55f)/.50f);scale=q;rad=(q-1)*1.5707963f;if(i==1)shape=cycle%2?1:2;}
            else if(i==1)shape=cycle%2?1:2;
        }
        if(scale<.008f)continue;
        vita2d_texture *tex=pss_spinner[shape];if(!tex)continue;
        float x=418.f+(i%2)*17.f,y=264.f+(i/2)*17.f;
        vita2d_draw_texture_tint_scale_rotate(tex,x,y+ui_y,scale,scale,rad,opacity(WHITE));
    }
}
