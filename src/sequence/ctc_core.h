// Sequence recognition: multi-digit recognition with a fully convolutional network and CTC.
// Portable C host code: synthetic data, strip normalization, scheduling, decoding and files.
// All network arithmetic goes through the KERNEL table (MASM in the app, C for reference).
#ifndef CTC_CORE_H
#define CTC_CORE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "ctc_ref.h"

#ifdef CTC_USE_REF
#define K_CONVF refConvF
#define K_CONVB refConvB
#define K_POOLF refPoolF
#define K_POOLB refPoolB
#define K_LOSS  refCtc
#define K_ADAM  refAdam
static void refAdd(float *d,const float *s,int n){for(int i=0;i<n;i++)d[i]+=s[i];}
#define K_ADD   refAdd
#else
extern void ctcConvF(const ConvShape*,const float*,const float*,const float*,float*);
extern void ctcConvB(const ConvShape*,const float*,const float*,const float*,float*,float*,float*);
extern void ctcPoolF(const PoolShape*,const float*,float*,int*);
extern void ctcPoolB(const PoolShape*,const float*,const float*,const int*,float*);
extern float ctcLoss(const float*,int,const int*,int,float*);
extern void ctcAdam(float*,const float*,float*,float*,int,const float*);
extern void ctcAdd(float*,const float*,int);
#define K_CONVF ctcConvF
#define K_CONVB ctcConvB
#define K_POOLF ctcPoolF
#define K_POOLB ctcPoolB
#define K_LOSS  ctcLoss
#define K_ADAM  ctcAdam
#define K_ADD   ctcAdd
#endif

enum { STRIP_H=28, STRIP_W=128, FRAMES=32, CTC_LAYERS=5, MAX_DIGITS=6 };
// Conv 3x3 16 + pool 2x2 / conv 3x3 32 + pool 2x2 / conv 3x3 64 + pool 2x1 /
// conv 3x5 96 (collapses height) + ReLU / conv 1x1 12 logits (11 used: 0-9 and blank).
static const ConvShape ctcConv[CTC_LAYERS]={
    {28,128, 1,16,3,3,1,1,28,128},
    {14, 64,16,32,3,3,1,1,14, 64},
    { 7, 32,32,64,3,3,1,1, 7, 32},
    { 3, 32,64,96,3,5,0,2, 1, 32},
    { 1, 32,96,12,1,1,0,0, 1, 32}};
static const PoolShape ctcPool[4]={
    {28,128,16,2,2,14,64},
    {14, 64,32,2,2, 7,32},
    { 7, 32,64,2,1, 3,32},
    { 1, 32,96,1,1, 1,32}};
static int ctcW[CTC_LAYERS],ctcB[CTC_LAYERS],ctcTotal;
static void ctcLayout(void){
    int at=0;
    for(int i=0;i<CTC_LAYERS;i++){
        const ConvShape *s=&ctcConv[i];
        ctcW[i]=at;at+=s->kh*s->kw*s->C*s->K;ctcB[i]=at;at+=s->K;
    }
    ctcTotal=(at+3)&~3;
}
static int convSize(int i){return ctcConv[i].Ho*ctcConv[i].Wo*ctcConv[i].K;}
static int inSize(int i){return ctcConv[i].H*ctcConv[i].W*ctcConv[i].C;}
static int poolSize(int i){return ctcPool[i].Ho*ctcPool[i].Wo*ctcPool[i].C;}

// Per-thread activations and gradients. 16-byte aligned blocks.
typedef struct {
    float *x[CTC_LAYERS];      // conv inputs (x[0] is the strip)
    float *z[CTC_LAYERS];      // conv outputs (z[4] are the logits)
    int *arg[4];
    float *dz,*dx,*grad;       // scratch for backprop and accumulated gradient
    float loss;int seqs,hits;
} CtcWork;
static void *alignedAlloc(size_t bytes){
    unsigned char *p=malloc(bytes+16+sizeof(void*));if(!p)return NULL;
    uintptr_t a=((uintptr_t)p+sizeof(void*)+15)&~(uintptr_t)15;
    ((void**)a)[-1]=p;memset((void*)a,0,bytes);return (void*)a;
}
static void alignedFree(void *a){if(a)free(((void**)a)[-1]);}
static int ctcWorkInit(CtcWork *w){
    memset(w,0,sizeof *w);
    int big=0;
    for(int i=0;i<CTC_LAYERS;i++){
        w->x[i]=i?NULL:alignedAlloc(4*inSize(0));
        w->z[i]=alignedAlloc(4*convSize(i));
        if(convSize(i)>big)big=convSize(i);
    }
    for(int i=0;i<4;i++){w->x[i+1]=alignedAlloc(4*poolSize(i));w->arg[i]=alignedAlloc(4*poolSize(i));}
    w->dz=alignedAlloc(4*big);w->dx=alignedAlloc(4*big);w->grad=alignedAlloc(4*ctcTotal);
    for(int i=0;i<CTC_LAYERS;i++)if(!w->x[i]||!w->z[i])return 0;
    return w->dz&&w->dx&&w->grad;
}
static void ctcWorkFree(CtcWork *w){
    for(int i=0;i<CTC_LAYERS;i++){alignedFree(w->x[i]);alignedFree(w->z[i]);}
    for(int i=0;i<4;i++)alignedFree(w->arg[i]);
    alignedFree(w->dz);alignedFree(w->dx);alignedFree(w->grad);
}
static void ctcForward(const float *theta,CtcWork *w){
    for(int i=0;i<CTC_LAYERS;i++){
        K_CONVF(&ctcConv[i],w->x[i],theta+ctcW[i],theta+ctcB[i],w->z[i]);
        if(i<4)K_POOLF(&ctcPool[i],w->z[i],w->x[i+1],w->arg[i]);
    }
}
// Adds this sample's gradient to w->grad and returns its loss.
static float ctcBackward(const float *theta,CtcWork *w,const int *label,int L){
    float loss=K_LOSS(w->z[4],FRAMES,label,L,w->dz);
    for(int i=CTC_LAYERS-1;i>=0;i--){
        K_CONVB(&ctcConv[i],w->x[i],theta+ctcW[i],w->dz,i?w->dx:NULL,w->grad+ctcW[i],w->grad+ctcB[i]);
        if(i)K_POOLB(&ctcPool[i-1],w->x[i],w->dx,w->arg[i-1],w->dz);
    }
    return loss;
}

