// Beta page: write several digits on a wide canvas and read them with the CTC model.
// Win32 host for src/beta/ctc_core.h; network arithmetic runs in src/asm/ctc.asm.
#include "ctc_train.h"
#include "ctc_verify.h"

enum { BETA_PAGE=7, BETA_X=40, BETA_Y=144, BETA_W=1120, BETA_H=232, BETA_PEN=9,
       BETA_CLEAR=301, BETA_SAMPLE=302, BETA_POINTS=12000 };
static unsigned char betaInk[BETA_W*BETA_H];
static short betaPts[BETA_POINTS][2];
static int betaPtN,betaDrawing,betaLoaded=-1,betaSampleMode,betaTruth[MAX_DIGITS],betaTruthN;
static float *betaTheta,betaStrip[STRIP_H*STRIP_W],betaScale;
static CtcWork betaWork;static CtcResult betaResult;static int betaHasResult;
static char betaInfo[160]="";
static unsigned betaRng=318;

static double ctcClock(void){return stamp();}
typedef struct {CtcJob job;void *ctx;int tid;} BetaThread;
static DWORD WINAPI betaRunner(LPVOID p){BetaThread *t=p;t->job(t->ctx,t->tid);return 0;}
static void ctcParallel(int n,CtcJob job,void *ctx){
    HANDLE h[CTC_THREADS_MAX];BetaThread a[CTC_THREADS_MAX];int started=0;
    for(int i=1;i<n;i++){a[i]=(BetaThread){job,ctx,i};h[started]=CreateThread(NULL,0,betaRunner,&a[i],0,NULL);
        if(h[started])started++;else job(ctx,i);}
    job(ctx,0);
    if(started)WaitForMultipleObjects(started,h,TRUE,INFINITE);
    for(int i=0;i<started;i++)CloseHandle(h[i]);
}
static int betaThreads(void){SYSTEM_INFO s;GetSystemInfo(&s);int n=(int)s.dwNumberOfProcessors;return n<1?1:n>8?8:n;}

