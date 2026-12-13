#pragma once
/* Launcher-owned folders: exact title IDs, no changes to installed applications or shell DB. */
static int folder_owner[MAX_APPS];
static void folder_reindex(void){for(int i=0;i<MAX_APPS;i++)folder_owner[i]=-1;for(int f=0;f<folder_n;f++)for(int j=0;j<folders[f].n;j++){int ix=find_app(folders[f].ids[j]);if(ix>=0&&folder_owner[ix]<0)folder_owner[ix]=f;}}
static int folder_of(int ix){return ix>=0&&ix<count?folder_owner[ix]:-1;}
/* Known ID matches first, exact normalized installed titles second for forks.
 * Source: Brewology VPK metadata, GameBrew, upstream VitaIPTV and VitaDB listing.
 * Not a network catalog; no app is downloaded and no absent service is shown. */
static int tv_match(const App *a){
    static const char *const ids[]={"VTUB00001","GRVA00024","TWTC00001","LVTW00001","VIPTV0001","SWITCHFIN","GMCA00001","VPLEX0001"};
    static const char *const names[]={"youtube","vitube","vitatube","vivotube","tubevita","netstream","twitch","twitchvita","twitchonvita","livevita","vitaiptv","switchfin","vitaplex","plenx","gmca","plex","jellyfin","ssplayer","sssplayer","wiliwili","netflix","crunchyroll","hulu"};
    for(unsigned i=0;i<sizeof ids/sizeof ids[0];i++)if(!strcasecmp(a->id,ids[i]))return 1;
    char key[128];int n=0;
    for(const unsigned char *p=(const unsigned char*)a->name;*p&&n<127;p++)if(isalnum(*p))key[n++]=(char)tolower(*p);
    key[n]=0;
    for(unsigned i=0;i<sizeof names/sizeof names[0];i++)if(!strcmp(key,names[i]))return 1;
    return 0;
}
static void tv_rebuild(void){
    tv_count=0;for(int i=0;i<count;i++){
        apps[i].tv_video=tv_match(&apps[i]);
        if(apps[i].tv_video){tv_items[tv_count++]=i;apps[i].recent=0;apps[i].local_launch=0;}
    }
    for(int i=1;i<tv_count;i++){int v=tv_items[i],j=i;while(j>0&&name_order(&apps[v],&apps[tv_items[j-1]])<0){tv_items[j]=tv_items[j-1];j--;}tv_items[j]=v;}
    log_event("TV & Video installed count=%d",tv_count);
}
static int home_collection(int ix){return ix==count+SYS_TV?TV_COLLECTION:folder_index(ix);}
static int collection_member(int f,int ix){return f==TV_COLLECTION?tv_match(&apps[ix]):folder_of(ix)==f;}
static int folder_members(int f){if(f==TV_COLLECTION)return tv_count;int n=0;if(f>=0&&f<folder_n)for(int i=0;i<count;i++)if(folder_of(i)==f)n++;return n;}
static void folder_load(void){
    FILE *fp=fopen(DATA "/folders.bin","rb");if(!fp)fp=fopen(DATA "/folders.bak","rb");if(!fp)return;unsigned magic=0;int n=0;
    if(fread(&magic,4,1,fp)==1&&magic==0x464f4c31&&fread(&n,sizeof n,1,fp)==1&&n>=0&&n<=FOLDER_MAX&&fread(folders,sizeof folders[0],n,fp)==(size_t)n){
        folder_n=n;for(int f=0;f<n;f++){folders[f].name[63]=0;if(folders[f].n<0||folders[f].n>MAX_APPS)folders[f].n=0;for(int j=0;j<folders[f].n;j++)folders[f].ids[j][9]=0;}
    }fclose(fp);
}
static int folder_save(void){
    FILE *fp=fopen(DATA "/folders.tmp","wb");if(!fp)return 0;unsigned magic=0x464f4c31;
    int ok=fwrite(&magic,4,1,fp)==1&&fwrite(&folder_n,sizeof folder_n,1,fp)==1&&fwrite(folders,sizeof folders[0],folder_n,fp)==(size_t)folder_n;
    if(fclose(fp))ok=0;if(!ok){sceIoRemove(DATA "/folders.tmp");return 0;}
    sceIoRemove(DATA "/folders.bak");sceIoRename(DATA "/folders.bin",DATA "/folders.bak");
    if(sceIoRename(DATA "/folders.tmp",DATA "/folders.bin")<0){sceIoRename(DATA "/folders.bak",DATA "/folders.bin");return 0;}return 1;
}
static void folder_tile(int f,float x,float y,float size){
    box(x,y,size,size,C(9,42,112,255));int shown=0;
    /* PS4 reference: three content thumbnails and a folder symbol in bottom right. */
    for(int i=0;i<count&&shown<3;i++)if(folder_of(i)==f){float w=size*.47f,xx=x+size*.025f+(shown%2)*size*.49f,yy=y+size*.025f+(shown/2)*size*.49f;vita2d_texture *tex=icon_for(i);if(tex)fit_art(tex,xx,yy,w,w,1);else glyph(I_APP,xx+w*.2f,yy+w*.2f,w*.6f,LIGHT);shown++;}
    float xx=x+size*.61f,yy=y+size*.71f,w=size*.28f;ref_button(RB_FOLDER,xx,yy-w*.14f,w,w*.72f);
}
static void folder_art_add(int ix,unsigned char *keep,int *queue,int *n){if(ix>=0&&ix<count&&!keep[ix]&&*n<24){keep[ix]=1;queue[(*n)++]=ix;}}
static void folder_art_wanted(unsigned char *keep,int *queue,int *n){
    if(zone==HOME&&home_collection(selected)!=-1&&(folder_inline()||!folder_mode)){
        int f=home_collection(selected),total=folder_members(f);int start=folder_inline()&&folder_cursor>2?folder_cursor-2:0;
        for(int k=start;k<total&&k<start+10;k++)folder_art_add(folder_nth(f,k),keep,queue,n);
        if(folder_inline())return;
    }
    if(folder_mode==6){for(int i=0;i<count;i++)if(folder_draft[i])folder_art_add(i,keep,queue,n);return;}
    if(folder_mode==2){int start=folder_cursor>=14?((folder_cursor/7)-1)*7:0;for(int i=start;i<count&&i<start+21;i++)folder_art_add(i,keep,queue,n);return;}
    if(folder_mode==3){int shown=0,skip=folder_cursor>=8?((folder_cursor/4)-1)*4:0;for(int i=0;i<count&&shown<12;i++)if(folder_mode==2||folder_of(i)==folder_current){if(skip>0){skip--;continue;}folder_art_add(i,keep,queue,n);shown++;}return;}
    if(zone==LIBRARY&&cat==FOLDERS){int start=lib_top;for(int j=start;j<lib_count&&j<start+9;j++){int f=folder_index(lib_items[j]),k=0;for(int i=0;i<count&&k<4;i++)if(folder_of(i)==f){folder_art_add(i,keep,queue,n);k++;}}}
    else if(home_zone(zone)){for(int j=0;j<home_count;j++)if(folder_index(home_items[j])>=0&&72+tile_x[j]-scroll<960&&72+tile_x[j]-scroll+tile_size[j]>0){int f=folder_index(home_items[j]),k=0;for(int i=0;i<count&&k<4;i++)if(folder_of(i)==f){folder_art_add(i,keep,queue,n);k++;}}}
}
static SceWChar16 folder_initial[64],folder_result[64],folder_title[]={ 'N','a','m','e',0 };
static void folder_keyboard(void){
    memset(folder_initial,0,sizeof folder_initial);memset(folder_result,0,sizeof folder_result);
    /* ASCII initial text; accept UTF-16 output and convert explicitly. */
    for(int i=0;i<63&&folder_name[i];i++){unsigned char c=folder_name[i];if(c<128)folder_initial[i]=c;else break;}
    SceImeDialogParam p;sceImeDialogParamInit(&p);p.title=folder_title;p.maxTextLength=31;p.initialText=folder_initial;p.inputTextBuffer=folder_result;p.dialogMode=SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
    int rc=sceImeDialogInit(&p);if(rc>=0)folder_ime=1;else log_event("folder ime init=%08X",(unsigned)rc);
}
static void folder_ime_poll(void){
    if(!folder_ime||sceImeDialogGetStatus()!=SCE_COMMON_DIALOG_STATUS_FINISHED)return;
    SceImeDialogResult r={0};int rc=sceImeDialogGetResult(&r);sceImeDialogTerm();folder_ime=0;
    if(rc<0||r.button!=SCE_IME_DIALOG_BUTTON_ENTER)return;
    char out[64];int n=0;for(int i=0;i<31&&folder_result[i]&&n<60;i++){unsigned c=folder_result[i];if(c<32||c==127)continue;if(c<128)out[n++]=c;else if(c<2048){out[n++]=0xc0|(c>>6);out[n++]=0x80|(c&63);}else if(c<0xd800||c>0xdfff){out[n++]=0xe0|(c>>12);out[n++]=0x80|((c>>6)&63);out[n++]=0x80|(c&63);}}out[n]=0;if(n)snprintf(folder_name,sizeof folder_name,"%s",out);
}
static void folder_edit(int f,int seed){
    folder_current=f;folder_seed=seed;folder_cursor=0;folder_mode=6;
    memset(folder_draft,0,sizeof folder_draft);
    if(f>=0){snprintf(folder_name,sizeof folder_name,"%s",folders[f].name);for(int i=0;i<count;i++)folder_draft[i]=folder_of(i)==f;}
    else snprintf(folder_name,sizeof folder_name,"Folder %d",folder_n+1);
    if(seed>=0&&seed<count)folder_draft[seed]=1;
}
static void folder_begin(int seed){folder_origin=zone;folder_seed=seed;folder_mode=1;folder_cursor=0;option_open=0;}
static void folder_open(int f){folder_current=f;folder_origin=zone;folder_cursor=0;folder_mode=3;option_open=0;folder_slide=0;memset(folder_child_scale,0,sizeof folder_child_scale);focus_age=0;}
static void folder_options(int f){folder_current=f;folder_origin=zone;folder_cursor=0;folder_mode=4;option_open=0;}
static void folder_commit(void){
    int f=folder_current,n=0;for(int i=0;i<count;i++)n+=!!folder_draft[i];if(!n||(!folder_name[0]))return;
    if(f<0){if(folder_n>=FOLDER_MAX)return;f=folder_n++;}
    for(int k=0;k<folder_n;k++)if(k!=f){int out=0;for(int j=0;j<folders[k].n;j++){int ix=find_app(folders[k].ids[j]);if(ix>=0&&folder_draft[ix])continue;if(out!=j)memcpy(folders[k].ids[out],folders[k].ids[j],10);out++;}folders[k].n=out;}
    folders[f].n=0;snprintf(folders[f].name,sizeof folders[f].name,"%s",folder_name);
    for(int i=0;i<count;i++)if(folder_draft[i])memcpy(folders[f].ids[folders[f].n++],apps[i].id,10);
    for(int k=0;k<folder_n;){if(folders[k].n){k++;continue;}memmove(folders+k,folders+k+1,(folder_n-k-1)*sizeof folders[0]);folder_n--;}
    if(!folder_save()){log_event("folder save failed");folder_n=0;folder_load();}folder_mode=0;home_rebuild();if(folder_origin==LIBRARY)rebuild_library();log_event("folder saved count=%d",n);
}
static int folder_nth(int f,int k){if(f==TV_COLLECTION)return k>=0&&k<tv_count?tv_items[k]:-1;for(int i=0;i<count;i++)if(folder_of(i)==f){if(k--==0)return i;}return -1;}
static float folder_child_size(int k,float y);
static void folder_home_tick(void){
    float goal=folder_inline()?1.f:0.f;
    folder_expand+=(goal-folder_expand)*(1-expf(-12.f*dt));if(fabsf(goal-folder_expand)<.002f)folder_expand=goal;
    if(zone!=HOME||home_collection(selected)==-1)return;
    int f=home_collection(selected),n=folder_members(f);float pos=0,target=0,y=folder_child_y();
    static int previous=-1;if(f!=previous){memset(folder_child_scale,0,sizeof folder_child_scale);folder_slide=0;previous=f;}
    for(int k=0;k<n;k++){
        float q=folder_inline()&&k==folder_cursor?1:0;
        folder_child_scale[k]+=(q-folder_child_scale[k])*(1-expf(-16.f*dt));
        if(k==folder_cursor)target=fmaxf(0,pos-124);
        pos+=folder_child_size(k,y)+gfx_size(6);
    }
    folder_slide+=((folder_inline()?target:0)-folder_slide)*(1-expf(-16.f*dt));
}
/* Use the actual animated parent bounds, never clamp the child origin
 * upward into the parent. If a transition leaves too little space,
 * temporarily hide the child row rather than overlap it. */
