enum {LAB_GRAD,LAB_BENCH,LAB_ERRORS,LAB_INT8,LAB_CLASSES,LAB_ACTION=40,LAB_NEXT,LAB_CLEAR,LAB_TAB=50};
static int labPredict(unsigned char*,float*);
static int actualDigit,outputDigit,caseIndex=-1,maskX=-1,maskY=-1;
static float originalScores[10],maskedScores[10];
static int maskedDigit;
static unsigned char maskedImage[784];

static void updateMask(void) {
    if(caseIndex<0) return;

    memcpy(maskedImage,testImages[caseIndex],sizeof maskedImage);
    if(maskX>=0) {
        for(int y=max(0,maskY-3);y<=min(27,maskY+3);y++)
            for(int x=max(0,maskX-3);x<=min(27,maskX+3);x++) maskedImage[y*28+x]=0;
    }
    maskedDigit=labPredict(maskedImage,maskedScores);
}

static void chooseCase(int start) {

    caseIndex=-1;
    maskX=maskY=-1;
    for(int i=0;i<TEST_IMAGES;i++) {
        int sample=(start+i)%TEST_IMAGES;
        if(testLabels[sample]==actualDigit && predictions[sample]==outputDigit) {
            caseIndex=sample;
            labPredict(testImages[sample],originalScores);
            updateMask();
            return;
        }
    }
}

static void showDigit(HDC dc,int x,int y,const unsigned char *pixels,int zoom) {
    for(int r=0;r<28;r++) for(int c=0;c<28;c++) {
        int p=pixels[r*28+c];
        box(dc,x+c*zoom,y+r*zoom,zoom,zoom,RGB(p,p,p));
    }
}

static void labHeader(HDC dc,const char *titleText,const char *description) {
    label(dc,40,157,title,inkColor,titleText);
    label(dc,40,197,normal,muted,description);
    box(dc,40,228,1120,1,grid);
}

#include "lab_measure.h"
#include "lab_controls.h"
#include "plots.h"
static void drawBenchmark(HDC dc) {
    char text[140];
    labHeader(dc,"Forward dot products   /   FP32","Separate operators. Only forward dot products change. Backpropagation and optimizer use the same SIMD code.");
    button(dc,LAB_ACTION,40,257,245,"Measure Scalar / SSE",!running || hold);
    if(!benchmarkReady) {
        if(!running||hold)label(dc,40,324,normal,muted,"Measure five paired trials to compare latency and numerical agreement.");
        if(running&&!hold) label(dc,40,324,normal,muted,"Pause training to measure the current weights.");
        return;
    }
    label(dc,40,328,heading,inkColor,"Scope");
    label(dc,470,328,heading,muted,"Scalar");
    label(dc,699,328,heading,blue,"SSE");
    label(dc,935,328,heading,inkColor,"Speedup");
    const char *scopes[]={"Input + layer 1 (us / image)","End-to-end inference (us / image)","One training batch (ms)"};
    double scalar[]={experiment.scalarUs,experiment.fullScalarUs,experiment.trainScalarMs};
    double sse[]={experiment.sseUs,experiment.fullSseUs,experiment.trainSseMs};
    for(int i=0;i<3;i++) {
        int y=376+i*71;
        label(dc,40,y,normal,inkColor,scopes[i]);
        sprintf(text,"%.3f",scalar[i]);
        label(dc,470,y,normal,inkColor,text);
        sprintf(text,"%.3f",sse[i]);
        label(dc,699,y,normal,blue,text);
        sprintf(text,"%.2fx",sse[i]>0?scalar[i]/sse[i]:0);
        label(dc,935,y,normal,inkColor,text);
        pairedBars(dc,40,y+30,1120,scalar[i],sse[i],fmax(scalar[i],sse[i]));
    }
    label(dc,40,579,small,muted,"Latency per row   /   gray: Scalar   /   blue: SSE   /   shorter is faster");
    sprintf(text,"Image 63, max layer 1 error %.8g   |   Max abs weight error after training %.8g",
        experiment.mapDifference,experiment.updateDifference);
    label(dc,40,605,normal,blue,text);
    label(dc,40,644,small,muted,"Median of 5 paired trials. First layer and inference include preprocessing of 64 test images.");
    sprintf(text,"Training: same %d samples, weights and optimizer. Updates are discarded.",benchN);label(dc,40,674,small,muted,text);

}

