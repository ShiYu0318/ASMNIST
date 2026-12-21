// Sequence recognition: training and evaluation loop for the CTC model. The host supplies
// ctcParallel (thread fan-out), ctcClock (seconds) and the MNIST arrays.
#ifndef CTC_TRAIN_H
#define CTC_TRAIN_H
#include "ctc_core.h"

typedef void (*CtcJob)(void *ctx,int tid);
static void ctcParallel(int threads,CtcJob job,void *ctx);
static double ctcClock(void);

enum { CTC_THREADS_MAX=16 };
typedef struct {
    const unsigned char (*img)[784];const unsigned char *lab;int count;
    const float *theta;CtcWork *work;int threads,batch;unsigned seed;int evalMode;
    CtcScore score[CTC_THREADS_MAX];
} CtcJobCtx;

static float *ctcCanvas[CTC_THREADS_MAX];
static void ctcTrainJob(void *p,int tid){
    CtcJobCtx *c=p;CtcWork *w=&c->work[tid];
    unsigned rng=c->seed*2654435761u+tid*40503u+1;
    int per=(c->batch+c->threads-1)/c->threads,from=tid*per,to=from+per>c->batch?c->batch:from+per;
    int label[MAX_DIGITS];
    memset(w->grad,0,4*ctcTotal);w->loss=0;w->seqs=0;
    for(int i=from;i<to;i++){
        int L=synthStrip(c->img,c->lab,c->count,&rng,ctcCanvas[tid],w->x[0],label,0);
        ctcForward(c->theta,w);
        w->loss+=ctcBackward(c->theta,w,label,L);w->seqs++;
    }
}
static void ctcEvalJob(void *p,int tid){
    CtcJobCtx *c=p;CtcWork *w=&c->work[tid];CtcScore *s=&c->score[tid];
    memset(s,0,sizeof *s);
    int label[MAX_DIGITS];CtcResult r;
    for(int i=tid;i<EVAL_N;i+=c->threads){
        unsigned rng=777u+(unsigned)i*2654435761u;
        int L=synthStrip(c->img,c->lab,c->count,&rng,ctcCanvas[tid],w->x[0],label,1+i%MAX_DIGITS);
        ctcForward(c->theta,w);ctcDecode(w->z[4],&r);ctcScoreOne(s,&r,label,L);
    }
}
static CtcScore ctcEvaluate(const float *theta,CtcWork *work,int threads,
                            const unsigned char (*img)[784],const unsigned char *lab,int count){
    CtcJobCtx c={img,lab,count,theta,work,threads,0,0,1};
    ctcParallel(threads,ctcEvalJob,&c);
    CtcScore t={0};
    for(int i=0;i<threads;i++){
        t.seqHits+=c.score[i].seqHits;t.seqN+=c.score[i].seqN;t.edits+=c.score[i].edits;t.chars+=c.score[i].chars;
        for(int L=0;L<=MAX_DIGITS;L++){t.byLen[L][0]+=c.score[i].byLen[L][0];t.byLen[L][1]+=c.score[i].byLen[L][1];}
    }
    return t;
}
static int ctcAllocWork(CtcWork *work,int threads){
    for(int i=0;i<threads;i++){
        if(!ctcWorkInit(&work[i]))return 0;
        if(!ctcCanvas[i]&&!(ctcCanvas[i]=malloc(4*SYN_W*SYN_H)))return 0;
    }
    return 1;
}
// Trains from scratch and writes models/ctc.bin and models/ctc.csv. Returns 0 on success.
static int ctcTrain(int epochs,int stepsPerEpoch,int batch,unsigned seed,int threads,
                    const unsigned char (*img)[784],const unsigned char *lab,
                    const unsigned char (*testImg)[784],const unsigned char *testLab,const char *dir){
    ctcLayout();
    if(threads<1)threads=1;if(threads>CTC_THREADS_MAX)threads=CTC_THREADS_MAX;
    CtcWork work[CTC_THREADS_MAX];
    float *theta=alignedAlloc(4*ctcTotal),*m=alignedAlloc(4*ctcTotal),*v=alignedAlloc(4*ctcTotal);
    if(!theta||!m||!v||!ctcAllocWork(work,threads))return 1;
    ctcInit(theta,seed);
    char path[260];sprintf(path,"%s/ctc.csv",dir);
    FILE *log=fopen(path,"w");if(!log)return 2;
    fprintf(log,"epoch,steps,train_loss,seq_acc,cer,seconds\n");
    CtcJobCtx c={img,lab,60000,theta,work,threads,batch,seed,0};
    int total=epochs*stepsPerEpoch,warm=300;double t0=ctcClock();
    float b1=0.9f,b2=0.999f,p1=1,p2=1;
    for(int e=1;e<=epochs;e++){
        double lossSum=0;int seqs=0;
        for(int st=0;st<stepsPerEpoch;st++){
            int step=(e-1)*stepsPerEpoch+st;
            c.seed=seed+step*7919u+1;
            ctcParallel(threads,ctcTrainJob,&c);
            for(int i=1;i<threads;i++)K_ADD(work[0].grad,work[i].grad,ctcTotal);
            for(int i=0;i<threads;i++){lossSum+=work[i].loss;seqs+=work[i].seqs;}
            float lr=step<warm?2e-3f*(step+1)/warm:1e-5f+0.5f*(2e-3f-1e-5f)*(1+cosf(3.14159265f*(step-warm)/(total-warm)));
            p1*=b1;p2*=b2;
            float k[8]={lr*sqrtf(1-p2)/(1-p1),b1,1-b1,b2,1-b2,1e-8f,1.0f/batch,1.0f};
            K_ADAM(theta,work[0].grad,m,v,ctcTotal,k);
            if(st%50==0){printf("\repoch %d step %d/%d loss %.4f lr %.5f  %.0fs   ",e,st,stepsPerEpoch,seqs?lossSum/seqs:0,lr,ctcClock()-t0);fflush(stdout);}
        }
        CtcScore s=ctcEvaluate(theta,work,threads,testImg,testLab,10000);
        double sec=ctcClock()-t0;
        printf("\repoch %d loss %.4f | test sequences %.2f%% | CER %.2f%% | %.0fs\n",e,lossSum/seqs,
               100.0*s.seqHits/s.seqN,100.0*s.edits/s.chars,sec);
        fprintf(log,"%d,%d,%.6f,%.6f,%.6f,%.1f\n",e,e*stepsPerEpoch,lossSum/seqs,(double)s.seqHits/s.seqN,(double)s.edits/s.chars,sec);
        fflush(log);
        sprintf(path,"%s/ctc.bin",dir);
        if(!ctcSave(path,theta)){fclose(log);return 3;}
    }
    CtcScore s=ctcEvaluate(theta,work,threads,testImg,testLab,10000);
    fprintf(log,"# by length (digits,hits,n):");
    for(int L=1;L<=MAX_DIGITS;L++)fprintf(log," %d:%d/%d",L,s.byLen[L][0],s.byLen[L][1]);
    fprintf(log,"\n");
    fclose(log);
    for(int i=0;i<threads;i++)ctcWorkFree(&work[i]);
    alignedFree(theta);alignedFree(m);alignedFree(v);
    return 0;
}
#endif
