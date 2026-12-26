// The same two jobs as bench.ts, in plain C.
#include <string.h>
static unsigned char m[4<<20];
__attribute__((noinline)) void fill(int n){const char*t="<p>hello <b>tiny</b> world</p> ";for(int i=0;i<n;i++)m[i]=t[i%31];}
__attribute__((noinline)) int strip(int n){int o=0,tag=0;unsigned h=0;for(int i=0;i<n;i++){int c=m[i];if(c==60)tag=1;else if(c==62)tag=0;else if(!tag){m[n+o]=c;o++;h=h*31+c;}}return h^o;}
__attribute__((noinline)) int sieve(int n){memset(m,1,n);int k=0;for(int i=2;i<n;i++)if(m[i]){k++;for(int j=i+i;j<n;j+=i)m[j]=0;}return k;}
