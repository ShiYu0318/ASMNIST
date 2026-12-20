// All probes run between UI batches, after every worker has joined.
int labScalar,firstOnly;
unsigned netSeed=318;
extern unsigned batchState[60004]; // shuffle RNG, update count, best hits, LR factor, permutation
extern void batchNet(int count);
static int inspectInput;
static int labTab,labOpen,labLayer,labUnit,labTap,labIn,tapBase,probeN,probeTrial,labBusy,evalAt;
static float beforeW[LIMIT],afterW[LIMIT],sumGrad[LIMIT],probeRate;
static void invalidateLab(void){
    benchmarkReady=analysisReady=probeN=labBusy=evalAt=0;
    inspectInput=0;
    labLayer=labUnit=labTap=labIn=tapBase=0;
}
static void changedWeights(void){
    benchmarkReady=analysisReady=probeN=labBusy=evalAt=0;
}
static struct {
    float w[LIMIT],m[LIMIT],v[LIMIT],rate;
    unsigned schedule[60004],rng[4];
    int n,hits;
    double cost;
} saved;
static void labSnapshot(int restore){
#define MOVE(a,b,n) do{if(restore)memcpy((a),(b),(n));else memcpy((b),(a),(n));}while(0)
    MOVE(theta,saved.w,total*4);MOVE(mom,saved.m,total*4);MOVE(var2,saved.v,total*4);
    MOVE(batchState,saved.schedule,sizeof saved.schedule);
    for(int i=0;i<4;i++)MOVE(&workers[i].rng,&saved.rng[i],4);
    MOVE(&seen,&saved.n,4);MOVE(&hitN,&saved.hits,4);
    MOVE(&sumCE,&saved.cost,8);MOVE(&eta,&saved.rate,4);
#undef MOVE
    if(restore)qDirty=1;
}
static void captureUpdate(int start,int trial){
    probeN=seen-start;probeRate=eta;probeTrial=trial;
    memcpy(sumGrad,workers[0].grad,total*4);
    memcpy(afterW,theta,total*4);
}
static int labData(void){
    if(!trainLoaded)trainLoaded=readSplit(0);
    return trainLoaded;
}
static int labCount(void){return V(STOP)||V(SCHED)==5?55000:60000;}
static void probeBatch(void){
    int count=labCount();
    labSnapshot(0);
    if(seen>=count)seen=0;
    int start=seen;
    memcpy(beforeW,theta,total*4);
    batchNet(count);
    captureUpdate(start,1);
    labSnapshot(1);
}
