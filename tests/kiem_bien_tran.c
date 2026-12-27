#include <stdio.h>
#include <limits.h>
typedef unsigned long long u;
int main(){u gh=ULLONG_MAX;
for(int p=1;p<=16;p++){int quay=0;for(int t=0;t<p;t++){u n=gh-1000;n-=n%p;n+=t;int b=0;for(;n<gh;){u m=n+(u)p;if(m<n){quay++;break;}n=m;if(++b>5000)break;}}if(p==1||p==2||p==3||p==16)printf("xenke p=%d: %d/%d luong quay vong ve dau\n",p,quay,p);}
u C[]={1,7,1000,10000,1ULL<<40};for(int i=0;i<5;i++){u c=C[i],kc=gh/c;for(u k=kc-1;;k++){u d=k*c;if(d>=gh||k>gh/c){printf("lo C=%llu dung tai k=%llu\n",c,k-kc);break;}u e=d+c;int tr=e<d;if(e>gh)e=gh;if(tr)printf("lo C=%llu: lo k=gh/C%+lld tran cuoi, bo %llu nonce cuoi\n",c,(long long)(k-kc),gh-d);}}}
