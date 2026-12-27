// Plays the startup song, or three beeps, through the monitor. maddis-os starts it with "beep" or "song".
// The driver (sound/monsound.asm) only passes numbers along. Everything about how sound works is in here.
// Two parts of the graphics card matter: the sound part (a standard called HD Audio), and the picture part, which has to
// be told to send sound next to the picture. Those settings come from the open source driver in Linux (nouveau, MIT).
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32;
static int sys(int a,int b,int c,int d,int S){int r;__asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(a),"c"(c),"d"(d),"S"(S),"D"(0):"memory");return r;}
void*memset(void*d,int c,__SIZE_TYPE__ n){u8*p=d;while(n--)*p++=c;return d;}
void*memcpy(void*d,const void*s,__SIZE_TYPE__ n){u8*p=d;const u8*q=s;while(n--)*p++=*q++;return d;}
extern char params[];
// what maddis-os can see: state 1 = getting ready, 2 = playing, 3 = done, 4 = it didn't work
struct talk{int state,quit;char line[120];}; static volatile struct talk*talk;
static void quit(void){for(;;)sys(-1,0,0,0,0);}
static void nap(int n){sys(5,n,0,0,0);}                             // hundredths of a second
static int now(void){return sys(26,9,0,0,0);}

// ---- a report, saved as sound.txt next to the apps. For when it doesn't work ----
static char rep[16000]; static int rn;
static void out(const char*s){while(*s&&rn<15900)rep[rn++]=*s++;}
static void hex(const char*name,u32 v){out(name);out(" ");char b[9];b[8]=0;for(int i=7;i>=0;i--){b[i]="0123456789abcdef"[v&15];v>>=4;}out(b);out("\n");}
struct __attribute__((packed)) finfo{u32 op,a,b,n;void*buf;u8 z;const char*path;};
static int file(int op,u32 at,int n,void*buf,const char*path,int*count){
  struct finfo f={op,at,0,n,buf,0,path}; int r,b=(int)&f;
  __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory"); if(count)*count=b; return r;
}
static char base[64]; static char*in(const char*name,int up){            // up = next to the apps folder, not in it
  static char p[100]; int n=0; for(char*s=base;*s;)p[n++]=*s++; if(up)while(n&&p[n-1]!='/')n--; else p[n++]='/'; while(*name)p[n++]=*name++; p[n]=0; return p;
}
// In memory. Only a problem goes on the stick, because the less we write, the less can go wrong when the power goes off.
static void report(int bad){static u8 about[40];int n=0;if(file(5,0,0,about,"/tmp5/1/where",0)||bad)file(2,0,rn,rep,in("sound.txt",0),&n);if(!bad)file(2,0,rn,rep,"/tmp5/1/sound.txt",0);}
static void end(int state,const char*line){
  out(line);out("\n");report(state==4||params[0]!='s'); if(talk){int i=0;for(;line[i]&&i<119;i++)talk->line[i]=line[i];talk->line[i]=0;talk->state=state;} quit();
}

// ---- the driver ----
#define RING 524288                                                 // 2.7 seconds of sound
static int drv; static u32 info[134];                               // ids, addresses, and where our 130 pages really are
static int ask(int code,void*i,int il,void*o,int ol){int c[6]={drv,code,(int)i,il,(int)o,ol};return sys(68,17,(int)c,0,0);}
static u32 rd(u32 at,int size){u32 a[2]={at,size},v=0;ask(2,a,8,&v,4);return v;}
static void wr(u32 at,int size,u32 v){u32 a[3]={at,size,v};ask(3,a,12,0,0);}
static u32 gr(u32 at){u32 v=0xBAD0BAD0;ask(4,&at,4,&v,4);return v;}
static int gw(u32 at,u32 v){u32 a[2]={at,v};return ask(5,a,8,0,0);}
static void gm(u32 at,u32 mask,u32 v){gw(at,(gr(at)&~mask)|v);}
static void put(const void*s,int n,u32 at){u32 a[3]={(u32)s,n,at};ask(6,a,12,0,0);}
static u32 look(u32 at){u32 v=0;ask(7,&at,4,&v,4);return v;}

