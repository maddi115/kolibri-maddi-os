// Opens maddis-os when the PC was started straight from the USB stick. KolibriOS needs a few seconds before it can read
// the stick, so this waits for it, and says what's happening. It looks for apps/maddis on every USB disk.
// Then it copies the whole program into memory, and opens it from there. So the next time, no stick is needed and nothing has to be waited for.
// If the stick won't open in 25 seconds, it opens the small spare copy that KolibriOS keeps in memory, so maddis-os always starts.
typedef unsigned char u8; typedef unsigned u32;
static int sys(int a,int b,int c,int d,int S,int D){int r;__asm__ volatile("int $0x40":"=a"(r):"a"(a),"b"(b),"c"(c),"d"(d),"S"(S),"D"(D):"memory");return r;}
struct __attribute__((packed)) f{u32 op,a;const void*b;u32 c;void*d;u8 z;const char*path;};
static int file(struct f*x){int r,b=(int)x;__asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory");return r;}
static char base[]="/usbhd0/1/apps",path[]="/usbhd0/1/apps/maddis",line[]="Looking for the USB stick...   0 s";
static const char*note="This can take a little while.";
// Until then it covers the whole screen, so the first thing you see is maddis-os. Esc shows the KolibriOS desktop.
static int big=1,sw,sh;
static const char*const art[]={" __  __           _     _ _                     ","|  \\/  | __ _  __| | __| (_)___        ___  ___ ","| |\\/| |/ _` |/ _` |/ _` | / __|_____ / _ \\/ __|",
  "| |  | | (_| | (_| | (_| | \\__ \\_____| (_) \\__ \\","|_|  |_|\\__,_|\\__,_|\\__,_|_|___/      \\___/|___/"};
static void text(int x,int y,const char*s,int c){int n=0;while(s[n])n++;sys(4,(x<<16)+y,0x50000000|c,(int)s,n,0x0E1216);}
static int mid(const char*s){int n=0;while(s[n])n++;return (sw-n*8)/2;}
static void draw(void){
  sys(12,1,0,0,0,0);
  if(big){int y=sh/2-90; sys(0,sw-1,sh-1,0x010E1216,0,0); sys(13,sw,sh,0x0E1216,0,0);
    for(int i=0;i<5;i++)text(mid(art[0]),y+i*16,art[i],0x2EE6A0); text(mid(line),y+120,line,0xC5CDD5); text(mid(note),y+146,note,0x74808C); text(mid("Esc shows the desktop"),sh-40,"Esc shows the desktop",0x4A5560);}
  else{sys(0,(240<<16)+460,(200<<16)+120,0x340E1216,0,(int)"maddis-os"); text(24,22,line,0x2EE6A0); text(24,50,note,0x74808C);}
  sys(12,2,0,0,0,0);
}
static int why;                                                     // the last error KolibriOS gave us, shown on the screen
static void go(struct f*run){int r=file(run);if(r<=0)why=-r;else{sys(5,big?80:1,0,0,0,0);sys(-1,0,0,0,0,0);}}   // stay a moment, so the desktop doesn't flash by
static int already(void){                                           // is maddis-os open? Then go to it instead of opening a second one
  static u8 b[1024]; int max=1; for(int i=1;i<=max&&i<256;i++){max=sys(9,(int)b,i,0,0,0); const char*w="maddis",*n=(char*)b+10; int k=0,s=*(unsigned short*)(b+50); while(k<6&&(n[k]|32)==w[k])k++;
    if(k==6&&!n[6]&&s!=9&&s!=4&&s!=3){sys(18,22,2,i,0,0);sys(18,3,i,0,0,0);return 1;}} return 0;}
// ---- the copy in memory: a disk of our own, 8 MB, called /tmp5/1. It's gone when the PC turns off ----
static u8 b_[1000000];
static int took(const char*from,const char*to){                     // copy one file, and check it. How many bytes, or -1
  struct f r={0,0,0,sizeof b_,b_,0,from}; int n,e,b=(int)&r; __asm__ volatile("int $0x40":"=a"(e),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory"); n=b;
  if((e&&e!=6)||n<=0||n>=(int)sizeof b_)return -1; struct f w={2,0,0,n,b_,0,to}; if(file(&w))return -1;
  static u8 info[40]; struct f l={5,0,0,0,info,0,to}; return file(&l)||*(int*)(info+32)!=n?-1:n;
}
static int song(void);
static void join(char*o,const char*a,const char*b){while(*a)*o++=*a++;while(*b)*o++=*b++;*o=0;}
static int copyall(void){                                           // 1 = all of it is in memory
  static u8 info[40]; struct f there={5,0,0,0,info,0,"/tmp5/1"}; static char from[64],to[32];
  if(file(&there)){                                                 // KolibriOS has a driver for memory disks. Number 5 is ours
    int h=sys(68,16,(int)"tmpdisk",0,0,0); if(!h)h=sys(68,16,(int)"TMPDISK",0,0,0); if(!h)return 0;
    struct __attribute__((packed)){u32 size;u8 id;}want={16384+song(),5}; int c[6]={h,1,(int)&want,5,0,0}; if(sys(68,17,(int)c,0,0,0)){want.size=16384;if(sys(68,17,(int)c,0,0,0))return 0;}   // no room for the song? Then just the program
    int i=0; while(file(&there)&&i<50){sys(5,2,0,0,0,0);i++;}
  }
  static const char*const need[]={"/maddis","/sound","/monsound.sys","/cacert.pem","/hello"},*const nice[]={"/maddis.set","/maddis.web"};
  for(int i=0;i<5;i++){join(from,base,need[i]);join(to,"/tmp5/1",need[i]);if(took(from,to)<0)return 0;}
  for(int i=0;i<2;i++){join(from,base,nice[i]);join(to,"/tmp5/1",nice[i]);took(from,to);}
  join(from,base,""); int n=0; while(from[n])n++; while(from[n-1]!='/')n--; from[n]=0; join(from+n,"keys.txt",""); took(from,"/tmp5/1/keys.txt");
  n=0; while(base[n])n++; struct f w={2,0,0,n,base,0,"/tmp5/1/where"}; return !file(&w);   // last, so a half copy is never used
}
static int song(void){                                              // room for the song too, if this PC has plenty of memory. In pieces of 512 bytes
  static char p[64]; static u8 info[40]; join(p,base,""); int n=0; while(p[n])n++; while(n&&p[n-1]!='/')n--; join(p+n,"song.pcm",""); struct f l={5,0,0,0,info,0,p};
  if(file(&l))return 0; u32 s=*(u32*)(info+32); return s<200000000&&(s>>10)*3<(u32)sys(18,16,0,0,0,0)?s/512+1000:0;
}
static void quick(void){                                            // it's in memory already: open it right away
  static char at[64]; struct f r={0,0,0,63,at,0,"/tmp5/1/where"}; int e=file(&r); if((e&&e!=6)||at[0]!='/')return;
  struct f run={7,0,at,0,0,0,"/tmp5/1/maddis"}; if(file(&run)>0)sys(-1,0,0,0,0,0);
}
void main_(void){
  if(already())sys(-1,0,0,0,0,0);
  quick();
  static u8 info[40]; int start=sys(26,9,0,0,0,0),shown=-1,spare=0,size=sys(14,0,0,0,0,0); sw=((u32)size>>16)+1; sh=(size&0xffff)+1;
  sys(40,7,0,0,0,0); sys(18,25,2,-1,1,0); draw();
  for(;;){
    int s=(sys(26,9,0,0,0,0)-start)/100;
    if(s<=90)for(int i=0;i<8;i++)for(int p=1;p<4;p++){
      base[6]=path[6]='0'+i; base[8]=path[8]='0'+p;
      struct f look={5,0,0,0,info,0,path}; int e=file(&look); if(e){if(i==0&&p==1)why=e;continue;}
      note="Found it."; draw(); if(copyall())quick();              // from memory if we can, else straight from the stick
      struct f run={7,0,base,0,0,0,path}; go(&run);
    }
    if(s>=25&&!spare){spare=1;struct f run={7,0,"/sys",0,0,0,"/sys/maddis"}; go(&run);}
    if(s!=shown&&s<=90){shown=s;line[30]=s>9?'0'+s/10:' ';line[31]='0'+s%10;if(s>=8){static char t[]="KolibriOS says: error   0. I keep trying.";t[22]=why>99?'0'+why/100:' ';t[23]=why>9?'0'+why/10%10:' ';t[24]='0'+why%10;note=t;}draw();}
    int e=sys(23,30,0,0,0,0);
    if(e==1)draw(); else if(e==2){if(((sys(2,0,0,0,0,0)>>8)&255)==27&&big){big=0;sys(18,25,2,-1,0,0);sys(67,240,200,460,120,0);draw();}}
    else if(e==3&&((sys(17,0,0,0,0,0)>>8)&0xffffff)==1)sys(-1,0,0,0,0,0);
  }
}