// Reads models/ctc.csv: last epoch line and the by-length summary.
static void betaReadLog(void){
    FILE *f=fopen("models/ctc.csv","r");betaInfo[0]=0;if(!f)return;
    char line[256],last[256]="",lens[256]="";
    while(fgets(line,sizeof line,f)){if(line[0]=='#')strcpy(lens,line);else if(line[0]>='0'&&line[0]<='9')strcpy(last,line);}
    fclose(f);
    int e,steps;float loss,acc,cer,sec;
    if(sscanf(last,"%d,%d,%f,%f,%f,%f",&e,&steps,&loss,&acc,&cer,&sec)==6)
        sprintf(betaInfo,"Synthetic test: %.2f%% strings exact  /  CER %.2f%%  /  %d epochs",acc*100,cer*100,e);
}
static int betaReady(void){
    if(betaLoaded>=0)return betaLoaded;
    ctcLayout();betaTheta=alignedAlloc(4*ctcTotal);
    betaLoaded=betaTheta&&ctcWorkInit(&betaWork)&&ctcLoad("models/ctc.bin",betaTheta);
    betaReadLog();
    return betaLoaded;
}
static void betaRecognize(void){
    betaHasResult=0;
    if(!betaReady())return;
    ctcForward(betaTheta,&betaWork);ctcDecode(betaWork.z[4],&betaResult);betaHasResult=1;
}
// Renders the recorded pen path into the 28 x 128 strip with an MNIST-like 2.5 px stroke,
// independent of how large the digits were written.
static float betaSegDist(float px,float py,float ax,float ay,float bx,float by){
    float vx=bx-ax,vy=by-ay,wx=px-ax,wy=py-ay,l=vx*vx+vy*vy,t=l>0?(wx*vx+wy*vy)/l:0;
    t=t<0?0:t>1?1:t;float dx=wx-t*vx,dy=wy-t*vy;return sqrtf(dx*dx+dy*dy);
}
static int betaRender(void){
    memset(betaStrip,0,sizeof betaStrip);
    if(!betaPtN)return 0;
    int x0=99999,y0=99999,x1=-1,y1=-1;
    for(int i=0;i<betaPtN;i++){if(betaPts[i][0]<0)continue;
        if(betaPts[i][0]<x0)x0=betaPts[i][0];if(betaPts[i][0]>x1)x1=betaPts[i][0];
        if(betaPts[i][1]<y0)y0=betaPts[i][1];if(betaPts[i][1]>y1)y1=betaPts[i][1];}
    const float r=1.25f;
    float bw=x1-x0+1.0f,bh=y1-y0+1.0f;if(bh<8)bh=8;
    float f=(20-2*r)/bh;if(bw*f+2*r>120)f=(120-2*r)/bw;
    float ox=4+r,oy=14-(y1-y0)*f/2;
    betaScale=f;
    for(int i=1;i<betaPtN;i++){
        int a=i-1;if(betaPts[i][0]<0)continue;if(betaPts[a][0]<0)a=i;
        float ax=ox+(betaPts[a][0]-x0)*f,ay=oy+(betaPts[a][1]-y0)*f,bx=ox+(betaPts[i][0]-x0)*f,by=oy+(betaPts[i][1]-y0)*f;
        int lx=(int)floorf(fminf(ax,bx)-r-1),hx=(int)ceilf(fmaxf(ax,bx)+r+1),ly=(int)floorf(fminf(ay,by)-r-1),hy=(int)ceilf(fmaxf(ay,by)+r+1);
        for(int y=ly;y<=hy;y++)for(int x=lx;x<=hx;x++){
            if(x<0||y<0||x>=STRIP_W||y>=STRIP_H)continue;
            float d=betaSegDist(x+0.5f,y+0.5f,ax,ay,bx,by),v=r+0.5f-d;
            v=v<0?0:v>1?1:v;if(v>betaStrip[y*STRIP_W+x])betaStrip[y*STRIP_W+x]=v;
        }
    }
    return 1;
}
static void betaUpdate(void){
    if(!betaSampleMode&&!betaRender()){betaHasResult=0;return;}
    if(!betaReady())return;
    memcpy(betaWork.x[0],betaStrip,sizeof betaStrip);
    betaRecognize();
}
static void betaClear(void){
    memset(betaInk,0,sizeof betaInk);betaPtN=0;betaSampleMode=0;betaTruthN=0;betaHasResult=0;
    memset(betaStrip,0,sizeof betaStrip);
}
static void betaSample(void){
    static float canvas[SYN_W*SYN_H];
    betaClear();betaSampleMode=1;
    betaTruthN=synthStrip((const unsigned char(*)[784])testImages,testLabels,10000,&betaRng,canvas,betaStrip,betaTruth,0);
    for(int y=0;y<BETA_H;y++)for(int x=0;x<BETA_W;x++){
        float sx=x*(float)SYN_W/BETA_W,sy=(y-(BETA_H-SYN_H*BETA_W/(float)SYN_W)/2)*SYN_W/(float)BETA_W;
        int ix=(int)sx,iy=(int)sy;
        betaInk[y*BETA_W+x]=iy>=0&&iy<SYN_H?(unsigned char)(255*canvas[iy*SYN_W+ix]):0;
    }
    betaUpdate();
}
static void betaStroke(int x,int y,int start){
    x=max(0,min(BETA_W-1,x));y=max(0,min(BETA_H-1,y));
    if(betaSampleMode)betaClear();
    if(start&&betaPtN&&betaPtN<BETA_POINTS){betaPts[betaPtN][0]=-1;betaPts[betaPtN][1]=-1;betaPtN++;}
    int lx=start||!betaPtN||betaPts[betaPtN-1][0]<0?x:betaPts[betaPtN-1][0];
    int ly=start||!betaPtN||betaPts[betaPtN-1][0]<0?y:betaPts[betaPtN-1][1];
    if(betaPtN<BETA_POINTS){betaPts[betaPtN][0]=(short)x;betaPts[betaPtN][1]=(short)y;betaPtN++;}
    int dx=x-lx,dy=y-ly,n=max(1,max(abs(dx),abs(dy)));
    for(int i=0;i<=n;i++){
        int a=lx+dx*i/n,b=ly+dy*i/n;
        for(int j=max(0,b-BETA_PEN);j<=min(BETA_H-1,b+BETA_PEN);j++)
            for(int k=max(0,a-BETA_PEN);k<=min(BETA_W-1,a+BETA_PEN);k++)
                if((j-b)*(j-b)+(k-a)*(k-a)<=BETA_PEN*BETA_PEN)betaInk[j*BETA_W+k]=255;
    }
}

