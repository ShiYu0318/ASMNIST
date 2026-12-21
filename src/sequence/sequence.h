// Sequence page: write several digits on a wide canvas and read them with the CTC model.
// Win32 host for src/sequence/ctc_core.h; network arithmetic runs in src/asm/ctc.asm.
#include "ctc_train.h"
#include "ctc_verify.h"

enum { SEQ_PAGE=7, SEQ_X=40, SEQ_Y=144, SEQ_W=1120, SEQ_H=232, SEQ_PEN=9,
       SEQ_CLEAR=301, SEQ_SAMPLE=302, SEQ_POINTS=12000 };
static unsigned char seqInk[SEQ_W*SEQ_H];
static short seqPts[SEQ_POINTS][2];
static int seqPtN,seqDrawing,seqLoaded=-1,seqSampleMode,seqTruth[MAX_DIGITS],seqTruthN;
static float *seqTheta,seqStrip[STRIP_H*STRIP_W],seqScale;
static CtcWork seqWork;static CtcResult seqResult;static int seqHasResult;
static char seqInfo[160]="";
static unsigned seqRng=318;

static double ctcClock(void){return stamp();}
typedef struct {CtcJob job;void *ctx;int tid;} SeqThread;
static DWORD WINAPI seqRunner(LPVOID p){SeqThread *t=p;t->job(t->ctx,t->tid);return 0;}
static void ctcParallel(int n,CtcJob job,void *ctx){
    HANDLE h[CTC_THREADS_MAX];SeqThread a[CTC_THREADS_MAX];int started=0;
    for(int i=1;i<n;i++){a[i]=(SeqThread){job,ctx,i};h[started]=CreateThread(NULL,0,seqRunner,&a[i],0,NULL);
        if(h[started])started++;else job(ctx,i);}
    job(ctx,0);
    if(started)WaitForMultipleObjects(started,h,TRUE,INFINITE);
    for(int i=0;i<started;i++)CloseHandle(h[i]);
}
static int seqThreads(void){SYSTEM_INFO s;GetSystemInfo(&s);int n=(int)s.dwNumberOfProcessors;return n<1?1:n>8?8:n;}

