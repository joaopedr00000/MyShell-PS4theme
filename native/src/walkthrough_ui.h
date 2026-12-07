#pragma once
/* Reference-driven launcher pages. Unsupported features never mutate native settings. */
typedef struct {int id;const char *title;const char *rows[12];} RefPage;
static const RefPage ref_pages[]={
{100,"User's Guide",{"User's Guide"}},
{101,"Accessibility",{"Zoom","Invert Colors","Larger Text","Bold Text","High Contrast","Closed Captions","Button Assignments","Add to Quick Menu"}},
{102,"Users",{"Switch User","Create User","Delete User","Login Settings"}},
{103,"Parental Controls",{"Restrict Use of PS4 Features","Sub Account Management"}},
{104,"Application Saved Data Management",{"Saved Data in System Storage","Saved Data in Online Storage","Saved Data on USB Storage Device","Auto-Upload"}},
{105,"System Storage Management",{"Applications","Capture Gallery","Saved Data","Themes","Free Space"}},
{106,"System Software Update",{"System Software Update"}},
{107,"Sharing and Broadcasts",{"SHARE Button Control Type","Video Clip Settings","Screenshot Settings","Broadcast Settings","Audio Sharing Settings"}},
{108,"PlayStation App Connection Settings",{"Add Device","Connection History"}},
{109,"Remote Play Connection Settings",{"Enable Remote Play","Add Device","Connect Directly with PS Vita/PS TV"}},
{110,"Video Playback Settings",{"Video Playback Settings","Display Subtitles"}},
{111,"Devices",{"Bluetooth Devices","Audio Devices","Controllers","External Keyboard","Mouse","USB Storage Devices","PlayStation Camera"}},
{112,"Date and Time",{"Date and Time Settings","Date Format","Time Format"}},
{113,"Power Save Settings",{"Set Time Until PS4 Enters Rest Mode","Set Features Available in Rest Mode","Set Time Until Controllers Turn Off"}},
{114,"Initialization",{"Clear Learning Dictionary","Restore Default Settings","Initialize PS4"}},
{115,"Audio Devices",{"Input Device","Output Device","Adjust Microphone Level","Volume Control (Headphones)","Output to Headphones"}},
{116,"Network",{"Connect to the Internet","Set Up Internet Connection","Test Internet Connection","View Status of PlayStation Network Services","View Connection Status","Online game info"}},
{117,"Sound and Screen",{"Video Output Settings","Start Screensaver","Display Area Settings","Audio Output Settings","System Music","Key Tone","Launcher sound settings"}},
{118,"Video Output Settings",{"Resolution","RGB Range","HDR","Deep Color Output"}},
{119,"Themes",{"Select Theme","Flow","Moving background","Game backgrounds"}},
{120,"System",{"System Information","Automatic Downloads","Voice Operation Settings","Limit Number of Content Items on Home Screen","Enable HDMI Device Link","Enable HDCP","Report System Software Errors Automatically","Back Up and Restore","Transfer Data from Another PS4","VitaOrbis settings"}},
{121,"Profile",{"Set Online Status","Overview","Games","Friends / Communities","Recent Activities","Switch User","Log Out"}},
{200,"Quick Menu",{"Close Application","Sound/Devices","Online Friends","Party","Power","Customize","Share"}},
{201,"Share",{"Video Clip","Screenshot","Start Share Play","Save Screenshot","Sharing and Broadcast Settings","View Guide"}},
{202,"Customize",{"Menu Items","Sort"}},
{203,"Create Party",{"Party Name","Make This Party Private","Player Limit for Party","Create Party"}},
{204,"PlayStation Plus",{"Manage Membership","Deals","My PS Plus Games"}},
{205,"Messages",{"Select Players","Create Message","Add Players","Chat in Party","Group Settings"}},
{206,"Events",{"My Events","Recommended","All","Games","Tournaments","Invitations","Create Event"}},
{207,"Communities",{"Search","My Communities","Friends' Communities","Trending","Create a Community"}}
};
static const RefPage *ref_def(int id){for(unsigned i=0;i<sizeof(ref_pages)/sizeof(ref_pages[0]);i++)if(ref_pages[i].id==id)return &ref_pages[i];return NULL;}
static int ref_count(const RefPage *p){int n=0;if(p)while(n<12&&p->rows[n])n++;return n;}
static int ref_stack[8],ref_pos[8],ref_level;
static void ref_open(int page){if(ref_page&&ref_level<8){ref_stack[ref_level]=ref_page;ref_pos[ref_level++]=ref_cursor;}else if(!ref_page)ref_level=0;ref_page=page;ref_cursor=0;ref_page_mix=0;}
static void ref_close(void){if(ref_level){ref_page=ref_stack[--ref_level];ref_cursor=ref_pos[ref_level];}else ref_page=0;ref_page_mix=0;}
static void ref_settings(int g){ref_page=ref_level=0;settings_group=g;move_zone(SETTINGS_SUB);}
static void ref_action(void){
    int i=ref_cursor;
    if(ref_page==111&&i==1){ref_open(115);return;}
    if(ref_page==116&&i==5){ref_settings(1);return;}
    if(ref_page==117){if(i==0){ref_open(118);return;}if(i==4){music_toggle();return;}if(i==5){sfx_enabled=!sfx_enabled;music_save();return;}if(i==6){ref_settings(3);return;}}
    if(ref_page==119&&(i==2||i==3)){ref_settings(2);return;}
    if(ref_page==120){if(i==3){home_limit=!home_limit;home_config(1);home_rebuild();return;}if(i==9){ref_settings(5);return;}}
    if((ref_page==102&&i==0)||(ref_page==121&&(i==5||i==6))){ref_page=ref_level=0;move_zone(LOGIN);return;}
    if(ref_page==105&&i==1){ref_page=ref_level=0;media_mode=0;gallery_enter();move_zone(GALLERY);return;}
    if(ref_page==200){if(i==1){ref_open(115);return;}if(i==2||i==3){ref_page=ref_level=0;social_page=i==2?1:8;social_item=0;ref_social_reset();move_zone(SOCIAL_PAGE);return;}if(i==4){ref_page=ref_level=0;move_zone(POWER_MENU);return;}if(i==5){ref_open(202);return;}if(i==6){ref_open(201);return;}}
    if(ref_page==201&&i==4){ref_open(107);return;}
    ref_unavailable();
}
static void ref_input(unsigned p){
    if(ref_notice){if(p&(SCE_CTRL_CROSS|SCE_CTRL_CIRCLE))ref_notice=0;return;}
    if(p&(SCE_CTRL_CIRCLE|SCE_CTRL_SELECT)){ref_close();return;}
    const RefPage *d=ref_def(ref_page);int n=ref_count(d);if(!n){ref_close();return;}
    if(p&SCE_CTRL_UP)ref_cursor=clamp(ref_cursor-1,n-1);
    if(p&SCE_CTRL_DOWN)ref_cursor=clamp(ref_cursor+1,n-1);
    if(p&SCE_CTRL_CROSS)ref_action();
}
static const char *ref_social_tabs(int p,int i){
    static const char *nt[]={"New","Notifications","Invitations","Game Alerts","Downloads","Uploads","From PlayStation","Discover"};
    static const char *ft[]={"Search","All Friends","Favorite Groups","Following","Now Playing","Players Met","Friend Requests"};
    return p==0?nt[i]:ft[i];
}
static int ref_social_n(void){return social_page==0?8:7;}
static int ref_social_data(void){return social_page==0?(ref_social_tab<=1):ref_social_tab==1;}
static int ref_social_draw(void){
    if(social_page!=0&&social_page!=1&&social_page!=2&&social_page!=3&&social_page!=5&&social_page!=6&&social_page!=7&&social_page!=8)return 0;
    if(social_page==3){page_title("Profile");settings_ref_footer();if(avatar_tex&&profile==1)fit_art(avatar_tex,71,85,72,72,1);else glyph(I_USER,82,96,50,LIGHT);presence_dot(60,121);text(155,123,1.1f,WHITE,profile==1?player_name:profile==2?"Guest":"New User");const RefPage *p=ref_def(121);for(int i=0;i<ref_count(p);i++){float y=170+i*43;setting_line(144,y,670,p->rows[i],NULL,24);if(i==social_item)setting_selection(144,y,670);}return 1;}
    if(social_page!=0&&social_page!=1){
        const int pages[]={0,0,205,121,0,204,207,206,203};
        const RefPage *d=ref_def(pages[social_page]);if(!d)return 0;
        page_title(d->title);settings_ref_footer();
        for(int i=0;i<ref_count(d);i++){float y=100+i*43;setting_line(144,y,670,d->rows[i],NULL,24);if(i==social_item)setting_selection(144,y,670);}
        return 1;
    }
    page_title(social_page==0?"Notifications":"Friends");settings_ref_footer();
    for(int i=0;i<ref_social_n();i++){float y=95+i*43;setting_line(57,y,248,ref_social_tabs(social_page,i),NULL,social_page==0?1:2);if(ref_social_rail&&i==ref_social_tab)outline(57,y,248,40);}
    if(!ref_social_data())return 1;
    int n=native_rows(),top=social_item>5?social_item-5:0;float x=327,w=570;
    if(!n){centered(610,260,.82f,LIGHT,social_page==0?"No notifications":"No friends");return 1;}
    for(int i=top;i<n&&i<top+6;i++){
        float y=96+(i-top)*61;box(x,y,w,57,C(34,91,176,85));if(!ref_social_rail&&i==social_item)outline(x,y,w,57);ui_icon(social_page==0?1:2,x+8,y+11,31);
        if(social_page==1)native_fit(x+53,y+34,w-70,.89f,WHITE,friend_names[i]);
        else{native_fit(x+53,y+21,w-70,.81f,WHITE,notices[i].title);native_fit(x+53,y+43,w-70,.65f,LIGHT,notices[i].desc);}
    }return 1;
}
static int ref_social_input(unsigned p){
    if(p&SCE_CTRL_CIRCLE){if(!ref_social_rail&&(social_page==0||social_page==1)){ref_social_rail=1;return 1;}return 0;}
    if(social_page==0||social_page==1){
        if(ref_social_rail){if(p&SCE_CTRL_UP)ref_social_tab=clamp(ref_social_tab-1,ref_social_n()-1);if(p&SCE_CTRL_DOWN)ref_social_tab=clamp(ref_social_tab+1,ref_social_n()-1);if(p&(SCE_CTRL_CROSS|SCE_CTRL_RIGHT)){if(ref_social_data()&&native_rows()){ref_social_rail=0;social_item=0;}else if(!ref_social_data())ref_unavailable();}return 1;}
        if(p&SCE_CTRL_LEFT)ref_social_rail=1;if(p&SCE_CTRL_UP) social_item=clamp(social_item-1,native_rows()-1);if(p&SCE_CTRL_DOWN)social_item=clamp(social_item+1,native_rows()-1);if(p&SCE_CTRL_CROSS)ref_unavailable();return 1;
    }
    const int pages[]={0,0,205,121,0,204,207,206,203};int id=pages[social_page];if(!id)return 0;
    int n=ref_count(ref_def(id));if(p&SCE_CTRL_UP)social_item=clamp(social_item-1,n-1);if(p&SCE_CTRL_DOWN)social_item=clamp(social_item+1,n-1);
    if(p&SCE_CTRL_CROSS){if(social_page==3&&(social_item==5||social_item==6))move_zone(LOGIN);else ref_unavailable();}return 1;
}
static void ref_draw(void){
    if(ref_page){
        const RefPage *d=ref_def(ref_page);if(!d)return;ref_page_mix=fminf(1,ref_page_mix+dt/.23f);
        float a=ui_alpha,m=smooth01(ref_page_mix);ui_alpha=m;
        int panel=ref_page>=200&&ref_page<=202;float x=panel?42:144,w=panel?590:670;
        box(0,0,panel?670:960,544,C(5,31,91,250));
        text(panel?42:54,57,1.25f,WHITE,d->title);box(0,69,panel?670:960,1,C(157,203,255,66));
        int top=ref_cursor>7?ref_cursor-7:0;for(int i=top;i<ref_count(d)&&i<top+9;i++){float y=90+(i-top)*43;setting_line(x,y,w,d->rows[i],NULL,24);if(i==ref_cursor)setting_selection(x,y,w);}
        if(!panel)settings_ref_footer();else{ref_button(RB_CIRCLE,45,490,17,17);text(67,503,.76f,WHITE,"Back");}
        ui_alpha=a;
    }
    if(ref_notice){box(0,0,960,544,C(0,10,40,165));gradient(150,192,660,160,C(13,61,133,255),C(3,23,70,255));centered(480,252,.97f,WHITE,"Isso não está disponível no Vita");outline(405,285,150,40);centered(480,312,.86f,WHITE,"OK");}
}
static int ref_touch(float x,float y){
    if(ref_notice){if(x>=405&&x<=555&&y>=285&&y<=325)ref_notice=0;return 1;}
    if(ref_page){int panel=ref_page>=200&&ref_page<=202;float left=panel?42:144,w=panel?590:670;if(x>=left&&x<left+w&&y>=90&&y<477){int i=(ref_cursor>7?ref_cursor-7:0)+(int)(y-90)/43;if(i<ref_count(ref_def(ref_page))){ref_cursor=i;ref_action();}}else if(y>=480&&x<200)ref_close();return 1;}
    if(zone==SOCIAL_PAGE&&(social_page==0||social_page==1)){if(x>=57&&x<305&&y>=95&&y<95+43*ref_social_n()){ref_social_rail=1;ref_social_tab=(int)(y-95)/43;if(!ref_social_data())ref_unavailable();return 1;}if(x>=327&&x<897&&y>=96&&y<462&&ref_social_data()){int top=social_item>5?social_item-5:0,i=top+(int)(y-96)/61;if(i<native_rows()){if(!ref_social_rail&&i==social_item)ref_unavailable();social_item=i;ref_social_rail=0;}return 1;}return 1;}
    if(zone==SOCIAL_PAGE&&social_page!=4){int base=social_page==3?170:100;const int pages[]={0,0,205,121,0,204,207,206,203};int n=ref_count(ref_def(pages[social_page]));if(x>=144&&x<814&&y>=base&&y<base+43*n){social_item=(int)(y-base)/43;ref_social_input(SCE_CTRL_CROSS);}return 1;}
    return 0;
}
