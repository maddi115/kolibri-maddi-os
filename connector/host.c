// The connector: gives the AssemblyScript app a window, letters and a keyboard on KolibriOS.
#include "app.h"
#define WIDE 126                                                    // most letters across, and most rows
#define TALL 64
static int W=61,H=26,left0=8,top0=10,full;                          // letters across and down, where they start, full screen or not
typedef unsigned uint;

// Two sides of a split screen are two whole copies of the app, each with its own memory and letters.
struct w2c_env{char scr_[TALL][WIDE+1];u8 at_[TALL][WIDE];int cx_,cy_,ink_,cursor_,theme_,from_,to_,drag_,want_;char url_[4100];w2c_app app_;int on;u32 seen_[TALL];u8 mem_[1048576] __attribute__((aligned(16)));};
static struct w2c_env side[2],*cur=side; static int split;
#define scr cur->scr_
#define at cur->at_
#define cx cur->cx_
#define cy cur->cy_
#define ink cur->ink_
#define cursor cur->cursor_
#define theme cur->theme_
#define from cur->from_
#define to cur->to_
#define dragging cur->drag_
#define want cur->want_
#define url cur->url_
#define app cur->app_
#define mem cur->mem_
#define HIDE __attribute__((unused))
static wasm_rt_memory_t *grown;