// ---------- random numbers ----------
static unsigned ctcNext(unsigned *s){unsigned x=*s;x^=x<<13;x^=x>>17;x^=x<<5;return *s=x?x:0x9E3779B9u;}
static float ctcUnit(unsigned *s){return (ctcNext(s)>>8)*(1.0f/16777216.0f);}
static float ctcRange(unsigned *s,float a,float b){return a+(b-a)*ctcUnit(s);}
static void ctcInit(float *theta,unsigned seed){
    unsigned s=seed?seed:1;
    memset(theta,0,4*ctcTotal);
    for(int i=0;i<CTC_LAYERS;i++){
        const ConvShape *c=&ctcConv[i];
        int fan=c->kh*c->kw*c->C,n=fan*c->K;
        float lim=sqrtf((i==CTC_LAYERS-1?3.0f:6.0f)/fan);
        for(int j=0;j<n;j++)theta[ctcW[i]+j]=ctcRange(&s,-lim,lim);
    }
}

// ---------- strips ----------
static float sampleBilinear(const float *src,int w,int h,float x,float y){
    x-=0.5f;y-=0.5f;
    int x0=(int)floorf(x),y0=(int)floorf(y);float fx=x-x0,fy=y-y0,v=0;
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        int xx=x0+i,yy=y0+j;
        if(xx<0||yy<0||xx>=w||yy>=h)continue;
        v+=src[yy*w+xx]*(i?fx:1-fx)*(j?fy:1-fy);
    }
    return v;
}
// Crops the ink in src (values 0..1), scales its height to 20 pixels (or its width to 120),
// and places it 4 pixels from the left, centred on row 14 of the 28 x 128 strip.
static int normalizeStrip(const float *src,int w,int h,float *out,float *scaleOut,int *originOut){
    int x0=w,y0=h,x1=-1,y1=-1;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(src[y*w+x]>0.05f){
        if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
    }
    memset(out,0,4*STRIP_H*STRIP_W);
    if(x1<0)return 0;
    float bw=x1-x0+1,bh=y1-y0+1,f=20.0f/bh;
    if(bw*f>120)f=120/bw;
    float ox=4,oy=14-bh*f/2;
    int n=(int)ceilf(1/f);if(n<1)n=1;if(n>12)n=12;
    for(int y=0;y<STRIP_H;y++)for(int x=0;x<STRIP_W;x++){
        float sum=0;
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){
            float sx=x0+(x+(i+0.5f)/n-ox)/f,sy=y0+(y+(j+0.5f)/n-oy)/f;
            sum+=sampleBilinear(src,w,h,sx,sy);
        }
        float v=sum/(n*n);out[y*STRIP_W+x]=v>1?1:v;
    }
    if(scaleOut)*scaleOut=f;
    if(originOut){originOut[0]=x0;originOut[1]=y0;}
    return 1;
}
// Builds one synthetic strip from MNIST digits: random length, size, baseline, spacing and overlap.
enum { SYN_W=420, SYN_H=72 };
static int synthStrip(const unsigned char (*img)[784],const unsigned char *lab,int count,unsigned *rng,
                      float *canvas,float *strip,int *label,int fixedLen){
    int L=fixedLen?fixedLen:1+ctcNext(rng)%MAX_DIGITS;
    memset(canvas,0,4*SYN_W*SYN_H);
    float cursor=12+ctcRange(rng,0,10);
    for(int d=0;d<L;d++){
        int id=ctcNext(rng)%count;const unsigned char *p=img[id];label[d]=lab[id];
        int x0=28,y0=28,x1=-1,y1=-1;
        for(int y=0;y<28;y++)for(int x=0;x<28;x++)if(p[y*28+x]>20){
            if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
        }
        if(x1<0){d--;continue;}
        float s=ctcRange(rng,0.88f,1.12f),sx=s*ctcRange(rng,0.9f,1.1f);
        float bw=(x1-x0+1)*sx,bh=(y1-y0+1)*s;
        float top=SYN_H/2-bh/2+ctcRange(rng,-2.5f,2.5f);
        float slant=ctcRange(rng,-0.15f,0.15f);
        for(int y=0;y<(int)ceilf(bh)+1;y++)for(int x=-4;x<(int)ceilf(bw)+5;x++){
            float sy=y0+(y+0.5f)/s,sxp=x0+(x+0.5f+slant*(y-bh/2))/sx;
            float v=0;
            {   // bilinear on the uint8 digit
                float fx=sxp-0.5f,fy=sy-0.5f;int ix=(int)floorf(fx),iy=(int)floorf(fy);float ax=fx-ix,ay=fy-iy;
                for(int j=0;j<2;j++)for(int i=0;i<2;i++){
                    int xx=ix+i,yy=iy+j;if(xx<0||yy<0||xx>27||yy>27)continue;
                    v+=p[yy*28+xx]/255.0f*(i?ax:1-ax)*(j?ay:1-ay);
                }
            }
            int cx=(int)cursor+x,cy=(int)top+y;
            if(v>0&&cx>=0&&cx<SYN_W&&cy>=0&&cy<SYN_H&&v>canvas[cy*SYN_W+cx])canvas[cy*SYN_W+cx]=v;
        }
        cursor+=bw+ctcRange(rng,-2,8);
    }
    normalizeStrip(canvas,SYN_W,SYN_H,strip,NULL,NULL);
    return L;
}

