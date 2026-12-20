static int validSpecs(Spec*,int);
static Spec readSpecs[MAXDEPTH],backupSpecs[MAXDEPTH];
static int restoreNet(const char *file){
 FILE *f=fopen(file,"rb");if(!f)return 0;
 int oldCount=specCount;memcpy(backupSpecs,specs,oldCount*sizeof(Spec));
 Config tmp={0},old=cfg;int ok=fread(&tmp,sizeof tmp,1,f)==1;
 int hasStack=tmp.v[0]&0x40000000;tmp.v[0]&=~0x40000000;
 for(int i=0;ok&&i<NSET;i++)ok=optionIndex(i,tmp.v[i])>=0;
 if(ok){
  cfg=tmp;specCount=0;layout();

  unsigned tag=0;
  if(hasStack){
   int count=0;
   ok=fread(&tag,4,1,f)==1&&tag==0x324E5341&&fread(&count,4,1,f)==1&&count>0&&count<MAXDEPTH
      &&fread(specs,sizeof(Spec),count,f)==count&&validSpecs(specs,count);
   if(ok){specCount=count;ok=layout();}
  }
  ok=ok&&total<=LIMIT&&fread(bestW,4,total,f)==total&&fgetc(f)==EOF;
  for(int i=0;ok&&i<total;i++)ok=isfinite(bestW[i]);
  if(ok){resetNet();memcpy(theta,bestW,total*4);}else{cfg=old;specCount=oldCount;memcpy(specs,backupSpecs,oldCount*sizeof(Spec));layout();}
 }
 fclose(f);return ok;
}
static int frameSource,frameNumber,frameLast,customTable;
static int page,running,hold,modeNet,focusLayer,offsetMap,pageRow,pointsN;
int validN,validHits;
static float curves[2][1200];
static char statusNet[120]="Ready";
static const char *modeNames[]={"Standard","Deskew","TTA x3"};
static void selectNet(int which){
 invalidateLab();
 if(which<3){specCount=0;cfg=presets[which];resetNet();strcpy(statusNet,"Initialized");}
 else if(!restoreNet(which==3?"models/study.bin":"models/custom.bin")){
  strcpy(statusNet,"Checkpoint unavailable");return;
 }else strcpy(statusNet,which==3?"Study checkpoint":"Custom checkpoint");
 pointsN=focusLayer=offsetMap=validN=validHits=0;
 frameSource=which>=3?which:0;frameLast=frameNumber=0;eta=0;
 if(frameSource){
  FILE *f=fopen(which==3?"models/study.frames":"models/custom.frames","rb");
  if(f){fseek(f,0,SEEK_END);frameLast=ftell(f)/(headerSize()+4*total)-1;fclose(f);}
  if(frameLast<1||frameLast>V(EP))frameSource=0;
  else{
   frameNumber=frameLast;
   FILE *trace=fopen(which==3?"models/study.trace":"models/custom.trace","r");
   if(trace){
    int e,n;float ce,acc;
    while(pointsN<frameLast*50&&fscanf(trace,"%d,%d,%f,%f",&e,&n,&ce,&acc)==4){
     if(e!=pointsN/50+1||!isfinite(ce)||ce<0||!isfinite(acc)||acc<0||acc>1)break;
     curves[0][pointsN]=ce;curves[1][pointsN++]=acc;
    }
    fclose(trace);
   }
   if(which==4){
    FILE *idx=fopen("models/custom.index","r");int e;
    if(idx){if(fscanf(idx,"%d",&e)==1&&e>0&&e<=frameLast)frameNumber=e;fclose(idx);}
   }
  }
 }
}
static void showFrame(int index){
 FILE *f=fopen(frameSource==3?"models/study.frames":"models/custom.frames","rb");
 if(!f)return;
 Config c,expected=cfg;if(specCount)expected.v[0]|=0x40000000;unsigned tag;int count;
 if(!fseek(f,index*(headerSize()+4*total),SEEK_SET)&&fread(&c,sizeof c,1,f)==1&&!memcmp(&c,&expected,sizeof cfg)
  &&(!specCount||(fread(&tag,4,1,f)==1&&tag==0x324E5341&&fread(&count,4,1,f)==1&&count==specCount&&
      fread(readSpecs,sizeof(Spec),count,f)==count&&!memcmp(specs,readSpecs,count*sizeof(Spec))))
  &&fread(bestW,4,total,f)==total){
  changedWeights();resetNet();memcpy(theta,bestW,total*4);qDirty=1;frameNumber=index;
  sprintf(statusNet,"Viewing epoch %02d",index);
 }
 fclose(f);
}
static int useHoldout(void){return V(STOP)||V(SCHED)==5;}
static void runStudio(HWND hwnd){
 if(!trainLoaded&&!readSplit(0)){strcpy(statusNet,"MNIST read failed");return;}
 if(hwnd){
 char seed[32];GetWindowTextA(seedEditor,seed,sizeof seed);
 if(!parseSeed(seed,&netSeed)){strcpy(statusNet,"Enter seed 1 .. 4294967295 in Lab");return;}
 }
 invalidateLab();if(hwnd)stopReplay(hwnd);trainLoaded=1;resetNet();running=1;hold=pointsN=validN=validHits=0;page=1;
 frameSource=0;writeFrame("models/pending.frames",0);
 strcpy(statusNet,"Training");if(hwnd)SetTimer(hwnd,3,20,NULL);
}
static void stopStudio(HWND hwnd){running=hold=0;if(hwnd)KillTimer(hwnd,3);}
static int singleUpdate;
static void tickStudio(HWND hwnd){
 int count=useHoldout()?55000:60000;
 if(seen<count){
  double t=stamp();do{
   int start=seen;
   changedWeights();
   if(singleUpdate||(page==6&&labTab==0))memcpy(beforeW,theta,total*4);
   timedBatch(count);
   if(singleUpdate||(page==6&&labTab==0))captureUpdate(start,0);
   if(seen*50>=(pointsN-epochN*50+1)*count){
    curves[0][pointsN]=sumCE/seen;curves[1][pointsN++]=(float)hitN/seen;
   }
  }while(!singleUpdate&&seen<count&&stamp()-t<.022);
  if(!isfinite(sumCE)){stopStudio(hwnd);strcpy(statusNet,"Diverged - reduce LR");return;}

  if(seen<count)return;
 }
 if(useHoldout()){
  validateSlice();
  sprintf(statusNet,"Validation %d / 5000",validN);
  if(validN<5000)return;

 }
 writeFrame("models/pending.frames",epochN+1);
 FILE *f=fopen("models/pending.csv",epochN?"a":"w");
 if(f){
  if(!epochN)fprintf(f,"epoch,n,train_ce,train_pct,validation_hits,validation_n,seconds,lr\n");
  fprintf(f,"%d,%d,%.6f,%.3f,%d,%d,%.4f,%.7f\n",epochN+1,count,sumCE/count,100.*hitN/count,validHits,validN,elapsed,eta);fclose(f);
 }
 if(!hwnd){printf("Epoch %d: %d images, CE %.6f, accuracy %.2f%%\n",epochN+1,count,sumCE/count,100.*hitN/count);fflush(stdout);}
 if(finishEpoch()){
  if(useHoldout())changedWeights();
  stopStudio(hwnd);

  if(saveNet("models/pending.bin")&&MoveFileExA("models/pending.bin","models/custom.bin",MOVEFILE_REPLACE_EXISTING)){
   MoveFileExA("models/pending.csv","models/custom.csv",MOVEFILE_REPLACE_EXISTING);
   if(MoveFileExA("models/pending.frames","models/custom.frames",MOVEFILE_REPLACE_EXISTING))frameSource=4;
   frameLast=epochN+1;frameNumber=useHoldout()?bestN:epochN+1;
   FILE *trace=fopen("models/custom.trace","w");
   if(trace){
    for(int i=0;i<pointsN;i++)fprintf(trace,"%d,%d,%.7f,%.7f\n",1+i/50,(1+i%50)*count/50,curves[0][i],curves[1][i]);
    fclose(trace);
   }
   FILE *idx=fopen("models/custom.index","w");if(idx){fprintf(idx,"%d",frameNumber);fclose(idx);}
   sprintf(statusNet,"Saved custom / epoch %d",frameNumber);
  }
  else strcpy(statusNet,"Save failed");
 }else{validN=validHits=0;strcpy(statusNet,"Training");}
}
