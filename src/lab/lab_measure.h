// Measure forward FP32 dot products with the same even/odd accumulation.
// Keep backward, nonlinearities and optimizer identical between the two runs.
static int benchN,labBytes,labMode;
static float refMap[SIDE_BUF],refTheta[LIMIT];
static void measureCurrent(void){
    int oldInt=intMode,oldVec=V(VEC),oldFuse=fused;
    double t[2][3][5];
    labSnapshot(0);
    fused=intMode=V(VEC)=0;
    experiment.mapDifference=experiment.updateDifference=0;
    int count=labCount(),limit=layers[0].out/(layers[0].pool?2:1);
    int size=limit*limit*layers[0].n;
    for(int r=0;r<5;r++)for(int j=0;j<2;j++){
        int k=(r+j)%2;
        labScalar=!k;
        labSnapshot(1);
        if(seen>=count)seen=0;
        int start=seen;
        firstOnly=1;
        classifyNet(testImages[0],0);
        double ts=stamp();
        for(int i=0;i<64;i++)classifyNet(testImages[i],0);
        t[k][0][r]=(stamp()-ts)*1e6/64;
        float *a=preview.a+plane[1]/4;
        if(!j)memcpy(refMap,a,size*4);
        else for(int i=0;i<size;i++)experiment.mapDifference=fmaxf(experiment.mapDifference,fabsf(refMap[i]-a[i]));
        firstOnly=0;
        ts=stamp();
        for(int i=0;i<64;i++)classifyNet(testImages[i],0);
        t[k][1][r]=(stamp()-ts)*1e6/64;
        ts=stamp();batchNet(count);
        t[k][2][r]=(stamp()-ts)*1e3;
        benchN=seen-start;
        if(!j)memcpy(refTheta,theta,total*4);
        else for(int i=0;i<total;i++)experiment.updateDifference=fmaxf(experiment.updateDifference,fabsf(refTheta[i]-theta[i]));
    }
    labSnapshot(1);
    labScalar=0;intMode=oldInt;V(VEC)=oldVec;fused=oldFuse;
    experiment.scalarUs=medianTime(t[0][0]);experiment.sseUs=medianTime(t[1][0]);
    experiment.fullScalarUs=medianTime(t[0][1]);experiment.fullSseUs=medianTime(t[1][1]);
    experiment.trainScalarMs=medianTime(t[0][2]);experiment.trainSseMs=medianTime(t[1][2]);
    benchmarkReady=1;
}
static int labPredict(unsigned char *pixels,float *dest){
    int old=intMode;intMode=0;
    int result=classifyNet(pixels,labMode);
    memcpy(dest,preview.a+plane[depth]/4,10*sizeof(float));
    intMode=old;
    return result;
}
static void beginEvaluation(HWND hwnd){
    labMode=modeNet;
    memset(confusion,0,sizeof confusion);
    analysisReady=evalAt=0;labBusy=1;
    experiment.fpHits=experiment.int8Hits=experiment.disagreements=0;
    experiment.fpUs=experiment.int8Us=0;
    int old=intMode;
    for(int k=0;k<2;k++){intMode=k;classifyNet(testImages[0],labMode);}
    labBytes=qBytes;intMode=old;
    if(hwnd)SetTimer(hwnd,4,10,NULL);
}
static void evaluationSlice(HWND hwnd){
    if(!labBusy){if(hwnd)KillTimer(hwnd,4);return;}
    int end=min(TEST_IMAGES,evalAt+64),old=intMode;
    for(int k=0;k<2;k++){
        intMode=k;
        double ts=stamp();
        for(int i=evalAt;i<end;i++){
            int p=classifyNet(testImages[i],labMode),truth=testLabels[i];
            if(!k){
                predictions[i]=p;confusion[truth][p]++;
                experiment.fpHits+=p==truth;
            }else{
                experiment.int8Hits+=p==truth;
                experiment.disagreements+=p!=predictions[i];
            }
        }
        double dt=(stamp()-ts)*1e6/TEST_IMAGES;
        if(k)experiment.int8Us+=dt;else experiment.fpUs+=dt;
    }
    intMode=old;evalAt=end;
    if(end==TEST_IMAGES){
        if(hwnd)KillTimer(hwnd,4);
        labBusy=0;analysisReady=1;
        actualDigit=0;outputDigit=1;
        for(int a=0;a<10;a++)for(int b=0;b<10;b++)
            if(a!=b&&confusion[a][b]>confusion[actualDigit][outputDigit]){actualDigit=a;outputDigit=b;}
        if(!confusion[actualDigit][outputDigit])outputDigit=0;
        chooseCase(0);
    }
}
