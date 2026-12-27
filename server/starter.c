// Opens maddis-os when the PC was started straight from the USB stick. KolibriOS needs a few seconds before it can read
// the stick, so this waits for it, and says what's happening. It looks for apps/maddis on every USB disk.
// If the stick won't open in 25 seconds, it opens the copy that KolibriOS keeps in memory, so maddis-os always starts.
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
static void go(struct f*run){if(file(run)>0){sys(5,big?80:1,0,0,0,0);sys(-1,0,0,0,0,0);}}   // stay a moment, so the desktop doesn't flash by
void main_(void){
  static u8 info[40]; int start=sys(26,9,0,0,0,0),shown=-1,spare=0,size=sys(14,0,0,0,0,0); sw=((u32)size>>16)+1; sh=(size&0xffff)+1;
  sys(40,7,0,0,0,0); sys(18,25,2,-1,1,0); draw();
  for(;;){
    int s=(sys(26,9,0,0,0,0)-start)/100;
    if(s<=90)for(int i=0;i<8;i++)for(int p=1;p<4;p++){
      base[6]=path[6]='0'+i; base[8]=path[8]='0'+p;
      struct f look={5,0,0,0,info,0,path}; if(file(&look))continue;
      struct f run={7,0,base,0,0,0,path}; go(&run);
    }
    if(s>=25&&!spare){spare=1;struct f run={7,0,"/sys",0,0,0,"/sys/maddis"}; go(&run);}
    if(s!=shown&&s<=90){shown=s;line[30]=s>9?'0'+s/10:' ';line[31]='0'+s%10;if(s==90){note="Can't read the stick. Take a photo of this and restart.";}draw();}
    int e=sys(23,30,0,0,0,0);
    if(e==1)draw(); else if(e==2){if(((sys(2,0,0,0,0,0)>>8)&255)==27&&big){big=0;sys(18,25,2,-1,0,0);sys(67,240,200,460,120,0);draw();}}
    else if(e==3&&((sys(17,0,0,0,0,0)>>8)&0xffffff)==1)sys(-1,0,0,0,0,0);
  }
}
