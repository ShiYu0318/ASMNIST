// Console commands share the same network, checkpoint and experiment code.
static int consoleCommand(int argc,char **argv){
    if(argc>1&&!strcmp(argv[1],"compare")){
        if(!restoreNet("models/study.bin"))return 2;
        FILE *f=fopen("models/paths.csv","w");if(!f)return 3;
        fprintf(f,"pass,fused,int8,hits,n,seconds,payload_bytes,changes_vs_fp32\n");
        int ref[10000];
        for(int i=0;i<10000;i++)ref[i]=classifyNet(testImages[i],0);
        for(int r=0;r<3;r++)for(int j=0;j<4;j++){
            int id=(j+r)%4;fused=id&1;intMode=id>>1;
            classifyNet(testImages[0],0);
            double t=stamp();int h=scoreNet(1,10000,0);double dt=stamp()-t;
            int changes=0;
            for(int i=0;i<10000;i++)changes+=ref[i]!=classifyNet(testImages[i],0);
            if(!intMode&&changes)return 4;
            fprintf(f,"%d,%d,%d,%d,10000,%.6f,%d,%d\n",r,fused,intMode,h,dt,intMode?qBytes:total*4,changes);
            printf("pass %d fused %d int8 %d hits %d %.5fs changes %d\n",r,fused,intMode,h,dt,changes);fflush(stdout);
        }
        return fclose(f)!=0;
    }
    if(argc>1 && !strcmp(argv[1],"reference")){fused=0;return study();}
    if(argc>1 && !strcmp(argv[1],"study"))return study();
    if(argc>1&&(!strcmp(argv[1],"train")||!strcmp(argv[1],"test")||!strcmp(argv[1],"analyze"))){
        int custom=GetFileAttributesA("models/custom.bin")!=INVALID_FILE_ATTRIBUTES;
        const char *file=custom?"models/custom.bin":"models/study.bin";
        if(!restoreNet(file)){fprintf(stderr,"Cannot read %s\n",file);return 1;}
        printf("%s | %d layers | %d slots\n",file,depth,total);
        if(!strcmp(argv[1],"train")){
            announce("ASMNIST | configurable x86 MASM training");
            if(argc>2&&!parseSeed(argv[2],&netSeed))return 1;
            runStudio(NULL);
            while(running)tickStudio(NULL);
            if(strncmp(statusNet,"Saved custom",12)){fprintf(stderr,"%s\n",statusNet);return 1;}
        }
        if(strcmp(argv[1],"analyze")){
            int h=scoreNet(1,10000,0);
            printf("Test: %d / 10000\n",h);
            return h<0||h>10000;
        }
        if(!labData())return 1;
        measureCurrent();beginEvaluation(NULL);
        while(labBusy)evaluationSlice(NULL);
        printf("Scalar/SSE: first %.3f / %.3f us, inference %.3f / %.3f us, batch (%d) %.3f / %.3f ms\n",
            experiment.scalarUs,experiment.sseUs,experiment.fullScalarUs,experiment.fullSseUs,benchN,
            experiment.trainScalarMs,experiment.trainSseMs);
        printf("Layer error %g | Update error %g\n",experiment.mapDifference,experiment.updateDifference);
        printf("FP32 %d / 10000 | INT8 %d / 10000 | %d changed\n",experiment.fpHits,experiment.int8Hits,experiment.disagreements);
        for(int a=0;a<10;a++){
            for(int b=0;b<10;b++)printf("%5d",confusion[a][b]);
            puts("");
        }
        return 0;
    }
    if(argc>1 && !strcmp(argv[1],"verify")){
        if(!readSplit(0))return 1;
        for(int i=0;i<6;i++){
            cfg=presets[1];V(ACT)=i;V(P1)=V(P2)=1;
            resetNet();printf("Activation %d\n",i);
            if(!checkNet())return 2;
            if(i>=3){
                extern int checkPacked(int,float*);float err[2];
                int mismatch=checkPacked(i,err);
                printf("Packed %d max errors %.9g %.9g\n",i,err[0],err[1]);
                if(mismatch)return 6;
            }
        }
        if(!restoreNet("models/study.bin"))return 3;
        for(int i=0;i<3;i++)printf("Mode %d %d/10000\n",i,scoreNet(1,10000,i));
        int ref[10000];int originalCaps=caps;intMode=1;
        for(int i=0;i<10000;i++)ref[i]=classifyNet(testImages[i],0);
        caps&=~1;qDirty=1;
        for(int i=0;i<10000;i++)if(ref[i]!=classifyNet(testImages[i],0))return 5;
        caps=originalCaps;qDirty=1;
        puts("Study INT8 dispatch and SSE2 reference: identical classes on 10000 images");
        return 0;
    }
    if(argc>1&&!strncmp(argv[1],"ctc-",4)){int r=betaCommand(argc,argv);if(r!=2)return r;}
    fputs("Usage: ASMNIST.exe [run|train [seed]|test|analyze|verify|study|compare|reference]\n"
          "       ASMNIST.exe [ctc-train [epochs [seed]]|ctc-test|ctc-check]   (beta)\n",stderr);
    return 2;
}