#include "collection_layout.h"
static float folder_child_y(void){
    float bottom=content_y+tile_size[home_pos]*1.22f;
    for(int i=0;i<=home_count;i++){
        float x=72+tile_x[i]-scroll;
        if(x+tile_size[i]>=0&&x<=960)bottom=fmaxf(bottom,content_y+tile_size[i]);
    }
    return collection_row_y(bottom);
}
static float folder_child_size(int k,float y){return collection_tile_size(y,gfx_size(101+40*folder_child_scale[k]));}
static void folder_home_draw(void){
    int f=home_collection(selected);if(f==-1)return;
    int n=folder_members(f);float a=ui_alpha,y=folder_child_y(),x=72-folder_slide;
    ui_alpha=a*smooth01(focus_age/.16f)*(1.f-function_mix)*(1.f-option_mix);
    if(y>=COLLECTION_BOTTOM-48.f){ui_alpha=a;return;}
    vita2d_set_clip_rectangle(0,(int)fmaxf(64,y-3),960,(int)COLLECTION_BOTTOM+3);vita2d_enable_clipping();
    for(int k=0;k<n;k++){
        int ix=folder_nth(f,k);float size=folder_child_size(k,y);
        if(ix>=0&&x+size>=0&&x<960)tile(ix,x,y,size,folder_inline()&&k==folder_cursor);
        x+=size+gfx_size(6);
    }
    if(f==TV_COLLECTION&&!n)text(72,y+33,.82f,LIGHT,"No streaming applications installed");
    vita2d_disable_clipping();
    const char *label=f==TV_COLLECTION?"TV & Video":folders[f].name;
    if(folder_inline()&&n>0){int ix=folder_nth(f,folder_cursor);if(ix>=0)label=apps[ix].name;}
    vita2d_set_clip_rectangle(0,479,960,529);vita2d_enable_clipping();
    box(0,479,960,49,C(5,26,76,90));native_fit(72,511,816,.86f,WHITE,label);
    vita2d_disable_clipping();ui_alpha=a;
}
static void folder_draw(void){
    if(!folder_mode||folder_inline())return;box(0,0,960,544,C(3,24,79,250));
    if(folder_mode==6){page_title(folder_current<0?"Add to New Folder":"Edit Folder");settings_ref_footer();int n=0;for(int i=0;i<count;i++)n+=!!folder_draft[i];char num[16];snprintf(num,sizeof num,"%d",n);text(257,107,.82f,LIGHT,"Name");box(327,84,568,31,C(7,40,91,160));text(338,106,.85f,WHITE,folder_name);text(195,153,.82f,LIGHT,"Number of Items");text(338,153,.82f,WHITE,num);text(249,197,.82f,LIGHT,"Content");box(327,172,220,33,C(22,75,149,145));centered(437,195,.83f,WHITE,"Select");text(275,235,.82f,LIGHT,"Sort");int k=0;for(int i=0;i<count&&k<7;i++)if(folder_draft[i]){float x=327+k*78;vita2d_texture *tx=icon_for(i);if(tx)fit_art(tx,x,247,72,72,1);else glyph(I_APP,x+14,263,44,LIGHT);k++;}box(327,410,195,38,C(24,75,145,135));box(548,410,195,38,C(24,75,145,135));centered(424,436,.83f,WHITE,"Cancel");centered(645,436,.83f,WHITE,"OK");if(folder_cursor==0)outline(327,84,568,31);else if(folder_cursor==1)outline(327,172,220,33);else if(folder_cursor==2)outline(327,410,195,38);else outline(548,410,195,38);return;}
    if(folder_mode==1){page_title("Add to Folder");for(int i=0;i<=folder_n&&i<folder_cursor+9;i++){int top=folder_cursor>7?folder_cursor-7:0;if(i<top)continue;float y=91+(i-top)*43;if(i==folder_cursor)outline(144,y,670,40);text(160,y+26,.90f,WHITE,i==0?"Create New":folders[i-1].name);}return;}
    if(folder_mode==4||folder_mode==5){page_title(folders[folder_current].name);const char *r[]={"Edit Folder","Delete Folder","Cancel"};if(folder_mode==5){text(144,132,.9f,WHITE,"Delete Folder?");text(144,171,.78f,LIGHT,"Games and applications will not be deleted.");}for(int i=0;i<(folder_mode==5?2:3);i++){float y=(folder_mode==5?215:100)+i*48;if(i==folder_cursor)outline(144,y,670,42);text(160,y+28,.9f,WHITE,folder_mode==5?(i?"Cancel":"Delete Folder"):r[i]);}return;}
    int editing=folder_mode==2,total=editing?count:folder_members(folder_current);
    page_title(editing?"Select Content":folder_current==TV_COLLECTION?"TV & Video":folders[folder_current].name);settings_ref_footer();
    if(editing){
        int n=0;for(int i=0;i<count;i++)if(folder_draft[i]){if(n<9){vita2d_texture *tx=icon_for(i);if(tx)fit_art(tx,72+n*30,83,26,26,1);}n++;}
        char buf[16];snprintf(buf,sizeof buf,"%d",n);text(46,104,.72f,LIGHT,buf);
        int start=folder_cursor>=14?((folder_cursor/7)-1)*7:0;
        for(int k=start;k<count&&k<start+21;k++){
            float x=74+(k%7)*88,y=151+(k-start)/7*104;
            vita2d_texture *tx=icon_for(k);if(tx)fit_art(tx,x,y,82,82,1);else glyph(I_APP,x+16,y+16,50,LIGHT);
            box(x,y-15,13,13,C(5,32,82,210));box(x,y-15,13,1,LIGHT);box(x,y-3,13,1,LIGHT);box(x,y-15,1,13,LIGHT);box(x+12,y-15,1,13,LIGHT);
            if(folder_draft[k]){for(int j=0;j<3;j++)box(x+2+j,y-10+j,2,2,WHITE);for(int j=0;j<6;j++)box(x+4+j,y-8-j,2,2,WHITE);}
            if(k==folder_cursor){outline(x,y,82,82);native_fit(74,467,615,.72f,WHITE,apps[k].name);}
        }
        const char *labels[]={"Select All","Deselect All","Confirm"};for(int i=0;i<3;i++){float y=i==2?423:151+i*48;box(711,y,184,37,C(22,75,149,145));centered(803,y+25,.81f,WHITE,labels[i]);if(folder_cursor==-1-i)outline(711,y,184,37);}
        return;
    }
    int start=folder_cursor>=8?((folder_cursor/4)-1)*4:0;
    for(int k=start;k<total&&k<start+12;k++){int ix=folder_nth(folder_current,k);if(ix<0)continue;float x=72+(k%4)*205,y=108+(k-start)/4*107;box(x,y,198,99,C(23,83,167,170));vita2d_texture *tx=icon_for(ix);if(tx)fit_art(tx,x+3,y+4,86,86,1);else glyph(I_APP,x+23,y+20,46,LIGHT);native_fit(x+94,y+25,99,.67f,WHITE,apps[ix].name);if(k==folder_cursor)outline(x,y,198,99);}

}
static void folder_input(unsigned p){
    if(folder_inline()){
        int total=folder_members(folder_current);
        if(p&(SCE_CTRL_UP|SCE_CTRL_CIRCLE)){folder_mode=0;focus_age=0;return;}
        if(!total){folder_mode=0;return;}
        if(p&SCE_CTRL_LEFT)folder_cursor=clamp(folder_cursor-1,total-1);
        if(p&SCE_CTRL_RIGHT)folder_cursor=clamp(folder_cursor+1,total-1);
        if(p&SCE_CTRL_CROSS){int ix=folder_nth(folder_current,folder_cursor);if(ix>=0){launch_pending=ix;launch_mix=0;}}
        return;
    }
    if(folder_mode==6){if(p&SCE_CTRL_CIRCLE){folder_mode=0;return;}if(p&SCE_CTRL_UP)folder_cursor=clamp(folder_cursor-1,3);if(p&SCE_CTRL_DOWN)folder_cursor=clamp(folder_cursor+1,3);if(p&SCE_CTRL_LEFT&&folder_cursor==3)folder_cursor=2;if(p&SCE_CTRL_RIGHT&&folder_cursor==2)folder_cursor=3;if(p&SCE_CTRL_CROSS){if(folder_cursor==0)folder_keyboard();else if(folder_cursor==1){folder_mode=2;folder_cursor=0;}else if(folder_cursor==2)folder_mode=0;else folder_commit();}return;}
    if(folder_mode==2){if(p&SCE_CTRL_CIRCLE){folder_mode=6;folder_cursor=1;return;}if(p&SCE_CTRL_START){folder_mode=6;folder_cursor=1;return;}if(folder_cursor<0){if(p&SCE_CTRL_UP)folder_cursor=folder_cursor<-1?folder_cursor+1:-1; if(p&SCE_CTRL_DOWN)folder_cursor=folder_cursor>-3?folder_cursor-1:-3;if(p&SCE_CTRL_LEFT)folder_cursor=0;if(p&SCE_CTRL_CROSS){if(folder_cursor==-3){folder_mode=6;folder_cursor=1;}else for(int i=0;i<count;i++)folder_draft[i]=folder_cursor==-1;}return;}if(p&SCE_CTRL_RIGHT){if(folder_cursor%7==6||folder_cursor+1>=count)folder_cursor=-1;else folder_cursor++;}if(p&SCE_CTRL_LEFT&&folder_cursor>0)folder_cursor--;if(p&SCE_CTRL_UP)folder_cursor=clamp(folder_cursor-7,count?count-1:0);if(p&SCE_CTRL_DOWN)folder_cursor=clamp(folder_cursor+7,count?count-1:0);if(p&SCE_CTRL_CROSS&&folder_cursor>=0&&folder_cursor<count)folder_draft[folder_cursor]=!folder_draft[folder_cursor];return;}
    if(p&SCE_CTRL_CIRCLE){folder_mode=0;return;}
    if(folder_mode==1){if(p&SCE_CTRL_UP)folder_cursor=clamp(folder_cursor-1,folder_n);if(p&SCE_CTRL_DOWN)folder_cursor=clamp(folder_cursor+1,folder_n);if(p&SCE_CTRL_CROSS){if(!folder_cursor&&folder_n>=FOLDER_MAX)return;folder_edit(folder_cursor-1,folder_seed);}return;}
    if(folder_mode==4||folder_mode==5){
        if(p&SCE_CTRL_UP)folder_cursor=clamp(folder_cursor-1,folder_mode==5?1:2);if(p&SCE_CTRL_DOWN)folder_cursor=clamp(folder_cursor+1,folder_mode==5?1:2);
        if(p&SCE_CTRL_CROSS){if(folder_mode==4){if(folder_cursor==0)folder_edit(folder_current,-1);else if(folder_cursor==1){folder_mode=5;folder_cursor=1;}else folder_mode=0;}else{if(!folder_cursor){memmove(folders+folder_current,folders+folder_current+1,(folder_n-folder_current-1)*sizeof folders[0]);folder_n--;if(!folder_save()){folder_n=0;folder_load();}home_rebuild();if(folder_origin==LIBRARY)rebuild_library();}folder_mode=0;}}return;}
    int editing=folder_mode==2,total=editing?count:folder_members(folder_current);if(!total)return;
    if(editing&&(p&SCE_CTRL_TRIANGLE)){folder_keyboard();return;}if(editing&&(p&SCE_CTRL_START)){folder_commit();return;}
    if(p&SCE_CTRL_UP){if(editing&&folder_cursor==-1)folder_cursor=total-1;else if(editing&&folder_cursor<4)folder_cursor=-2;else folder_cursor=clamp(folder_cursor-4,total-1);}
    if(p&SCE_CTRL_DOWN){if(folder_cursor==-2)folder_cursor=0;else if(editing&&folder_cursor>=0&&folder_cursor+4>=total)folder_cursor=-1;else if(folder_cursor>=0)folder_cursor=clamp(folder_cursor+4,total-1);}
    if(folder_cursor>=0){if(p&SCE_CTRL_LEFT)folder_cursor=clamp(folder_cursor-1,total-1);if(p&SCE_CTRL_RIGHT)folder_cursor=clamp(folder_cursor+1,total-1);}
    if(p&SCE_CTRL_CROSS){if(editing){if(folder_cursor==-2)folder_keyboard();else if(folder_cursor==-1)folder_commit();else folder_draft[folder_cursor]=!folder_draft[folder_cursor];}else{int ix=folder_nth(folder_current,folder_cursor);if(ix>=0){folder_mode=0;selected=ix;launch();}}}
}
static void folder_touch(float x,float y){
    if(folder_mode==6){if(x>=327&&y>=84&&y<=115)folder_cursor=0;else if(x>=327&&x<=547&&y>=172&&y<=205)folder_cursor=1;else if(y>=410&&y<=448&&x>=327&&x<=743)folder_cursor=x<523?2:3;else return;folder_input(SCE_CTRL_CROSS);return;}
    if(folder_mode==2){if(x>=711&&x<=895){if(y>=151&&y<=188)folder_cursor=-1;else if(y>=199&&y<=236)folder_cursor=-2;else if(y>=423&&y<=460)folder_cursor=-3;else return;folder_input(SCE_CTRL_CROSS);return;}int start=folder_cursor>=14?((folder_cursor/7)-1)*7:0;if(x>=74&&x<690&&y>=136&&y<463){int k=start+(int)((y-136)/104)*7+(int)((x-74)/88);if(k>=0&&k<count){folder_cursor=k;folder_input(SCE_CTRL_CROSS);}}return;}
    if(folder_inline()){float xx=72-folder_slide,yy=folder_child_y();if(yy>=COLLECTION_BOTTOM-48.f)return;int n=folder_members(folder_current);for(int k=0;k<n;k++){float sz=folder_child_size(k,yy);if(x>=xx&&x<xx+sz&&y>=yy&&y<yy+sz){int same=k==folder_cursor;folder_cursor=k;if(same)folder_input(SCE_CTRL_CROSS);return;}xx+=sz+gfx_size(6);}if(y<yy)folder_input(SCE_CTRL_UP);return;}
    if(folder_mode==1){int top=folder_cursor>7?folder_cursor-7:0;int i=top+(int)((y-91)/43);if(x>=144&&x<814&&y>=91&&i<=folder_n){folder_cursor=i;folder_input(SCE_CTRL_CROSS);}return;}
    if(folder_mode==4||folder_mode==5){int base=folder_mode==5?215:100,i=(int)((y-base)/48);if(x>=144&&x<814&&y>=base&&i<(folder_mode==5?2:3)){folder_cursor=i;folder_input(SCE_CTRL_CROSS);}return;}
    int edit=folder_mode==2,total=edit?count:folder_members(folder_current);
    if(edit&&y>=82&&y<117){folder_keyboard();return;}if(edit&&x>=710&&y>=475){folder_commit();return;}
    int base=edit?132:108,start=folder_cursor>=8?((folder_cursor/4)-1)*4:0;
    if(x<72||x>=892||y<base||y>=base+321)return;int col=(int)(x-72)/205,row=(int)(y-base)/107,k=start+row*4+col;
    if(col<4&&k<total){folder_cursor=k;folder_input(SCE_CTRL_CROSS);}
}
