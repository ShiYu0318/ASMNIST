// Native (non-Windows) host for the sequence (CTC) model, using the C reference kernels.
// Build (C reference kernels): cc -O3 -march=native -DCTC_USE_REF tests/sequence/ctc_host.c -lm -lpthread -o ctc_host
// Build (MASM kernels via tests/sequence/masm2gas.py): cc -m32 -O2 -msse2 -mfpmath=sse -no-pie tests/sequence/ctc_host.c ctc.s -lm -lpthread
// Usage (from the repository root): ctc_host check | dump N | train EPOCHS STEPS BATCH SEED THREADS [DIR] | eval MODEL
#include <pthread.h>
#include <time.h>
#include "../../src/sequence/ctc_train.h"

static unsigned char trImg[60000][784],trLab[60000],teImg[10000][784],teLab[10000];
static int readAll(const char *p,void *b,size_t n){FILE *f=fopen(p,"rb");if(!f)return 0;size_t r=fread(b,1,n,f);fclose(f);return r==n;}
static double ctcClock(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
typedef struct {CtcJob job;void *ctx;int tid;} Arg;
static void *runner(void *p){Arg *a=p;a->job(a->ctx,a->tid);return NULL;}
static void ctcParallel(int n,CtcJob job,void *ctx){
    pthread_t t[CTC_THREADS_MAX];Arg a[CTC_THREADS_MAX];
    for(int i=1;i<n;i++){a[i]=(Arg){job,ctx,i};pthread_create(&t[i],NULL,runner,&a[i]);}
    job(ctx,0);
    for(int i=1;i<n;i++)pthread_join(t[i],NULL);
}
static int check(void){
    ctcLayout();CtcWork w;if(!ctcWorkInit(&w))return 1;
    float *theta=alignedAlloc(4*ctcTotal);ctcInit(theta,5);{unsigned q=9;for(int l=0;l<CTC_LAYERS;l++)for(int k=0;k<ctcConv[l].K;k++)theta[ctcB[l]+k]=ctcRange(&q,-0.1f,0.1f);}
    unsigned rng=3;float *canvas=malloc(4*SYN_W*SYN_H);int label[MAX_DIGITS];
    int L=synthStrip((const unsigned char(*)[784])teImg,teLab,10000,&rng,canvas,w.x[0],label,4);
    ctcForward(theta,&w);memset(w.grad,0,4*ctcTotal);
    float loss=ctcBackward(theta,&w,label,L);
    printf("labels %d %d %d %d loss %.5f params %d\n",label[0],label[1],label[2],label[3],loss,ctcTotal);
    double worst=0;
    for(int layer=0;layer<CTC_LAYERS;layer++)for(int j=0;j<6;j++){
        int n=ctcB[layer]-ctcW[layer];
        int i=j<5?ctcW[layer]+(int)(ctcNext(&rng)%n):ctcB[layer]+(int)(ctcNext(&rng)%ctcConv[layer].K);
        if(layer==4&&(i-ctcW[4])%12==11)continue;
        float keep=theta[i],eps=j<5?1e-2f:1e-3f;
        theta[i]=keep+eps;ctcForward(theta,&w);float a=K_LOSS(w.z[4],FRAMES,label,L,w.dz);
        theta[i]=keep-eps;ctcForward(theta,&w);float b=K_LOSS(w.z[4],FRAMES,label,L,w.dz);
        theta[i]=keep;
        double num=(a-b)/(2*eps),rel=fabs(num-w.grad[i])/fmax(1e-3,fabs(num)+fabs(w.grad[i]));
        if(rel>worst)worst=rel;
        printf("layer %d idx %6d analytic %+.6f numeric %+.6f rel %.4f\n",layer,i,w.grad[i],num,rel);
    }
    printf("worst relative difference %.4f\n",worst);
    return worst>0.05;
}
int main(int argc,char **argv){
    if(!readAll("data/train-images",trImg,sizeof trImg)||!readAll("data/train-labels",trLab,sizeof trLab)||
       !readAll("data/t10k-images",teImg,sizeof teImg)||!readAll("data/t10k-labels",teLab,sizeof teLab))return 9;
    if(argc>1&&!strcmp(argv[1],"check"))return check();
    if(argc>2&&!strcmp(argv[1],"dump")){
        unsigned rng=11;float *canvas=malloc(4*SYN_W*SYN_H),strip[STRIP_H*STRIP_W];int label[MAX_DIGITS];
        int n=atoi(argv[2]);FILE *f=fopen("/tmp/strips.pgm","wb");fprintf(f,"P5 %d %d 255\n",STRIP_W,STRIP_H*n);
        for(int i=0;i<n;i++){int L=synthStrip((const unsigned char(*)[784])trImg,trLab,60000,&rng,canvas,strip,label,0);
            for(int j=0;j<STRIP_H*STRIP_W;j++)fputc((int)(strip[j]*255),f);
            for(int j=0;j<L;j++)printf("%d",label[j]);puts("");}
        fclose(f);return 0;
    }
    if(argc>6&&!strcmp(argv[1],"train"))
        return ctcTrain(atoi(argv[2]),atoi(argv[3]),atoi(argv[4]),(unsigned)atoi(argv[5]),atoi(argv[6]),
                        (const unsigned char(*)[784])trImg,trLab,(const unsigned char(*)[784])teImg,teLab,argc>7?argv[7]:"models");
    if(argc>2&&!strcmp(argv[1],"eval")){
        ctcLayout();float *theta=alignedAlloc(4*ctcTotal);if(!ctcLoad(argv[2],theta))return 3;
        CtcWork w[2];ctcAllocWork(w,2);
        CtcScore s=ctcEvaluate(theta,w,2,(const unsigned char(*)[784])teImg,teLab,10000);
        printf("sequences %d/%d (%.2f%%) CER %.2f%%\n",s.seqHits,s.seqN,100.0*s.seqHits/s.seqN,100.0*s.edits/s.chars);
        for(int L=1;L<=MAX_DIGITS;L++)printf("  %d digits: %d/%d\n",L,s.byLen[L][0],s.byLen[L][1]);
        return 0;
    }
    return 2;
}
