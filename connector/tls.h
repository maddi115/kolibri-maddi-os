int tls_setup(const unsigned char*pem,int n); int tls_ready(void); int tls_open(int s,const char*host); void tls_close(void);
int tls_send(const void*b,int n); int tls_recv(void*b,int n); extern int tls_why;
int net_send(int s,const void*b,int n); int net_wait(int s,void*b,int n);       // host.c has these two
