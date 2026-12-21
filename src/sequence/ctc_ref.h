// Sequence recognition: portable C reference for the multi-digit CTC kernels in src/asm/ctc.asm.
// Same layouts and semantics as the MASM routines; used for verification only.
#ifndef CTC_REF_H
#define CTC_REF_H
#include <math.h>
#include <string.h>

// All tensors are row-major HWC float32. Weights are [kh][kw][C][K], K a multiple of 4.
typedef struct { int H,W,C,K,kh,kw,ph,pw,Ho,Wo; } ConvShape;
// ReLU followed by non-overlapping max pooling of sh x sw (1 x 1 is a plain ReLU).
typedef struct { int H,W,C,sh,sw,Ho,Wo; } PoolShape;

static void refConvF(const ConvShape *s,const float *in,const float *w,const float *b,float *out){
    for(int oy=0;oy<s->Ho;oy++)for(int ox=0;ox<s->Wo;ox++){
        float *o=out+(oy*s->Wo+ox)*s->K;
        for(int k=0;k<s->K;k++)o[k]=b[k];
        for(int dy=0;dy<s->kh;dy++){
            int iy=oy+dy-s->ph;if(iy<0||iy>=s->H)continue;
            for(int dx=0;dx<s->kw;dx++){
                int ix=ox+dx-s->pw;if(ix<0||ix>=s->W)continue;
                const float *x=in+(iy*s->W+ix)*s->C,*wk=w+(dy*s->kw+dx)*s->C*s->K;
                for(int c=0;c<s->C;c++)for(int k=0;k<s->K;k++)o[k]+=x[c]*wk[c*s->K+k];
            }
        }
    }
}
// Accumulates dw and db; overwrites din when it is not NULL.
static void refConvB(const ConvShape *s,const float *in,const float *w,const float *dout,float *din,float *dw,float *db){
    if(din)memset(din,0,sizeof(float)*s->H*s->W*s->C);
    for(int oy=0;oy<s->Ho;oy++)for(int ox=0;ox<s->Wo;ox++){
        const float *d=dout+(oy*s->Wo+ox)*s->K;
        for(int k=0;k<s->K;k++)db[k]+=d[k];
        for(int dy=0;dy<s->kh;dy++){
            int iy=oy+dy-s->ph;if(iy<0||iy>=s->H)continue;
            for(int dx=0;dx<s->kw;dx++){
                int ix=ox+dx-s->pw;if(ix<0||ix>=s->W)continue;
                const float *x=in+(iy*s->W+ix)*s->C;
                const float *wk=w+(dy*s->kw+dx)*s->C*s->K;float *gk=dw+(dy*s->kw+dx)*s->C*s->K;
                for(int c=0;c<s->C;c++){
                    float g=0;
                    for(int k=0;k<s->K;k++){gk[c*s->K+k]+=x[c]*d[k];g+=wk[c*s->K+k]*d[k];}
                    if(din)din[(iy*s->W+ix)*s->C+c]+=g;
                }
            }
        }
    }
}
static void refPoolF(const PoolShape *s,const float *x,float *out,int *arg){
    for(int oy=0;oy<s->Ho;oy++)for(int ox=0;ox<s->Wo;ox++)for(int c=0;c<s->C;c++){
        int best=(oy*s->sh*s->W+ox*s->sw)*s->C+c;
        for(int a=0;a<s->sh;a++)for(int b=0;b<s->sw;b++){
            int i=((oy*s->sh+a)*s->W+ox*s->sw+b)*s->C+c;
            if(x[i]>x[best])best=i;
        }
        int o=(oy*s->Wo+ox)*s->C+c;
        out[o]=x[best]>0?x[best]:0;arg[o]=best;
    }
}
static void refPoolB(const PoolShape *s,const float *out,const float *dout,const int *arg,float *dx){
    memset(dx,0,sizeof(float)*s->H*s->W*s->C);
    for(int i=0;i<s->Ho*s->Wo*s->C;i++)if(out[i]>0)dx[arg[i]]+=dout[i];
}

