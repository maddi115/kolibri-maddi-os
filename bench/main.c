// Runs each job 41 times and prints the middle time in milliseconds.
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef W
#include "bench.h"
static w2c_bench w;
#define fill(n) w2c_bench_fill(&w,n)
#define strip(n) w2c_bench_strip(&w,n)
#define sieve(n) w2c_bench_sieve(&w,n)
#else
void fill(int);int strip(int);int sieve(int);
#endif
static double t(void){struct timespec s;clock_gettime(CLOCK_MONOTONIC,&s);return s.tv_sec*1e3+s.tv_nsec/1e6;}
static int c(const void*a,const void*b){double x=*(double*)a-*(double*)b;return x<0?-1:x>0;}
int main(){
#ifdef W
 wasm_rt_init();wasm2c_bench_instantiate(&w);
#endif
 int N=1<<20;double d[2][41];int r1,r2;for(int i=0;i<41;i++){fill(N);double a=t();r1=strip(N);d[0][i]=t()-a;a=t();r2=sieve(N);d[1][i]=t()-a;}
 qsort(d[0],41,8,c);qsort(d[1],41,8,c);printf("%.2f %.2f   check %d %d\n",d[0][20],d[1][20],r1,r2);}
