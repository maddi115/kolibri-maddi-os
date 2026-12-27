// https for maddis-os when it runs straight from the USB stick. Uses the Mbed TLS that comes with KolibriOS.
// tls_open checks who the site is against cacert.pem, the same list of trusted names that browsers use. No match, no connection.
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/platform_time.h"
#include "psa/crypto.h"
#include "tls.h"

static int sys(int a,int b,int c,int d){int r;__asm__ volatile("int $0x40":"=a"(r):"a"(a),"b"(b),"c"(c),"d"(d):"memory");return r;}

// ---- memory: one big block, cut into pieces ----
#define HEAP (6<<20)
struct piece{size_t size;struct piece*next;}; static _Alignas(16) unsigned char heap[HEAP]; static struct piece*spare; static int begun;
void*tls_calloc(size_t n,size_t s){
  if(!begun){begun=1;spare=(void*)heap;spare->size=HEAP;spare->next=0;}
  if(s&&n>HEAP/s)return 0; size_t need=(n*s+16+15)&~15; if(need<32)need=32;
  for(struct piece**p=&spare;*p;p=&(*p)->next)if((*p)->size>=need){
    struct piece*f=*p; if(f->size>=need+32){struct piece*r=(void*)((char*)f+need);r->size=f->size-need;r->next=f->next;*p=r;f->size=need;}else *p=f->next;
    char*m=(char*)f+16; memset(m,0,f->size-16); return m;
  }
  return 0;
}
void tls_free(void*m){
  if(!m)return; struct piece*f=(void*)((char*)m-16),**p=&spare; while(*p&&*p<f)p=&(*p)->next;
  struct piece*before=p==&spare?0:(void*)((char*)p-offsetof(struct piece,next)); f->next=*p; *p=f;
  if(f->next&&(char*)f+f->size==(char*)f->next){f->size+=f->next->size;f->next=f->next->next;}
  if(before&&(char*)before+before->size==(char*)f){before->size+=f->size;before->next=f->next;}
}
// ---- the few C library parts it needs ----
size_t strlen(const char*s){const char*p=s;while(*p)p++;return p-s;}
int strcmp(const char*a,const char*b){while(*a&&*a==*b)a++,b++;return (unsigned char)*a-(unsigned char)*b;}
int strncmp(const char*a,const char*b,size_t n){for(;n&&*a&&*a==*b;a++,b++,n--);return n?(unsigned char)*a-(unsigned char)*b:0;}
char*strchr(const char*s,int c){for(;;s++){if(*s==(char)c)return (char*)s;if(!*s)return 0;}}
char*strstr(const char*a,const char*b){size_t n=strlen(b);for(;*a;a++)if(!strncmp(a,b,n))return (char*)a;return n?0:(char*)a;}
void*memchr(const void*s,int c,size_t n){const unsigned char*p=s;for(;n--;p++)if(*p==(unsigned char)c)return (void*)p;return 0;}
int vsnprintf(char*b,size_t n,const char*f,va_list a){(void)f;(void)a;if(n)*b=0;return 0;}      // only used for messages nobody sees
int snprintf(char*b,size_t n,const char*f,...){(void)f;if(n)*b=0;return 0;}
int printf(const char*f,...){(void)f;return 0;}
int getpid(void){return 1;}
void explicit_bzero(void*p,size_t n){volatile unsigned char*v=p;while(n--)*v++=0;}
void exit(int c){(void)c;for(;;)sys(-1,0,0,0);}
// ---- the clock, to see if a certificate is still good ----
static int bcd(int x){return (x&15)+(x>>4&15)*10;}
static long days(int y,int m,int d){y-=m<=2;long e=y/400;unsigned q=y-e*400,o=(153*(m+(m>2?-3:9))+2)/5+d-1;return e*146097+q*365+q/4-q/100+o-719468;}
time_t time(time_t*t){int c=sys(3,0,0,0),d=sys(29,0,0,0);time_t r=days(2000+bcd(d&255),bcd(d>>8&255),bcd(d>>16&255))*86400+bcd(c&255)*3600+bcd(c>>8&255)*60+bcd(c>>16&255);if(t)*t=r;return r;}
struct tm*mbedtls_platform_gmtime_r(const mbedtls_time_t*t,struct tm*o){
  long z=*t/86400,s=*t%86400; memset(o,0,sizeof*o); o->tm_hour=s/3600;o->tm_min=s/60%60;o->tm_sec=s%60;
  z+=719468;long e=z/146097;unsigned q=z-e*146097,y=(q-q/1460+q/36524-q/146096)/365,n=q-(365*y+y/4-y/100),m=(5*n+2)/153;
  o->tm_mday=n-(153*m+2)/5+1;o->tm_mon=(m<10?m+3:m-9)-1;o->tm_year=y+e*400+(o->tm_mon<2)-1900; return o;
}
mbedtls_ms_time_t mbedtls_ms_time(void){return (mbedtls_ms_time_t)(unsigned)sys(26,9,0,0)*10;}

