/* 1.7: the PS menu's picture, built from layers. Plain C with no Vita
 * calls: the kernel plugin uses it, and so does the Mac preview
 * (../plugin/test/menu_preview.c), so what is previewed is what is drawn.
 *
 *   background  the game's last frame, shrunk to a 120 x 68 grid by
 *               averaging, blurred, darkened (ml_grid_*), stretched back
 *               with bilinear filtering; black if it could not be read
 *   icon        128 x 128, premultiplied A8B8G8R8, a circle
 *   L           the name and the three rows (rows not highlighted)
 *   F           the three rows, highlighted
 * L and F hold two bytes a pixel: alpha, then grey premultiplied by alpha
 * (everything in them is black, white or grey). The highlighted row comes
 * from F, the rest from L. */
#ifndef MENU_LAYERS_H
#define MENU_LAYERS_H
#include <stdint.h>

/* Row y of L or F (unpacked). The kernel plugin defines these before
 * including this file, to unpack one row at a time from the compressed
 * art (1.11: unpacked whole, L and F needed 1.2 MB at a PS press, more
 * than FAKE-08 leaves free). */
#ifndef ML_L_ROW
#define ML_L_ROW(L, y) ((L) + ((y) - ML_L_Y0) * ML_W * 2)
#endif
#ifndef ML_F_ROW
#define ML_F_ROW(F, y) ((F) + ((y) - ML_F_Y0) * ML_W * 2)
#endif
/* Where ml_compose writes row y (the kernel plugin's half-size screen:
 * two rows at a time into a strip, then shrunk). */
#ifndef ML_DST_ROW
#define ML_DST_ROW(fb, y) ((fb) + (y) * ML_W)
#endif

#define ML_W 960
#define ML_H 544
/* layout (the plugin draws to the same numbers: hide_livearea.h) */
#define ML_ICON_X 416
#define ML_ICON_Y 50
#define ML_ICON_S 128
#define ML_NAME_Y 188 /* 40 high, baseline at +29 */
#define ML_NAME_H 40
#define ML_ROW_Y0 248 /* rows 68 high, 84 apart: 248, 332, 416 */
#define ML_ROW_H 68
#define ML_ROW_STEP 84
#define ML_ROWS 3
#define ML_LABEL_DY 14 /* label strip 40 high at row + 14, baseline at +28 */
/* 1.2.0: the minimal style (ml_style 1, ps_menu=2): the three items side
 * by side in one row between two lines, button hints below, no icon or
 * name. All inside the bands below, so L and F keep their size. */
#define ML_MIN_TITLE_Y 219 /* "Game paused": strip 40 high, baseline at 248 */
#define ML_MIN_BOX_Y 280 /* the highlight box: 44 high */
#define ML_MIN_BOX_H 44
#define ML_MIN_LABEL_DY 1 /* label strip at box + 1: baseline at 309 (capitals centred) */
#define ML_MIN_LINE_Y0 196
#define ML_MIN_LINE_Y1 348
#define ML_MIN_HINT_Y 481 /* hint strip 32 high, baseline at 505 */
#define ML_MIN_HINT_H 32
/* the bands L and F cover */
#define ML_L_Y0 ML_NAME_Y
#define ML_L_H (520 - ML_L_Y0) /* to 520 (1.2.0: the minimal style's hints; was 488) */
#define ML_F_Y0 (ML_ROW_Y0 - 4)
#define ML_F_H (2 * ML_ROW_STEP + ML_ROW_H + 8) /* 244 .. 488 */
#define ML_L_BYTES (ML_W * ML_L_H * 2)
#define ML_F_BYTES (ML_W * ML_F_H * 2)
#define ML_ICON_BYTES (ML_ICON_S * ML_ICON_S * 4)
/* background */
#define ML_GW 120
#define ML_GH 68
#define ML_CELL 8
#define ML_DARK 79 /* of 256: blur, brightness -17 %, black at 63 % (the XD design) */

static inline int ml_row_top(int r) { return ML_ROW_Y0 + r * ML_ROW_STEP; }

/* The items' boxes: rows (style 0, from x0 .. x1) or one row (style 1,
 * each its own span, set by the plugin). */