// ---- the picture part: turn sound on next to the picture ----
static int fresh;                                                   // the monitor wasn't getting sound before
static int screen(void){                                            // 0 = nothing to do or done
  u32 id=gr(0),chip=(id>>20)&0x1ff; hex("card",id);
  if(chip<0x160||chip>0x17f)return 1;                               // settings below are for RTX 20 and 30 cards only
  hex("sound allowed on",gr(0x08a15c));
  int sor=-1,head=0; u32 how=0;
  for(int i=0;i<8;i++){u32 c=gr(0x688300+i*0x20);if(c){hex("cable",i);hex(" now",c);hex(" next",gr(0x680300+i*0x20));}
    if(sor<0&&(c&0xff)&&(c>>8&15)!=0){sor=i;how=c;}}
  if(sor<0)return 2; while(!(how>>head&1))head++;
  u32 h=head*0x400,p=head*0x800,s=0x10ec00+sor*0x30+head*4;
  hex("screen",head); hex(" total",gr(0x68a064+h)); hex(" blank end",gr(0x68a06c+h)); hex(" blank start",gr(0x68a070+h)); hex(" speed",gr(0x68a00c+h));
  int total=gr(0x68a064+h)&0xffff,wide=(gr(0x68a070+h)&0xffff)-(gr(0x68a06c+h)&0xffff),blank=total-wide; if(wide<640||blank<80||blank>2000)blank=280;
  int room=(blank-56-18)/32; if(room>31)room=31; if(room<1)room=1;
  static const u32 watch[]={0x6f0000,0x6f0004,0x6f0008,0x6f000c,0x6f0080,0x6f0084,0x6f00c0,0x6f00cc,0x6f0100,0x6f0104,0x6f0108,0x6f010c};
  for(int i=0;i<12;i++)hex(" was",gr(watch[i]+h)); hex("hdmi was",gr(0x6165c0+p)); hex("pair was",gr(0x616528+p)); hex("plug was",gr(s+0x10));
  fresh=!(gr(0x6165c0+p)&0x40000000)||(gr(s+0x10)&3)!=3; int kind=how>>8&15; if(kind==1||kind==2||kind==5){
    if(!(gr(0x6f0000+h)&1)){                                        // "this is a normal picture": monitors expect that line on HDMI
      gw(0x6f0008+h,0x000d0282);gw(0x6f000c+h,0x0000006f);gw(0x6f0010+h,0);gw(0x6f0014+h,0);gw(0x6f0018+h,0);gm(0x6f0000+h,1,1);}
    gm(0x6f00c0+h,1,0); gw(0x6f00cc+h,0x10); gm(0x6f00c0+h,1,1);
    gw(0x6f0080+h,0x82000000);                                      // let the card work out the sound clock
    gm(0x6165c0+p,0x401f007f,0x40000000|room<<16|56);               // HDMI on, with room for sound
  }
  gm(0x616528+p,0x70,head<<4);                                      // this screen's sound goes to this cable
  gm(s+0x10,0x80000001,0x80000001);                                 // tell the sound part: a monitor is there
  static const u8 about[96]={0x10,0,6,0,0x60,0x10,0,1,[20]=0x09,0x07,0x07};   // and it takes stereo, 32 to 48 kHz, 16 to 24 bit
  for(int i=0;i<96;i++)gw(s,i<<8|about[i]); gm(s+0x10,0x80000002,0x80000002);
  hex("hdmi",gr(0x6165c0+p)); hex("pair",gr(0x616528+p)); hex("plug",gr(s+0x10)); hex("clock",gr(0x6f0080+h)); return 0;
}