// Reads models/ctc.csv: last epoch line and the by-length summary.
static void seqReadLog(void){
    FILE *f=fopen("models/ctc.csv","r");seqInfo[0]=0;if(!f)return;
    char line[256],last[256]="";
    while(fgets(line,sizeof line,f)){if(line[0]>='0'&&line[0]<='9')strcpy(last,line);}
    fclose(f);
    int e,steps;float loss,acc,cer,sec;
    if(sscanf(last,"%d,%d,%f,%f,%f,%f",&e,&steps,&loss,&acc,&cer,&sec)==6)
        sprintf(seqInfo,"Synthetic test: %.2f%% strings exact  /  CER %.2f%%  /  %d epochs",acc*100,cer*100,e);
}
static int seqReady(void){
    if(seqLoaded>=0)return seqLoaded;
    ctcLayout();seqTheta=alignedAlloc(4*ctcTotal);
    seqLoaded=seqTheta&&ctcWorkInit(&seqWork)&&ctcLoad("models/ctc.bin",seqTheta);
    seqReadLog();
    return seqLoaded;
}
static void seqRecognize(void){
    seqHasResult=0;
    if(!seqReady())return;
    ctcForward(seqTheta,&seqWork);ctcDecode(seqWork.z[4],&seqResult);seqHasResult=1;
}
// Renders the recorded pen path into the 28 x 128 strip with an MNIST-like 2.5 px stroke,
// independent of how large the digits were written.
static float seqSegDist(float px,float py,float ax,float ay,float bx,float by){
    float vx=bx-ax,vy=by-ay,wx=px-ax,wy=py-ay,l=vx*vx+vy*vy,t=l>0?(wx*vx+wy*vy)/l:0;
    t=t<0?0:t>1?1:t;float dx=wx-t*vx,dy=wy-t*vy;return sqrtf(dx*dx+dy*dy);
}
static int seqRender(void){
    memset(seqStrip,0,sizeof seqStrip);
    if(!seqPtN)return 0;
    int x0=99999,y0=99999,x1=-1,y1=-1;
    for(int i=0;i<seqPtN;i++){if(seqPts[i][0]<0)continue;
        if(seqPts[i][0]<x0)x0=seqPts[i][0];if(seqPts[i][0]>x1)x1=seqPts[i][0];
        if(seqPts[i][1]<y0)y0=seqPts[i][1];if(seqPts[i][1]>y1)y1=seqPts[i][1];}
    const float r=1.25f;
    float bw=x1-x0+1.0f,bh=y1-y0+1.0f;if(bh<8)bh=8;
    float f=(20-2*r)/bh;if(bw*f+2*r>120)f=(120-2*r)/bw;
    float ox=4+r,oy=14-(y1-y0)*f/2;
    seqScale=f;
    for(int i=1;i<seqPtN;i++){
        int a=i-1;if(seqPts[i][0]<0)continue;if(seqPts[a][0]<0)a=i;
        float ax=ox+(seqPts[a][0]-x0)*f,ay=oy+(seqPts[a][1]-y0)*f,bx=ox+(seqPts[i][0]-x0)*f,by=oy+(seqPts[i][1]-y0)*f;
        int lx=(int)floorf(fminf(ax,bx)-r-1),hx=(int)ceilf(fmaxf(ax,bx)+r+1),ly=(int)floorf(fminf(ay,by)-r-1),hy=(int)ceilf(fmaxf(ay,by)+r+1);
        for(int y=ly;y<=hy;y++)for(int x=lx;x<=hx;x++){
            if(x<0||y<0||x>=STRIP_W||y>=STRIP_H)continue;
            float d=seqSegDist(x+0.5f,y+0.5f,ax,ay,bx,by),v=r+0.5f-d;
            v=v<0?0:v>1?1:v;if(v>seqStrip[y*STRIP_W+x])seqStrip[y*STRIP_W+x]=v;
        }
    }
    return 1;
}
static void seqUpdate(void){
    if(!seqSampleMode&&!seqRender()){seqHasResult=0;return;}
    if(!seqReady())return;
    memcpy(seqWork.x[0],seqStrip,sizeof seqStrip);
    seqRecognize();
}
static void seqClear(void){
    memset(seqInk,0,sizeof seqInk);seqPtN=0;seqSampleMode=0;seqTruthN=0;seqHasResult=0;
    memset(seqStrip,0,sizeof seqStrip);
}
static void seqSample(void){
    static float canvas[SYN_W*SYN_H];
    seqClear();seqSampleMode=1;
    seqTruthN=synthStrip((const unsigned char(*)[784])testImages,testLabels,10000,&seqRng,canvas,seqStrip,seqTruth,0);
    for(int y=0;y<SEQ_H;y++)for(int x=0;x<SEQ_W;x++){
        float sx=x*(float)SYN_W/SEQ_W,sy=(y-(SEQ_H-SYN_H*SEQ_W/(float)SYN_W)/2)*SYN_W/(float)SEQ_W;
        int ix=(int)sx,iy=(int)sy;
        seqInk[y*SEQ_W+x]=iy>=0&&iy<SYN_H?(unsigned char)(255*canvas[iy*SYN_W+ix]):0;
    }
    seqUpdate();
}
static void seqStroke(int x,int y,int start){
    x=max(0,min(SEQ_W-1,x));y=max(0,min(SEQ_H-1,y));
    if(seqSampleMode)seqClear();
    if(start&&seqPtN&&seqPtN<SEQ_POINTS){seqPts[seqPtN][0]=-1;seqPts[seqPtN][1]=-1;seqPtN++;}
    int lx=start||!seqPtN||seqPts[seqPtN-1][0]<0?x:seqPts[seqPtN-1][0];
    int ly=start||!seqPtN||seqPts[seqPtN-1][0]<0?y:seqPts[seqPtN-1][1];
    if(seqPtN<SEQ_POINTS){seqPts[seqPtN][0]=(short)x;seqPts[seqPtN][1]=(short)y;seqPtN++;}
    int dx=x-lx,dy=y-ly,n=max(1,max(abs(dx),abs(dy)));
    for(int i=0;i<=n;i++){
        int a=lx+dx*i/n,b=ly+dy*i/n;
        for(int j=max(0,b-SEQ_PEN);j<=min(SEQ_H-1,b+SEQ_PEN);j++)
            for(int k=max(0,a-SEQ_PEN);k<=min(SEQ_W-1,a+SEQ_PEN);k++)
                if((j-b)*(j-b)+(k-a)*(k-a)<=SEQ_PEN*SEQ_PEN)seqInk[j*SEQ_W+k]=255;
    }
}

