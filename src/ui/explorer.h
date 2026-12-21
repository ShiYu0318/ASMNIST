// Each column takes a partial Fisher-Yates sample from a label index.
enum { DATA_PAGE=4, ROWS=9, NAV_X=194, NAV_STEP=92, NAV_TABS=6, NAV_END=NAV_X+NAV_STEP*NAV_TABS };
static int splitTest=1,browseReady,recordId[ROWS][10],classSize[10];
static int byDigit[60000],startDigit[10],chosenRow=-1,chosenDigit;
static unsigned sampleState;
static void resample(int digit){
    int *ids=byDigit+startDigit[digit];
    for(int r=0;r<ROWS;r++){
        sampleState=sampleState*1664525u+1013904223u;
        int k=r+(int)(((uint64_t)sampleState*(classSize[digit]-r))>>32);
        int tmp=ids[r];ids[r]=ids[k];ids[k]=tmp;
        recordId[r][digit]=ids[r];
    }
    if(chosenDigit==digit)chosenRow=-1;
}
static int indexData(int test){
    if(!test&&!trainLoaded){
        if(!readSplit(0))return 0;
        trainLoaded=1;
    }
    unsigned char *targets=test?testLabels:labels;
    int n=test?10000:60000,next[10];
    memset(classSize,0,sizeof classSize);
    for(int i=0;i<n;i++)classSize[targets[i]]++;
    for(int d=0;d<10;d++){
        if(classSize[d]<ROWS)return 0;
        startDigit[d]=next[d]=d?startDigit[d-1]+classSize[d-1]:0;
    }
    for(int i=0;i<n;i++)byDigit[next[targets[i]]++]=i;
    splitTest=test;chosenRow=-1;
    for(int d=0;d<10;d++)resample(d);
    browseReady=1;
    return 1;
}
static void browseView(HDC dc){
    char s[96];
    label(dc,40,106,heading,inkColor,"MNIST");
    label(dc,132,108,normal,muted,"28 x 28   /   grayscale   /   90 samples");
    button(dc,180,620,98,164,"Train  60,000",1);
    button(dc,181,796,98,164,"Test  10,000",1);
    button(dc,182,973,98,187,"Shuffle all",1);
    box(dc,splitTest?796:620,140,164,3,blue);
    if(!browseReady){label(dc,40,160,normal,rust,"Dataset unavailable");return;}
    for(int d=0;d<10;d++){
        int x=40+112*d;
        target(x,154,109,49);
        box(dc,x,154,109,49,RGB(22,28,39));
        sprintf(s,"%d",d);label(dc,x+12,164,title,blue,s);
        sprintf(s,"%d",classSize[d]);label(dc,x+53,171,small,muted,s);
        for(int r=0;r<ROWS;r++){
            int y=209+60*r,id=recordId[r][d];
            target(x,y,109,58);
            int selected=r==chosenRow&&d==chosenDigit;
            box(dc,x,y,109,58,selected?blue:RGB(4,6,10));
            showDigit(dc,x+26,y+1,splitTest?testImages[id]:images[id],2);
        }
    }
    label(dc,40,767,small,muted,"Digit header: shuffle column      Image: open in Monitor      Arrows: move      Enter: select      R: shuffle all");
}
static void browseClick(HWND hwnd,int x,int y){
    if(y>=98&&y<136){
        if((x>=620&&x<784)||(x>=796&&x<960)){
            if(!indexData(x>=796))uiDialog(hwnd,"Check MNIST data files.","Dataset",MB_OK);
        }else if(x>=973&&x<1160&&browseReady)for(int d=0;d<10;d++)resample(d);
    }
    if(!browseReady||x<40||x>=1160)return;
    if((x-40)%112>=109)return;
    int d=(x-40)/112;
    if(y>=154&&y<203)resample(d);
    if(y>=209&&y<209+ROWS*60&&(y-209)%60<58){
        chosenRow=(y-209)/60;chosenDigit=d;
        int id=recordId[chosenRow][d];
        memcpy(input,splitTest?testImages[id]:images[id],784);
        memset(ink,0,sizeof ink);example=1;page=1;
        sprintf(sourceInfo,"%s #%d   /   label %d",splitTest?"Test":"Train",id,d);
    }
}
static int section(void){
    if(page==SEQ_PAGE)return 5;
    if(page==6)return 4;
    if(page==DATA_PAGE)return 0;
    return page+1;
}
enum { SOUND_X=750,SOUND_W=82,LANG_X=840,LANG_W=66,CANCEL_X=914,CANCEL_W=74 };
static void topBar(HDC dc){
    const char *names[]={"Dataset","Model","Monitor","Analysis","Lab","Sequence"};
    int tab=section();
    for(int i=0;i<NAV_TABS;i++){
        int x=NAV_X+i*NAV_STEP;
        target(x,12,NAV_STEP,38);
        COLORREF color=i==tab?inkColor:muted;
        centered(dc,x,12,NAV_STEP,38,normal,color,names[i]);
        if(i==tab)box(dc,x+7,47,NAV_STEP-14,3,blue);
    }

    char line[220];
    if(page==SEQ_PAGE)sprintf(line,"Sequence    /    multi-digit CTC    /    %s",seqLoaded>0?"models/ctc.bin":"no CTC model");
    else if(page==0&&dirty)sprintf(line,"Draft    /    %d hidden layers    /    %s",draftN,draftOK?"Valid layout":"Check dimensions");
    else sprintf(line,"%s    /    %d layers    /    %d slots    /    %s",statusNet,depth,total,page==6?"Lab":intMode?"INT8 preview":"FP32");
    label(dc,216,57,small,blue,line);
    button(dc,201,SOUND_X,18,SOUND_W,audioEnabled?"Sound on":"Muted",1);
    button(dc,202,LANG_X,18,LANG_W,traditionalChinese?"English":"zh-TW",1);
    if(running)button(dc,76,CANCEL_X,18,CANCEL_W,"Cancel",1);
    if(page!=7)button(dc,START,998,18,162,running?(hold?"Resume":"Pause"):page==0&&dirty?"Apply + train":"Train new",running||page||!dirty||draftOK);
    box(dc,40,81,1120,1,grid);
}