static inline int sys(int a,int b,int c,int d,int S,int D){int r;__asm__ volatile("int $0x40":"=a"(r):"a"(a),"b"(b),"c"(c),"d"(d),"S"(S),"D"(D):"memory");return r;}
void *memset(void*d,int c,size_t n){u8*p=d;while(n--)*p++=c;return d;}
void *memcpy(void*d,const void*s,size_t n){u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
void *memmove(void*d,const void*s,size_t n){u8*p=d;const u8*q=s;if(p<q)while(n--)*p++=*q++;else while(n--)p[n]=q[n];return d;}
int memcmp(const void*a,const void*b,size_t n){const u8*p=a,*q=b;for(;n--;p++,q++)if(*p!=*q)return *p-*q;return 0;}
void quit(void){for(;;)sys(-1,0,0,0,0,0);}
void abort(void){quit();for(;;);}
void wasm_rt_trap(wasm_rt_trap_t t){(void)t;abort();}
bool wasm_rt_is_initialized(void){return 1;}
void wasm_rt_allocate_memory(wasm_rt_memory_t*m,uint64_t p,uint64_t max,bool is64){(void)is64;if(p>16)abort();m->data=mem;m->pages=p;m->max_pages=max;m->size=p*65536;grown=m;}
void wasm_rt_free_memory(wasm_rt_memory_t*m){(void)m;}
uint64_t wasm_rt_grow_memory(wasm_rt_memory_t*m,uint64_t d){return d?(uint64_t)-1:m->pages;}

void w2c_env_clear(struct w2c_env*e){(void)e;for(int y=0;y<TALL;y++)memset(scr[y],' ',WIDE);memset(at,0,sizeof at);cx=cy=0;}
static void nl(void){cx=0;if(++cy==H){memmove(scr[0],scr[1],(H-1)*(WIDE+1));memset(scr[H-1],' ',WIDE);memmove(at[0],at[1],(H-1)*WIDE);memset(at[H-1],0,WIDE);cy=H-1;}}
void w2c_env_put(struct w2c_env*e,u32 c){(void)e;if(c==10)nl();else if(c==8){if(!cx&&cy){cy--;cx=W;}if(cx){scr[cy][--cx]=' ';at[cy][cx]=0;}}else{if(cx>=W)nl();at[cy][cx]=ink;scr[cy][cx++]=c;}}
void w2c_env_style(struct w2c_env*e,u32 n){(void)e;if(n<8)ink=n;else if(n>=16&&n<20)theme=n-16;else if(n==32)cursor=0;else if(n==33)cursor=1;}


static int cancelled,postn; static int shoot(void); static int later;
void w2c_env_ask(struct w2c_env*e,u32 what,u32 p,u32 n){(void)e;want=what;if(n>4099)n=4099;memcpy(url,mem+p,n);url[n]=0;}

// ---- highlighting with the mouse ----
static int active;                                                  // which side has the keyboard
static int lit(int c){int a=from<to?from:to,b=from<to?to:from;return from>=0&&a!=b&&c>=a&&c<b;}
static void work(void); static void draw(void);
#define PAPER 0x0E1216                                              // the background
static const int accents[4]={0x2EE6A0,0xFFB454,0xF2F5F8,0x6CB6FF};  // green, amber, white, blue: the one bright color
static int inkof(int k){return k==1||k==4?accents[theme]:k==2?0x74808C:k==3?0xF2F5F8:k==5?0xB9E3D0:k==6?0x2B343D:k==7?0xFF7B72:0xC5CDD5;}
static int left(void){return left0+(cur-side)*(W*8+12);}
static void box(int x,int y,int w,int t,int c){sys(13,(x<<16)+w,(y<<16)+t,c,0,0);}
static void shape(int x,int y,int c,int n,int col){                 // letters 128 and up are drawn: lines, soft corners, bar, dot, typing mark
  if(c==128)box(x,y+8,n*8,1,col); else if(c==129)box(x+3,y,1,16,col); else if(c==134)box(x+2,y,3,16,col); else if(c==137)box(x,y+1,2,14,col);
  else if(c==135){box(x+2,y+5,4,6,col);box(x+1,y+6,6,4,col);}
  else if(c<134){int r=c&1,b=c>131;                                 // 130 top left, 131 top right, 132 and 133 the bottom ones
    box(r?x:x+7,y+8,r?1:1,1,col); box(r?x:x+6,y+8,2,1,col); box(r?x+2:x+4,b?y+7:y+9,r?1:2,1,col); if(r)box(x+1,b?y+7:y+9,1,1,col);
    box(r?x+3:x+3,b?y+6:y+10,1,1,col); box(x+3,b?y:y+11,1,b?6:5,col);}
}
static void lines(void){                                            // only rows that changed are drawn again
  int blink=cursor&&cx<W&&(!split||active==cur-side); char k=scr[cy][cx<W?cx:0]; if(blink)scr[cy][cx]='_';
  for(int y=0;y<H;y++){
    u32 sum=2166136261u+theme; for(int x=0;x<W;x++)sum=((sum^(u8)scr[y][x]^(at[y][x]<<8)^(lit(y*W+x)<<16))*16777619u); sum|=1;
    if(sum==cur->seen_[y])continue; cur->seen_[y]=sum;
    for(int x=0,s;x<W;x=s){
      int on=lit(y*W+x),i=at[y][x],g=(u8)scr[y][x]>127?(u8)scr[y][x]:0;
      for(s=x+1;s<W&&lit(y*W+s)==on&&at[y][s]==i&&((u8)scr[y][s]>127?(u8)scr[y][s]:0)==g&&(!g||g==128);s++);
      int flip=on||i==1,bg=flip?accents[theme]:i==5?0x1A2128:PAPER,px=left()+x*8,py=top0+y*16;
      if(g){box(px,py,(s-x)*8,16,bg);shape(px,py,g,s-x,flip?PAPER:inkof(i));}
      else sys(4,(px<<16)+py,0x50000000|(flip?PAPER:inkof(i)),(int)scr[y]+x,s-x,bg);
    }
  }
  if(blink)scr[cy][cx]=k;
}
static void work(void);
static void bars(void){                                            // a bright line over the side you're using
  if(!split)return; struct w2c_env*was=cur;
  for(int i=0;i<2;i++){cur=side+i;sys(13,((left()-4)<<16)+W*8+8,(top0-7<<16)+3,i==active?accents[theme]:0x2B343D,0,0);}
  cur=was; sys(13,((left0+W*8+5)<<16)+2,(top0-7<<16)+H*16+10,0x2B343D,0,0);
}
static void use(int i){if(i!=active&&(split||!i)){active=i;struct w2c_env*was=cur;cur=side;lines();if(split){cur=side+1;lines();}cur=was;bars();}}
static void mouse(void){
  int p=sys(37,1,0,0,0,0),b=sys(37,2,0,0,0,0)&1,i=split&&(p>>16)>left0+W*8+6; static int held;
  if(!held){if(b)use(i);cur=side+(b?active:i);} else cur=side+active;
  held=b; int x=(p>>16)-left(),y=(short)p-top0;
  int w=(short)sys(37,7,0,0,0,0); if(w){w2c_app_wheel(&app,w);lines();}
  if(!b){cur=side+active;x=(p>>16)-left();int d=dragging;dragging=0;if(d==1&&from==to&&from>=0){int c=from,col=(x<0?0:x>=W*8?W-1:x/8);from=to=-1;w2c_app_click(&app,col,c/W);work();lines();}return;}
  if(!dragging){dragging=(x>=-12&&x<W*8+12&&y>=0&&y<H*16)?1:2;if(dragging==1)from=to=-1;}
  if(dragging!=1)return;
  x=(x+4)/8;y/=16; if(x<0)x=0;if(x>W)x=W;if(y<0)y=0;if(y>=H)y=H-1;
  int c=y*W+x,old=to; if(from<0)from=c; to=c; if(old!=to)lines();
}
static void front(void){                                            // in full screen the keyboard is ours. Other programs that open at startup like to take it
  static u8 b[1024]; sys(9,(int)b,-1,0,0,0); if(b[70]&2)return; int me=sys(18,21,*(int*)(b+30),0,0,0); if(me&&sys(18,7,0,0,0,0)!=me)sys(18,3,me,0,0,0);
}
static int wide(void){return split?W*16+37:W*8+25;}
static int screenw(void){return (u32)sys(14,0,0,0,0,0)>>16;}       // both are one less than the real size
static int screenh(void){return sys(14,0,0,0,0,0)&0xffff;}
static int tall(void){return H*16+24+sys(48,4,0,0,0,0);}
static void draw(void){
  struct w2c_env*was=cur; memset(side[0].seen_,0,sizeof side[0].seen_); memset(side[1].seen_,0,sizeof side[1].seen_);
  sys(12,1,0,0,0,0);
  if(full){sys(0,screenw(),screenh(),0x010E1216,0,0);sys(13,screenw()+1,screenh()+1,PAPER,0,0);}   // no frame, just us
  else sys(0,(120<<16)+wide(),(60<<16)+tall(),0x340E1216,0,(int)"maddis-os (AssemblyScript)");
  if(!full)sys(71,1,(int)"maddis-os (AssemblyScript)",0,0,0);        // KolibriOS forgets the title if we started without a frame
  cur=side; lines(); if(split){cur=side+1;lines();} bars(); cur=was; sys(12,2,0,0,0,0);
}
// Works out how many letters fit, sizes the window, and tells the app. For full screen on or off, and for splitting.
static void layout(void){
  int sw=screenw()+1,sh=screenh()+1,w=61,h=26;
  if(full){w=split?(sw-20)/16:(sw-16)/8;h=(sh-16)/16;if(w>WIDE)w=WIDE;if(h>TALL)h=TALL;}
  W=w;H=h; left0=full?(sw-(split?w*16+12:w*8))/2:8; top0=full?(sh-h*16)/2:10;
  sys(18,25,2,-1,full,0);                                          // in full screen, stay above the KolibriOS taskbar
  if(full)sys(67,0,0,sw-1,sh-1,0); else sys(67,split?5:120,60,wide(),tall(),0);   // a 1024 screen just fits two sides
  struct w2c_env*was=cur;
  for(int i=0;i<2;i++){cur=side+i;if(!cur->on)continue; from=to=-1;
    if(cy>=H){int d=cy-H+1;memmove(scr[0],scr[d],H*(WIDE+1));memmove(at[0],at[d],H*WIDE);cy=H-1;}   // keep the last lines of the terminal
    for(int y=H;y<TALL;y++){memset(scr[y],' ',WIDE);memset(at[y],0,WIDE);}
    w2c_app_size(&app,W,H);}
  cur=was;
}

// ---- files ----
struct __attribute__((packed)) finfo{u32 op,a,b,n;void*buf;u8 z;const char*path;};
static int file(int op,int n,void*buf,const char*path,int*count){
  struct finfo f={op,0,0,n,buf,0,path}; int r,b=(int)&f;
  __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory"); if(count)*count=b; return r;
}
// Where our files are. The starter program tells us when we run straight from the USB stick; then there's no Xubuntu to help.
extern char params[]; static char base[64]="/hd1/1"; static int native,memory;
static const char*in(const char*name){static char p[96];int n=0;for(const char*s=base;*s;)p[n++]=*s++;p[n++]='/';while(*name)p[n++]=*name++;p[n]=0;return p;}
// The starter keeps the whole program in memory, on a disk of our own. Programs and settings are read from there, so the stick can be slow or gone.
static int kept; static const char*ram(const char*name){static char p[64]="/tmp5/1/";int n=8;while(*name)p[n++]=*name++;p[n]=0;return p;}
static const char*prog(const char*name){return kept?ram(name):in(name);}
static void feed(const char*s){while(*s)w2c_app_feed(&app,(u8)*s++);}
static u8 dir[32+304*32];
static int list(void){
  int n=0,r=file(1,32,dir,base,&n);
  if(r&&r!=6)return 2;
  for(int i=0;i<n&&i<32;i++){u8*d=dir+32+304*i;if((d[0]&8)||d[40]=='.')continue;feed((char*)d+40);feed(d[0]&16?"/\n":"\n");}
  return 0;
}

// ---- internet ----
static int neterr;
static int net(int fn,int s,int a,int b,int c){int r,x=fn;__asm__ volatile("int $0x40":"=a"(r),"+b"(x):"a"(75),"c"(s),"d"(a),"S"(b),"D"(c):"memory");neterr=x;return r;}
struct addr{unsigned short family;u8 port[2];u8 ip[4];u8 z[8];};
static int now(void){return sys(26,9,0,0,0,0);}                 // hundredths of a second
static const char low[]="\0\33" "1234567890-=\b\tqwertyuiop[]\r\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ",
  high[]="\0\33" "!@#$%^&*()_+\b\tQWERTYUIOP{}\r\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";
static int english(int k){                                        // physical key -> letter, always US English. 0 = nothing
  static int ext; k&=255; if(k==0xE0){ext=1;return 0;} int e=ext;ext=0;
  if(k>=0x80)return 0; int m=sys(66,3,0,0,0,0),num=(m&128)&&!e;   // m: 1,2 shift 4,8 ctrl 64 caps 128 num lock
  if(k>=0x47&&k<=0x53){
    static const int pad[]={262,256,260,'-',258,'5',259,'+',263,257,261,0,127};
    return num&&pad[k-0x47]!='-'&&pad[k-0x47]!='+'?"789-456+1230."[k-0x47]:pad[k-0x47]>=127||!e?pad[k-0x47]:0;}
  if(e)return k==0x1C?13:k==0x35?'/':0;
  if(k==0x3C)return 1002; if(k==0x3D)return 1003; if(k==0x57)return 1004;   // F2 split, F3 other side, F11 full screen
  if(k>=(int)sizeof low-1)return 0; int c=low[k];
  if(m&12)return c=='c'?3:c=='v'?22:c=='l'?12:c=='f'?6:c=='d'?4:c=='o'?15:c=='n'?14:0;
  if(m&0x30)return 0;
  int up=(m&3)!=0; if(c>='a'&&c<='z'&&(m&64))up=!up; return (u8)(up?high[k]:c);
}
static void beat(void);
static int stop(void){                                             // was Ctrl+C pressed while we wait?
  for(int k;((k=sys(2,0,0,0,0,0))&255)!=1;)if((k&255)==2){if(native)shoot();else later=1;}else if(english(k>>8)==3)cancelled=1; beat(); return cancelled;}
static int asking,stepped;                                         // while an AI thinks, the dots keep moving
static int recv_(int s,void*b,int n,int wait){                    // waits, but not forever
  for(int t=now(),spin=0;;){int r=net(7,s,(int)b,n,0x40);if(r>=0)return r; if(neterr!=6)return -1;   // 6 = nothing yet
    if(stop()||now()-t>wait)return -1; if(asking&&now()-stepped>=12){stepped=now();w2c_app_step(&app);lines();} if(spin<300){spin++;sys(68,1,0,0,0,0);}else sys(5,1,0,0,0,0);}
}
static int conn(int type,const u8*ip,int port){
  struct addr a={2,{port>>8,port},{ip[0],ip[1],ip[2],ip[3]},{0}};
  int s=net(0,2,type,0,0); if(s==-1)return -1;
  if(net(4,s,(int)&a,16,0)==-1){net(1,s,0,0,0);return -1;} return s;
}
static u8 pkt[600];
static int lookup(const char*h,u8*ip){                            // name -> address
  int v[4]={0},k=0; const char*p=h;
  for(;*p>='0'&&*p<='9'||*p=='.';p++)if(*p=='.'){if(++k>3)break;}else v[k]=v[k]*10+*p-'0';
  if(!*p&&k==3){for(int i=0;i<4;i++)ip[i]=v[i];return 1;}
  u32 dns=0; for(int d=1;d<8;d++){u32 x=sys(76,(1<<16)|(d<<8)|4,0,0,0,0);if(x&&x!=~0u){dns=x;break;}}
  if(!dns)return 0;
  for(int try=0;try<3;try++){
    int s=conn(2,(u8*)&dns,53); if(s==-1)return 0;
    u8 id=now(); memset(pkt,0,12); pkt[0]=0x4d;pkt[1]=id;pkt[2]=1;pkt[5]=1; int n=12;
    for(p=h;*p;){int L=n++,c=0;while(*p&&*p!='.'&&n<200){pkt[n++]=*p++;c++;}if(!c||c>63){net(1,s,0,0,0);return 0;}pkt[L]=c;if(*p)p++;}
    pkt[n++]=0;pkt[n++]=0;pkt[n++]=1;pkt[n++]=0;pkt[n++]=1; int q=n;
    net(6,s,(int)pkt,n,0); n=recv_(s,pkt,sizeof pkt,200); net(1,s,0,0,0);
    if(cancelled)return 0; if(n<q||pkt[0]!=0x4d||pkt[1]!=id)continue;
    int an=pkt[6]<<8|pkt[7],i=q;
    while(an--&&i<n){
      while(i<n&&pkt[i]&&pkt[i]<0xc0)i+=pkt[i]+1; i+=(i<n&&pkt[i]>=0xc0)?2:1;
      if(i+10>n)break; int ty=pkt[i]<<8|pkt[i+1],l=pkt[i+8]<<8|pkt[i+9]; i+=10;
      if(ty==1&&l==4&&i+4<=n){memcpy(ip,pkt+i,4);return 1;} i+=l;
    }
    return 0;
  }
  return 0;
}
static u8 file_[2000000]; static int flen;
static bool same(const char*a,const char*b){for(;*b;a++,b++)if(*a!=*b&&(*a|32)!=*b)return 0;return 1;}
// Reads a page. keep=1 stores it in file_, keep=0 gives it to the app. Returns a problem number, 0 = fine.
// post, if given, is text to send. Only our own PC gets the X-Maddis line.
static int get(const char*u,int keep,const char*post){
  static char host[64],req[1024],num[10]; static u8 b[1024]; static char head[1025]; u8 ip[4]; int port=80,n=0,i=0;
  if(same(u,"https://"))return 4; if(same(u,"http://"))u+=7;
  while(*u&&*u!='/'&&*u!=':'&&i<63)host[i++]=*u++; host[i]=0;
  if(*u==':'){port=0;for(u++;*u>='0'&&*u<='9'&&port<99999;u++)port=port*10+*u-'0';} if(!port||port>65535)return 1;
  if(native&&same(host,"10.0.2.2"))return 8;                        // no Xubuntu helper when we run from the stick
  if(!lookup(host,ip))return cancelled?6:1;
  int s=conn(1,ip,port); if(s==-1)return 2;
  int pl=postn; if(post&&!pl)while(post[pl])pl++; for(int v=pl,j=9;j>=0;j--){num[j]=j<9?'0'+v%10:0;if(j<9)v/=10;}
  const char*part[]={post?"POST ":"GET ",*u?u:"/"," HTTP/1.0\r\nHost: ",host,"\r\nUser-Agent: maddis-os\r\nConnection: close",keep&4?"\r\nX-Maddis: 1":"",post?"\r\nContent-Length: ":"",post?num:"","\r\n\r\n"};
  for(i=0;i<9;i++)for(const char*p=part[i];*p&&n<1023;)req[n++]=*p++;
  net(6,s,(int)req,n,0); if(post)for(int o=0,r;o<pl;o+=r)if((r=net(6,s,(int)post+o,pl-o,0))<=0)break;
  int body=0,h=0,code=0,size=-1,r,end=0; flen=0;
  while(!end&&!stop()&&(r=recv_(s,b,sizeof b,keep&2?12000:1000))>0)   // an AI gets 2 minutes
    for(i=0;i<r;i++){
    if(body){if(keep&1){if(flen==sizeof file_){end=1;break;}file_[flen++]=b[i];}else w2c_app_feed(&app,b[i]);if(size>=0&&++h==size){end=1;break;}continue;}
    if(h==1024){net(1,s,0,0,0);return 3;}
    head[h++]=b[i]; head[h]=0;
    if(h>3&&head[h-1]=='\n'&&head[h-2]=='\r'&&head[h-3]=='\n'){
      for(char*p=head;*p&&*p!='\n';p++)if(*p==' '){for(p++;*p>='0'&&*p<='9';p++)code=code*10+*p-'0';break;}
      for(char*p=head;*p;p++){
        if(same(p,"\ncontent-length: ")){size=0;for(p+=17;*p>='0'&&*p<='9';p++)size=size*10+*p-'0';}
        if(code/100==3&&same(p,"\nlocation: https://")){net(1,s,0,0,0);return 4;}
      }
      if(code!=200||!size){net(1,s,0,0,0);return 3;}
      body=1;h=0;
    }
  }
  // KolibriOS bug (kernel tcp_input.inc .do_data): it ignores the other side's goodbye if we hung up first, and keeps that
  // connection forever. About 470 of those and the internet stops. So: let the other side hang up first.
  if(end&&!same(host,"127."))while(recv_(s,b,sizeof b,200)>0);
  net(1,s,0,0,0); if(cancelled)return 6;
  if(!body)return 2; return (keep&1)&&flen!=size?3:0;               // never run a half-downloaded app
}
#define HOME "10.0.2.2:8123"                                        // your Xubuntu, as seen from the window

// ---- copy and paste, shared with KolibriOS and Xubuntu ----
static char text[4100],last[4100]; static int lost;                 // when the helper last didn't answer
#define nohost (lost&&now()-lost<1000)
struct clip{u32 size,type,enc;char s[4100];}; static struct clip cl;
static void copy(void){
  int a=from<to?from:to,b=from<to?to:from,n=0;
  for(int c=a;c<b;c++){
    text[n++]=(u8)scr[c/W][c%W]>127?' ':scr[c/W][c%W];
    if(c%W==W-1||c==b-1){int full=text[n-1]!=' ';while(n&&text[n-1]==' ')n--;if(c<b-1&&!(full&&c%W==W-1))text[n++]='\n';}
  }
  text[n]=0; from=to=-1; if(!n)return;
  cl.size=n+13;cl.type=0;cl.enc=1;memcpy(cl.s,text,n+1); sys(54,2,n+13,(int)&cl,0,0);
  if(!nohost){cancelled=0;if(get(HOME "/clip",5,text)==2)lost=now();else memcpy(last,text,n+1);}
  w2c_app_event(&app,5);
}
static void paste(void){
  int n=0; from=to=-1; text[0]=0;
  if(!nohost){cancelled=0;int r=get(HOME "/clip",5,0);if(r==2)lost=now();
    if(!r&&flen<4096){file_[flen]=0;if(flen+1>4096||memcmp(file_,last,flen+1)){memcpy(text,file_,flen+1);memcpy(last,file_,flen+1);n=flen;}}}
  int c=sys(54,0,0,0,0,0);
  if(!n&&c>0){u32*p=(u32*)sys(54,1,c-1,0,0,0);
    if((u32)p>1&&p!=(u32*)-1){if(p[1]==0&&p[0]>12){n=p[0]-12;if(n>4096)n=4096;memcpy(text,p+3,n);text[n]=0;}sys(68,13,(int)p,0,0,0);}}
  if(!text[0]&&last[0])memcpy(text,last,sizeof text);
  for(char*p=text;*p;p++)w2c_app_key(&app,*p<32&&*p>0?' ':*p);     // a pasted new line never presses Enter for you
  if(text[0])w2c_app_event(&app,6);
}
static void words(int v){char s[12];int i=11;s[11]=0;do s[--i]='0'+v%10;while(v/=10);feed(s+i);}
#include "web.h"
#include "shot.h"
static int chat(void){                                              // your PC passes the message on to the AI
  if(native)return nativechat(); asking=1; int r=get(HOME "/ask",7,url); asking=0; if(!r){file_[flen<(int)sizeof file_-1?flen:(int)sizeof file_-1]=0;feed((char*)file_);} return r;
}
static int ready(void){if(native)return nativeready(); int r=get(HOME "/ai",5,0);if(!r){file_[flen]=0;feed((char*)file_);}return r;}   // which AIs have a key
// ---- the tiny web server (server/hello.c), which keeps its log in memory we both can see ----
struct log{int count,beat,quit;u8 ip[32][4];}; static volatile struct log*logs; static int logged;
static void beat(void){if(logs)logs->beat++;}
static int serve(void){
  if(!logs){logs=(void*)sys(68,22,(int)"maddis-serve",sizeof(struct log),5,0);if((u32)logs<4096){logs=0;return 2;}}
  logs->quit=0; int was=logs->beat; logs->beat=was+1;
  struct __attribute__((packed)){u32 op,a;const char*arg;u32 c,d;u8 z;const char*path;}f={7,0,"quiet",0,0,0,prog("hello")};
  int r,b=(int)&f; __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory"); if(r<=0)return 2;
  logged=logs->count; sys(5,20,0,0,0,0); return 0;
}
static void visits(void){                                          // tell the terminal who came by
  if(!logs)return; beat(); int n=logs->count,more=n-logged-4; if(n==logged)return;
  if(more>0)logged+=more; else more=0;
  struct w2c_env*was=cur;
  for(;logged<n;logged++){volatile u8*i=logs->ip[logged&31];for(int s=0;s<=split;s++){cur=side+s;if(cur->on)w2c_app_visit(&app,logged+1,i[0],i[1],i[2],i[3],more);}more=0;}
  for(int s=0;s<=split;s++){cur=side+s;lines();} cur=was;
}
#include "sound.h"
static int mine(const char*u){if(same(u,"http://"))u+=7;return same(u,"localhost")?9:same(u,"127.0.0.1")?9:0;}
static int local(int keep){                                        // localhost: visit our own web server, without leaving KolibriOS
  static char u[4200]; const char*p=url; if(same(p,"http://"))p+=7; p+=9; if(*p==':')for(p++;*p>='0'&&*p<='9';p++);
  int n=0; for(const char*s="127.0.0.1";*s;)u[n++]=*s++;           // KolibriOS only answers itself on this address
  while(*p)u[n++]=*p++; u[n]=0; return get(u,keep,0);
}
static void say(int v,const char*t){char s[12];int i=11;s[11]=0;do s[--i]='0'+v%10;while(v/=10);feed(s+i);feed(t);}
static int speed(void){                                            // 3000 pages from ourselves to ourselves, down one connection
  static const u8 me[4]={127,0,0,1}; static const char ask_[]="GET / HTTP/1.1\r\nHost: localhost\r\n\r\n"; static char b[2048];
  int s=conn(1,me,80); if(s==-1)return 2; int t=now(),n=0;
  for(;n<3000;n++){
    if(net(6,s,(int)ask_,sizeof ask_-1,0)<=0)break;
    int got=0,r; while((r=recv_(s,b+got,sizeof b-got,300))>0){got+=r;if(got>6&&!memcmp(b+got-7,"program",7)||got==sizeof b)break;}
    if(r<=0)break;
  }
  t=now()-t; net(1,s,0,0,0); if(cancelled)return 6; if(!n)return 2; if(t<1)t=1;
  say(n," pages in ");say(t*10," ms\n");say(n*100/t," pages a second, ");int us=t*10000/n;say(us/1000,".");if(us%1000<100)feed("0");if(us%1000<10)feed("0");say(us%1000," ms each\n"); return 0;
}
static int page(void){                                             // your PC does the https part and hands back the page
  if(mine(url)){feed("http://localhost:8080/\n");return local(0);}
  if(native)return webpage(url);
  if(!same(url,"http://")&&!nohost){int r=get(HOME "/page",6,url);if(r!=2)return r;lost=now();}
  if(same(url,"https://"))return 4;
  feed(url);feed("\n"); return get(url,0,0);                       // plain http goes straight out from KolibriOS
}
// Settings and bookmarks. In the window they're kept in memory and Xubuntu saves them. From the stick we save them ourselves.
static const char*spot(int i,const char*name){                     // the places to look, in order
  static char p[40]; if(native)return kept?(i==0?ram(name):i==1?in(name):0):i?0:in(name); if(i==2)return in(name); if(i>2)return 0;
  int n=0;for(const char*s=i?"/sys/":"/tmp0/1/";*s;)p[n++]=*s++;while(*name)p[n++]=*name++;p[n]=0;return p;
}
static int readkept(const char*name,int max){
  static u8 b[4100]; const char*p; for(int i=0;(p=spot(i,name));i++){int n=0,r=file(0,max,b,p,&n);if((!r||r==6)&&n>0&&n<=max){b[n]=0;feed((char*)b);return 0;}} return 0;
}
// The stick keeps a list of where the pieces of each file are. If the power goes off while that list changes, it can get damaged.
// So these two files always stay the same size, and we write over them. Then the list never changes. Nothing new = nothing written.
static int over(const char*p,int size){
  static u8 b[4100],i[40]; int n=0; while(url[n])n++; if(n>size)size=n; memcpy(b,url,n); memset(b+n,0,size-n);
  if(!file(5,0,i,p,0)&&*(int*)(i+32)==size){static u8 old[4100];int g=0,r=file(0,size,old,p,&g);if(!r&&g==size&&!memcmp(old,b,size))return 0; return file(3,size,b,p,0);}
  return file(2,size,b,p,0);
}
static void keep_(const char*name){if(native){over(in(name),name[7]=='w'?4000:39);if(kept)over(ram(name),name[7]=='w'?4000:39);return;}
  int n=0;while(url[n])n++; for(int i=0;i<2;i++){const char*p=spot(i,name);if(!p||(!file(2,n,url,p,0)&&!kept))break;}}
static int load(void){if(native)feed("u");return readkept("maddis.set",39);}
static int books_(void){return readkept("maddis.web",4000);}
static void savebooks(void){
  if(!*url){url[0]='\n';url[1]=0;} keep_("maddis.web"); if(!nohost){cancelled=0;if(get(HOME "/books",5,url)==2)lost=now();}
}
static void save(void){keep_("maddis.set"); if(!nohost){cancelled=0;if(get(HOME "/save",5,url)==2)lost=now();}}   // and on the stick, for next time
static int update(void);
static void splitto(int n){                                        // 1 = two sides, 0 = back to one
  if(n==split)return; split=n; if(!n)active=0;
  layout();
  if(n&&!side[1].on){struct w2c_env*was=cur;cur=side+1;from=to=-1;cursor=1;cur->on=1;w2c_env_clear(0);wasm2c_app_instantiate(&app,cur);w2c_app_start(&app);work();w2c_app_size(&app,W,H);cur=was;}
  draw();
}
static void other(void){                                           // the other side reads the settings again
  struct w2c_env*was=cur; cur=cur==side?side+1:side; if(cur->on){w2c_app_refresh(&app);work();if(split||cur==side)lines();} cur=was;
}
static int fullscreen(void){                                       // "s" is the setting, asked once when we open
  static int began; if(url[0]=='s'){if(began++||full)return 0;} full=!full; layout(); draw(); return 0;
}
static int netsurf(void){                                         // the bigger browser that comes with KolibriOS. It downloads itself the first time
  if(full){url[0]=0;fullscreen();} static const char*const spots[]={"/sys/network/netsurf","/kolibrios/netsurf/netsurf"};
  for(int i=0;i<2;i++)if(file(7,0,0,spots[i],0)>0)return 0; return 1;
}
static int music(int play){                                        // your PC makes the sound
  static int began; if(play&&url[0]=='s'&&began++)return 0;
  if(native)return !play?hush():url[0]=='p'&&!hush()?14:sound(url[0]=='s'?2:1);   // 14 = it was playing, so now it's off
  int r=get(HOME "/music",5,!play?"x":url[0]=='s'?"s":"t"); return !r&&flen&&file_[0]=='x'?14:r;
}
static int stick(void){                                            // really read from the stick, a different spot each time. 0 = fine
  static u8 b[4096]; static u32 spot_; struct finfo f={5,0,0,0,b,0,root("song.pcm")}; int r,x=(int)&f; __asm__ volatile("int $0x40":"=a"(r),"+b"(x):"a"(70):"ecx","edx","esi","edi","memory");
  if(r==5)return file(5,0,b,in("maddis"),0); if(r)return r; u32 n=*(u32*)(b+32); if(n<8192)return 0;
  spot_=(spot_+now()*4096u+1048576)%(n-4096)&~4095u; struct finfo g={0,spot_,0,4096,b,0,root("song.pcm")}; x=(int)&g; __asm__ volatile("int $0x40":"=a"(r),"+b"(x):"a"(70):"ecx","edx","esi","edi","memory"); return r;
}
// X hides us. We keep running, so the icon brings everything back at once, with no loading. "quit" is the real goodbye.
static int hide(void){static u8 b[1024];sys(9,(int)b,-1,0,0,0);return sys(18,22,1,*(int*)(b+30),0,0)?1:0;}
static int again(void){hush();if(logs)logs->quit=1;sys(5,50,0,0,0,0);return sys(18,9,3,0,0,0);}   // first let everything finish writing
static int check(void){                                            // read the whole stick part of maddis-os back. Changes nothing
  if(!native||memory)return 8; static const char*const n[]={"maddis","sound","monsound.sys","cacert.pem","hello"}; int bad=0;
  for(int i=0;i<5;i++){int a=readall(in(n[i]),file_,1000000),b=kept?readall(ram(n[i]),file_+1000000,1000000):a; if(!a||a!=b||(kept&&memcmp(file_,file_+1000000,a))){feed("  damaged: ");feed(n[i]);feed("\n");bad++;}}
  if(!bad)feed("program files: fine\n"); static u8 i_[40]; if(file(5,0,i_,root("song.pcm"),0)){feed("song:          none\n");return bad?1:0;}
  u32 size=*(u32*)(i_+32),at_=0; while(at_<size&&!stop()){u32 k=size-at_<262144?size-at_:262144; struct finfo f={0,at_,0,k,file_,0,root("song.pcm")}; int r,x=(int)&f; __asm__ volatile("int $0x40":"=a"(r),"+b"(x):"a"(70):"ecx","edx","esi","edi","memory"); if(r||(u32)x!=k)break; at_+=k;}
  if(cancelled)return 6; feed(at_<size?"song:          damaged\n":"song:          fine\n"); return bad||at_<size?1:0;
}
static int status(void){                                           // what works right now, in plain words
  feed("version:      v9.3, 2026-12-26\n"); feed(memory?"started from: the small spare copy. the stick did not open\n":kept?"started from: memory. opens without the stick\n":native?"started from: the USB stick\n":"started from: a window on Xubuntu\n");
  u32 ip=0; for(int d=1;d<8;d++){u32 x=sys(76,(1<<16)|(d<<8)|2,0,0,0,0);if(x&&x!=~0u){ip=x;break;}}
  if((ip&0xFFFF)==0xFEA9)feed("internet:     no, the router didn't answer\n");     // KolibriOS made this one up itself
  else if(ip){feed("internet:     yes, address ");for(int i=0;i<4;i++){words((ip>>(i*8))&255);feed(i<3?".":"\n");}} else feed("internet:     no address yet. is the cable in?\n");
  feed("screen:       ");words(screenw()+1);feed(" x ");words(screenh()+1);feed("\n");
  feed(memory?"saving:       only until you turn the PC off\n":native?"saving:       on the stick\n":"saving:       by Xubuntu\n");
  if(native&&!memory){int e=stick();if(e){feed("stick:        error ");words(e);feed(". it did not answer\n");}else feed("stick:        fine\n");}
  if(talk&&talk->line[0]){static char l[121];for(int i=0;i<120;i++)l[i]=talk->line[i];feed("sound:        ");feed(l);feed("\n");} if(native)feed(memory?"I keep looking for the stick. if nothing happens, type restart\n":""); return 0;
}
static int newchat(void){if(native){talkn=0;memset(talk_,0,sizeof talk_);return 0;}return get(HOME "/new",5,"x");}
static void leave(void){if(logs)logs->quit=1;if(native)hush();quit();}
static void work(void){                                            // do what the app asked for
  while(want){
    int w=want; want=0; cancelled=0;
    if(w==5){save();other();continue;}
    if(w==8){savebooks();other();continue;}
    if(split||cur==side)lines();
    int r=w==1?list():w==2?page():w==4?chat():w==6?load():w==7?(native?netsurf():get(HOME "/open",5,url)):w==9?books_():w==10?serve():w==11?(splitto(!split),0):w==12?speed():w==13?(logs?(logs->quit=1,logs=0,0):1):w==14?newchat():w==15?fullscreen():w==22?shoot():w==23?(native?sound(0):8):w==16?music(1):w==17?music(0):w==18?ready():w==24?(native?hide():8):w==25?(native?(leave(),0):8):w==19?status():w==21?netsurf():w==26?check():w==20?again():update();
    w2c_app_done(&app,r);
    if(w==10&&!r){                                                 // terminal on this side, the page on the other
      struct w2c_env*was=cur; splitto(1); cur=was==side?side+1:side; w2c_app_local(&app); work(); lines(); cur=was; bars();
    }
  }
}
static int update(void){
  if(native)return upgrade();
  if(get(HOME "/maddis",5,0)||flen<36||memcmp(file_,"MENUET01",8))return 5;
  const char*spots[]={"/tmp0/1/maddis","/sys/maddis"};
  for(int i=0;i<2;i++)if(!file(2,flen,file_,spots[i],0)&&file(7,0,0,spots[i],0)>0)quit();
  return 5;
}
static void comeback(void){                                        // we run from memory: is the stick answering again?
  static int last_; static char dir_[]="/usbhd0/1/apps",path[]="/usbhd0/1/apps/maddis"; static u8 about[40]; if(now()-last_<200)return; last_=now();
  for(int i=0;i<8;i++)for(int p=1;p<4;p++){dir_[6]=path[6]='0'+i;dir_[8]=path[8]='0'+p; if(file(5,0,about,path,0))continue;
    toast("The stick is back. Opening maddis-os from it");sys(5,150,0,0,0,0); if(launch(path,dir_)>0)quit();}
}
void main_(void){
  if(params[0]=='/'){int i=0;for(;params[i]&&i<63;i++)base[i]=params[i];base[i]=0;memory=same(base,"/sys");native=memory||same(base,"/usbhd");}
  if(native&&!memory){static char w[64];int n=0,r=file(0,63,w,ram("where"),&n);if((!r||r==6)&&n>0&&n<63){w[n]=0;int i=0;while(w[i]&&w[i]==base[i])i++;kept=!w[i]&&!base[i];}}
  sys(68,11,0,0,0,0); sys(66,1,1,0,0,0); sys(40,0xC0000027,0,0,0,0); sys(66,4,0x58,0,0,0);   // F12 reaches us from any program
 
  from=to=-1; cursor=1; cur->on=1; w2c_env_clear(0); wasm2c_app_instantiate(&app,cur); w2c_app_start(&app); work(); lines();
  int settle=now()+500;                                            // the first 5 seconds, also in a window
  for(;;){
    int busy=0; for(int i=0;i<=split;i++){cur=side+i;busy|=w2c_app_moving(&app);}   // is an answer typing itself out?
    int early=now()<settle,e=sys(23,busy?3:logs||toasted?15:early?25:full?50:memory?200:500,0,0,0,0); if(full||early)front(); if(memory)comeback(); visits(); if(later){later=0;shoot();} untoast();
    if(busy&&now()-stepped>=3){stepped=now();for(int i=0;i<=split;i++){cur=side+i;w2c_app_step(&app);lines();}}
    cur=side+active;
    if(e==1)draw();
    else if(e==2){int k; while(((k=sys(2,0,0,0,0,0))&255)!=1){
      if((k&255)==2){shoot();continue;}                             // the only key we asked for this way is F12
      k=english(k>>8); if(!k)continue;
      if(k==1002){splitto(!split);use(split);cur=side+active;continue;}
      if(k==1003){if(split){use(!active);cur=side+active;}continue;}
      if(k==1004){url[0]=0;fullscreen();continue;}
      if(k==22)paste();
      else if(k==3&&from>=0&&from!=to)copy();
      else{from=to=-1; w2c_app_key(&app,k);}
      work();
    } lines(); bars();}
    else if(e==6)mouse();
    else if(e==3&&((sys(17,0,0,0,0,0)>>8)&0xffffff)==1){if(!native||hide())leave();}
  }
}