static void betaView(HDC dc){
    int ready=betaReady();
    label(dc,40,96,heading,inkColor,"Multi-digit recognition  (beta)");
    label(dc,40,120,small,muted,"Write several digits in one row  /  fully convolutional CNN + CTC  /  28 x 128 strip  /  32 frames");
    target(BETA_X,BETA_Y,BETA_W,BETA_H);
    box(dc,BETA_X,BETA_Y,BETA_W,BETA_H,RGB(0,0,0));
    for(int y=0;y<BETA_H;y++)for(int x=0;x<BETA_W;x++){
        int c=betaInk[y*BETA_W+x];if(!c)continue;
        int start=x;while(x<BETA_W&&betaInk[y*BETA_W+x]==c)x++;
        box(dc,BETA_X+start,BETA_Y+y,x-start,1,c==255?inkColor:RGB(c,c,c));x--;
    }
    if(!betaPtN&&!betaSampleMode)label(dc,BETA_X+20,BETA_Y+BETA_H/2-8,small,muted,"Draw here: up to six digits, left to right");
    button(dc,BETA_CLEAR,40,388,96,"Clear",1);
    button(dc,BETA_SAMPLE,146,388,174,"Synthetic sample",ready);
    if(betaTruthN){
        char t[64]="Truth  ";for(int i=0;i<betaTruthN;i++)sprintf(t+strlen(t),"%d",betaTruth[i]);
        label(dc,336,398,normal,muted,t);
    }
    // normalized strip, frame grid and per-frame probabilities
    const int SX=64,SY=470,CELL=4,FW=STRIP_W*CELL/FRAMES;
    label(dc,40,442,normal,inkColor,"Network input  28 x 128");
    box(dc,SX,SY,STRIP_W*CELL,STRIP_H*CELL,RGB(0,0,0));
    for(int y=0;y<STRIP_H;y++)for(int x=0;x<STRIP_W;x++){
        int c=(int)(255*betaStrip[y*STRIP_W+x]);if(c>4)box(dc,SX+x*CELL,SY+y*CELL,CELL,CELL,RGB(c,c,c));
    }
    const int HY=SY+STRIP_H*CELL+14,RH=12;
    for(int k=0;k<CTC_CLASSES;k++){
        char s[4];sprintf(s,k==CTC_BLANK?"-":"%d",k);label(dc,44,HY+k*RH-2,small,muted,s);
        for(int t=0;t<FRAMES;t++){
            float p=betaHasResult?betaResult.prob[t][k]:0;
            box(dc,SX+t*FW,HY+k*RH,FW-1,RH-1,mix(RGB(22,26,35),k==CTC_BLANK?muted:blue,p));
        }
    }
    if(betaHasResult)for(int i=0;i<betaResult.n;i++){
        int x=SX+betaResult.start[i]*FW,w=(betaResult.end[i]-betaResult.start[i]+1)*FW;
        box(dc,x,SY-6,w,3,rust);
    }
    label(dc,SX,HY+CTC_CLASSES*RH+6,small,muted,"Each column is one frame (4 input pixels).  Rows: digits 0-9 and blank.");
    // prediction
    const int PX=640;
    label(dc,PX,442,normal,inkColor,"Prediction");
    if(!ready){
        label(dc,PX,480,normal,rust,"models/ctc.bin not found");
        label(dc,PX,506,small,muted,"Train it with:  ASMNIST.exe ctc-train");
    }else if(betaHasResult){
        char s[FRAMES+1];for(int i=0;i<betaResult.n;i++)s[i]=(char)('0'+betaResult.digit[i]);s[betaResult.n]=0;
        label(dc,PX,466,large,betaResult.n?inkColor:muted,betaResult.n?s:"-");
        int ok=betaTruthN&&betaResult.n==betaTruthN;
        for(int i=0;ok&&i<betaTruthN;i++)ok=betaResult.digit[i]==betaTruth[i];
        if(betaTruthN)label(dc,PX+300,494,normal,ok?blue:rust,ok?"matches truth":"differs from truth");
        for(int i=0;i<betaResult.n&&i<6;i++){
            char line[64];int y=566+i*24;
            sprintf(line,"%d   frames %02d-%02d",betaResult.digit[i],betaResult.start[i],betaResult.end[i]);
            label(dc,PX,y,small,inkColor,line);
            box(dc,PX+190,y+3,300,10,grid);box(dc,PX+190,y+3,(int)(300*betaResult.conf[i]),10,blue);
            sprintf(line,"%.1f%%",100*betaResult.conf[i]);label(dc,PX+498,y,small,muted,line);
        }
    }else label(dc,PX,480,small,muted,"Draw digits above, then release the mouse.");
    label(dc,PX,722,small,muted,"Greedy CTC decoding: best class per frame, merge repeats, drop blanks.");
    label(dc,PX,744,small,ready?blue:muted,betaInfo[0]?betaInfo:"Run ASMNIST.exe ctc-test for scores.");
}
static void betaClick(HWND hwnd,int x,int y){
    (void)hwnd;
    if(y>=388&&y<426){
        if(x>=40&&x<136){betaClear();cue(FX_CANCEL);}
        else if(x>=146&&x<320&&betaReady()){betaSample();cue(FX_OPEN);}
    }
}