static void seqView(HDC dc){
    int ready=seqReady();
    label(dc,40,96,heading,inkColor,"Sequence recognition");
    label(dc,40,120,small,muted,"Write several digits in one row  /  fully convolutional CNN + CTC  /  28 x 128 strip  /  32 frames");
    // The freehand canvas is pointer-only. Tab focuses controls that can be activated.
    box(dc,SEQ_X,SEQ_Y,SEQ_W,SEQ_H,RGB(0,0,0));
    for(int y=0;y<SEQ_H;y++)for(int x=0;x<SEQ_W;x++){
        int c=seqInk[y*SEQ_W+x];if(!c)continue;
        int start=x;while(x<SEQ_W&&seqInk[y*SEQ_W+x]==c)x++;
        box(dc,SEQ_X+start,SEQ_Y+y,x-start,1,c==255?inkColor:RGB(c,c,c));x--;
    }
    if(!seqPtN&&!seqSampleMode)label(dc,SEQ_X+20,SEQ_Y+SEQ_H/2-8,small,muted,"Draw here: up to six digits, left to right");
    button(dc,SEQ_CLEAR,40,388,96,"Clear",1);
    button(dc,SEQ_SAMPLE,146,388,174,"Synthetic sample",ready);
    if(seqTruthN){
        char t[64]="Truth  ";for(int i=0;i<seqTruthN;i++)sprintf(t+strlen(t),"%d",seqTruth[i]);
        label(dc,336,398,normal,muted,t);
    }
    label(dc,770,398,small,muted,"R   New sample         C   Clear canvas");
    // normalized strip, frame grid and per-frame probabilities
    const int SX=64,SY=470,CELL=4,FW=STRIP_W*CELL/FRAMES;
    label(dc,40,442,normal,inkColor,"Network input  28 x 128");
    box(dc,SX,SY,STRIP_W*CELL,STRIP_H*CELL,RGB(0,0,0));
    for(int y=0;y<STRIP_H;y++)for(int x=0;x<STRIP_W;x++){
        int c=(int)(255*seqStrip[y*STRIP_W+x]);if(c>4)box(dc,SX+x*CELL,SY+y*CELL,CELL,CELL,RGB(c,c,c));
    }
    const int HY=SY+STRIP_H*CELL+14,RH=12;
    for(int k=0;k<CTC_CLASSES;k++){
        char s[4];sprintf(s,k==CTC_BLANK?"-":"%d",k);label(dc,44,HY+k*RH-2,small,muted,s);
        for(int t=0;t<FRAMES;t++){
            float p=seqHasResult?seqResult.prob[t][k]:0;
            box(dc,SX+t*FW,HY+k*RH,FW-1,RH-1,mix(RGB(22,26,35),k==CTC_BLANK?muted:blue,p));
        }
    }
    if(seqHasResult)for(int i=0;i<seqResult.n;i++){
        int x=SX+seqResult.start[i]*FW,w=(seqResult.end[i]-seqResult.start[i]+1)*FW;
        box(dc,x,SY-6,w,3,rust);
    }
    label(dc,SX,HY+CTC_CLASSES*RH+6,small,muted,"Each column is one frame (4 input pixels).  Rows: digits 0-9 and blank.");
    // prediction
    const int PX=640;
    label(dc,PX,442,normal,inkColor,"Prediction");
    if(!ready){
        label(dc,PX,480,normal,rust,"models/ctc.bin not found");
        label(dc,PX,506,small,muted,"Train it with:  ASMNIST.exe ctc-train");
    }else if(seqHasResult){
        char s[FRAMES+1];for(int i=0;i<seqResult.n;i++)s[i]=(char)('0'+seqResult.digit[i]);s[seqResult.n]=0;
        if(seqResult.n>MAX_DIGITS){
            label(dc,PX,475,normal,rust,"More than six digits");
            label(dc,PX,510,small,muted,"Clear and retry. Showing the first six frame groups below.");
        }else label(dc,PX,466,large,seqResult.n?inkColor:muted,seqResult.n?s:"-");
        int ok=seqTruthN&&seqResult.n==seqTruthN;
        for(int i=0;ok&&i<seqTruthN;i++)ok=seqResult.digit[i]==seqTruth[i];
        if(seqTruthN)label(dc,PX+300,494,normal,ok?blue:rust,ok?"matches truth":"differs from truth");
        for(int i=0;i<seqResult.n&&i<6;i++){
            char line[64];int y=566+i*24;
            sprintf(line,"%d   frames %02d-%02d",seqResult.digit[i],seqResult.start[i],seqResult.end[i]);
            label(dc,PX,y,small,inkColor,line);
            box(dc,PX+190,y+3,300,10,grid);box(dc,PX+190,y+3,(int)(300*seqResult.conf[i]),10,blue);
            sprintf(line,"%.1f%%",100*seqResult.conf[i]);label(dc,PX+498,y,small,muted,line);
        }
    }else label(dc,PX,480,small,muted,"Draw digits above, then release the mouse.");
    label(dc,PX,722,small,muted,"Greedy CTC decoding: best class per frame, merge repeats, drop blanks.");
    label(dc,PX,744,small,ready?blue:muted,seqInfo[0]?seqInfo:"Run ASMNIST.exe ctc-test for scores.");
}
static void seqClick(HWND hwnd,int x,int y){
    (void)hwnd;
    if(y>=388&&y<426){
        if(x>=40&&x<136){seqClear();cue(FX_CANCEL);}
        else if(x>=146&&x<320&&seqReady()){seqSample();cue(FX_OPEN);}
    }
}