static int ml_style;
static int ml_orbis,ml_orbis_phase;
static int ml_orbis_progress=256,ml_orbis_clock,orb_alpha=256;
static int ml_ix[ML_ROWS][2];
static inline int ml_item_top(int r) { return ml_style ? ML_MIN_BOX_Y : ml_row_top(r); }
static inline int ml_item_h(void) { return ml_style ? ML_MIN_BOX_H : ML_ROW_H; }

/* ---- background grid: sums of 8 samples a cell, from up to two source
 * rows a grid row; sums is ML_GW * ML_GH * 3 uint16. */
static inline uint32_t ml_rgb(uint32_t v, int fmt10) {
  if (fmt10) /* A2B10G10R10: R in bits 0-9, G 10-19, B 20-29 */
    return ((v >> 2) & 0xFF) | (((v >> 12) & 0xFF) << 8) | (((v >> 22) & 0xFF) << 16);
  return v & 0xFFFFFF; /* A8B8G8R8: R in the low byte */
}

/* The two source rows sampled for grid row gy of a frame h high. */
static inline int ml_src_row(int gy, int k, int h) {
  return ((gy * ML_CELL + 2 + 4 * k) * h) / ML_H;
}

/* Adds 4 samples a cell of one source row (w wide) into grid row gy. */
static inline void ml_grid_add(uint16_t *sums, int gy, const uint32_t *row, int w, int fmt10) {
  uint16_t *g = sums + gy * ML_GW * 3;
  for (int gx = 0; gx < ML_GW; gx++)
    for (int k = 0; k < 4; k++) {
      uint32_t c = ml_rgb(row[((gx * ML_CELL + 1 + 2 * k) * w) / ML_W], fmt10);
      g[gx * 3] += c & 0xFF;
      g[gx * 3 + 1] += (c >> 8) & 0xFF;
      g[gx * 3 + 2] += (c >> 16) & 0xFF;
    }
}

/* Averages (8 samples a cell), blurs twice with a 3 x 3 box, darkens:
 * out is ML_GW * ML_GH * 3 bytes; tmp the same size. */
static inline void ml_grid_finish(const uint16_t *sums, uint8_t *out, uint8_t *tmp) {
  for (int i = 0; i < ML_GW * ML_GH * 3; i++)
    out[i] = (uint8_t)((sums[i] + 4) >> 3);
  for (int pass = 0; pass < 2; pass++) {
    for (int y = 0; y < ML_GH; y++)
      for (int x = 0; x < ML_GW; x++)
        for (int c = 0; c < 3; c++) {
          int s = 0, n = 0;
          for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
              int yy = y + dy, xx = x + dx;
              if (yy < 0 || yy >= ML_GH || xx < 0 || xx >= ML_GW)
                continue;
              s += out[(yy * ML_GW + xx) * 3 + c];
              n++;
            }
          tmp[(y * ML_GW + x) * 3 + c] = (uint8_t)((s + n / 2) / n);
        }
    for (int i = 0; i < ML_GW * ML_GH * 3; i++)
      out[i] = tmp[i];
  }
  for (int i = 0; i < ML_GW * ML_GH * 3; i++)
    out[i] = (uint8_t)((out[i] * ML_DARK) >> 8);
}

/* ---- compose screen rows [y0, y1) into fb, and into fb2 too unless NULL
 * (A8B8G8R8, ML_W pitch). grid NULL: black. focus: the highlighted row
 * (from F), -1 none. Each row is built in `row` (ML_W pixels of ordinary
 * memory) and then copied out whole: the screens are in video memory,
 * which is slow to read back (1.7-dev1/1.8-dev1 built them in place: 356
 * ms for the screen on the Vita). The background is stretched in two
 * steps: between two grid rows once a screen row, then along it from a
 * table. */
static inline unsigned ml_div255(unsigned v) { return (v + 128 + ((v + 128) >> 8)) >> 8; }

