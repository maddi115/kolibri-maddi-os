// The web without Xubuntu: https pages and the chat, when maddis-os runs straight from the USB stick.
// host.c includes this. tls.c does the secure part. The key in keys.txt only goes to the AI it belongs to, and only over https.
#include "tls.h"
static char tag_[32]; static int code_,cut_;                        // what the site said, 200 = fine
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
static int addto(char*d,int n,int max,const char*s){while(*s&&n<max-1)d[n++]=*s++;d[n]=0;return n;}
static int readall(const char*path,u8*b,int max){int n=0,r=file(0,max,b,path,&n);return (!r||r==6)&&n>0&&n<=max?n:0;}
int net_send(int s,const void*b,int n){return cancelled?-1:net(6,s,(int)b,n,0);}
static int patience=1500;
int net_wait(int s,void*b,int n){int r=recv_(s,b,n,patience);return r<0?-1:r;}
static const char*root(const char*name){static char p[96];int n=addto(p,0,96,base);while(n&&p[n-1]!='/')n--;addto(p,n,96,name);return p;}   // next to the apps folder

static int secure(void){                                           // reads the list of trusted names, once
#ifdef NOTLS
  return 0;
#else
  if(tls_ready())return 1; int n=readall(prog("cacert.pem"),file_,sizeof file_-1); if(!n)return 0; file_[n]=0; return tls_setup(file_,n+1);
#endif
}
static const char*headline(const char*name){                       // the value of one line in the site's reply, in small letters for short ones
  for(char*p=(char*)file_;*p;p++)if(*p=='\n'&&same(p+1,name)){p+=1+slen(name);while(*p==' ')p++;return p;} return 0;
}
static int hex(int c){return c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1;}
// One question to one site. The answer ends up in file_, flen letters. Returns a problem number, 0 = the site answered.
static int fetch(const char*u,const char*more,const char*post,int*start){
  static char host[128],req[6000]; u8 ip[4]; int tls=0,i=0,n=0; code_=flen=cut_=0;
  if(same(u,"https://")){tls=1;u+=8;}else if(same(u,"http://"))u+=7; int port=tls?443:80;
  while(*u&&*u!='/'&&*u!=':'&&*u!='?'&&*u!='#'&&i<127){if(*u=='@')return 1;host[i++]=*u++;} host[i]=0; if(!i||i==127)return 1;
  if(*u==':'){port=0;for(u++;*u>='0'&&*u<='9'&&port<99999;u++)port=port*10+*u-'0';} if(!port||port>65535)return 1;
  if(tls&&!secure())return 8;
  if(!lookup(host,ip))return cancelled?6:1;
  int s=conn(1,ip,port); if(s==-1)return cancelled?6:2;
#ifndef NOTLS
  if(tls){patience=1500;int r=tls_open(s,host);if(r){net(1,s,0,0,0);return cancelled?6:r==1?9:2;}}
#endif
  n=addto(req,n,sizeof req,post?"POST ":"GET "); if(*u!='/')n=addto(req,n,sizeof req,"/");
  for(;*u&&*u!='#'&&n<4500;u++){static const char h[]="0123456789ABCDEF";if((u8)*u<=32||(u8)*u>126||*u=='"'||*u=='<'||*u=='>'){req[n++]='%';req[n++]=h[(u8)*u>>4];req[n++]=h[*u&15];}else req[n++]=*u;} req[n]=0;
  n=addto(req,n,sizeof req," HTTP/1.1\r\nHost: "); n=addto(req,n,sizeof req,host);
  if(port!=(tls?443:80)){char num[8];int v=port,j=7;num[7]=0;do num[--j]='0'+v%10;while(v/=10);n=addto(req,n,sizeof req,":");n=addto(req,n,sizeof req,num+j);}
  n=addto(req,n,sizeof req,"\r\nUser-Agent: Mozilla/5.0 (X11; Linux x86_64) maddis-os/9.3\r\nAccept: text/html,text/plain,application/json\r\nAccept-Language: en\r\nAccept-Encoding: identity\r\nConnection: close\r\n");
  if(more)n=addto(req,n,sizeof req,more);
  if(post){char num[12];int v=slen(post),j=11;num[11]=0;do num[--j]='0'+v%10;while(v/=10);n=addto(req,n,sizeof req,"Content-Length: ");n=addto(req,n,sizeof req,num+j);n=addto(req,n,sizeof req,"\r\n");}
  n=addto(req,n,sizeof req,"\r\n");
  patience=post?12000:2000; int ok=1;                              // an AI gets 2 minutes
#ifndef NOTLS
  if(tls)ok=tls_send(req,n)==n&&(!post||tls_send(post,slen(post))>=0); else
#endif
  {const char*part[]={req,post?post:""};for(i=0;i<2;i++)for(int o=0,l=i?slen(post?post:""):n,r;ok&&o<l;o+=r)if((r=net(6,s,(int)part[i]+o,l-o,0))<=0){ok=0;break;}}
  memset(req,0,sizeof req);                                        // it may have held the key
  int body=0,size=-1,chunks=0,cp=0,max=sizeof file_-1,fin=0;
  while(ok&&!fin&&!stop()&&flen<max){
    int want_=max-flen>8192?8192:max-flen,r=
#ifndef NOTLS
      tls?tls_recv(file_+flen,want_):
#endif
      net_wait(s,file_+flen,want_);
    if(r<=0)break; int before=flen; flen+=r; file_[flen]=0;
    again: if(!body){
      for(i=before>3?before-3:0;i+3<flen;i++)if(file_[i]=='\r'&&file_[i+1]=='\n'&&file_[i+2]=='\r'&&file_[i+3]=='\n'){body=i+4;break;}
      if(!body){if(flen>40000)break;continue;}
      char*p=(char*)file_; while(*p&&*p!=' '&&*p!='\r')p++; code_=0; if(*p==' ')for(p++;*p>='0'&&*p<='9';p++)code_=code_*10+*p-'0';
      if(code_/100==1){memmove(file_,file_+body,flen-body+1);flen-=body;body=0;before=0;if(flen)goto again;continue;}   // "go on", the real answer follows
      u8 keep=file_[body];file_[body]=0; const char*v;
      if((v=headline("content-length:")))for(size=0;*v>='0'&&*v<='9'&&size<100000000;v++)size=size*10+*v-'0';
      if((v=headline("transfer-encoding:"))&&same(v,"chunked"))chunks=1; file_[body]=keep; cp=body;
    }
    if(chunks)while(cp<flen){                                       // the page comes in pieces, each with its size first
      int q=cp,l=0,d; while(q<flen&&(d=hex(file_[q]))>=0&&l<100000000){l=l*16+d;q++;} while(q<flen&&file_[q]!='\n')q++;
      if(q>=flen)break; if(!l){fin=1;break;} if(q+1+l+2>flen)break; cp=q+1+l+2;
    } else if(size>=0&&flen-body>=size)fin=1;
  }
#ifndef NOTLS
  if(tls)tls_close();
#endif
  { u8 b[256]; int t=now(); while(!cancelled&&now()-t<30&&recv_(s,b,sizeof b,30)>0); } net(1,s,0,0,0);   // let the other side hang up first, see get()
  if(cancelled)return 6; if(!body)return 2; cut_=!fin&&(chunks||size>=0);
  if(chunks){                                                      // glue the pieces together
    int in_=body,out=body; for(;in_<flen;){int l=0,d;while(in_<flen&&(d=hex(file_[in_]))>=0&&l<100000000){l=l*16+d;in_++;}while(in_<flen&&file_[in_]!='\n')in_++;in_++;
      if(!l||in_>=flen)break; if(l>flen-in_)l=flen-in_; memmove(file_+out,file_+in_,l);out+=l;in_+=l+2;} flen=out;
  } else if(size>=0&&flen-body>size)flen=body+size;
  file_[flen]=0; *start=body; return 0;
}

