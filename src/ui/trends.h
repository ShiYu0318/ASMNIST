// Keep different runs and evaluation splits separate. Only the Final row
// extends FullTrain: Deskew and TTA score the same weights a second time.
typedef struct {
    char name[32];
    int n,m,epoch,hits,slots;
    double ce,acc,seconds,eval,lr;
} LogRow;
static int charts=1;
static int parseLog(char *line,LogRow *r){
    int flags;
    memset(r,0,sizeof *r);
    if(customTable==1){
        strcpy(r->name,"Custom");
        if(sscanf(line,"%d,%d,%lf,%lf,%d,%d,%lf,%lf",&r->epoch,&r->n,&r->ce,&r->acc,&r->hits,&r->m,&r->seconds,&r->lr)!=8)return 0;
    }else if(sscanf(line,"%31[^,],%d,%d,%d,%lf,%lf,%d,%lf,%lf,%lf,%d,%d",r->name,&r->n,&r->m,&r->epoch,&r->ce,&r->acc,&r->hits,&r->seconds,&r->eval,&r->lr,&r->slots,&flags)!=12)return 0;
    return r->epoch>0&&r->n>0&&r->m>=0&&isfinite(r->ce)&&isfinite(r->acc)&&isfinite(r->lr)&&isfinite(r->seconds)&&isfinite(r->eval);
}
static void trendPlot(HDC dc,int x,int y,const char *name,double *v,int n,COLORREF color,const char *format){
    double low=v[0],high=v[0];char s[48];
    for(int i=1;i<n;i++){low=fmin(low,v[i]);high=fmax(high,v[i]);}
    label(dc,x,y,heading,inkColor,name);
    snprintf(s,sizeof s,format,v[n-1]);label(dc,x+405,y,value,color,s);
    if(high==low){high=strstr(name,"accuracy")?100:fmax(high*1.1,.0003);low=0;}
    for(int j=0;j<=3;j++){
        snprintf(s,sizeof s,format,high-(high-low)*j/3.);
        label(dc,x,y+43+j*38,small,muted,s);box(dc,x+87,y+51+j*38,432,1,grid);
    }
    int px=0,py=0;
    for(int i=0;i<n;i++){
        int u=x+87+431*i/max(n-1,1),b=y+51+(int)(114*(high-v[i])/(high-low));
        if(i)plotLine(dc,px,py,u,b,color);
        box(dc,u-3,b-3,7,7,color);
        if(n<=10||!i||i==n-1||i%4==0){
            sprintf(s,"%d",i+1);centered(dc,u-15,y+177,30,20,small,muted,s);
        }
        px=u;py=b;
    }
}
static void trendsView(HDC dc){
    FILE *f=fopen(customTable?"models/custom.csv":"models/study.csv","r");
    char line[256],s[144];LogRow r,tests[3];
    double loss[20],acc[20],rate[20],elapsedTime[20],maxTime=0;
    int n=0,t=0,trainN=0;
    if(f){
        while(fgets(line,sizeof line,f)){
            if(!parseLog(line,&r))continue;
            if(!customTable&&r.m==10000&&t<3){tests[t++]=r;maxTime=fmax(maxTime,r.eval);}
            if(!customTable&&strcmp(r.name,"FullTrain")&&strcmp(r.name,"Final"))continue;
            if(n>=20||r.epoch!=n+1)continue;
            loss[n]=r.ce;acc[n]=r.acc;rate[n]=r.lr;elapsedTime[n]=r.seconds;
            trainN=r.n;n++;
        }
        fclose(f);
    }
    if(!n){label(dc,40,196,normal,muted,customTable?"Complete a custom training run to view its history.":"Run study to record training history.");return;}
    sprintf(s,"%s    /    %d training images    /    %d epochs    /    horizontal axis: epoch",customTable?"Custom run":"Full training run",trainN,n);
    label(dc,40,157,normal,muted,s);
    if(!customTable)button(dc,91,938,144,222,"Validation ranking",1);
    trendPlot(dc,40,207,"Cross-entropy",loss,n,rust,"%.4f");
    trendPlot(dc,624,207,"Training accuracy (%)",acc,n,blue,"%.2f");
    trendPlot(dc,40,430,"Learning rate",rate,n,purple,"%.6f");
    trendPlot(dc,624,430,"Cumulative training (s)",elapsedTime,n,blue,"%.2f");
    box(dc,40,645,1120,1,grid);
    if(t){
        label(dc,40,661,small,muted,"Official test   /   10,000 images                         Total evaluation time (ms)");
        for(int j=0;j<t;j++){
            int y=688+30*j;
            label(dc,40,y,normal,inkColor,tests[j].name);
            sprintf(s,"%.2f%%",tests[j].hits/100.);label(dc,196,y,normal,blue,s);
            sprintf(s,"%d errors",10000-tests[j].hits);label(dc,325,y,normal,muted,s);
            if(maxTime>0)box(dc,498,y+6,(int)(510*tests[j].eval/maxTime),7,purple);
            sprintf(s,"%.1f",tests[j].eval*1000);label(dc,1033,y,normal,inkColor,s);
        }
    }else label(dc,40,682,normal,muted,"Saved training metrics only. Use Lab to evaluate the active weights on the official test split.");
}

