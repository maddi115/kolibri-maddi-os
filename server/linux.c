// The same tiny web server for Linux, only used to compare the speed. No libraries at all.
#define CALL(n,a,b,c,d,e) ({long r;register long r10 __asm__("r10")=(long)(d);register long r8 __asm__("r8")=(long)(e);\
  __asm__ volatile("syscall":"=a"(r):"a"(n),"D"((long)(a)),"S"((long)(b)),"d"((long)(c)),"r"(r10),"r"(r8):"rcx","r11","memory");r;})
static const char reply[]="HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 212\r\nConnection: close\r\n\r\n"
"<!doctype html><meta name=viewport content='width=device-width'><title>KolibriOS</title><body style='background:#101418;color:#00ff9c;font:22px monospace;padding:9vw'>hello from KolibriOS<p>sent by a tiny program";
__attribute__((noreturn)) void _start(void){
  struct{unsigned short family;unsigned char port[2],ip[4],z[8];}a={2,{8081>>8,8081&255},{127,0,0,1},{0}};
  static char in[2048]; int one=1; long s=CALL(41,2,1,0,0,0);
  CALL(54,s,1,2,&one,4); if(CALL(49,s,&a,16,0,0)<0)CALL(60,1,0,0,0,0); CALL(50,s,10,0,0,0);
  for(;;){long c=CALL(43,s,0,0,0,0);if(c<0)continue; if(CALL(0,c,in,sizeof in,0,0)>0)CALL(1,c,reply,sizeof reply-1,0,0); CALL(3,c,0,0,0,0);}
}