static void drawErrors(HDC dc) {
    char text[120];
    labHeader(dc,"Inspect test errors","Current weights, FP32. Select a cell to inspect examples from the official test split.");
    button(dc,LAB_ACTION,40,249,239,labBusy?"Stop evaluation":"Evaluate 10,000 digits",!running || hold);
    if(!analysisReady) return;
    label(dc,40,304,small,muted,"True label");
    label(dc,241,304,small,muted,"Predicted class");
    for(int i=0;i<10;i++) {
        sprintf(text,"%d",i);
        label(dc,116+i*48,331,small,muted,text);
        label(dc,65,365+i*34,small,muted,text);
        for(int j=0;j<10;j++) {
            int count=confusion[i][j];
            int x=96+j*48,y=356+i*34;
            float intensity=fminf(1,logf(1.f+count)/7);
            COLORREF accent=i==j?blue:rust;
            box(dc,x,y,46,32,mix(paper,accent,.12f+.52f*intensity));
            if(i==actualDigit && j==outputDigit) box(dc,x,y+28,46,4,inkColor);
            sprintf(text,"%4d",count);
            label(dc,x+5,y+8,small,count?inkColor:muted,text);
        }
    }
    if(caseIndex<0) {
        label(dc,643,339,normal,muted,"No test images in this cell.");
        return;
    }
    sprintf(text,"Test #%d    True %d    FP32 prediction %d",caseIndex,actualDigit,outputDigit);
    label(dc,635,307,heading,inkColor,text);
    label(dc,635,341,normal,muted,"Original");
    label(dc,849,341,normal,muted,"Click to mask 7 x 7");
    showDigit(dc,635,370,testImages[caseIndex],6);
    showDigit(dc,849,370,maskedImage,6);
    sprintf(text,"P(%d) = %.2f%%",outputDigit,100*originalScores[outputDigit]);
    label(dc,635,552,normal,inkColor,text);
    sprintf(text,"P(%d) = %.2f%%",outputDigit,100*maskedScores[outputDigit]);
    label(dc,849,552,normal,inkColor,text);
    sprintf(text,"Prediction %d    Change %+.2f pp",maskedDigit,
        100*(maskedScores[outputDigit]-originalScores[outputDigit]));
    label(dc,635,592,normal,blue,text);
    label(dc,1048,342,small,muted,"P(class)");
    for(int j=0;j<10;j++){
        sprintf(text,"%d",j);label(dc,1048,370+26*j,small,muted,text);
        pairedBars(dc,1067,373+26*j,92,originalScores[j],maskedScores[j],1);
    }
    label(dc,635,694,small,muted,"Gray: original   /   blue: masked   /   0 - 100%");
    button(dc,LAB_NEXT,635,631,188,"Next example",1);
    button(dc,LAB_CLEAR,849,631,168,"Clear mask",maskX>=0);
}

static void drawQuantized(HDC dc) {
    char text[140];
    labHeader(dc,"FP32 vs. INT8 inference","Current weights and 10,000 official test images.");
    button(dc,LAB_ACTION,40,257,244,labBusy?"Stop evaluation":"Evaluate FP32 / INT8",!running || hold);
    if(!analysisReady) return;
    label(dc,450,330,heading,muted,"FP32");
    label(dc,785,330,heading,blue,"INT8 / integer MAC");
    const char *fields[]={"Test accuracy","Correct / total","Mean latency per image","Model payload"};
    double fp[]={experiment.fpHits,experiment.fpHits,experiment.fpUs,total*4.};
    double q[]={experiment.int8Hits,experiment.int8Hits,experiment.int8Us,labBytes};
    for(int i=0;i<4;i++) {
        int y=372+i*61;
        label(dc,40,y,normal,muted,fields[i]);
        if(i==0) sprintf(text,"%.2f%%",experiment.fpHits/100.f);
        if(i==1) sprintf(text,"%d / 10000",experiment.fpHits);
        if(i==2) sprintf(text,"%.3f us",experiment.fpUs);
        if(i==3) sprintf(text,"%d bytes",total*4);
        label(dc,450,y,normal,inkColor,text);
        if(i==0) sprintf(text,"%.2f%%",experiment.int8Hits/100.f);
        if(i==1) sprintf(text,"%d / 10000",experiment.int8Hits);
        if(i==2) sprintf(text,"%.3f us",experiment.int8Us);
        if(i==3) sprintf(text,"%d bytes",labBytes);
        label(dc,785,y,normal,blue,text);
        pairedBars(dc,40,y+27,1120,fp[i],q[i],i<2?10000:fmax(fp[i],q[i]));
    }
    sprintf(text,"INT8   /   %+.2f pp accuracy   /   %.2fx speed   /   %.1f%% smaller payload",
        (experiment.int8Hits-experiment.fpHits)/100.,experiment.int8Us>0?experiment.fpUs/experiment.int8Us:0,100.-100.*labBytes/(4.*total));
    label(dc,40,614,normal,blue,text);
    label(dc,40,742,small,muted,"Gray: FP32   /   blue: INT8   /   accuracy and hits use 10,000 images, time and bytes scale to the larger value.");
    sprintf(text,"%d predictions changed    /    dynamic activation scaling",
        experiment.disagreements);
    label(dc,40,641,normal,inkColor,text);
    label(dc,40,673,small,muted,"Mean time across 10,000 images after warm-up. Payload excludes temporary buffers.");
    label(dc,40,703,small,muted,"INT8 convolution and dense products accumulate in INT32. Bias, pooling and softmax use FP32.");
}