// Console: ASMNIST.exe ctc-train [epochs [seed]] | ctc-test | ctc-check
static int seqCommand(int argc,char **argv){
    if(!strcmp(argv[1],"ctc-check"))return ctcKernelCheck()!=0;
    if(!readSplit(0))return 1;
    if(!strcmp(argv[1],"ctc-train")){
        int epochs=argc>2?atoi(argv[2]):10;unsigned seed=318;
        if(argc>3&&!parseSeed(argv[3],&seed))return 1;
        if(epochs<1||epochs>200)return 1;
        printf("ASMNIST | sequence CTC training | %d epochs x 600 steps x 32 strips | seed %u | %d threads\n",epochs,seed,seqThreads());
        return ctcTrain(epochs,600,32,seed,seqThreads(),(const unsigned char(*)[784])images,labels,
                        (const unsigned char(*)[784])testImages,testLabels,"models");
    }
    if(!strcmp(argv[1],"ctc-test")){
        if(!seqReady()){fputs("Cannot read models/ctc.bin\n",stderr);return 1;}
        CtcWork w[CTC_THREADS_MAX];int n=seqThreads();if(!ctcAllocWork(w,n))return 1;
        double t=stamp();
        CtcScore s=ctcEvaluate(seqTheta,w,n,(const unsigned char(*)[784])testImages,testLabels,10000);
        printf("Synthetic test strips from the MNIST test split: %d / %d exact (%.2f%%), CER %.2f%%, %.2f s\n",
               s.seqHits,s.seqN,100.0*s.seqHits/s.seqN,100.0*s.edits/s.chars,stamp()-t);
        for(int L=1;L<=MAX_DIGITS;L++)printf("  %d digit%s  %4d / %4d\n",L,L>1?"s":" ",s.byLen[L][0],s.byLen[L][1]);
        return 0;
    }
    return 2;
}
