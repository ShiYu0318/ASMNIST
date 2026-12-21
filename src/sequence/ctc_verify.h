// Sequence recognition: compares every MASM kernel of src/asm/ctc.asm with the C reference on random data.
// Used by "ASMNIST.exe ctc-check" and by the native test harness.
#ifndef CTC_VERIFY_H
#define CTC_VERIFY_H
#include "ctc_core.h"
static unsigned vSeed=12345;
static float rnd(void){return ctcRange(&vSeed,-1,1);}
static double maxDiff(const float *a,const float *b,int n){double m=0;for(int i=0;i<n;i++){double d=fabs(a[i]-b[i])/(1+fabs(b[i]));if(!isfinite(d))return INFINITY;if(d>m)m=d;}return m;}
static float *fill(int n){float *p=alignedAlloc(4*n+64);for(int i=0;i<n;i++)p[i]=rnd();return p;}
static float *copy(const float *s,int n){float *p=alignedAlloc(4*n+64);memcpy(p,s,4*n);return p;}
static int vFailures;
static void report(const char *what,double d,double tol){printf("%-34s max rel diff %.3g %s\n",what,d,d<=tol?"ok":"FAIL");vFailures+=!(d<=tol);}

static int ctcKernelCheck(void){
    vFailures=0;vSeed=12345;ctcLayout();

    double worst=0;
    // A blank separates adjacent identical digits. The padded logit must never win.
    {
        float z[FRAMES*CTC_STRIDE]={0};CtcResult decoded;
        for(int t=0;t<FRAMES;t++){
            z[t*CTC_STRIDE+(t==0||t==1||t==3?4:CTC_BLANK)]=8;
            z[t*CTC_STRIDE+CTC_CLASSES]=99;
        }
        ctcDecode(z,&decoded);
        report("greedy 44 and padded channel",!(decoded.n==2&&decoded.digit[0]==4&&decoded.digit[1]==4&&
            decoded.start[0]==0&&decoded.end[0]==1&&decoded.start[1]==3),0);
    }
    for(int l=0;l<CTC_LAYERS;l++){
        const ConvShape *s=&ctcConv[l];
        int ni=s->H*s->W*s->C,no=s->Ho*s->Wo*s->K,nw=s->kh*s->kw*s->C*s->K;
        float *in=fill(ni),*w=fill(nw),*b=fill(s->K),*o1=fill(no),*o2=fill(no),*d=fill(no);
        refConvF(s,in,w,b,o1);ctcConvF(s,in,w,b,o2);
        char name[64];sprintf(name,"conv %d forward",l);report(name,maxDiff(o2,o1,no),1e-4);
        float *dw1=fill(nw),*dw2=copy(dw1,nw),*db1=fill(s->K),*db2=copy(db1,s->K),*di1=fill(ni),*di2=fill(ni);
        refConvB(s,in,w,d,di1,dw1,db1);ctcConvB(s,in,w,d,di2,dw2,db2);
        sprintf(name,"conv %d backward dw",l);report(name,maxDiff(dw2,dw1,nw),1e-5);
        sprintf(name,"conv %d backward db",l);report(name,maxDiff(db2,db1,s->K),1e-5);
        sprintf(name,"conv %d backward din",l);report(name,maxDiff(di2,di1,ni),1e-5);
        refConvB(s,in,w,d,NULL,dw1,db1);ctcConvB(s,in,w,d,NULL,dw2,db2);
        sprintf(name,"conv %d backward (no din)",l);report(name,maxDiff(dw2,dw1,nw),1e-5);
    }
    for(int l=0;l<4;l++){
        const PoolShape *s=&ctcPool[l];
        int ni=s->H*s->W*s->C,no=s->Ho*s->Wo*s->C;
        float *x=fill(ni),*o1=fill(no),*o2=fill(no),*d=fill(no),*g1=fill(ni),*g2=fill(ni);
        int *a1=malloc(4*no),*a2=malloc(4*no);
        refPoolF(s,x,o1,a1);ctcPoolF(s,x,o2,a2);
        char name[64];sprintf(name,"pool %d forward",l);report(name,maxDiff(o2,o1,no)+(memcmp(a1,a2,4*no)!=0),0);
        refPoolB(s,o1,d,a1,g1);ctcPoolB(s,o1,d,a1,g2);
        sprintf(name,"pool %d backward",l);report(name,maxDiff(g2,g1,ni),0);
    }
    for(int trial=0;trial<200;trial++){
        int T=FRAMES,L=1+trial%MAX_DIGITS,label[CTC_MAXLABEL];
        for(int i=0;i<L;i++)label[i]=ctcNext(&vSeed)%10;
        if(trial%7==0&&L>1)label[1]=label[0];
        float z[FRAMES*CTC_STRIDE],g1[FRAMES*CTC_STRIDE],g2[FRAMES*CTC_STRIDE];
        for(int i=0;i<FRAMES*CTC_STRIDE;i++)z[i]=rnd()*(trial%3+1)*3;
        float l1=refCtc(z,T,label,L,g1),l2=ctcLoss(z,T,label,L,g2);
        double d=fabs(l1-l2)/(1+fabs(l1))+maxDiff(g2,g1,FRAMES*CTC_STRIDE);
        if(!isfinite(d))worst=INFINITY;else if(d>worst)worst=d;
        if(trial==199)report("ctc loss + gradient (200 cases)",worst,1e-4);
    }
    {   // infeasible: 6 identical digits need 11 frames
        float z[3*CTC_STRIDE],g[3*CTC_STRIDE];int label[6]={4,4,4,4,4,4};
        for(int i=0;i<3*CTC_STRIDE;i++)z[i]=rnd();
        float l=ctcLoss(z,3,label,6,g);int zero=1;for(int i=0;i<3*CTC_STRIDE;i++)zero&=g[i]==0;
        report("ctc infeasible label",fabs(l)+!zero,0);
    }
    {
        int n=1000;float *w1=fill(n),*g=fill(n),*m1=fill(n),*v1=fill(n);
        for(int i=0;i<n;i++)v1[i]=fabsf(v1[i]);
        float *w2=copy(w1,n),*m2=copy(m1,n),*v2=copy(v1,n);
        float c[8]={1e-3f,0.9f,0.1f,0.999f,0.001f,1e-8f,0.5f,0.3f};
        refAdam(w1,g,m1,v1,n,c);ctcAdam(w2,g,m2,v2,n,c);
        report("adam w",maxDiff(w2,w1,n),1e-6);report("adam m",maxDiff(m2,m1,n),1e-6);report("adam v",maxDiff(v2,v1,n),1e-6);
        float *a=fill(n),*b=copy(a,n),*s=fill(n);
        for(int i=0;i<n;i++)a[i]+=s[i];
        ctcAdd(b,s,n);report("add",maxDiff(b,a,n),0);
    }
    printf("%s\n",vFailures?"FAILED":"All MASM kernels match the C reference.");
    return vFailures;
}
#endif