enum { CTC_STRIDE=12, CTC_CLASSES=11, CTC_BLANK=10, CTC_MAXLABEL=8 };
static double refLse(double a,double b){
    if(a==-INFINITY)return b;
    if(b==-INFINITY)return a;
    return a>b?a+log1p(exp(b-a)):b+log1p(exp(a-b));
}
// Negative log-likelihood of label[0..L) under per-frame logits [T][12]; writes dlogits.
static float refCtc(const float *logits,int T,const int *label,int L,float *grad){
    double lp[64][CTC_CLASSES],al[64][2*CTC_MAXLABEL+1],be[64][2*CTC_MAXLABEL+1];
    int S=2*L+1,ext[2*CTC_MAXLABEL+1];
    for(int s=0;s<S;s++)ext[s]=s&1?label[s>>1]:CTC_BLANK;
    for(int t=0;t<T;t++){
        double m=logits[t*CTC_STRIDE],z=0;
        for(int k=1;k<CTC_CLASSES;k++)if(logits[t*CTC_STRIDE+k]>m)m=logits[t*CTC_STRIDE+k];
        for(int k=0;k<CTC_CLASSES;k++)z+=exp(logits[t*CTC_STRIDE+k]-m);
        for(int k=0;k<CTC_CLASSES;k++)lp[t][k]=logits[t*CTC_STRIDE+k]-m-log(z);
    }
    for(int t=0;t<T;t++)for(int s=0;s<S;s++)al[t][s]=be[t][s]=-INFINITY;
    al[0][0]=lp[0][ext[0]];if(S>1)al[0][1]=lp[0][ext[1]];
    for(int t=1;t<T;t++)for(int s=0;s<S;s++){
        double a=al[t-1][s];
        if(s>0)a=refLse(a,al[t-1][s-1]);
        if(s>1&&ext[s]!=CTC_BLANK&&ext[s]!=ext[s-2])a=refLse(a,al[t-1][s-2]);
        al[t][s]=a+lp[t][ext[s]];
    }
    be[T-1][S-1]=0;if(S>1)be[T-1][S-2]=0;
    for(int t=T-2;t>=0;t--)for(int s=0;s<S;s++){
        double b=be[t+1][s]+lp[t+1][ext[s]];
        if(s+1<S)b=refLse(b,be[t+1][s+1]+lp[t+1][ext[s+1]]);
        if(s+2<S&&ext[s+2]!=CTC_BLANK&&ext[s+2]!=ext[s])b=refLse(b,be[t+1][s+2]+lp[t+1][ext[s+2]]);
        be[t][s]=b;
    }
    double logP=al[T-1][S-1];if(S>1)logP=refLse(logP,al[T-1][S-2]);
    memset(grad,0,sizeof(float)*T*CTC_STRIDE);
    if(!isfinite(logP))return 0;
    for(int t=0;t<T;t++){
        double g[CTC_CLASSES];
        for(int k=0;k<CTC_CLASSES;k++)g[k]=-INFINITY;
        for(int s=0;s<S;s++)g[ext[s]]=refLse(g[ext[s]],al[t][s]+be[t][s]);
        for(int k=0;k<CTC_CLASSES;k++)grad[t*CTC_STRIDE+k]=(float)(exp(lp[t][k])-exp(g[k]-logP));
    }
    return (float)-logP;
}
// c: lr, beta1, 1-beta1, beta2, 1-beta2, eps, gradient scale, clip
static void refAdam(float *w,const float *g,float *m,float *v,int n,const float *c){
    for(int i=0;i<n;i++){
        float x=g[i]*c[6];x=x>c[7]?c[7]:x<-c[7]?-c[7]:x;
        m[i]=c[1]*m[i]+c[2]*x;v[i]=c[3]*v[i]+c[4]*x*x;
        w[i]-=c[0]*m[i]/(sqrtf(v[i])+c[5]);
    }
}
#endif
