// The same two jobs as bench.c and bench.mjs: strip the tags from text, and find primes.
export function fill(n:i32):void{ const t="<p>hello <b>tiny</b> world</p> "; for(let i=0;i<n;i++)store<u8>(65536+i,<u8>t.charCodeAt(i%31)); }
export function strip(n:i32):i32{ let o=0,tag=0,h=0; for(let i=0;i<n;i++){const c:i32=load<u8>(65536+i); if(c==60)tag=1; else if(c==62)tag=0; else if(!tag){store<u8>(65536+n+o,<u8>c);o++;h=h*31+c;}} return h^o; }
export function sieve(n:i32):i32{ memory.fill(65536,1,n); let k=0; for(let i=2;i<n;i++)if(load<u8>(65536+i)){k++;for(let j=i+i;j<n;j+=i)store<u8>(65536+j,0);} return k; }