// Console: ASMNIST.exe ctc-train [epochs [seed]] | ctc-test | ctc-check
static int betaCommand(int argc,char **argv){
    if(!strcmp(argv[1],"ctc-check"))return ctcKernelCheck()!=0;
    if(!readSplit(0))return 1;
    if(!strcmp(argv[1],"ctc-train")){
        int epochs=argc>2?atoi(argv[2]):10;unsigned seed=318;
        if(argc>3&&!parseSeed(argv[3],&seed))return 1;
        if(epochs<1||epochs>200)return 1;
        printf("ASMNIST beta | CTC training | %d epochs x 600 steps x 32 strips | seed %u | %d threads\n",epochs,seed,betaThreads());
        return ctcTrain(epochs,600,32,seed,betaThreads(),(const unsigned char(*)[784])images,labels,
                        (const unsigned char(*)[784])testImages,testLabels,"models");
    }
    if(!strcmp(argv[1],"ctc-test")){
        if(!betaReady()){fputs("Cannot read models/ctc.bin\n",stderr);return 1;}
        CtcWork w[CTC_THREADS_MAX];int n=betaThreads();if(!ctcAllocWork(w,n))return 1;
        double t=stamp();
        CtcScore s=ctcEvaluate(betaTheta,w,n,(const unsigned char(*)[784])testImages,testLabels,10000);
        printf("Synthetic test strips from the MNIST test split: %d / %d exact (%.2f%%), CER %.2f%%, %.2f s\n",
               s.seqHits,s.seqN,100.0*s.seqHits/s.seqN,100.0*s.edits/s.chars,stamp()-t);
        for(int L=1;L<=MAX_DIGITS;L++)printf("  %d digit%s  %4d / %4d\n",L,L>1?"s":" ",s.byLen[L][0],s.byLen[L][1]);
        return 0;
    }
    return 2;
}
