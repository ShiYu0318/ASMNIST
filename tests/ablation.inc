// Compile only with ASMNIST_ABLATION. Same MASM engine as the release.
// Rotate order per seed. Always score the last 2,000 training records.
{
    const char *names[]={"Pro","NoAffine","NoDropout","NoL2","NoClip","FixedLR","MeanPool1","MeanPool2","OneWorker","Separate"};
    const int fieldsToChange[]={-1,AUG,DROP,REG,CLIP,SCHED,P1,P2,THREADS,-1};
    const int values[]={0,0,0,0,0,0,1,1,1,0};
    if(!readSplit(0))return 2;
    puts("seed,run,epoch,n,hits,eval_n,train_s,ce,train_pct");
    for(int rep=0;rep<3;rep++){
        for(int id=0;id<10;id++){
            int i=(id+rep*3)%10;
            netSeed=318+rep;cfg=presets[2];V(EP)=2;specCount=0;fused=i!=9;
            if(fieldsToChange[i]>=0)V(fieldsToChange[i])=values[i];
            resetNet();
            for(int ep=1;ep<=2;ep++){
                while(seen<6000)timedBatch(6000);
                int hits=scoreNet(0,2000,0);
                printf("%u,%s,%d,6000,%d,2000,%.6f,%.7f,%.4f\n",netSeed,names[i],ep,hits,elapsed,sumCE/6000.,hitN/60.);
                fflush(stdout);finishEpoch();
            }
        }
    }
    return 0;
}
