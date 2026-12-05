#pragma once
static FILE *mj_file;
static vita2d_texture *mj_tex;
static int mj_active,mj_paused,mj_end;
static uint32_t mj_rate,mj_start,mj_endpos,mj_pos;
static uint64_t mj_due;
static int mj_read32(FILE *f,uint32_t *v){unsigned char b[4];if(fread(b,1,4,f)!=4)return 0;*v=u32(b);return 1;}
static void mj_close(void){if(mj_file){fclose(mj_file);mj_file=NULL;}if(mj_tex){vita2d_wait_rendering_done();vita2d_free_texture(mj_tex);mj_tex=NULL;}mj_active=mj_paused=mj_end=0;}
static int mj_open(const char *path){
    mj_close();mj_file=fopen(path,"rb");if(!mj_file)return 0;
    unsigned char h[12];uint32_t size;long end;
    if(fseek(mj_file,0,SEEK_END)||(end=ftell(mj_file))<12||end>0x7fffffff||fseek(mj_file,0,SEEK_SET)||fread(h,1,12,mj_file)!=12||memcmp(h,"RIFF",4)||memcmp(h+8,"AVI ",4))goto fail;
    mj_rate=66667;mj_start=mj_endpos=0;int valid=0;
    for(uint32_t p=12;p+8<=(uint32_t)end;){if(fseek(mj_file,p,SEEK_SET)||fread(h,1,8,mj_file)!=8)goto fail;size=u32(h+4);if(size>(uint32_t)end-p-8)goto fail;
        if(!memcmp(h,"LIST",4)&&size>=4){if(fread(h+8,1,4,mj_file)!=4)goto fail;
            if(!memcmp(h+8,"hdrl",4)){uint32_t q=p+12,lim=p+8+size;for(;q+8<=lim;){if(fseek(mj_file,q,SEEK_SET)||fread(h,1,8,mj_file)!=8)goto fail;uint32_t n=u32(h+4);if(n>lim-q-8)goto fail;
                if(!memcmp(h,"avih",4)&&n>=4){uint32_t v;if(mj_read32(mj_file,&v)&&v>=33333&&v<=1000000)mj_rate=v;}
                if(!memcmp(h,"LIST",4)&&n>=4){if(fread(h+8,1,4,mj_file)!=4)goto fail;if(!memcmp(h+8,"strl",4)){uint32_t z=q+12,zend=q+8+n;for(;z+8<=zend;){if(fseek(mj_file,z,SEEK_SET)||fread(h,1,8,mj_file)!=8)goto fail;uint32_t a=u32(h+4);if(a>zend-z-8)goto fail;if(!memcmp(h,"strh",4)&&a>=8){if(fread(h,1,8,mj_file)!=8)goto fail;if(!memcmp(h,"vidsMJPG",8))valid=1;}z+=8+a+(a&1);}}}q+=8+n+(n&1);}}
            else if(!memcmp(h+8,"movi",4)){mj_start=p+12;mj_endpos=p+8+size;break;}
        }p+=8+size+(size&1);
    }
    if(!valid||!mj_start)goto fail;mj_pos=mj_start;mj_due=ticks();mj_active=1;return 1;
fail:mj_close();return 0;
}
static unsigned char *mj_decode(unsigned char *data,unsigned n,unsigned *w,unsigned *h){
    JpegWork *j=calloc(1,sizeof *j);if(!j)return NULL;unsigned char *out=NULL;
    j->c.err=jpeg_std_error(&j->err.base);j->err.base.error_exit=jpeg_fail;if(setjmp(j->err.jump))goto done;
    jpeg_create_decompress(&j->c);j->created=1;jpeg_mem_src(&j->c,data,n);jpeg_read_header(&j->c,TRUE);
    if(j->c.image_width>640||j->c.image_height>480||!j->c.image_width||!j->c.image_height)goto done;
    j->c.out_color_space=JCS_RGB;jpeg_start_decompress(&j->c);*w=j->c.output_width;*h=j->c.output_height;
    j->pixels=malloc((size_t)*w**h*4);j->row=malloc(*w*3);if(!j->pixels||!j->row)goto done;
    while(j->c.output_scanline<*h){unsigned y=j->c.output_scanline;JSAMPROW row=j->row;if(jpeg_read_scanlines(&j->c,&row,1)!=1)goto done;unsigned char *p=j->pixels+(size_t)y**w*4;for(unsigned x=0;x<*w;x++){p[x*4]=row[x*3];p[x*4+1]=row[x*3+1];p[x*4+2]=row[x*3+2];p[x*4+3]=255;}}
    jpeg_finish_decompress(&j->c);out=j->pixels;j->pixels=NULL;
done:if(j->created)jpeg_destroy_decompress(&j->c);free(j->row);free(j->pixels);free(j);return out;
}
static void mj_poll(void){
    if(!mj_active||mj_paused||mj_end||ticks()<mj_due)return;
    unsigned char h[8];for(int i=0;i<64&&mj_pos+8<=mj_endpos;i++){
        if(fseek(mj_file,mj_pos,SEEK_SET)||fread(h,1,8,mj_file)!=8)break;uint32_t n=u32(h+4);
        if(n>mj_endpos-mj_pos-8)break;
        if(!memcmp(h,"LIST",4)&&n>=4){mj_pos+=12;continue;}mj_pos+=8+n+(n&1);
        if((h[2]!='d'||(h[3]!='c'&&h[3]!='b'))||n<4||n>512*1024)continue;
        unsigned char *b=malloc(n);if(!b)break;if(fread(b,1,n,mj_file)!=n){free(b);break;}
        ArtJob a={0};a.pixels=mj_decode(b,n,&a.w,&a.h);free(b);if(!a.pixels)break;
        if(!mj_tex){mj_tex=upload_art(&a);log_event("gallery MJPEG first frame %ux%u",a.w,a.h);flush_log();}
        else if(vita2d_texture_get_width(mj_tex)==a.w&&vita2d_texture_get_height(mj_tex)==a.h){unsigned char *d=vita2d_texture_get_datap(mj_tex);unsigned st=vita2d_texture_get_stride(mj_tex);if(d&&st>=a.w*4)for(unsigned y=0;y<a.h;y++)memcpy(d+y*st,a.pixels+(size_t)y*a.w*4,a.w*4);}
        free(a.pixels);if(!mj_tex)break;mj_due=ticks()+mj_rate;return;
    }mj_end=1;log_event("gallery MJPEG end");
}
static void mj_input(unsigned p){if(p&SCE_CTRL_CROSS){if(mj_end){mj_pos=mj_start;mj_end=0;}else mj_paused=!mj_paused;mj_due=ticks();}if(p&SCE_CTRL_LEFT){mj_pos=mj_start;mj_end=0;mj_due=ticks();}}
static void mj_draw(void){if(mj_tex)fit_art(mj_tex,0,0,960,544,0);else centered(480,270,.9,WHITE,"Please wait...");if(mj_end)centered(480,430,.85,WHITE,"X: Retry");}