// ---------- decoding ----------
typedef struct { int n,digit[FRAMES],start[FRAMES],end[FRAMES];float conf[FRAMES];float prob[FRAMES][CTC_CLASSES]; } CtcResult;
static void ctcDecode(const float *logits,CtcResult *r){
    int prev=CTC_BLANK;r->n=0;
    for(int t=0;t<FRAMES;t++){
        const float *z=logits+t*CTC_STRIDE;float m=z[0],sum=0;int best=0;
        for(int k=1;k<CTC_CLASSES;k++)if(z[k]>m){m=z[k];best=k;}
        for(int k=0;k<CTC_CLASSES;k++)sum+=r->prob[t][k]=expf(z[k]-m);
        for(int k=0;k<CTC_CLASSES;k++)r->prob[t][k]/=sum;
        if(best!=CTC_BLANK&&best!=prev){
            r->digit[r->n]=best;r->start[r->n]=r->end[r->n]=t;r->conf[r->n]=r->prob[t][best];r->n++;
        }else if(best!=CTC_BLANK&&r->n){
            r->end[r->n-1]=t;if(r->prob[t][best]>r->conf[r->n-1])r->conf[r->n-1]=r->prob[t][best];
        }
        prev=best;
    }
}
static int editDistance(const int *a,int n,const int *b,int m){
    int d[MAX_DIGITS+FRAMES+2][MAX_DIGITS+FRAMES+2];
    for(int i=0;i<=n;i++)d[i][0]=i;
    for(int j=0;j<=m;j++)d[0][j]=j;
    for(int i=1;i<=n;i++)for(int j=1;j<=m;j++){
        int c=d[i-1][j-1]+(a[i-1]!=b[j-1]);
        if(d[i-1][j]+1<c)c=d[i-1][j]+1;
        if(d[i][j-1]+1<c)c=d[i][j-1]+1;
        d[i][j]=c;
    }
    return d[n][m];
}

// ---------- files ----------
static const char ctcMagic[4]={'A','C','T','C'};
static int ctcSave(const char *path,const float *theta){
    FILE *f=fopen(path,"wb");if(!f)return 0;
    int ok=fwrite(ctcMagic,1,4,f)==4&&fwrite(&ctcTotal,4,1,f)==1&&fwrite(theta,4,ctcTotal,f)==(size_t)ctcTotal;
    return fclose(f)==0&&ok;
}
static int ctcLoad(const char *path,float *theta){
    FILE *f=fopen(path,"rb");if(!f)return 0;
    char m[4];int n=0;
    int ok=fread(m,1,4,f)==4&&!memcmp(m,ctcMagic,4)&&fread(&n,4,1,f)==1&&n==ctcTotal
         &&fread(theta,4,n,f)==(size_t)n&&fgetc(f)==EOF;
    for(int i=0;ok&&i<n;i++)ok=isfinite(theta[i]);
    fclose(f);return ok;
}

// ---------- evaluation on a fixed synthetic test set ----------
enum { EVAL_N=3000 };
typedef struct { int seqHits,seqN,edits,chars,byLen[MAX_DIGITS+1][2]; } CtcScore;
static void ctcScoreOne(CtcScore *s,const CtcResult *r,const int *label,int L){
    int e=editDistance(r->digit,r->n,label,L);
    s->seqN++;s->seqHits+=e==0;s->edits+=e;s->chars+=L;s->byLen[L][0]+=e==0;s->byLen[L][1]++;
}
#endif
