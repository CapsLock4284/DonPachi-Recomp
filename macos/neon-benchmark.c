/* Synthetic, ROM-free regression and benchmark for the ARM64 video routines. */
#include "cave/video.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
void baseline_video_rotated(const uint32_t *,uint32_t *);
void baseline_video_compose(const uint32_t *const *,int,uint32_t,size_t,uint32_t *);
static uint32_t seed=0x9e3779b9u;
static uint32_t rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec/1e9;}
static volatile uint32_t guard;
static void check(const uint32_t *a,const uint32_t *b,size_t n,const char *label){
 for(size_t i=0;i<n;i++)if(a[i]!=b[i]){fprintf(stderr,"%s mismatch index %zu: %08x != %08x\n",label,i,a[i],b[i]);exit(1);}
}
#define N ((size_t)1280*960)
static uint32_t source[VIDEO_WIDTH*VIDEO_HEIGHT], ra[VIDEO_WIDTH*VIDEO_HEIGHT], rb[VIDEO_WIDTH*VIDEO_HEIGHT];
static uint32_t data[VIDEO_PLANES][N], ca[N], cb[N];
static const uint32_t *planes[VIDEO_PLANES];
static double med(double *x){for(int i=0;i<5;i++)for(int j=i+1;j<5;j++)if(x[i]>x[j]){double z=x[i];x[i]=x[j];x[j]=z;}return x[2];}
static void fill(int count,size_t n,int mode){
 for(int l=0;l<count;l++)for(size_t i=0;i<n;i++){uint32_t r=rnd();data[l][i]=r%5==0?0:mode? r : ((1u+r%(l==count-1?4u:64u))<<24)|(rnd()&0xffffff);}
}
int main(void){
 for(int l=0;l<VIDEO_PLANES;l++)planes[l]=data[l];
 for(int i=0;i<100;i++){for(size_t j=0;j<VIDEO_WIDTH*VIDEO_HEIGHT;j++)source[j]=rnd();baseline_video_rotated(source,ra);video_rotated(source,rb);check(ra,rb,VIDEO_WIDTH*VIDEO_HEIGHT,"rotation");}
 for(int count=1;count<=VIDEO_PLANES;count++)for(int mode=0;mode<2;mode++){
  fill(count,N,mode);
  for(size_t n=0;n<36;n++){uint32_t bg=rnd();baseline_video_compose(planes,count,bg,n,ca);video_compose(planes,count,bg,n,cb);check(ca,cb,n,"composition tail");}
  baseline_video_compose(planes,count,0x123456,N,ca);video_compose(planes,count,0x123456,N,cb);check(ca,cb,N,"composition full");
 }
 puts("PASS: 100 rotations; 360 tail cases; 10 full synthetic compositions; all pixels identical.");
 double base[5],opt[5];size_t n=VIDEO_WIDTH*VIDEO_HEIGHT;
 for(int r=0;r<5;r++)for(int pass=0;pass<2;pass++){int fast=(r+pass)%2;double t=now();for(int i=0;i<2000;i++){if(fast)video_rotated(source,rb);else baseline_video_rotated(source,ra);guard^=fast?rb[i%n]:ra[i%n];}(fast?opt:base)[r]=now()-t;}
 double b=med(base),o=med(opt);printf("ROTATE median 2000: %.6f -> %.6f s, speedup %.2fx\n",b,o,b/o);
 fill(4,N,0);
 for(int r=0;r<5;r++)for(int pass=0;pass<2;pass++){int fast=(r+pass)%2;double t=now();for(int i=0;i<80;i++){if(fast)video_compose(planes,4,0x123456,N,cb);else baseline_video_compose(planes,4,0x123456,N,ca);guard^=fast?cb[i]:ca[i];}(fast?opt:base)[r]=now()-t;}
 b=med(base);o=med(opt);printf("COMPOSE median 80 (1280x960): %.6f -> %.6f s, speedup %.2fx\n",b,o,b/o);
 return 0;
}