// ---- letters: maddis-os shows plain English ones ----
static const char*plainly(u32 c){                                  // the closest plain letters
  static char one[2]; if(c<128){one[0]=c;return one;}
  static const char latin[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"
    "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlLlLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
  if(c>=0xC0&&c<0x180){one[0]=latin[c-0xC0];return one;}
  if(c==0x2018||c==0x2019||c==0x2032||c==0x201A||c==0xB4)return "'"; if(c==0x201C||c==0x201D||c==0x201E||c==0x2033||c==0xAB||c==0xBB)return "\"";
  if((c>=0x2010&&c<=0x2015)||c==0x2212)return "-"; if(c==0x2026)return "..."; if(c==0xA0||(c>=0x2000&&c<=0x200A)||c==0x202F||c==0x3000)return " ";
  if(c==0xAD||(c>=0x200B&&c<=0x200F)||c==0xFEFF||c==0x2060||(c>=0xFE00&&c<=0xFE0F)||(c>=0x300&&c<0x370))return "";
  if(c==0x2022||c==0xB7||c==0x25CF||c==0x25AA)return "*"; if(c==0x2192)return "->"; if(c==0x2190)return "<-"; if(c==0x2191)return "^"; if(c==0xA9)return "(c)"; if(c==0xAE)return "(R)"; if(c==0x2122)return "(TM)";
  if(c==0xD7)return "x"; if(c==0xB0)return " deg"; if(c==0xBD)return "1/2"; if(c==0xBC)return "1/4"; if(c==0xBE)return "3/4"; if(c==0x20AC)return "EUR"; if(c==0xA3)return "GBP"; if(c==0x2264)return "<="; if(c==0x2265)return ">="; if(c==0x2248)return "~"; if(c==0xB1)return "+/-"; if(c==0xB2)return "2"; if(c==0xB3)return "3";
  return "?";
}
static u32 utf(const u8**q,const u8*end){                          // one letter of any language. Old pages that don't use utf-8 still come out right
  const u8*p=*q; u32 c=*p++; int n=c<0x80?0:c>=0xC2&&c<0xE0?1:c>=0xE0&&c<0xF0?2:c>=0xF0&&c<0xF5?3:0;
  if(n){u32 v=c&(0x3F>>n);int i=0;for(;i<n&&p+i<end&&(p[i]&0xC0)==0x80;i++)v=v<<6|(p[i]&63);if(i==n){*q=p+n;return v;}}
  *q=p; if(c>=0x80&&c<0xA0)return c==0x91||c==0x92?'\'':c==0x93||c==0x94?'"':c==0x96||c==0x97?'-':c==0x85?0x2026:c==0x95?'*':' '; return c;
}
static void tell(const char*s){feed(s);}
static void trouble(const char*u,const char*what){feed(u);feed("\n<title>Something went wrong</title><p>");feed(what);}

// ---- reading JSON, the format the AI and Hacker News answer in ----
static const char*jsp(const char*p){while(*p==' '||*p=='\n'||*p=='\r'||*p=='\t')p++;return p;}
static const char*jstrend(const char*p){for(p++;*p&&*p!='"';p++)if(*p=='\\'&&p[1])p++;return *p?p+1:p;}
static const char*jskip(const char*p){                             // past one value, whatever it is
  p=jsp(p); if(*p=='"')return jstrend(p); if(*p!='{'&&*p!='['){while(*p&&*p!=','&&*p!='}'&&*p!=']')p++;return p;}
  int deep=0; for(;*p;){if(*p=='"'){p=jstrend(p);continue;}if(*p=='{'||*p=='[')deep++;else if((*p=='}'||*p==']')&&!--deep)return p+1;p++;} return p;
}
static const char*jget(const char*p,const char*key){               // the value with this name, or 0
  p=jsp(p); if(*p!='{')return 0; int n=slen(key);
  for(p=jsp(p+1);*p=='"';){const char*k=p+1,*e=jstrend(p);int hit=e-k-1==n&&!memcmp(k,key,n);p=jsp(e);if(*p!=':')return 0;p=jsp(p+1);if(hit)return p;p=jsp(jskip(p));if(*p!=',')return 0;p=jsp(p+1);}
  return 0;
}
static int jtext(const char*p,char*out,int n,int max){             // a JSON text, as plain letters
  if(!p||*p!='"')return n; const u8*q=(const u8*)p+1,*end=(const u8*)jstrend(p)-1;
  while(q<end){
    u32 c; if(*q=='\\'){q++;c=*q++; if(c=='n')c='\n';else if(c=='t')c=' ';else if(c=='r'||c=='b'||c=='f')continue;
      else if(c=='u'){c=0;for(int i=0;i<4&&q<end;i++){int d=hex(*q++);c=c*16+(d<0?0:d);}
        if(c>=0xD800&&c<0xDC00&&q+6<=end&&q[0]=='\\'&&q[1]=='u'){q+=6;c=0x1F600;}}}
    else c=utf(&q,end);
    for(const char*s=plainly(c);*s&&n<max-1;)out[n++]=*s++;
  }
  out[n]=0; return n;
}
static int jout(char*out,int n,int max,const char*s){              // plain text -> inside a JSON text
  for(;*s&&n<max-3;s++){if(*s=='"'||*s=='\\'){out[n++]='\\';out[n++]=*s;}else if(*s=='\n'){out[n++]='\\';out[n++]='n';}else if((u8)*s>=32&&(u8)*s<127)out[n++]=*s;} out[n]=0; return n;
}
static int jnum(const char*p){int v=0;if(p)while(*p>='0'&&*p<='9')v=v*10+*p++-'0';return v;}

// ---- pages ----
static char addr_[4200],next_[4200];
static void feedhtml(const char*s){for(;*s;s++){if(*s=='<')feed("&lt;");else if(*s=='>')feed("&gt;");else if(*s=='&')feed("&amp;");else if(*s=='"')feed("&quot;");else{char c[2]={*s,0};feed(c);}}}
static void hackernews(const char*p){                              // its search is an app, but it has a plain list we can read
  static char t[1000]; feed("<title>Hacker News search</title><form action=\"https://hn.algolia.com/\"><input name=q placeholder=\"Search Hacker News\"></form>");
  p=jget(p,"hits"); int any=0; if(p&&*p=='[')for(p=jsp(p+1);*p=='{';){
    static char id[40]; jtext(jget(p,"objectID"),id,0,40); jtext(jget(p,"url"),t,0,sizeof t); any=1;
    feed("<p><a href=\""); if(jget(p,"url")&&*jget(p,"url")=='"'&&t[0])feedhtml(t);else{feed("https://news.ycombinator.com/item?id=");feedhtml(id);}
    jtext(jget(p,"title"),t,0,sizeof t); feed("\">");feedhtml(t);feed("</a><br>");words(jnum(jget(p,"points")));feed(" points, <a href=\"https://news.ycombinator.com/item?id=");feedhtml(id);feed("\">");words(jnum(jget(p,"num_comments")));feed(" comments</a>");
    p=jsp(jskip(p)); if(*p!=',')break; p=jsp(p+1);
  }
  if(!any)feed("Nothing found.");
}
static int from_(const char*u,const char*key,char*out,int max){    // one part of an address, like q=
  int n=0,k=slen(key); while(*u&&*u!='?')u++; for(;*u;u++)if((*u=='?'||*u=='&')&&same(u+1,key)&&u[k+1]=='='){
    for(u+=k+2;*u&&*u!='&'&&*u!='#'&&n<max-1;u++){if(*u=='%'&&hex(u[1])>=0&&hex(u[2])>=0){out[n++]=hex(u[1])*16+hex(u[2]);u+=2;}else out[n++]=*u;} out[n]=0; return n;}
  return 0;
}
static bool onsite(const char*u,const char*site){                   // is this address on that site, or a part of it?
  if(same(u,"https://"))u+=8;else if(same(u,"http://"))u+=7; int n=0,k=slen(site); while(u[n]&&u[n]!='/'&&u[n]!=':'&&u[n]!='?'&&u[n]!='#')n++;
  return n>=k&&same(u+n-k,site)&&(n==k||u[n-k-1]=='.');
}
static int webpage(const char*u){
  int n=0,at_=0; if(!same(u,"http://")&&!same(u,"https://"))n=addto(addr_,0,sizeof addr_,"https://"); addto(addr_,n,sizeof addr_,u);
  int news=0;
  for(int hop=0;;hop++){
    const char*path=addr_+8; while(*path&&*path!='/')path++;
    if(onsite(addr_,"duckduckgo.com")&&same(path,"/l/")&&from_(addr_,"uddg",next_,sizeof next_)&&same(next_,"http"))addto(addr_,0,sizeof addr_,next_);   // search results point here first
    if(onsite(addr_,"hn.algolia.com")&&!news){news=1;const char*q=addr_;while(*q&&*q!='?')q++;for(;*q;q++)if((*q=='?'||*q=='&')&&same(q+1,"q="))break;
      n=addto(next_,0,sizeof next_,"https://hn.algolia.com/api/v1/search?tags=story&hitsPerPage=30&query=");if(*q)for(q+=3;*q&&*q!='&'&&*q!='#'&&n<4000;)next_[n++]=*q++;next_[n]=0;addto(addr_,0,sizeof addr_,next_);}
    int r=fetch(addr_,0,0,&at_); if(r)return r;
    if(code_==301||code_==302||code_==303||code_==307||code_==308){
      if(hop==6){trouble(addr_,"That site keeps sending us in circles.");return 0;}
      u8 keep=file_[at_];file_[at_]=0;const char*v=headline("location:");n=0;if(v)while(*v&&*v!='\r'&&*v!='\n'&&n<4000)next_[n++]=*v++;next_[n]=0;file_[at_]=keep;
      if(!n){trouble(addr_,"That site sent us nowhere.");return 0;}
      if(same(next_,"http://")||same(next_,"https://")){if(same(addr_,"https://")&&same(next_,"http://")){memmove(next_+5,next_+4,n-3);next_[4]='s';}addto(addr_,0,sizeof addr_,next_);continue;}   // never from secure to not secure
      int k=0,sl=0; if(next_[0]=='/'&&next_[1]=='/'){while(addr_[k]&&addr_[k]!='/')k++;}
      else{for(;addr_[k];k++)if(addr_[k]=='/'&&++sl==3)break; if(next_[0]!='/'){int last=k;for(int j=k;addr_[j]&&addr_[j]!='?'&&addr_[j]!='#';j++)if(addr_[j]=='/')last=j;if(!addr_[k])addr_[k]='/';k=last+1;}}
      addto(addr_,k,sizeof addr_,next_); continue;
    }
    break;
  }
  if(code_!=200){static char t[60];int v=code_,j=0;char num[8];do num[j++]='0'+v%10;while(v/=10);n=addto(t,0,60,"The site said no (error ");while(j)t[n++]=num[--j];t[n]=0;addto(t,n,60,").");trouble(addr_,t);return 0;}
  u8 keep=file_[at_];file_[at_]=0; const char*v=headline("content-type:"); int html=!v||same(v,"text/html")||same(v,"application/xhtml"),texty=html||same(v,"text/")||same(v,"application/json"),zip=headline("content-encoding:")&&!same(headline("content-encoding:"),"identity"); file_[at_]=keep;
  if(!texty){trouble(addr_,"That's a file, not a page.");return 0;} if(zip){trouble(addr_,"That site sent something I can't read.");return 0;}
  if(news){feed(addr_);feed("\n");hackernews((char*)file_+at_);return 0;}
  feed(addr_);feed("\n"); const u8*p=file_+at_,*end=file_+flen; int out=0;
  while(p<end&&out<600000){
    if(html&&*p=='<'){                                              // programs, styles and drawings aren't text. Skip them
      if(end-p>4&&!memcmp(p,"<!--",4)){for(p+=4;p<end&&!(p[0]=='-'&&p[1]=='-'&&p[2]=='>');p++);p+=3;continue;}
      static const char*const skip_[]={"script","style","svg","template"}; int hit=0;
      for(int i=0;i<4;i++){int k=slen(skip_[i]);u8 c=p[k+1];if(same((char*)p+1,skip_[i])&&(c=='>'||c==' '||c=='\n'||c=='\t'||c=='/'||c=='\r')){
        for(p++;p<end&&!(p[0]=='<'&&p[1]=='/'&&same((char*)p+2,skip_[i]));p++); while(p<end&&*p!='>')p++; p++; feed(" "); hit=1; break;}}
      if(hit)continue;
    }
    u32 c=utf(&p,end); if(!html&&c=='<'){feed("&lt;");continue;} if(!html&&c=='&'){feed("&amp;");continue;} if(!html&&c=='\n'){feed("<br>");continue;}
    if(c>=127||c>=32||c=='\n'||c=='\t'||c=='\r'){if(c=='\r'||c=='\t')c=' ';if(c==127)continue;const char*s=plainly(c);out+=1;feed(s);}
  }
  return 0;
}

// ---- the chat ----
#define TALK 60000
static char talk_[TALK],body_[TALK+4000],answer_[16000],key_[600]; static int talkn;   // the talk so far, as JSON. Forgotten when we close
static const char RULES_[]="You are the chat inside maddis-os, a small text shell running on KolibriOS, started from a USB stick on a real PC. Be friendly, clear and short: under 150 words unless asked for more. "
  "Use plain ASCII letters and short paragraphs. No headings, bold, tables or links in brackets. Put programs between lines of ```, but write maddis-os commands inside the sentence. "
  "maddis-os commands, if they ask: menu, get ADDRESS, search WORDS, chat, serve, speed, stop, split (F2), full (F11), netsurf, screenshot (F12), music (starts it, and stops it again), check (looks for damage on the stick), beep (tests the sound), update, settings, status, hide (X does it too; the icon brings it back), quit, restart, help. "
  "You cannot run commands or see the screen or files, so never claim that you did.";
static int setting(const char*name,char*out,int max){              // one line of keys.txt, like minimax=...
  static u8 b[4100]; int n=kept?readall(ram("keys.txt"),b,4096):0,k=slen(name),o=0; if(!n)n=readall(root("keys.txt"),b,4096); b[n]=0;
  for(char*p=(char*)b;*p;){while(*p==' '||*p=='\r'||*p=='\n'||*p=='\t')p++; int hit=same(p,name)&&(p[k]=='='||p[k]==' ');
    if(hit){char*v=p+k;while(*v==' ')v++;if(*v=='='){for(v++;*v==' ';v++);while((u8)*v>32&&(u8)*v<127&&o<max-1)out[o++]=*v++;break;}} while(*p&&*p!='\n')p++;}
  out[o]=0; memset(b,0,sizeof b); return o;
}
static int nativeready(void){if(!secure())return 8;if(setting("minimax",key_,sizeof key_))feed("m");if(setting("claude",key_,sizeof key_))feed("c");memset(key_,0,sizeof key_);return 0;}
static int sorry(const char*who,const char*what){feed("\1");feed(who);feed(what);feed("\n");return 0;}
static int nativechat(void){
  int mini=url[0]=='m',n,at_=0; const char*who=mini?"MiniMax":"Claude"; static char where[300],more[900],model[100]; if(!url[0]||!url[1])return sorry("","That message was empty.");
  if(!secure())return 8;
  if(!setting(mini?"minimax":"claude",key_,sizeof key_))return sorry(who," needs a key first. In Xubuntu run: bash ~/kolibri-maddi-os/xubuntu/key.sh");
  if(!setting(mini?"minimax_model":"claude_model",model,sizeof model))addto(model,0,sizeof model,mini?"MiniMax-M3":"claude-haiku-5-5");
  if(!setting(mini?"minimax_url":"claude_url",where,sizeof where))addto(where,0,sizeof where,mini?"https://api.minimax.io/anthropic/v1/messages":"https://api.anthropic.com/v1/messages");
  if(!same(where,"https://")){memset(key_,0,sizeof key_);return sorry("","The address in keys.txt has to start with https, or your key could be seen.");}
  while(talkn>TALK-22000){int cut=0,seen=0;for(;cut<talkn;cut++)if(talk_[cut]=='\2'&&++seen==3)break;if(cut>=talkn){talkn=0;break;}memmove(talk_,talk_+cut,talkn-cut+1);talkn-=cut;}   // too long: forget the oldest. \2 starts each message
  int was=talkn; talk_[talkn++]='\2'; talkn=addto(talk_,talkn,TALK,"{\"role\":\"user\",\"content\":\""); talkn=jout(talk_,talkn,TALK-10,url+1); talkn=addto(talk_,talkn,TALK,"\"}");
  n=addto(body_,0,sizeof body_,"{\"model\":\""); n=jout(body_,n,sizeof body_,model); n=addto(body_,n,sizeof body_,"\",\"max_tokens\":4000,\"system\":\""); n=jout(body_,n,sizeof body_,RULES_); n=addto(body_,n,sizeof body_,"\",\"messages\":[");
  for(int i=0;i<talkn&&n<(int)sizeof body_-4;i++){if(talk_[i]=='\2'){if(i)body_[n++]=',';}else body_[n++]=talk_[i];} body_[n]=0; addto(body_,n,sizeof body_,"]}");
  n=addto(more,0,sizeof more,mini?"Authorization: Bearer ":"x-api-key: "); n=addto(more,n,sizeof more,key_); addto(more,n,sizeof more,"\r\nContent-Type: application/json\r\nanthropic-version: 2023-06-01\r\n");
  asking=1; int r=fetch(where,more,body_,&at_); asking=0; memset(more,0,sizeof more); memset(key_,0,sizeof key_);
  if(r||code_!=200||cut_)talkn=was; talk_[talkn]=0; if(r==6)return 6;
  if(r==9)return sorry(who," can't prove who it is, so your key was not sent. Is the date on this PC right?");
  if(r==1)return sorry("Can't find ",mini?"MiniMax. Is the internet on? Type status to see.":"Claude. Is the internet on? Type status to see."); if(r)return sorry("Can't reach ",mini?"MiniMax. Try again.":"Claude. Try again.");
  if(code_!=200){static char t[80];int v=code_,j=0;char num[8];do num[j++]='0'+v%10;while(v/=10);n=addto(t,0,80," had a problem (error ");while(j)t[n++]=num[--j];t[n]=0;addto(t,n,80,"). Try again, or press Tab to switch.");
    return sorry(who,code_==401?" says the key is wrong. In Xubuntu run: bash ~/kolibri-maddi-os/xubuntu/key.sh":code_==402?" says there is no money left on this key.":code_==403?" says this key is not allowed to do that.":code_==429?" is busy or your limit is used up. Wait a bit, or press Tab to switch.":t);}
  if(cut_)return sorry(who,"'s answer got cut off. Try again.");
  const char*p=jget((char*)file_+at_,"content"); n=0; answer_[0]=0;
  if(p&&*p=='[')for(p=jsp(p+1);*p=='{';){const char*t=jget(p,"type");if(t&&same(t,"\"text\""))n=jtext(jget(p,"text"),answer_,n,sizeof answer_);p=jsp(jskip(p));if(*p!=',')break;p=jsp(p+1);}
  char*a=answer_; while(*a==' '||*a=='\n')a++; if(!*a){talkn=was;talk_[talkn]=0;return sorry(who," sent back an empty answer. Try again.");}
  talk_[talkn++]='\2'; talkn=addto(talk_,talkn,TALK,"{\"role\":\"assistant\",\"content\":\""); talkn=jout(talk_,talkn,TALK-10,a); talkn=addto(talk_,talkn,TALK,"\"}");
  for(int line=1,shown_=0,code=0;*a&&shown_<12000;a++,shown_++){                              // no ** and no # in front of a line, but leave code alone
    if(line&&a[0]=='`'&&a[1]=='`'&&a[2]=='`')code=!code; if(code){char c[2]={*a,0};feed(c);line=*a=='\n';continue;}
    if(a[0]=='*'&&a[1]=='*'){a++;continue;} if(line&&*a=='#'){while(*a=='#')a++;while(*a==' ')a++;if(!*a)break;} char c[2]={*a,0};feed(c);line=*a=='\n';
  }
  feed("\n"); return 0;
}