// ---- the sound part ----
static int cad,wp;
static int verb(u32 v){                                             // one question to the sound part, one answer
  static int lost; wp=(wp+1)&255; u32 q=(u32)cad<<28|v; int was=rd(0x58,2)&255; put(&q,4,129*4096+wp*4); wr(0x48,2,wp);
  for(int i=0;i<4000;i++){int r=rd(0x58,2)&255;if(r!=was){wr(0x5d,1,5);return look(129*4096+2048+((was+1)&255)*8);} if(i>200)sys(68,1,0,0,0);}
  if(lost++<5)hex("no answer to",q); return -1;
}
#define say(nid,cmd,v) verb((nid)<<20|(cmd)<<8|(v))                 // short questions
#define set(nid,cmd,v) verb((nid)<<20|(cmd)<<16|(v))                // with a 16 bit number
static int wake(void){
  wr(8,4,rd(8,4)&~1u); for(int i=0;i<100&&rd(8,4)&1;i++)nap(1); nap(1); wr(8,4,rd(8,4)|1); for(int i=0;i<100&&!(rd(8,4)&1);i++)nap(1);
  if(!(rd(8,4)&1))return 1; nap(5); int who=rd(0xe,2); hex("listeners",who); if(!who)return 2; cad=0; while(!(who>>cad&1))cad++;
  wr(0x20,4,0); wr(0x4c,1,0); wr(0x5c,1,0); for(int i=0;i<50&&(rd(0x4c,1)&2||rd(0x5c,1)&2);i++)nap(1);   // answers off while we set them up
  u32 at=info[4+129]; wr(0x40,4,at); wr(0x44,4,0); wr(0x4e,1,2); wr(0x48,2,0); wr(0x4a,2,0x8000); for(int i=0;i<20&&!(rd(0x4a,2)&0x8000);i++)sys(68,1,0,0,0);
  wr(0x4a,2,0); for(int i=0;i<20&&rd(0x4a,2)&0x8000;i++)nap(1);
  wr(0x50,4,at+2048); wr(0x54,4,0); wr(0x5e,1,2); wr(0x58,2,0x8000); wr(0x5a,2,1); wp=0; wr(0x4c,1,2); wr(0x5c,1,3); nap(1); return 0;
}
static int pin,dac;
static int route(int real){                                         // find the way from the sound to the monitor
  int id=say(0,0xf00,0); hex("sound chip",id); if(id==-1||!id)return 1;
  int sub=say(0,0xf00,4),fg=0; for(int i=sub>>16&255,n=sub&255;n-->0;i++)if((say(i,0xf00,5)&0xff)==1){fg=i;break;} if(!fg)return 2;
  say(fg,0x705,0); nap(2); sub=say(fg,0xf00,4); int first=sub>>16&255,n=sub&255; pin=dac=0;
  for(int try=0;try<20&&!pin;try++){                                // the monitor can take a moment to show up
    for(int i=first;i<first+n;i++){
      u32 w=say(i,0xf00,9); if((w>>20&15)!=4)continue; u32 can=say(i,0xf00,0xc); if(!(can&0x10))continue;
      say(i,0x705,0); u32 there=say(i,0xf09,0); if(!try||there>>31){hex("way out",i);hex(" can",can);hex(" there",there);}
      if(!pin&&(!real||there>>31))pin=i;
    } if(!pin)nap(10);
  }
  if(!pin)return 3; u32 list=say(pin,0xf02,0); hex("from",list); dac=list&0x7f; if(!dac)return 4; if((say(pin,0xf00,0xe)&0x7f)>1)say(pin,0x701,0);
  hex("using",dac); hex(" takes",say(dac,0xf00,0xa)); return 0;
}
static u32 sd; static int silent;
static void stopit(void){wr(sd,1,rd(sd,1)&~2);for(int i=0;i<50&&rd(sd,1)&2;i++)nap(1);}
static int start(int real){                                         // our memory goes around and around, 48000 times a second
  static u32 list[128*4]; for(int i=0;i<128;i++){list[i*4]=info[4+i];list[i*4+1]=0;list[i*4+2]=4096;list[i*4+3]=0;} put(list,sizeof list,128*4096);
  sd=0x80+(rd(0,2)>>8&15)*0x20; wr(sd,1,0); wr(sd,1,1); for(int i=0;i<50&&!(rd(sd,1)&1);i++)nap(1); wr(sd,1,0); for(int i=0;i<50&&rd(sd,1)&1;i++)nap(1);
  say(dac,0x705,0); say(pin,0x705,0);
  wr(sd+3,1,0x1c); wr(sd+2,1,0x10); wr(sd+8,4,RING); wr(sd+0xc,2,127); wr(sd+0x12,2,0x11); wr(sd+0x18,4,info[4+128]); wr(sd+0x1c,4,0); wr(0x70,4,0);
  set(dac,2,0x11); if(real){say(dac,0x70d,1);say(dac,0x72d,1);} say(dac,0x706,0x10);
  if(say(dac,0xf00,9)&4)set(dac,3,0xb000|(say(dac,0xf00,0x12)&0x7f)); if(say(pin,0xf00,9)&4)set(pin,3,0xb000|(say(pin,0xf00,0x12)&0x7f));
  if(real){                                                         // the note that goes along: "this is stereo sound"
    for(int i=0;i<8;i++)say(pin,0x734,(i<2?i:15)<<4|i);
    static const u8 note[]={0x84,1,0x0a,0x70,1,0,0,0,0,0}; say(pin,0x730,0); say(pin,0x732,0); say(pin,0x730,0); for(int i=0;i<10;i++)say(pin,0x731,note[i]); say(pin,0x730,0); say(pin,0x732,0xc0);
  }
  say(pin,0x707,0x40); wr(sd,1,2);
  hex("way out set",say(pin,0xf07,0)); hex("sound set",say(dac,0xf06,0)); hex("form",say(dac,0xa00,0)); hex("note",say(pin,0xf32,0)); hex("running",rd(sd,4));
  u32 a=rd(sd+4,4); nap(10); u32 b=rd(sd+4,4); hex("place",a); hex(" later",b); return a==b;   // moving?
}
static short pcm[8192];                                             // 4096 moments, left and right
static u32 done_; static int broke, songat,left,quiet;
// The song comes from the stick once. While it plays we keep it in memory, so the next time the stick isn't needed.
#define KEEP "/tmp5/1/song.pcm"
static int keeping,fromram;
static void fill(int song){                                         // the next bit of sound
  if(quiet>0){quiet--;memset(pcm,0,sizeof pcm);return;}             // monitors swallow the first moment
  if(song){int n=0;memset(pcm,0,sizeof pcm);if(left>0){int r=file(0,songat,sizeof pcm,pcm,fromram?KEEP:in("song.pcm",1),&n);if((r&&r!=6)||n<=0){broke=r?r:6;n=left=0;}if(n>0&&keeping){if(file(songat?3:2,songat,n,pcm,KEEP,0))keeping=0;else if(n==left)file(2,0,4,"done","/tmp5/1/song.ok",0);} songat+=n;left-=n;for(int i=0;i<8192;i++)pcm[i]=pcm[i]*6/10;}return;}
  static double c=1,s=0; static int t;                              // three beeps: half a second on, half off
  for(int i=0;i<4096;i++,t++){double x=c*0.99834183-s*0.05756402;s=s*0.99834183+c*0.05756402;c=x; if((t&1023)==0){double g=1.5-0.5*(c*c+s*s);c*=g;s*=g;}
    int on=t<144000&&t%48000<24000,k=t%48000,soft=k<480?k:24000-k<480?24000-k:480; pcm[i*2]=pcm[i*2+1]=on?(short)(s*9000*soft/480):0;}
}
void main_(void){
  sys(68,11,0,0,0); int r,b=22;
  __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(68),"c"("maddis-sound"),"d"(sizeof(struct talk)),"S"(5):"memory"); if((u32)r>4096)talk=(void*)r;
  int song=params[0]=='s',i=0; for(const char*p=params+5;*p&&i<63;)base[i++]=*p++; base[i]=0; if(talk){talk->state=1;talk->quit=0;talk->line[0]=0;}
  out(song?"maddis-os sound report: song\n":"maddis-os sound report: beep\n");
  if(song){static u8 about[40]; fromram=!file(5,0,0,about,"/tmp5/1/song.ok",0)&&!file(5,0,0,about,KEEP,0); keeping=!fromram; hex("from memory",fromram); if(!fromram&&file(5,0,0,about,in("song.pcm",1),0))end(4,"No song on the stick yet. The README says how to add one.");left=*(int*)(about+32);hex("song",left);}
  drv=sys(68,16,(int)"MONSOUND",0,0); if(!drv)drv=sys(68,21,(int)"/tmp5/1/monsound.sys",0,0); if(!drv)drv=sys(68,21,(int)in("monsound.sys",0),0,0); if(!drv)end(4,"The sound driver didn't open.");
  u32 ver=0; ask(0,0,0,&ver,4); if(ver!=1)end(4,"Restart the PC once, so the new sound driver gets loaded.");
  if(ask(1,0,0,info,sizeof info))end(4,"No NVIDIA monitor sound on this PC.");
  hex("sound part",info[0]);hex("picture part",info[1]);hex(" at",info[2]);hex(" at",info[3]); int real=info[1]!=0;
  if(real){int w=screen();if(w==1)end(4,"I don't know this graphics card yet.");if(w)end(4,"Couldn't find which cable your monitor is on.");}
  report(0);                                                        // in case the next part freezes
  if(wake())end(4,"The sound part didn't wake up."); r=route(real); if(r)end(4,r==3?"The sound part doesn't see your monitor.":"The sound part answered in a way I don't know.");
  int wait=real&&fresh; hex("first time",wait);
  if(wait){                                                         // the first time, a monitor can miss it all. So: a silent practice round, then once more from the top
    memset(pcm,0,sizeof pcm); for(int n=0;n<RING;n+=sizeof pcm)put(pcm,sizeof pcm,n);
    start(real); nap(150); stopit(); say(dac,0x706,0); screen(); if(wake())end(4,"The sound part didn't wake up."); if(route(real))end(4,"The sound part lost your monitor.");
  }
  quiet=wait?18:6; int extra=quiet*sizeof pcm;                       // one and a half seconds, or half a second
  for(int n=0;n<RING;n+=sizeof pcm){fill(song);put(pcm,sizeof pcm,n);} done_=RING;
  int stuck=start(real); report(0); if(stuck){stopit();end(4,"The sound is not moving.");}
  if(talk)talk->state=2;
  u32 played=0,was=0; int over=now(),began=now(),total=(song?left+songat:576000)+extra;
  while(!(talk&&talk->quit)){                                       // keep filling the part that was already played
    u32 at=rd(sd+4,4)%RING; played+=(at-was+RING)%RING; if(at!=was)over=now(); was=at; if(now()-over>300){stopit();end(4,"The sound stopped moving.");}
    while(done_-played<=RING-2*sizeof pcm){fill(song);put(pcm,sizeof pcm,done_%RING);done_+=sizeof pcm;}
    if(played>=total)break; nap(5);
  }
  stopit(); say(dac,0x706,0); if(broke){static char t[]="The song stopped early. Reading the stick gave error   0.";t[54]=broke>99?'0'+broke/100%10:' ';t[54]=broke>9?'0'+broke/10%10:' ';t[55]='0'+broke%10;hex("read error",broke);end(4,t);} hex("played",played); hex("time",now()-began); end(3,talk&&talk->quit?"Stopped.":song?"The song is over.":"Three beeps were sent to your monitor.");
}