static void drawLab(HDC dc) {
    const char *tabs[]={"Batch gradient","Scalar / SSE","Confusion matrix","FP32 / INT8","Class metrics"};
    for(int i=0;i<5;i++) {
        int x=40+i*199;
        button(dc,LAB_TAB+i,x,98,185,tabs[i],1);
        if(labTab==i) box(dc,x,138,185,3,blue);
    }
    if(labTab==LAB_GRAD){drawGradient(dc);gradientPlot(dc);}
    if(labTab==LAB_CLASSES)classMetrics(dc);
    if(labTab==LAB_BENCH) drawBenchmark(dc);
    if(labTab==LAB_ERRORS){
        drawErrors(dc);
        if(analysisReady){
            for(int r=0;r<10;r++)for(int c=0;c<10;c++)target(96+c*48,356+r*34,48,34);
            if(caseIndex>=0)target(849,370,168,168);
        }
    }
    if(labTab==LAB_INT8) drawQuantized(dc);
    if(labTab>=LAB_ERRORS){
        char msg[120];
        sprintf(msg,"%s    /    %s    /    %d of 10000",modeNames[modeNet],fused?"Fused":"Separate",evalAt);
        label(dc,315,265,normal,blue,msg);
        if(labBusy)box(dc,315,290,800*evalAt/10000,3,blue);
        if(!analysisReady&&!labBusy)label(dc,40,340,normal,muted,running&&!hold?"Pause training to evaluate the current weights.":"Evaluate once to populate the confusion matrix, INT8 comparison and per-class metrics.");
    }
}


static void labCommand(HWND hwnd,int x,int y,int dir){
    if(y>=98&&y<136&&x>=40&&x<1035&&(x-40)%199<185)labTab=(x-40)/199;
    else if(labTab==LAB_CLASSES&&analysisReady&&x>=40&&x<1160&&y>=351&&y<741){
        actualDigit=(y-351)/39;outputDigit=actualDigit;int worst=0;
        for(int j=0;j<10;j++)if(j!=actualDigit&&confusion[actualDigit][j]>worst){
            worst=confusion[actualDigit][j];outputDigit=j;
        }
        labTab=LAB_ERRORS;chooseCase(0);
    }
    else if(labTab==LAB_GRAD)gradientClick(hwnd,x,y,dir);
    else if(x>=40&&x<285&&y>=(labTab==LAB_ERRORS?249:257)&&y<(labTab==LAB_ERRORS?287:295)&&(!running||hold)){
        if(labTab==LAB_BENCH){
            if(labData())measureCurrent();else strcpy(statusNet,"Training data unavailable");
        }else if(labBusy){labBusy=evalAt=0;KillTimer(hwnd,4);}
        else beginEvaluation(hwnd);
    }else if(labTab==LAB_ERRORS&&analysisReady){
        if(y>=631&&y<669&&x>=635&&x<823)chooseCase(caseIndex+1);
        else if(y>=631&&y<669&&x>=849&&x<1017){maskX=maskY=-1;updateMask();}
        else if(x>=96&&x<576&&y>=356&&y<696){
            actualDigit=(y-356)/34;outputDigit=(x-96)/48;chooseCase(0);
        }else if(caseIndex>=0&&x>=849&&x<1017&&y>=370&&y<538){
            maskX=(x-849)/6;maskY=(y-370)/6;updateMask();
        }
    }
}
