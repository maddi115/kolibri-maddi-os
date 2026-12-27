// Screenshots. F12 saves a picture of the whole screen as a PNG file, from any program. host.c includes this.
static u8*po; static u32 bitb; static int bitn;
static void bits(u32 v,int n){bitb|=v<<bitn;bitn+=n;while(bitn>=8){*po++=bitb;bitb>>=8;bitn-=8;}}
static u32 flip(u32 v,int n){u32 r=0;while(n--){r=r<<1|(v&1);v>>=1;}return r;}
static void sym(int c){if(c<144)bits(flip(0x30+c,8),8);else if(c<256)bits(flip(0x190+c-144,9),9);else if(c<280)bits(flip(c-256,7),7);else bits(flip(0xC0+c-280,8),8);}
static void again_(int len,int far){                               // "the same as LEN letters, FAR back"
  static const unsigned short L[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},
    D[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
  int i=28,j=29; while(L[i]>len)i--; while(D[j]>far)j--;
  sym(257+i); bits(len-L[i],i<8||i==28?0:(i-4)/4); bits(flip(j,5),5); bits(far-D[j],j<4?0:(j-2)/2);
}
static void squeeze(const u8*s,int n){                              // makes it smaller: screens are full of repeats
  static int seen[32768]; memset(seen,0,sizeof seen); bitb=bitn=0; bits(3,3);
  for(int i=0;i<n;){
    int len=0,p=0;
    if(i+4<=n){u32 v=s[i]|s[i+1]<<8|s[i+2]<<16|(u32)s[i+3]<<24;int h=(v*2654435761u)>>17;p=seen[h]-1;seen[h]=i+1;
      if(p>=0&&i-p<=32768)while(len<258&&i+len<n&&s[p+len]==s[i+len])len++;}
    if(len>=4){again_(len,i-p);i+=len;}else sym(s[i++]);
  }
  sym(256); if(bitn)bits(0,8-bitn);
}
static void be(u32 v){*po++=v>>24;*po++=v>>16;*po++=v>>8;*po++=v;}
static u32 crc(const u8*p,int n){static u32 t[256];if(!t[1])for(u32 i=0;i<256;i++){u32 c=i;for(int k=0;k<8;k++)c=c&1?0xEDB88320u^c>>1:c>>1;t[i]=c;}u32 c=~0u;while(n--)c=t[(c^*p++)&255]^c>>8;return ~c;}
static u8*part_(const char*name){u8*at_=po;be(0);memcpy(po,name,4);po+=4;return at_;}
static void close_(u8*at_){int n=po-at_-8;u8*end=po;po=at_;be(n);po=end;be(crc(at_+4,n+4));}
static int png(u8*out,const u8*raw,int w,int h){
  po=out; memcpy(po,"\x89PNG\r\n\x1a\n",8); po+=8;
  u8*c=part_("IHDR"); be(w);be(h);*po++=8;*po++=2;*po++=0;*po++=0;*po++=0; close_(c);
  c=part_("IDAT"); *po++=0x78;*po++=1; int n=(w*3+1)*h; squeeze(raw,n);
  u32 a=1,b=0; for(int i=0;i<n;){int m=n-i>5000?5000:n-i;while(m--){a+=raw[i++];b+=a;}a%=65521;b%=65521;} be(b<<16|a); close_(c);
  close_(part_("IEND")); return po-out;
}

static int toasted; static char note_[64];                    // a small message at the bottom, and "take one when you're done waiting"
static bool ontop(void){static u8 b[1024];sys(9,(int)b,-1,0,0,0);return sys(18,7,0,0,0,0)==sys(18,21,*(int*)(b+30),0,0,0);}
static void toast(const char*s){
  int n=addto(note_,0,sizeof note_,s);
  if(!ontop()){static char arg[80];int m=addto(arg,0,80,"'");m=addto(arg,m,80,note_);addto(arg,m,80,"' -t");
    struct __attribute__((packed)){u32 op,a;const char*arg;u32 c,d;u8 z;const char*path;}f={7,0,arg,0,0,0,"/sys/@notify"};int r,b=(int)&f;
    __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory");return;}
  int all=split?W*16+12:W*8,x=left0+(all-n*8)/2,y=top0+H*16-40; box(x-14,y-8,n*8+28,32,accents[theme]); sys(4,(x<<16)+y,0x50000000|PAPER,(int)note_,n,accents[theme]); toasted=now()|1;
}
static void untoast(void){if(toasted&&now()-toasted>200){toasted=0;draw();}}
static int shoot(void){                                            // 0 = saved
  static int busy,next=1; static char name[]="screenshots/shot-000.png"; if(busy)return 1; busy=1;
  if(toasted){toasted=0;draw();}
  int w=screenw()+1,h=screenh()+1,line=w*3+1,n=0,bad=1; u8*raw=(u8*)sys(68,12,line*h,0,0,0),*out=(u8*)sys(68,12,line*h/8*9+4096,0,0,0);
  if(memory)toast("Can't save it: maddis-os is running from memory");
  else if(!raw||!out)toast("Not enough memory for a screenshot");
  else{
    for(int y=0;y<h;y++){u8*r=raw+y*line;sys(36,(int)r+1,(w<<16)+1,y,0,0);*r=0;for(int i=1;i<line;i+=3){u8 t=r[i];r[i]=r[i+2];r[i+2]=t;}}
    n=png(out,raw,w,h);
    if(native){
      static char dir_[96],path[96]; static u8 about[40]; addto(dir_,0,96,root("screenshots")); file(9,0,0,dir_,0);
      for(;next<1000;next++){name[17]='0'+next/100;name[18]='0'+next/10%10;name[19]='0'+next%10;addto(path,0,96,root(name));if(file(5,0,about,path,0))break;}   // the first number that's still free
      int r=next<1000?file(2,n,out,path,0):8;
      if(r){toast(r==8?"The stick is full, so I couldn't save it":"Couldn't save the screenshot");if(next<1000)file(8,0,0,path,0);}
      else{char t[64];int m=addto(t,0,64,"Saved on the stick: ");addto(t,m,64,name);toast(t);bad=0;next++;}
    } else {postn=n;cancelled=0;int r=get(HOME "/shot",5,(char*)out);postn=0;toast(r?"Couldn't save it. Is the Xubuntu helper running?":"Saved in Pictures/maddis-os");bad=r!=0;}
  }
  if(raw)sys(68,13,(int)raw,0,0,0); if(out)sys(68,13,(int)out,0,0,0); busy=0; return bad;
}