// ---- a secure connection ----
static mbedtls_ssl_context ssl; static mbedtls_ssl_config conf; static mbedtls_x509_crt trusted; static int set,open_;
int tls_why;                                                        // the library's own number for the last problem
static int out_(void*s,const unsigned char*b,size_t n){int r=net_send((int)(intptr_t)s,b,n);return r>0?r:r==0?MBEDTLS_ERR_SSL_WANT_WRITE:-1;}
static int in_(void*s,unsigned char*b,size_t n){int r=net_wait((int)(intptr_t)s,b,n);return r;}   // waits. 0 = the other side hung up
int tls_ready(void){return set;}
int tls_setup(const unsigned char*pem,int n){                       // once: the list of trusted names, with a 0 at the end
  if(set)return 1; if(psa_crypto_init())return 0;
  mbedtls_x509_crt_init(&trusted); if(mbedtls_x509_crt_parse(&trusted,pem,n)<0||!trusted.version)return 0;
  mbedtls_ssl_config_init(&conf);
  if(mbedtls_ssl_config_defaults(&conf,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT))return 0;
  mbedtls_ssl_conf_authmode(&conf,MBEDTLS_SSL_VERIFY_REQUIRED); mbedtls_ssl_conf_ca_chain(&conf,&trusted,0);
  static const uint16_t signs[]={MBEDTLS_TLS1_3_SIG_ECDSA_SECP256R1_SHA256,MBEDTLS_TLS1_3_SIG_ECDSA_SECP384R1_SHA384,MBEDTLS_TLS1_3_SIG_ECDSA_SECP521R1_SHA512,
    MBEDTLS_TLS1_3_SIG_RSA_PKCS1_SHA256,MBEDTLS_TLS1_3_SIG_RSA_PKCS1_SHA384,MBEDTLS_TLS1_3_SIG_RSA_PKCS1_SHA512,
    MBEDTLS_TLS1_3_SIG_RSA_PSS_RSAE_SHA256,MBEDTLS_TLS1_3_SIG_RSA_PSS_RSAE_SHA384,MBEDTLS_TLS1_3_SIG_RSA_PSS_RSAE_SHA512,0};
  mbedtls_ssl_conf_sig_algs(&conf,signs);                           // the older RSA style first: TLS 1.3 sites can't use it, TLS 1.2 sites can
  static const char*speak[]={"http/1.1",0}; mbedtls_ssl_conf_alpn_protocols(&conf,speak);
  return set=1;
}
void tls_close(void){if(open_){mbedtls_ssl_close_notify(&ssl);mbedtls_ssl_free(&ssl);open_=0;}}
int tls_open(int s,const char*host){                                // 0 = fine, 1 = the site can't prove who it is, 2 = anything else
  tls_close(); mbedtls_ssl_init(&ssl); open_=1;
  if(mbedtls_ssl_setup(&ssl,&conf)||mbedtls_ssl_set_hostname(&ssl,host)){tls_close();return 2;}
  mbedtls_ssl_set_bio(&ssl,(void*)(intptr_t)s,out_,in_,0);
  int r; while((r=mbedtls_ssl_handshake(&ssl))==MBEDTLS_ERR_SSL_WANT_READ||r==MBEDTLS_ERR_SSL_WANT_WRITE);
  if(!r&&!mbedtls_ssl_get_verify_result(&ssl))return 0;
  uint32_t bad=mbedtls_ssl_get_verify_result(&ssl); tls_why=r; mbedtls_ssl_free(&ssl); open_=0;
  return r==MBEDTLS_ERR_X509_CERT_VERIFY_FAILED||(!r&&bad)?1:2;
}
int tls_send(const void*b,int n){const unsigned char*p=b;int o=0;while(o<n){int r=mbedtls_ssl_write(&ssl,p+o,n-o);if(r==MBEDTLS_ERR_SSL_WANT_WRITE||r==MBEDTLS_ERR_SSL_WANT_READ)continue;if(r<=0)return -1;o+=r;}return n;}
int tls_recv(void*b,int n){int r;do r=mbedtls_ssl_read(&ssl,b,n);while(r==MBEDTLS_ERR_SSL_WANT_READ||r==MBEDTLS_ERR_SSL_WANT_WRITE||r==MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET);if(r<0)tls_why=r;return r==MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY?0:r;}