static inline uint32_t ml_over_la(uint32_t px, const uint8_t *la) {
  unsigned a = la[0], g = la[1];
  if (!a)
    return px;
  if (a == 255)
    return 0xFF000000u | g * 0x010101u;
  unsigned ia = 255 - a;
  unsigned r = ml_div255((px & 0xFF) * ia) + g, gg = ml_div255(((px >> 8) & 0xFF) * ia) + g,
           b = ml_div255(((px >> 16) & 0xFF) * ia) + g;
  if (r > 255) r = 255;
  if (gg > 255) gg = 255;
  if (b > 255) b = 255;
  return 0xFF000000u | (b << 16) | (gg << 8) | r;
}

static inline uint32_t ml_over_argb(uint32_t px, uint32_t s) {
  unsigned a = s >> 24;
  if (!a)
    return px;
  if (a == 255)
    return s;
  unsigned ia = 255 - a, out = 0xFF000000u;
  for (int sh = 0; sh < 24; sh += 8) {
    unsigned c = ml_div255(((px >> sh) & 0xFF) * ia) + ((s >> sh) & 0xFF);
    out |= (c > 255 ? 255 : c) << sh;
  }
  return out;
}


/* PS4-inspired layout derived from supplied video. Integer-only kernel
 * compositor. The upstream RLE bands are used as a small text atlas. */
static inline uint32_t orb_blend(uint32_t a,uint32_t b,int t){
  if(t>=256)return b;if(t<=0)return a;
  unsigned rr=((a&255)*(256-t)+(b&255)*t)>>8;
  unsigned gg=(((a>>8)&255)*(256-t)+((b>>8)&255)*t)>>8;
  unsigned bb=(((a>>16)&255)*(256-t)+((b>>16)&255)*t)>>8;
  return 0xff000000u|(bb<<16)|(gg<<8)|rr;
}
static inline void orb_rect(uint32_t *row,int xa,int xb,int y,int x,int top,int w,int h,uint32_t c){
  if(y<top||y>=top+h)return;int a=x>xa?x:xa,b=x+w<xb?x+w:xb;for(int j=a;j<b;j++)row[j]=orb_blend(row[j],c,orb_alpha);
}
static inline void orb_border(uint32_t *row,int xa,int xb,int y,int x,int top,int w,int h,int selected){
  uint32_t c=selected?0xfff0eee7u:0xffa58a72u;int z=selected?2:1;
  orb_rect(row,xa,xb,y,x,top,w,z,c);orb_rect(row,xa,xb,y,x,top+h-z,w,z,c);
  orb_rect(row,xa,xb,y,x,top,z,h,c);orb_rect(row,xa,xb,y,x+w-z,top,z,h,c);
}
static inline void orb_text(uint32_t *row,int xa,int xb,int y,int top,int center,int width,int slot,const uint8_t *L){
  if(y<top||y>=top+32)return;
  const uint8_t *p=ML_L_ROW(L,ML_L_Y0+slot*32+y-top);
  int a=center-width/2,b=a+width;
  for(int x=a>xa?a:xa;x<b&&x<xb;x++){
    int sx=x-center+240;if(sx>=0&&sx<480)row[x]=orb_blend(row[x],ml_over_la(row[x],p+sx*2),orb_alpha);
  }
}
static inline void orb_text_left(uint32_t *row,int xa,int xb,int y,int top,int left,int width,int slot,const uint8_t *L){
  if(y<top||y>=top+32)return;
  const uint8_t *p=ML_L_ROW(L,ML_L_Y0+slot*32+y-top);
  for(int x=left>xa?left:xa;x<left+width&&x<xb;x++)row[x]=orb_blend(row[x],ml_over_la(row[x],p+(x-left)*2),orb_alpha);
}
static inline void orb_icon(uint32_t *row,int xa,int xb,int y,int x,int top,int size,const uint32_t *icon){
  if(!icon||y<top||y>=top+size)return;
  for(int j=x>xa?x:xa;j<x+size&&j<xb;j++)
    row[j]=orb_blend(row[j],ml_over_argb(row[j],icon[(y-top)*128/size*128+(j-x)*128/size]),orb_alpha);
}
/* Alpha masks of close symbol and resume/power-style reference icons.
 * 16x16, packed hex coverage; no dynamic allocations. */
