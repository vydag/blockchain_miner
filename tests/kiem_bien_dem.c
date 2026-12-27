#include "pow.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N (1u<<20)
static unsigned char d[N]; static unsigned long long ngoai;
static void in(void){unsigned long long thieu=0,trung=0;unsigned gh=atoi(getenv("GH"));for(unsigned i=0;i<gh;i++){thieu+=d[i]==0;trung+=d[i]>1;}for(unsigned i=gh;i<N;i++)ngoai+=d[i];fprintf(stdout,"thieu=%llu trung=%llu ngoai=%llu\n",thieu,trung,ngoai);}
__attribute__((constructor)) static void c(void){atexit(in);}
void pow_hash(const char*s,int len,unsigned char o[32]){(void)o;int i=len-1;while(s[i]!='|')i--;unsigned long long n=strtoull(s+i+1,0,10);
if(n<N)__atomic_fetch_add(&d[n],1,__ATOMIC_RELAXED);else __atomic_fetch_add(&ngoai,1,__ATOMIC_RELAXED);}
int pow_dat_do_kho(const unsigned char*h,int D){(void)h;(void)D;return 0;}
int pow_dem_so_0(const unsigned char*h){(void)h;return 0;}
void pow_hex(const unsigned char*h,char*o){(void)h;o[0]=0;}
int pow_xac_minh(const Block*b,int D){(void)b;(void)D;return 1;}
