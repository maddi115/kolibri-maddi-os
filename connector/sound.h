// Sound and updates, when we run from the USB stick. host.c includes this.
#define VERSION 93                                                  // goes up with every update. 93 is v9.3
struct talk{int state,quit;char line[120];}; static volatile struct talk*talk; // shared with server/sound.c
static int launch(const char*path,const char*arg){
  struct __attribute__((packed)){u32 op,a;const char*arg;u32 c,d;u8 z;const char*path;}f={7,0,arg,0,0,0,path};
  int r,b=(int)&f; __asm__ volatile("int $0x40":"=a"(r),"+b"(b):"a"(70):"ecx","edx","esi","edi","memory"); return r;
}
static int hush(void){                                              // stop what's playing. 1 = nothing was
  if(!talk||(talk->state!=1&&talk->state!=2))return 1; talk->quit=1; for(int i=0;i<200&&(talk->state==1||talk->state==2);i++)sys(5,1,0,0,0,0); return 0;
}
// what: 0 = three beeps, 1 = the song because you asked, 2 = the song because we just started
static int sound(int what){
  static u8 about[40]; char arg[80];
  if(memory){feed("sound needs the stick, and it didn't open. type status to see why\n");return 0;}
  if(what==2&&file(5,0,about,root("song.pcm"),0))return 1;         // no song on this stick yet. The app asks for this only once ever
  hush(); if(!talk){talk=(void*)sys(68,22,(int)"maddis-sound",sizeof(struct talk),5,0);if((u32)talk<4096){talk=0;return 0;}}
  talk->state=1; talk->quit=0; talk->line[0]=0;
  addto(arg,addto(arg,0,80,what?"song ":"beep "),80,base); if(launch(prog("sound"),arg)<=0){talk->state=0;feed("couldn't start it. run the newest maddis-setup.sh first\n");return 0;}
  sys(5,8,0,0,0,0); front(); if(what==2)return 0;                  // KolibriOS gives the keyboard to every program that opens. We want it back
  for(int t=now();!stop()&&now()-t<1500&&(talk->state==1||(!what&&talk->state==2));)sys(5,2,0,0,0,0);
  if(cancelled){hush();feed("stopped\n");return 0;}
  if(what&&talk->state==2){feed("playing. type music again to stop it\n");return 0;}
  if(talk->state==1){feed("it didn't answer. ");}
  static char line[121]; for(int i=0;i<120;i++)line[i]=talk->line[i]; if(line[0]){feed(line);feed("\n");}
  if(!what&&talk->state==3)feed("did you hear them? if not, send the file apps/sound.txt from the stick\n");
  else if(talk->state!=3)feed("the details are in apps/sound.txt on the stick\n");
  return 0;
}

// ---- updates, straight from GitHub ----
#define NEWEST "https://raw.githubusercontent.com/maddi115/kolibri-maddi-os/main/bin/update.pack"
static u32 at32(const u8*p){return p[0]|p[1]<<8|p[2]<<16|(u32)p[3]<<24;}
static int upgrade(void){                                           // 0 never comes back: the new one opens. 10 = nothing newer, 5 = something went wrong
  int a=0,r=memory?8:fetch(NEWEST,0,0,&a); if(r)return r; if(code_==404)return 10; if(code_!=200||cut_)return 3;
  const u8*p=file_+a,*end=file_+flen; if(end-p<20||memcmp(p,"MADDIS-UPD1\n",12))return 5;
  if((int)at32(p+12)<=VERSION)return 10; int n=at32(p+16); if(n<1||n>8)return 5;
  static const char*const ok[]={"maddis","hello","sound","monsound.sys","cacert.pem"}; struct{char name[17];const u8*b;int n;}f[8]; const u8*q=p+20;
  for(int i=0;i<n;i++){                                             // look at everything first. Nothing is written until all of it is right
    if(end-q<24)return 5; memcpy(f[i].name,q,16); f[i].name[16]=0; f[i].n=at32(q+16); u32 c=at32(q+20); q+=24; if(f[i].n<1||f[i].n>end-q||crc(q,f[i].n)!=c)return 5;
    int known=0; for(int k=0;k<5;k++)if(slen(ok[k])==slen(f[i].name)&&!memcmp(ok[k],f[i].name,slen(ok[k])))known=1; if(!known)return 5; f[i].b=q; q+=f[i].n;
  }
  u8*back=(u8*)sys(68,12,1000000,0,0,0); if(!back)return 5; int bad=0;
  int had=readall(in("maddis"),back,1000000); if(had>0)file(2,had,back,in("maddis.old"),0);   // keep the one that works
  for(int i=0;i<n&&!bad;i++){
    if(file(2,f[i].n,(void*)f[i].b,in(f[i].name),0)||f[i].n>1000000||readall(in(f[i].name),back,f[i].n)!=f[i].n||memcmp(back,f[i].b,f[i].n))bad=1;
    if(bad&&!memcmp(f[i].name,"maddis",7)){had=readall(in("maddis.old"),back,1000000);if(had>0)file(2,had,back,in("maddis"),0);}
  }
  sys(68,13,(int)back,0,0,0); if(bad)return 11;
  if(kept)for(int i=0;i<n;i++)if(file(2,f[i].n,(void*)f[i].b,ram(f[i].name),0)){file(8,0,0,ram("where"),0);kept=0;break;}   // and in memory
  if(launch(prog("maddis"),base)>0){hush();if(logs)logs->quit=1;quit();} return 12;
}