// Compare the same epoch and split. Each row links back to its raw log page.
typedef struct {LogRow run;int index;} Trial;
static Trial trials[26];
static int trialCount,highlightRow=-1;
static void validationView(HDC dc){
    char s[256];LogRow r;int index=0;
    FILE *f=fopen("models/study.csv","r");
    trialCount=0;double maxSec=0;
    if(f){
        while(fgets(s,sizeof s,f)){
            if(!parseLog(s,&r))continue;
            if(r.n==6000&&r.m==2000&&r.epoch==2&&trialCount<26){
                int j=trialCount++;
                while(j&&trials[j-1].run.hits<r.hits){trials[j]=trials[j-1];j--;}
                trials[j]=(Trial){r,index};maxSec=fmax(maxSec,r.seconds);
            }
            index++;
        }
        fclose(f);
    }
    label(dc,40,162,heading,inkColor,"Validation ranking");
    label(dc,255,165,normal,muted,"Epoch 2    /    6,000 training    /    2,000 validation    /    Select a row for the raw log");
    if(!trialCount){label(dc,40,250,normal,muted,"No matching experiments.");return;}
    box(dc,600,218,1,512,grid);
    for(int col=0;col<2;col++){
        int x=40+col*572;
        label(dc,x,217,small,muted,"Rank    Run");
        label(dc,x+155,217,small,blue,"Validation (%)");
        label(dc,x+354,217,small,purple,"Train time (s)");
    }
    for(int j=0;j<trialCount;j++){
        int x=40+j/13*572,y=248+j%13*37;LogRow a=trials[j].run;
        target(x,y,540,34);box(dc,x,y+34,540,1,grid);
        sprintf(s,"%02d",j+1);label(dc,x,y+8,small,muted,s);
        label(dc,x+48,y+7,normal,inkColor,a.name);
        double score=a.hits/20.;
        box(dc,x+155,y+15,105,5,grid);box(dc,x+155,y+15,(int)(105*max(0.,score-90.)/10),5,blue);
        sprintf(s,"%.2f",score);label(dc,x+271,y+8,small,blue,s);
        box(dc,x+354,y+15,105,5,grid);
        if(maxSec>0)box(dc,x+354,y+15,(int)(105*a.seconds/maxSec),5,purple);
        sprintf(s,"%.4f",a.seconds);label(dc,x+470,y+8,small,purple,s);
    }
    sprintf(s,"Blue: 90 - 100%% (clipped below 90%%)     /     Purple: 0 - %.4f s     /     Scoring excluded",maxSec);
    label(dc,40,750,small,muted,s);
}