static const char orb_glyphs[3][257]={
"00000000000000000000038ba820000000019eb8bf322000001bd400c90bc100007d2008e16eda0001d7003e61e74f3002e300bb09d11d6003e305e33f501c7002e41d80bb002e5000aa8d16e3006e10003ef51d8003e7000006a09d227ea000000002ddcdc70000000000255410000000000000000000000000000000000000",
"00000000000000000000006ddeeeed50000002fffffffff1000004fffffffff4000003fd5fff5ef4002437ffafffaff406fffffffffffff40dffffffffc29ff40effffffffb9fff40ef4bff59fffffd00efeffffffd898200effcffcff8000000efd2326ff8000000dfffcdfff80000005fffffffc2000000025555540000000",
"000000000000000000000007500000000000000ea00000000000200da01100000008f50ea0be3000008f801ea03df20003f9001ea001ec000af1001ea0006f300db0001c80003f600db0000110003f700bd0000000004f4005f500000000be0000cf40000008f500001cfa4236df700000007effffc400000000003552000000"
};
static inline void orb_glyph(uint32_t *row,int xa,int xb,int y,int top,int x,int n){
  if(y<top||y>=top+24)return;
  for(int j=x>xa?x:xa;j<x+24&&j<xb;j++){
    unsigned c=orb_glyphs[n][(y-top)*16/24*16+(j-x)*16/24],a=(c<='9'?c-'0':c-'a'+10)*17;
    uint8_t p[2]={(uint8_t)a,(uint8_t)a};row[j]=ml_over_la(row[j],p);
  }
}
static inline void orb_draw(uint32_t *row,int xa,int xb,int y,const uint8_t *L,const uint32_t *icon,int focus){
  int t=ml_orbis_progress;
  orb_alpha=256;
  if(!ml_orbis_phase){
    int dx=-279*(256-t)/256;
    orb_rect(row,xa,xb,y,dx,0,279,544,0xff571d12u);
    orb_rect(row,xa,xb,y,278+dx,0,1,544,0xff360d05u);
    orb_text_left(row,xa,xb,y,27,48+dx,222,0,L);
    orb_rect(row,xa,xb,y,dx,68,279,1,0xff826b50u);
    const int ys[3]={74,126,222};
    for(int r=0;r<3;r++){
      if(focus==r)orb_border(row,xa,xb,y,49+dx,ys[r],219,44,1);
      orb_glyph(row,xa,xb,y,ys[r]+10,57+dx,r);
      orb_text_left(row,xa,xb,y,ys[r]+6,97+dx,165,r+1,L);
    }
    orb_icon(row,xa,xb,y,55+dx,176,34,icon);orb_text_left(row,xa,xb,y,177,97+dx,165,8,L);
    orb_rect(row,xa,xb,y,55+dx,214,207,1,0xff826b50u);
    orb_rect(row,xa,xb,y,dx,488,279,1,0xff826b50u);
  }else{
    int fade=ml_orbis_phase==1?t:256;
    for(int x=xa;x<xb;x++){
      unsigned r=33-(unsigned)(y*15/544)-(unsigned)(x*3/960),g=63-(unsigned)(y*22/544)-(unsigned)(x*7/960),b=156-(unsigned)(y*20/544)-(unsigned)(x*11/960);
      row[x]=orb_blend(row[x],0xff000000u|(b<<16)|(g<<8)|r,fade);
    }
    orb_alpha=ml_orbis_phase==1?(t>64?(t-64)*256/192:0):256-t;
    orb_text_left(row,xa,xb,y,27,54,220,1,L);
    if(ml_orbis_phase==1||t<256){
      orb_border(row,xa,xb,y,270,413,195,35,focus==0);orb_border(row,xa,xb,y,494,413,198,35,focus==1);
      orb_text(row,xa,xb,y,414,367,182,5,L);orb_text(row,xa,xb,y,414,593,182,6,L);
    }
    orb_alpha=ml_orbis_phase==1?fade:256;
    orb_rect(row,xa,xb,y,0,68,960,1,0xff9c805au);
    orb_icon(row,xa,xb,y,150,214,64,icon);
    orb_text_left(row,xa,xb,y,231,224,480,8,L);
    orb_rect(row,xa,xb,y,219,284,596,1,0xff9c805au);
    orb_rect(row,xa,xb,y,0,476,960,1,0xff9c805au);
    if(ml_orbis_phase==1)orb_text(row,xa,xb,y,132,480,480,4,L);
    else{
      orb_alpha=256-t;orb_text(row,xa,xb,y,132,480,480,4,L);
      orb_alpha=t;orb_text(row,xa,xb,y,132,510,480,7,L);
      /* Small rotating/fading PlayStation-style geometric activity marks,
         not a fake percentage. Render only in the existing message band. */
      for(int j=0;j<3;j++){
        int f=(ml_orbis_clock+j*85)&255,x=333+j*13,cy=143-(f*8/256),rr=2+f*3/256;
        orb_alpha=(256-f)*t/256;
        for(int yy=-rr;yy<=rr;yy++){
          int xx=rr-(yy<0?-yy:yy);
          orb_rect(row,xa,xb,y,x-xx,cy+yy,1,1,0xfff0eee7u);
          orb_rect(row,xa,xb,y,x+xx,cy+yy,1,1,0xfff0eee7u);
        }
      }
    }
  }
  orb_alpha=256;
}

