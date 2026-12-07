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
static int party_private,party_limit=8;
static void ref_action(void){
    if(ref_page==203){if(ref_cursor==1){party_private=!party_private;return;}if(ref_cursor==2){party_limit=party_limit>=8?2:party_limit+1;return;}ref_unavailable();return;}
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
/* Exact rail order and spacing from original video; remote data is never fabricated. */
static const char *ref_social_tabs(int p,int i){
    static const char *nt[]={"New","Notifications","Invitations","Game Alerts","Downloads","Uploads","From PlayStation","Discover"};
    static const char *ft[]={"Search","All Friends","Favorite Groups","Following","Now Playing","Players Met","Friend Requests"};
    static const char *ct[]={"Search","Your Communities","Friends' Communities","Trending","Create a Community"};
    return p==0?nt[i]:p==1?ft[i]:ct[i];
}
static int ref_social_n(void){return social_page==0?8:social_page==1?7:5;}
static int ref_social_data(void){return social_page==0?(ref_social_tab<=1):social_page==1&&ref_social_tab==1;}
static float social_rail_y(int p,int k){
    if(p==6)return k==4?356:(float[]){85,134,176,216}[k];
    if(p==1)return (float[]){85,128,170,212,258,300,347}[k];
    return (float[]){85,132,174,216,258,300,342,384}[k];
}
static int social_rail_icon(int p,int k){
    static const int community[]={8,15,9,16};
    return p==0?k:p==1?8+k:community[k];
}
static void social_ref_footer(int friends){
    box(0,476,960,1,C(157,203,255,86));
    ref_button(RB_CROSS,55,481,17,17);text(75,496,.76f,WHITE,"Enter");
    ref_button(RB_CIRCLE,132,481,17,17);text(152,496,.76f,WHITE,"Back");
    if(friends){ref_button(RB_START,206,483,34,13);centered(223,493,.44f,WHITE,"START");text(244,496,.76f,WHITE,"Options Menu");}
    float x=710;
    if(profile==1&&avatar_tex)fit_art(avatar_tex,x,479,24,24,1);else glyph(I_USER,x,479,24,LIGHT);
    text(x+29,496,.76f,WHITE,profile==1?player_name:profile==2?"Guest":"New User");
}
static void social_rail_draw(void){
    int p=social_page,n=ref_social_n();
    float width=p==6?243:223;
    for(int k=0;k<n;k++){
        float y=social_rail_y(p,k);
        int focused=ref_social_rail&&k==ref_social_tab;
        if(p==6&&k==4){box(70,y,width,34,C(27,77,153,90));if(focused)outline(70,y,width,34);else box(70,y,width,1,C(147,189,242,100));centered(70+width/2,y+23,.86f,focused?WHITE:LIGHT,ref_social_tabs(p,k));continue;}
        unsigned col=focused?WHITE:C(150,184,228,255);
        float size=focused?29:24;
        social_sprite(social_rail_icon(p,k),90-size/2,y+21-size/2,size,col);
        text(112,y+27,focused?.90f:.83f,col,ref_social_tabs(p,k));
        if(focused)outline(69,y,width,42);
    }
    if(p==1){box(85,255,190,1,C(148,190,240,66));box(85,344,190,1,C(148,190,240,66));}
    if(p==6)box(70,126,240,1,C(148,190,240,66));
}
static void party_form_draw(void){
    page_title("Create Party");social_ref_footer(0);
    text(145,155,.85f,LIGHT,"Party Name");
    box(145,169,670,34,C(4,23,71,150));outline(145,169,670,34);
    char name[128];snprintf(name,sizeof name,"%s - %s",profile==1?player_name:tr("Guest"),tr("Party"));
    native_fit(151,192,650,.84f,WHITE,name);
    box(145,224,26,26,C(120,166,232,100));if(party_private){box(151,230,14,14,WHITE);}
    text(180,244,.88f,LIGHT,"Make This Party Private");social_sprite(18,358,226,19,WHITE);
    text(145,289,.86f,LIGHT,"Player Limit for Party");box(145,303,210,35,C(4,23,71,150));outline(145,303,210,35);
    char limit[40];snprintf(limit,sizeof limit,"%d %s",party_limit,tr("Players"));text(155,326,.87f,WHITE,limit);
    ref_button(RB_DOWN,331,315,13,12);
    text(370,313,.80f,LIGHT,"You can limit the party size.");text(370,335,.80f,LIGHT,"Choose the number of players.");
    box(370,413,220,35,C(37,86,164,100));centered(480,437,.86f,WHITE,"Create Party");
    const float xs[]={145,145,145,370},ys[]={169,221,303,413},ws[]={670,235,210,220},hs[]={34,31,35,35};
    outline(xs[ref_cursor],ys[ref_cursor],ws[ref_cursor],hs[ref_cursor]);
}
static int ref_social_draw(void){
    if(social_page==8){
        page_title("Parties");social_ref_footer(0);box(94,82,772,46,C(39,92,176,100));outline(94,82,772,46);centered(480,111,.89f,WHITE,"Create Party");
        social_sprite(17,280,250,36,WHITE);
        text(324,263,.86f,LIGHT,"Party service is not available on Vita.");text(324,288,.83f,LIGHT,"Create Party");return 1;
    }
    if(social_page==0||social_page==1||social_page==6){
        page_title(social_page==0?"Notifications":social_page==1?"Friends":"Communities");
        social_ref_footer(social_page==1);social_rail_draw();
        if(social_page==1&&ref_social_tab==0){
            box(338,85,552,35,C(4,23,71,150));outline(338,85,552,35);text(343,109,.89f,LIGHT,"Enter Online ID or Name");
            text(320,284,.83f,LIGHT,"Search for a PlayStation Network player.");return 1;
        }
        if(social_page==6&&ref_social_tab==0){box(354,85,546,35,C(4,23,71,150));outline(354,85,546,35);text(360,109,.86f,LIGHT,"Search");}
        if(!ref_social_data())return 1;
        int n=native_rows(),top=social_item>5?social_item-5:0;float x=social_page==0?338:328,w=562;
        if(!n){const char *msg=social_page==0?(notice_ok?"No notifications":"Native data unavailable"):(friend_status==0?"No friends":"Native data unavailable");centered(606,273,.86f,LIGHT,msg);return 1;}
        for(int j=top;j<n&&j<top+6;j++){
            float y=87+(j-top)*64;
            if(social_page==1){box(x,y,w,61,C(34,91,176,70));outline(x,y,w,61);social_sprite(9,x+14,y+15,30,LIGHT);native_fit(x+68,y+25,w-78,.91f,WHITE,friend_names[j]);}
            else{social_sprite(1,x+9,y+12,31,LIGHT);native_fit(x+54,y+21,w-70,.83f,WHITE,notices[j].title);native_fit(x+54,y+43,w-70,.66f,LIGHT,notices[j].desc);}
            if(!ref_social_rail&&j==social_item)outline(x,y,w,61);
        }return 1;
    }
    if(social_page==3){page_title("Profile");settings_ref_footer();if(avatar_tex&&profile==1)fit_art(avatar_tex,71,85,72,72,1);else glyph(I_USER,82,96,50,LIGHT);presence_dot(60,121);text(155,123,1.1f,WHITE,profile==1?player_name:profile==2?"Guest":"New User");const RefPage *p=ref_def(121);for(int j=0;j<ref_count(p);j++){float y=170+j*43;setting_line(144,y,670,p->rows[j],NULL,24);if(j==social_item)setting_selection(144,y,670);}return 1;}
    const int pages[]={0,0,205,121,0,204,207,206,203};
    const RefPage *d=ref_def(pages[social_page]);if(!d)return 0;
    page_title(d->title);settings_ref_footer();for(int j=0;j<ref_count(d);j++){float y=100+j*43;setting_line(144,y,670,d->rows[j],NULL,24);if(j==social_item)setting_selection(144,y,670);}return 1;
}
static int ref_social_input(unsigned p){
    if(p&SCE_CTRL_CIRCLE){if(!ref_social_rail&&(social_page==0||social_page==1)){ref_social_rail=1;return 1;}return 0;}
    if(social_page==8){if(p&SCE_CTRL_CROSS){party_private=0;party_limit=8;ref_open(203);}return 1;}
    if(social_page==0||social_page==1||social_page==6){
        if(p&SCE_CTRL_START){if(social_page==1)ref_unavailable();return 1;}
        if(ref_social_rail){
            if(p&SCE_CTRL_UP)ref_social_tab=clamp(ref_social_tab-1,ref_social_n()-1);
            if(p&SCE_CTRL_DOWN)ref_social_tab=clamp(ref_social_tab+1,ref_social_n()-1);
            if(p&(SCE_CTRL_CROSS|SCE_CTRL_RIGHT)){
                if(ref_social_data()&&native_rows()){ref_social_rail=0;social_item=0;}else if(!ref_social_data())ref_unavailable();
            }return 1;
        }
        if(p&SCE_CTRL_LEFT)ref_social_rail=1;
        int n=native_rows();if(n<=0){ref_social_rail=1;return 1;}
        if(p&SCE_CTRL_UP)social_item=clamp(social_item-1,n-1);if(p&SCE_CTRL_DOWN)social_item=clamp(social_item+1,n-1);if(p&SCE_CTRL_CROSS)ref_unavailable();return 1;
    }
    const int pages[]={0,0,205,121,0,204,207,206,203};int id=pages[social_page];if(!id)return 0;
    int n=ref_count(ref_def(id));if(p&SCE_CTRL_UP)social_item=clamp(social_item-1,n-1);if(p&SCE_CTRL_DOWN)social_item=clamp(social_item+1,n-1);
    if(p&SCE_CTRL_CROSS){if(social_page==3&&(social_item==5||social_item==6))move_zone(LOGIN);else ref_unavailable();}return 1;
}
static void ref_draw(void){
    if(ref_page){
        const RefPage *d=ref_def(ref_page);if(!d)return;ref_page_mix=fminf(1,ref_page_mix+dt/.23f);
        float a=ui_alpha,m=smooth01(ref_page_mix);ui_alpha=m;
        if(ref_page==203){box(0,0,960,544,C(5,31,91,250));party_form_draw();ui_alpha=a;}else{
        int panel=ref_page>=200&&ref_page<=202;float x=panel?42:144,w=panel?590:670;
        box(0,0,panel?670:960,544,C(5,31,91,250));
        text(panel?42:54,57,1.25f,WHITE,d->title);box(0,69,panel?670:960,1,C(157,203,255,66));
        int top=ref_cursor>7?ref_cursor-7:0;for(int i=top;i<ref_count(d)&&i<top+9;i++){float y=90+(i-top)*43;setting_line(x,y,w,d->rows[i],NULL,24);if(i==ref_cursor)setting_selection(x,y,w);}
        if(!panel)settings_ref_footer();else{ref_button(RB_CIRCLE,45,490,17,17);text(67,503,.76f,WHITE,"Back");}
        ui_alpha=a;}
    }
    if(ref_notice){box(0,0,960,544,C(0,10,40,165));gradient(150,192,660,160,C(13,61,133,255),C(3,23,70,255));centered(480,252,.97f,WHITE,"This is not available on Vita");outline(405,285,150,40);centered(480,312,.86f,WHITE,"OK");}
}
static int ref_touch(float x,float y){
    if(ref_notice){if(x>=405&&x<=555&&y>=285&&y<=325)ref_notice=0;return 1;}
    if(ref_page==203){if(x>=145&&x<=815&&y>=169&&y<=203)ref_cursor=0;else if(x>=145&&x<=380&&y>=221&&y<=252)ref_cursor=1;else if(x>=145&&x<=355&&y>=303&&y<=338)ref_cursor=2;else if(x>=370&&x<=590&&y>=413&&y<=448)ref_cursor=3;else return 1;ref_action();return 1;}
    if(ref_page){int panel=ref_page>=200&&ref_page<=202;float left=panel?42:144,w=panel?590:670;if(x>=left&&x<left+w&&y>=90&&y<477){int i=(ref_cursor>7?ref_cursor-7:0)+(int)(y-90)/43;if(i<ref_count(ref_def(ref_page))){ref_cursor=i;ref_action();}}else if(y>=480&&x<200)ref_close();return 1;}
    if(zone==SOCIAL_PAGE&&social_page==8){if(x>=94&&x<=866&&y>=82&&y<=128){ref_social_input(SCE_CTRL_CROSS);}return 1;}
    if(zone==SOCIAL_PAGE&&(social_page==0||social_page==1||social_page==6)){
        int p=social_page;float width=p==6?243:223;
        if(x>=69&&x<69+width){for(int j=0;j<ref_social_n();j++){float yy=social_rail_y(p,j);if(y>=yy&&y<yy+(p==6&&j==4?34:42)){ref_social_rail=1;ref_social_tab=j;if(!ref_social_data())ref_unavailable();return 1;}}}
        if(p==1&&y>=481&&y<=510&&x>=206&&x<345){ref_unavailable();return 1;}
        if(x>=328&&x<900&&y>=87&&y<471&&ref_social_data()){int top=social_item>5?social_item-5:0,j=top+(int)(y-87)/64;if(j<native_rows()){if(!ref_social_rail&&j==social_item)ref_unavailable();social_item=j;ref_social_rail=0;}return 1;}
        if(p==1&&ref_social_tab==0&&x>=338&&x<890&&y>=85&&y<=120)ref_unavailable();
        if(p==6&&ref_social_tab==0&&x>=354&&x<900&&y>=85&&y<=120)ref_unavailable();
        return 1;
    }
    if(zone==SOCIAL_PAGE&&social_page!=4){int base=social_page==3?170:100;const int pages[]={0,0,205,121,0,204,207,206,203};int n=ref_count(ref_def(pages[social_page]));if(x>=144&&x<814&&y>=base&&y<base+43*n){social_item=(int)(y-base)/43;ref_social_input(SCE_CTRL_CROSS);}return 1;}
    return 0;
}
