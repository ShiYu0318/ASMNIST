// NHWC, valid convolutions. Each layer owns a padded [fan+1][out] matrix.
enum { C1,C2,K1,K2,P1,P2,FC,ACT,OPT,LR,BS,EP,SCHED,INIT,DROP,REG,SMOOTH,CLIP,AUG,STOP,THREADS,VEC,NSET };
typedef struct {int v[NSET];} Config;
Config presets[]={
 {{4,0,3,3,1,2,0,0,0,30,50,12,1,0,0,0,0,0,0,0,1,0}},
 {{8,16,3,3,2,2,64,0,1,10,64,8,3,0,0,0,0,0,1,0,2,1}},
 {{16,32,3,3,2,2,128,0,2,1,64,8,3,0,10,1,0,1,2,0,4,1}}};
Config cfg;
#define V(i) (cfg.v[i])
enum { LIMIT=400000, SIDE_BUF=16384 };
typedef struct {int side,in,k,n,out,pool,fan,base,alpha;} Layer;
enum { MAXDEPTH=16384 };
typedef struct {int n,k,pool;} Spec;
Spec specs[MAXDEPTH];
int specCount,plane[MAXDEPTH+1],fused=1,intMode,qDirty=1,qBytes;
Layer layers[MAXDEPTH];
int depth,total,caps;
#ifdef _MSC_VER
#define ALN __declspec(align(32))
#else
#define ALN __attribute__((aligned(32)))
#endif
ALN float theta[LIMIT],mom[LIMIT],var2[LIMIT],bestW[LIMIT];
typedef struct {
 float mask[128];
 float a[5*SIDE_BUF],d[5][SIDE_BUF],z[4][SIDE_BUF],slope[4][SIDE_BUF];
 int pick[4][SIDE_BUF];
 ALN float grad[LIMIT];
 unsigned rng;
 double cost;
 int hits,begin,end;
 HANDLE go,done;
 float scratch[512+2*SIDE_BUF];
} Worker;
ALN Worker workers[4],preview;

#include <stddef.h>
_Static_assert(sizeof(Config)==88 && sizeof(Layer)==36,"MASM layer ABI");
_Static_assert(offsetof(Worker,grad)==1442304 && offsetof(Worker,scratch)==3042340,"MASM buffers");
_Static_assert(offsetof(Worker,cost)==3042312 && sizeof(Worker)==3175488,"MASM worker ABI");
extern int layout(void);
extern void resetNet(void),transform(float*,const unsigned char*,int,unsigned*,int);
extern int classifyNet(unsigned char*,int),scoreNet(int,int,int);

int epochN,seen,hitN,waitN,bestN;
double sumCE,elapsed;
float eta;
extern double stamp(void);
extern void timedBatch(int),validateSlice(void);
extern int startPool(void),finishEpoch(void),runStudy(void),checkNet(void);
void reportGradient(int i,double *actual,double *approx){
 printf("layer %d grad %.6f finite %.6f\n",i,*actual,*approx);
}
static int headerSize(void){return sizeof cfg+(specCount?8+specCount*sizeof(Spec):0);}
static int writeHeader(FILE *f){
 unsigned tag=0x324E5341;
 Config header=cfg;if(specCount)header.v[0]|=0x40000000;
 return fwrite(&header,sizeof header,1,f)==1&&(!specCount||(fwrite(&tag,4,1,f)==1&&fwrite(&specCount,4,1,f)==1&&fwrite(specs,sizeof(Spec),specCount,f)==specCount));
}
static int saveNet(const char *file){
 FILE *f=fopen(file,"wb");if(!f)return 0;
 int ok=writeHeader(f)&&fwrite(theta,4,total,f)==total;return !fclose(f)&&ok;
}
static int writeFrame(const char *file,int stage){
 FILE *f=fopen(file,stage?"ab":"wb");if(!f)return 0;
 int ok=writeHeader(f)&&fwrite(theta,4,total,f)==total;
 return !fclose(f)&&ok;
}
static FILE *studyFile,*traceFile;
int recordFrame(int index){return writeFrame(fused?"models/study.frames":"models/reference.frames",index);}
void recordPoint(void){
 fprintf(traceFile,"%d,%d,%.7f,%.7f\n",epochN+1,seen,sumCE/seen,(double)hitN/seen);
}
void recordRun(int id,int n,int m,int h,const double *dt){
 const char *names[]={"SGD","Momentum","Adam","Shift","Affine","Rich","Leaky","SiLU","SSE1T","Auto1T","Base","Pro","PReLU","ELU","GELU","Step","Exp","WarmCos","Xavier","HeNormal","XavNormal","Max","Decay","Smooth","Clip","Adam4T","Final","Deskew","TTA","FullTrain"};

 fprintf(studyFile,"%s,%d,%d,%d,%.6f,%.3f,%d,%.4f,%.4f,%.7f,%d,%d\n",names[id],n,m,epochN+1,sumCE/n,100.*hitN/n,h,elapsed,m?*dt:0,eta,total,caps);
 printf("%s %d %d/%d %.3fs\n",names[id],epochN+1,h,m,elapsed);fflush(stdout);
}
static int study(void){
 if(!readSplit(0))return 1;
 studyFile=fopen(fused?"models/study.csv":"models/reference.csv","w");traceFile=fopen(fused?"models/study.trace":"models/reference.trace","w");
 if(!studyFile||!traceFile)return 1;
 fprintf(studyFile,"run,train_n,eval_n,epoch,train_ce,train_pct,hits,train_s,eval_s,lr,params,caps\n");
 int fail=runStudy();
 fail|=fclose(studyFile)!=0;fail|=fclose(traceFile)!=0;
 return fail||!saveNet(fused?"models/study.bin":"models/reference.bin");
}