/* the background row cache (below): cleared for each new picture */
static int ml_bg_y = -1;
static void *ml_xinit; /* the scratch ml_compose's tables were made in */
/* Before drawing from a new frame, or in new working memory: 1.11-dev15
 * to dev21 got working memory at each press, often at the same address,
 * so the tables were thought made and read from fresh memory (the
 * background smeared into horizontal streaks). */
static inline void ml_bg_reset(void) {
  ml_bg_y = -1;
  ml_xinit = 0;
}

/* ml_compose's working memory, given by the caller (the kernel plugin keeps
 * its fixed memory small: 1.8-dev2 had these as 7.4 KB of statics). */
#define ML_SCRATCH_BYTES (ML_W * 4 * 2 + ML_W * 2 + ML_GW * 3 * 2 + ML_W)

/* Columns xa .. xb - 1 only (a highlight move: the rows' width). */
static inline void ml_compose(uint32_t *fb, uint32_t *fb2, int y0, int y1, int xa, int xb, const uint8_t *grid,
                              const uint8_t *L, const uint8_t *F, const uint32_t *icon, int focus, void *scratch) {
  if (xa < 0)
    xa = 0;
  if (xb > ML_W)
    xb = ML_W;
  uint32_t *row = (uint32_t *)scratch, *bg = row + ML_W;
  uint16_t *xf = (uint16_t *)(bg + ML_W), *vr = xf + ML_W;
  uint8_t *xg = (uint8_t *)(vr + ML_GW * 3);
  if (ml_xinit != scratch) {
    for (int x = 0; x < ML_W; x++) {
      int u = (x * 2 + 1) * 16 - 128; /* in 1/256 of a cell, from cell centres */
      int gx = u >> 8, fx = u & 255;
      if (u < 0) { gx = 0; fx = 0; }
      if (gx >= ML_GW - 1) { gx = ML_GW - 2; fx = 256; }
      xg[x] = (uint8_t)gx;
      xf[x] = (uint16_t)fx;
    }
    ml_xinit = scratch;
  }
  for (int y = y0; y < y1; y++) {
    if (grid) {
      /* the background, once per 2 x 2 pixels (it is a blur: no visible
       * difference), kept for the next row */
      static const uint8_t *bg_grid;
      int ye = y & ~1;
      if (ye != ml_bg_y || grid != bg_grid) {
        int v = (ye * 2 + 2) * 16 - 128; /* the 2-row block's centre */
        int gy = v >> 8, fy = v & 255;
        if (v < 0) { gy = 0; fy = 0; }
        if (gy >= ML_GH - 1) { gy = ML_GH - 2; fy = 256; }
        const uint8_t *g0 = grid + gy * ML_GW * 3, *g1 = g0 + ML_GW * 3;
        /* vr: between the two grid rows, x 256 */
        for (int i = 0; i < ML_GW * 3; i++)
          vr[i] = (uint16_t)(g0[i] * (256 - fy) + g1[i] * fy);
        for (int x = 0; x < ML_W; x += 2) {
          const uint16_t *p = vr + xg[x + 1] * 3;
          unsigned f = xf[x + 1], nf = 256 - f;
          unsigned r = (p[0] * nf + p[3] * f) >> 16, g = (p[1] * nf + p[4] * f) >> 16,
                   b = (p[2] * nf + p[5] * f) >> 16;
          bg[x] = bg[x + 1] = 0xFF000000u | (b << 16) | (g << 8) | r;
        }
        ml_bg_y = ye;
        bg_grid = grid;
      }
      for (int x = xa; x < xb; x++)
        row[x] = bg[x];
    } else {
      for (int x = xa; x < xb; x++)
        row[x] = 0xFF000000u;
    }
    if(ml_orbis){
      orb_draw(row,xa,xb,y,L,icon,focus);
      uint32_t *d=ML_DST_ROW(fb,y),*d2=fb2?ML_DST_ROW(fb2,y):0;
      for(int x=xa;x<xb;x++){d[x]=row[x];if(d2)d2[x]=row[x];}
      continue;
    }
    if (icon && y >= ML_ICON_Y && y < ML_ICON_Y + ML_ICON_S) {
      const uint32_t *s = icon + (y - ML_ICON_Y) * ML_ICON_S;
      for (int x = 0; x < ML_ICON_S; x++)
        if (ML_ICON_X + x >= xa && ML_ICON_X + x < xb)
          row[ML_ICON_X + x] = ml_over_argb(row[ML_ICON_X + x], s[x]);
    }
    const uint8_t *la = 0, *lf = 0;
    int fa = 0, fb_ = 0; /* style 1: F only in the focused box's columns */
    if (focus >= 0 && F && y >= ml_item_top(focus) - 4 && y < ml_item_top(focus) + ml_item_h() + 4 &&
        y >= ML_F_Y0 && y < ML_F_Y0 + ML_F_H) {
      if (!ml_style) {
        la = ML_F_ROW(F, y);
      } else {
        fa = ml_ix[focus][0] - 4;
        fb_ = ml_ix[focus][1] + 4;
        lf = ML_F_ROW(F, y);
      }
    }
    if (!la && L && y >= ML_L_Y0 && y < ML_L_Y0 + ML_L_H)
      la = ML_L_ROW(L, y);
    for (int x = xa; x < xb; x++) {
      const uint8_t *p = lf && x >= fa && x < fb_ ? lf + x * 2 : la ? la + x * 2 : 0;
      if (p && p[0])
        row[x] = ml_over_la(row[x], p);
    }
    uint32_t *d = ML_DST_ROW(fb, y), *d2 = fb2 ? ML_DST_ROW(fb2, y) : 0;
    for (int x = xa; x < xb; x++)
      d[x] = row[x];
    if (d2)
      for (int x = xa; x < xb; x++)
        d2[x] = row[x];
  }
}

/* The item at screen (x, y), or -1; rows span x0 .. x1 (style 0). Style 1:
 * the box's columns, and a little above and below it (a finger). */
static inline int ml_hit(int x, int y, int x0, int x1) {
  if(ml_orbis){
    if(ml_orbis_phase==2)return -1;
    if(ml_orbis_phase==1){if(y>=413&&y<448){if(x>=270&&x<465)return 0;if(x>=494&&x<692)return 1;}return -1;}
    if(x<49||x>=268)return -1;
    if(y>=74&&y<118)return 0;if(y>=126&&y<170)return 1;if(y>=222&&y<266)return 2;return -1;
  }
  if (ml_style) {
    if (y < ML_MIN_BOX_Y - 20 || y >= ML_MIN_BOX_Y + ML_MIN_BOX_H + 20)
      return -1;
    for (int r = 0; r < ML_ROWS; r++)
      if (x >= ml_ix[r][0] && x < ml_ix[r][1])
        return r;
    return -1;
  }
  if (x < x0 || x >= x1)
    return -1;
  for (int r = 0; r < ML_ROWS; r++)
    if (y >= ml_row_top(r) && y < ml_row_top(r) + ML_ROW_H)
      return r;
  return -1;
}
#endif
