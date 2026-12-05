#pragma once
/* Fictional offline web. No HTTP, credentials, purchases or arbitrary URLs. */
#define WEB_SITES 9
#define WEB_TABS 3
#define WEB_HISTORY 16
typedef struct {const char *name,*url,*tag,*desc;unsigned color;} WebSite;
static const WebSite web_sites[WEB_SITES]={
 {"Orbis Net","orbis.invalid","DIRECTORY","Your offline internet.",C(30,85,169,255)},
 {"Gooble","gooble.invalid","SEARCH","Find pages in the local web.",C(66,133,244,255)},
 {"LifeBoard","lifeboard.invalid","SOCIAL","The city, one post at a time.",C(45,87,150,255)},
 {"ClipTube","cliptube.invalid","VIDEO","Discover the local media gallery.",C(202,35,48,255)},
 {"Daily Wireframe","dailywireframe.invalid","NEWS","Fictional headlines from Orbis City.",C(30,35,44,255)},
 {"MarketBay","marketbay.invalid","MARKET","Browse imaginary products.",C(238,148,29,255)},
 {"WikiSphere","wikisphere.invalid","ENCYCLOPEDIA","Explore local articles.",C(73,79,89,255)},
 {"PixelGram","pixelgram.invalid","PHOTOS","A fictional photography feed.",C(162,55,128,255)},
 {"Arcade Hub","arcadehub.invalid","GAMES","A guide to Vita homebrew.",C(27,115,92,255)}
};
static const char *web_cards[WEB_SITES][6]={
{"Discover Orbis City","Read today's fictional headlines","Explore the local game scene","Meet fictional residents","Visit the concept market","Explore the photography feed"},
{"News and articles","Games and homebrew","Pictures and videos","Encyclopedia","Social posts","Concept products"},
{"Mira: Morning in Orbis City","Kai: Handheld games never die","Nova: Offline is underrated","Luna: A new photo walk","Theo: Arcade night","Rin: My tiny game library"},
{"Capture Gallery","Media Player","Video diagnostics","Behind the pixels","Retro console history","Offline viewing guide"},
{"A retro arcade opens downtown","Handheld festival announced","Library goes digital","City launches a local web","Developers meet at the arcade","A new park for photographers"},
{"Retro handheld concept","Blue headphones concept","Pocket camera concept","Compact travel case","Miniature desk arcade","Blue controller concept"},
{"The handheld console","The offline web","Homebrew software","Pixel art","Game preservation","Local storage"},
{"City skyline study","Blue waves study","Night arcade study","Sunset on the coast","Neon street","Mountain silhouettes"},
{"Library and collections","Homebrew games","About VitaOrbis","Ports and emulation","Game design corner","Preservation guide"}
};
static const char *web_cards_pt[WEB_SITES][6]={
{"Conheça Orbis City","Leia as notícias fictícias","Explore os jogos locais","Conheça moradores fictícios","Visite a loja conceitual","Veja a galeria de fotos"},
{"Notícias e artigos","Jogos e homebrews","Fotos e vídeos","Enciclopédia","Publicações sociais","Produtos conceituais"},
{"Mira: Manhã em Orbis City","Kai: Portáteis nunca morrem","Nova: Offline é legal","Luna: Passeio fotográfico","Theo: Noite no fliperama","Rin: Minha biblioteca"},
{"Galeria de capturas","Reprodutor de mídia","Diagnóstico de vídeo","Por trás dos pixels","História dos portáteis","Guia de reprodução offline"},
{"Fliperama abre no centro","Festival de portáteis anunciado","Biblioteca digitalizada","Cidade lança rede local","Desenvolvedores se encontram","Novo parque para fotógrafos"},
{"Portátil conceitual","Fones azuis conceituais","Câmera de bolso conceitual","Estojo de viagem compacto","Fliperama de mesa","Controle azul conceitual"},
{"O console portátil","A internet offline","Software homebrew","Pixel art","Preservação de jogos","Armazenamento local"},
{"Horizonte da cidade","Ondas azuis","Fliperama à noite","Pôr do sol no litoral","Rua de neon","Silhuetas de montanhas"},
{"Biblioteca e coleções","Jogos homebrew","Sobre VitaOrbis","Ports e emulação","Design de jogos","Guia de preservação"}
};
static const char *web_articles[WEB_SITES][6]={
{"A directory of local websites. Explore a fictional city without a connection.","The directory links to local articles and imaginary reports.","Find independently created games and utilities.","Meet characters from a fictional community.","Browse design concepts, not real products.","Discover illustrated locations from Orbis City."},
{"News is available in Daily Wireframe.","The Arcade Hub covers games and local software.","PixelGram offers fictional artwork and photo studies.","WikiSphere contains short educational articles.","LifeBoard is a fictional social feed.","MarketBay is an imaginary product catalog."},
{"I walked through the square this morning. The coffee shop was quiet, and the old arcade was already open.","My favorite games fit in a pocket. Today I spent some time exploring an independent game.","A local network does not need a server to be enjoyable. I like having a little corner of the web offline.","The light by the coast was perfect today. I made a small collection of imaginary photographs.","Our friends met at the arcade. We played a few rounds and talked about old handheld systems.","I am sorting my local collection by game and application. A good library makes everything easier to find."},
{"Open Capture Gallery from the VitaOrbis home screen to browse your own photos and videos.","Media Player offers internal video and image playback. It never launches another media app.","The hardware MP4 and software MJPEG samples are available separately from the Media Player menu.","A frame is an image displayed in sequence. Playback depends on decoding, timing and rendering.","Portable gaming has evolved from simple monochrome screens to color displays and 3D games.","Copy compatible media to the local media folder and refresh the gallery. No network is needed."},
{"FICTIONAL REPORT. A retro arcade has opened near the central square. Its imaginary owner plans weekly handheld gaming evenings.","FICTIONAL REPORT. Orbis City will host a festival dedicated to portable games and independent developers.","FICTIONAL REPORT. The city archive is now available offline, with articles on games and the history of portable devices.","FICTIONAL REPORT. Local residents can explore a small network of websites stored entirely on their devices.","FICTIONAL REPORT. Independent creators gathered to exchange ideas for small games, tools and artwork.","FICTIONAL REPORT. A coastal park has been opened in the imaginary city, with walking paths and skyline views."},
{"An imaginary handheld console with a blue shell, a compact screen and simple controls. Design concept only.","A fictional set of headphones designed for imaginary commuters. No real price or purchase.","A tiny camera design with a blue body and a simple lens. Concept only, not for sale.","A compact protective case for a fictional handheld console. This listing is an illustration.","A miniature cabinet imagined for a desk or shelf. This is a design concept, not a product.","A blue controller concept with a minimal design and rounded edges. No orders are accepted."},
{"Handheld consoles combine a display, controls, battery and computing hardware in a portable device.","An offline web stores documents and interfaces locally. Links can navigate without contacting a remote server.","Homebrew is independently created software for a platform, including games, utilities and emulators.","Pixel art builds images using small, deliberately placed blocks of color. It is popular in retro-inspired games.","Preservation involves documenting and maintaining software, metadata and historical context for future access.","Local storage keeps files on a device. Backups help protect important data against loss."},
{"An original illustrated skyline of the fictional Orbis City. Dark buildings stand against a blue evening sky.","A study of blue curves and gradients, inspired by the interface of a classic console.","An imaginary arcade illuminated with neon signs. An original graphic, not a real photograph.","A stylized sunset over a fictional coastal landscape, with orange light reflecting on the water.","An imaginary street lit by colorful signs and windows. The scene is illustrated rather than photographed.","A layered mountain landscape created from geometric shapes and blue tones."},
{"The VitaOrbis library groups installed titles and lets you choose how to sort them. Classification can be adjusted manually.","Homebrew developers create original games for the Vita. Some projects are small experiments, others are complete games.","VitaOrbis is an experimental launcher inspired by a familiar console interface. It uses local content and optional game metadata.","Ports adapt software to a different platform, while emulators reproduce aspects of another system.","Good game design balances readable controls, performance, feedback and interesting decisions.","Keep backups of your own saves and document the software you use. Do not modify original system databases."}
};
static const char *web_articles_pt[WEB_SITES][6]={
{"Diretório de sites locais. Explore uma cidade fictícia sem conexão.","O diretório reúne artigos locais e reportagens imaginárias.","Encontre jogos e ferramentas desenvolvidos de forma independente.","Conheça personagens de uma comunidade fictícia.","Veja conceitos de design, não produtos reais.","Descubra lugares ilustrados de Orbis City."},
{"Leia notícias no Daily Wireframe.","O Arcade Hub reúne jogos e software local.","O PixelGram exibe ilustrações e estudos fotográficos.","O WikiSphere contém artigos educativos.","O LifeBoard é uma rede social fictícia.","O MarketBay é um catálogo de produtos imaginários."},
{"Caminhei pela praça hoje cedo. O café estava tranquilo e o velho fliperama já estava aberto.","Meus jogos favoritos cabem no bolso. Hoje passei um tempo explorando um jogo independente.","Uma rede local não precisa de servidor para ser divertida. Gosto de ter um cantinho da internet offline.","A luz do litoral estava perfeita hoje. Fiz uma pequena coleção de fotografias imaginárias.","Meus amigos se reuniram no fliperama. Jogamos algumas partidas e conversamos sobre portáteis antigos.","Estou organizando minha coleção local entre jogos e aplicativos. Uma boa biblioteca facilita encontrar tudo."},
{"Abra a Galeria de capturas no menu inicial do VitaOrbis para navegar pelas suas fotos e vídeos.","O reprodutor permite assistir vídeos e imagens internamente. Ele não abre outro aplicativo.","Os testes MP4 por hardware e MJPEG por software estão disponíveis separadamente no menu de mídia.","Um quadro é uma imagem exibida em sequência. A reprodução depende da decodificação, sincronização e renderização.","Os portáteis evoluíram de telas monocromáticas simples para telas coloridas e jogos tridimensionais.","Copie arquivos compatíveis para a pasta local de mídia e atualize a galeria. Não é necessária conexão."},
{"REPORTAGEM FICTÍCIA. Um fliperama abriu perto da praça central. O proprietário imaginário planeja encontros semanais de jogadores.","REPORTAGEM FICTÍCIA. Orbis City receberá um festival dedicado a jogos portáteis e desenvolvedores independentes.","REPORTAGEM FICTÍCIA. O arquivo municipal está disponível offline, com artigos sobre jogos e história dos portáteis.","REPORTAGEM FICTÍCIA. Moradores podem explorar uma pequena rede de sites armazenados nos próprios dispositivos.","REPORTAGEM FICTÍCIA. Criadores independentes se reuniram para trocar ideias sobre jogos, ferramentas e arte.","REPORTAGEM FICTÍCIA. Um parque no litoral foi aberto na cidade imaginária, com trilhas e vistas do horizonte."},
{"Console portátil imaginário com carcaça azul, tela compacta e controles simples. Apenas conceito de design.","Fones fictícios para viajantes imaginários. Não há preço real nem possibilidade de compra.","Projeto de câmera pequena com corpo azul e lente simples. Conceito sem venda.","Estojo protetor compacto para um portátil fictício. Este anúncio é apenas uma ilustração.","Gabinete de fliperama em miniatura imaginado para uma mesa ou estante. Não é um produto real.","Conceito de controle azul com design minimalista e bordas arredondadas. Nenhum pedido é aceito."},
{"Consoles portáteis combinam tela, controles, bateria e hardware de processamento em um dispositivo fácil de transportar.","Uma internet offline armazena documentos e interfaces localmente. Links funcionam sem acessar servidores remotos.","Homebrew é software criado independentemente para uma plataforma, incluindo jogos, utilitários e emuladores.","Pixel art cria imagens com pequenos blocos de cor posicionados deliberadamente. É comum em jogos retrô.","Preservação envolve documentar e manter software, metadados e contexto histórico para acesso futuro.","O armazenamento local mantém arquivos no dispositivo. Cópias de segurança ajudam a evitar perdas."},
{"Ilustração original do horizonte da cidade fictícia Orbis City. Edifícios escuros contrastam com o céu azul.","Estudo de curvas e gradientes azuis, inspirado na interface de um console clássico.","Fliperama imaginário iluminado por neon. Arte original, não uma fotografia real.","Pôr do sol estilizado sobre uma paisagem costeira fictícia, com reflexos alaranjados na água.","Rua imaginária iluminada por placas e janelas coloridas. A cena é ilustrada, não fotografada.","Paisagem de montanhas em camadas, criada com formas geométricas e tons azuis."},
{"A biblioteca do VitaOrbis agrupa títulos instalados e permite escolher a ordenação. A classificação pode ser ajustada manualmente.","Desenvolvedores de homebrew criam jogos originais para o Vita. Alguns são experimentos e outros são jogos completos.","VitaOrbis é um launcher experimental inspirado em uma interface de console. Usa conteúdo local e metadados opcionais.","Ports adaptam software a outra plataforma, enquanto emuladores reproduzem aspectos de outro sistema.","Um bom design de jogo equilibra controles claros, desempenho, feedback e decisões interessantes.","Mantenha cópias de seus saves e documente o software usado. Não modifique os bancos de dados originais do sistema."}
};
static const char *web_title(int site,int item){return language==1?web_cards_pt[site][item]:web_cards[site][item];}
static const char *web_body(int site,int item){return language==1?web_articles_pt[site][item]:web_articles[site][item];}
static const char *wlang(const char *en,const char *pt){return language==1?pt:en;}
static unsigned char web_likes[WEB_SITES][6];
typedef struct {int site,article,focus,history[WEB_HISTORY],len,pos;} WebTab;
static WebTab web_tabs[WEB_TABS];
static int browser_tab;
static void browser_reset(void){memset(web_tabs,0,sizeof web_tabs);browser_tab=0;for(int i=0;i<WEB_TABS;i++){web_tabs[i].article=-1;web_tabs[i].len=1;}}
static void web_go(WebTab *t,int id){if(id<0||id>=WEB_SITES)return;if(id!=t->site){t->len=t->pos+1;if(t->len>=WEB_HISTORY){memmove(t->history,t->history+1,(WEB_HISTORY-1)*sizeof(int));t->len=WEB_HISTORY-1;}t->history[t->len++]=id;t->pos=t->len-1;}t->site=id;t->article=-1;t->focus=0;}
static void web_back(WebTab *t){if(t->article>=0){t->article=-1;return;}if(t->pos>0){t->site=t->history[--t->pos];t->focus=0;}else move_zone(HOME);}
static void web_text(float x,float y,float width,float sc,unsigned col,const char *str){char b[256];snprintf(b,sizeof b,"%s",str);size_t n=strlen(b);while(n&&vita2d_pgf_text_width(font,sc,b)>width){do{n--;}while(n&&((unsigned char)b[n]&0xc0)==0x80);b[n]=0;}text(x,y,sc,col,b);}
static void web_art(int site,int style,float x,float y,float w,float h){
    unsigned pal[]={C(28,69,138,255),C(35,135,158,255),C(111,43,134,255),C(212,111,50,255),C(28,41,92,255),C(69,110,141,255)};
    gradient(x,y,w,h,pal[style%6],C(9,20,43,255));
    if(site==5){ /* product silhouettes */
        box(x+w*.23f,y+h*.20f,w*.54f,h*.60f,C(217,224,234,255));
        box(x+w*.30f,y+h*.27f,w*.40f,h*.36f,C(28,46,77,255));
        box(x+w*.36f,y+h*.68f,w*.12f,h*.05f,C(52,103,167,255));box(x+w*.52f,y+h*.68f,w*.12f,h*.05f,C(52,103,167,255));
    }else if(site==3||site==8){
        for(int i=0;i<9;i++)box(x+8+i*(w-16)/9,y+h*.35f+(i%3)*h*.11f,(w-16)/10,h*.30f,C(25+style*12,110,170,180));
        if(site==3){float cx=x+w/2,cy=y+h/2;for(int i=0;i<16;i++)box(cx-12+i*2,cy-16+i,2,32-i*2,WHITE);}
        else {box(x+w*.34f,y+h*.31f,w*.32f,h*.38f,C(12,24,46,230));text(x+w*.43f,y+h*.53f,.85,WHITE,"X");}
    }else if(site==6){
        box(x+w*.22f,y+h*.12f,w*.56f,h*.76f,C(235,239,245,255));for(int k=0;k<5;k++)box(x+w*.29f,y+h*(.25f+k*.10f),w*.42f,2,C(90,107,128,255));
    }else {
        for(int i=0;i<7;i++){float bh=h*(.18f+.60f*(.5f+.5f*sinf(i*2.3f+style)));box(x+i*w/7+3,y+h-bh,w/7-6,bh,C(12,30,63,190));for(int k=0;k<3;k++)if(bh>20+k*12)box(x+i*w/7+9,y+h-bh+7+k*12,4,4,C(239,196,90,180));}
        if(style==1||style==3){for(int i=0;i<4;i++)box(x+12,y+12+i*13,w-24,2,C(108,207,243,125));}
    }
}
static void browser_draw(void){
    WebTab *t=&web_tabs[browser_tab];const WebSite *site=&web_sites[t->site];unsigned ink=C(31,44,63,255),muted=C(88,102,122,255);
    page_title("Internet Browser");text(780,57,.68,LIGHT,"OFFLINE / FICTIONAL");
    box(0,74,960,470,C(240,243,247,255));
    for(int i=0;i<WEB_TABS;i++){float x=24+i*304;box(x,78,300,31,i==browser_tab?C(255,255,255,255):C(193,207,226,255));web_text(x+10,99,280,.76,ink,web_sites[web_tabs[i].site].name);}
    box(24,114,912,34,C(255,255,255,255));char url[128];snprintf(url,sizeof url,"local://%s%s",site->url,t->article>=0?"/article":"");text(40,137,.79,ink,url);
    if(t->site==0){
        text(34,185,1.18,ink,"Orbis Net");text(34,211,.73,muted,wlang("Choose a fictional website","Escolha um site fictício"));
        for(int i=1;i<WEB_SITES;i++){int j=i-1;float x=34+(j%4)*225,y=230+(j/4)*115;box(x,y,214,104,C(255,255,255,255));box(x,y,214,29,web_sites[i].color);web_text(x+10,y+21,198,.81,WHITE,web_sites[i].name);web_text(x+10,y+54,198,.67,ink,web_sites[i].tag);web_text(x+10,y+79,198,.61,muted,web_sites[i].desc);if(t->focus==j)outline(x,y,214,104);}
    }else{
        box(24,154,912,44,site->color);text(40,184,1.12,WHITE,site->name);text(750,181,.65,WHITE,site->tag);int first=(t->focus/3)*3;char page[32];snprintf(page,sizeof page,"%d / 2",first/3+1);text(890,181,.62,WHITE,page);
        if(t->article>=0){int j=t->article;text(44,231,.95,ink,web_title(t->site,j));web_art(t->site,j,44,248,340,180);
            const char *p=web_body(t->site,j);for(int line=0;*p&&line<6;line++){char b[120];size_t n=0,last=0;while(p[n]&&n<sizeof b-1){size_t z=1;unsigned char cc=p[n];if(cc>=0xf0)z=4;else if(cc>=0xe0)z=3;else if(cc>=0xc0)z=2;if(n+z>=sizeof b||strlen(p+n)<z)break;memcpy(b+n,p+n,z);n+=z;b[n]=0;if(vita2d_pgf_text_width(font,.82,b)>510){n-=z;break;}if(p[n-1]==' ')last=n;}if(p[n]&&last)n=last;if(!n)break;b[n]=0;text(405,273+line*24,.82,ink,b);p+=n;while(*p==' ')p++;}text(405,433,.71,muted,web_likes[t->site][j]?wlang("Saved locally","Salvo localmente"):wlang("SELECT: Save / like","SELECT: Salvar / curtir"));}
        else if(t->site==1){
            centered(480,250,1.7,site->color,"Gooble");box(196,270,568,42,C(255,255,255,255));text(212,297,.83,muted,"Explore the local web");
            for(int k=0;k<3;k++){int j=first+k;float x=80+k*270;box(x,338,256,68,C(255,255,255,255));web_text(x+12,375,232,.78,ink,web_title(t->site,j));if(t->focus==j)outline(x,338,256,68);}
        }else if(t->site==2||t->site==4||t->site==6){
            for(int k=0;k<3;k++){int j=first+k;float y=211+k*88;box(34,y,892,81,C(255,255,255,255));box(44,y+10,56,56,site->color);centered(72,y+47,1.15,WHITE,j==0?"1":j==1?"2":"3");web_text(114,y+30,790,.91,ink,web_title(t->site,j));web_text(114,y+57,720,.72,muted,web_body(t->site,j));if(web_likes[t->site][j])text(853,y+57,.65,site->color,"+1");if(t->focus==j)outline(34,y,892,81);}
        }else{
            for(int k=0;k<3;k++){int j=first+k;float x=34+k*298;box(x,215,284,245,C(255,255,255,255));web_art(t->site,j,x+8,223,268,155);web_text(x+10,408,264,.81,ink,web_title(t->site,j));web_text(x+10,438,264,.65,muted,t->site==5?"Concept - not for sale":t->site==7?"Fictional artwork":"Open local page");if(t->focus==j)outline(x,215,284,245);}
        }
    }
    box(0,478,960,66,C(222,230,240,255));text(29,507,.70,ink,"L/R: Tabs   X: Open   Circle: Back   Triangle: Home   Square: Forward");
    text(29,532,.64,muted,wlang("No internet, accounts, purchases or real messages.","Sem internet, contas, compras ou mensagens reais."));
}
static void browser_input(unsigned p){
    if(p&SCE_CTRL_LTRIGGER)browser_tab=(browser_tab+WEB_TABS-1)%WEB_TABS;
    if(p&SCE_CTRL_RTRIGGER)browser_tab=(browser_tab+1)%WEB_TABS;
    WebTab *t=&web_tabs[browser_tab];
    if(p&SCE_CTRL_CIRCLE){web_back(t);return;}
    if(p&SCE_CTRL_TRIANGLE){web_go(t,0);return;}
    if(p&SCE_CTRL_SQUARE){if(t->pos+1<t->len){t->site=t->history[++t->pos];t->article=-1;t->focus=0;}return;}
    if(t->article>=0){if(p&SCE_CTRL_SELECT)web_likes[t->site][t->article]^=1;return;}
    int max=t->site==0?7:5;
    if(p&SCE_CTRL_LEFT&&t->focus>0)t->focus--;
    if(p&SCE_CTRL_RIGHT&&t->focus<max)t->focus++;
    int step=t->site==0?4:1;
    if(p&SCE_CTRL_UP&&t->focus>=step)t->focus-=step;
    if(p&SCE_CTRL_DOWN&&t->focus+step<=max)t->focus+=step;
    if(p&SCE_CTRL_CROSS){
        if(t->site==0)web_go(t,t->focus+1);
        else if(t->site==1){const int links[]={4,8,7,6,2,5};web_go(t,links[t->focus]);}
        else t->article=t->focus;
    }
}
