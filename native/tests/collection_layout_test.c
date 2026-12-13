#include <assert.h>
#include "../src/collection_layout.h"
int main(void){
    for(int scale=100;scale<=110;scale+=5)
        for(int parent_y=54;parent_y<=460;parent_y++)
            for(int p=90;p<=166;p++)
                for(int child=101;child<=141;child+=10){
                    float parent_bottom=parent_y+p*scale/100.f*1.22f;
                    float y=collection_row_y(parent_bottom);
                    float sz=collection_tile_size(y,child*scale/100.f);
                    assert(y>=parent_bottom+15.99f);
                    assert(sz>=0.f);
                    if(y<COLLECTION_BOTTOM-48.f){
                        assert(sz>0.f);
                        assert(y+sz*1.22f<=COLLECTION_BOTTOM-2.99f);
                        assert(y+sz*1.22f<479.f);
                    }
                }
    return 0;
}
