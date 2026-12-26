// A really tiny web server for KolibriOS. It sends one page to anyone who asks, and counts them.
typedef unsigned char u8; typedef unsigned u32; typedef unsigned short u16;
#define FORM(r,a,b,c,d,S,D) __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(a),"c"(c),"d"(d),"S"(S),"D"(D):"memory")
static int sys(int a,int b,int c,int d){int r;FORM(r,a,b,c,d,0,0);return r;}
static int err;                                                     // why the last network call failed. 6 = nothing yet
static int net(int fn,int s,const void*d,int S){int r,b=fn;FORM(r,75,b,s,d,S,fn==7?0x40:0);err=b;return r;}
// The log, in memory that maddis-os can see too.
struct log{int count,beat,quit;u8 ip[32][4];}; static volatile struct log*logs;
// KolibriOS bug (kernel socket.inc, socket_accept .wouldblock): with nobody waiting, it writes its answer 8 bytes off,
// so eax isn't -1 and ebp gets damaged. So: keep ebp safe, and trust the visitor's address instead (family 2 = real).
struct addr{u16 family;u8 port[2];u8 ip[4];u8 z[8];};
static int next(int s){
  static struct addr who; who.family=0; int r;
  __asm__ volatile("push %%ebp; int $0x40; pop %%ebp":"=a"(r):"a"(75),"b"(5),"c"(s),"d"(&who),"S"(16):"memory","cc");
  if(who.family==2&&logs)for(int i=0;i<4;i++)logs->ip[logs->count&31][i]=who.ip[i];
  return who.family==2?r:-1;
}
static const char reply[]="HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 212\r\nConnection: close\r\n\r\n"
"<!doctype html><meta name=viewport content='width=device-width'><title>KolibriOS</title><body style='background:#101418;color:#00ff9c;font:22px monospace;padding:9vw'>hello from KolibriOS<p>sent by a tiny program";
static int count,port_ok; static char num[]="Pages sent:          ";
static void text(int y,const char*s,int color){int b=(20<<16)+y,r;FORM(r,4,b,0xD0000000|color,s,0,0x101418);}
static void draw(void){
  int c=count,i=20; for(int k=11;k<21;k++)num[k]=' '; do num[i--]='0'+c%10; while(c/=10);
  text(46,num,0x00FF9C);
}
static void window(void){
  int b=(120<<16)+380,r; sys(12,1,0,0);
  FORM(r,0,b,(590<<16)+120,0x34101418,0,"Tiny web server");
  text(16,port_ok?"Web server is on. Port 80.":"Port 80 is busy. Close the other one.",0xE8E8E8); draw(); sys(12,2,0,0);
}
static void nap(int t){if(t<400)sys(68,1,0,0);else sys(5,1,0,0);}         // first just let others run, then really sleep
static int asked(int s,int first){                                  // read what they ask for, up to the blank line. 0 = they left
  static u8 in[2048]; int n=0,r;
  for(int t=0;t<(first?500:430);){
    r=net(7,s,in+n,(int)sizeof in-n);
    if(r>0){n+=r; if(n>3&&in[n-1]=='\n'&&in[n-3]=='\n')break; if(n>=(int)sizeof in)n=0;}
    else if(r==0||err!=6)return 0; else nap(t++);
  }
  return n>3&&in[0]=='G'&&in[1]=='E'&&in[2]=='T';
}
// Send the page, then wait for the visitor to ask again or hang up. They must hang up first: if we do, KolibriOS keeps
// that connection forever and runs out after about 470.
static void visitor(int s){
  for(int first=1;asked(s,first);first=0){
    for(int o=0,r;o<(int)sizeof reply-1;o+=r)if((r=net(6,s,reply+o,sizeof reply-1-o))<=0)goto bye;
    if(!first&&logs){volatile u8*a=logs->ip[(logs->count-1)&31],*b=logs->ip[logs->count&31];for(int i=0;i<4;i++)b[i]=a[i];}
    count++; if(logs){logs->count++;}
  }
  bye: net(1,s,0,0);
}
extern char params[];                                                // "quiet" = no window, maddis-os shows the log
void main_(void){
  struct addr a={2,{0,80},{0},{0}};
  int s=net(0,2,(void*)(1|0x80000000),0);
  port_ok=s!=-1&&net(2,s,&a,16)!=-1&&net(3,s,(void*)10,0)!=-1;
  int quiet=params[0]=='q',beat=0,still=0; sys(68,11,0,0); {int b=22,r;FORM(r,68,b,"maddis-serve",sizeof(struct log),5,0);if((u32)r>4096)logs=(void*)r;}
  if(quiet&&!port_ok)sys(-1,0,0,0);
  sys(40,quiet?0x80:0x87,0,0); if(!quiet)window();
  for(;;){
    int e=sys(23,20,0,0);
    if(e==1)window(); else if(e==2)sys(2,0,0,0);
    else if(e==3&&((sys(17,0,0,0)>>8)&0xffffff)==1){net(1,s,0,0);sys(-1,0,0,0);}
    int was=count; if(port_ok)for(int c;(c=next(s))!=-1;)visitor(c);
    if(count!=was&&!quiet)draw();
    if(quiet){                                                      // stop when told to, or when maddis-os is gone for 10 seconds
      if(!logs||logs->quit)break; if(logs->beat!=beat){beat=logs->beat;still=sys(26,9,0,0);} else if(sys(26,9,0,0)-still>1000)break;
    }
  }
  net(1,s,0,0); sys(-1,0,0,0);
}
