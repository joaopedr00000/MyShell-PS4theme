#pragma once
/* Framebuffer coordinates, shared with host regression tests. */
#define COLLECTION_BOTTOM 468.f
static inline float collection_row_y(float parent_bottom){
    float y=parent_bottom+16.f;
    return y>282.f?y:282.f;
}
static inline float collection_tile_size(float y,float desired){
    /* Tile + 22% Start strip + 3 px rounding tolerance. */
    float available=(COLLECTION_BOTTOM-y-3.f)/1.22f;
    if(available<0.f)return 0.f;
    return desired<available?desired:available;
}
