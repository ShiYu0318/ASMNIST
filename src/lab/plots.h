// Both bars start at zero. Different time units are never compared on one axis.
static void pairedBars(HDC dc,int x,int y,int width,double a,double b,double limit){
    if(limit<=0)return;
    box(dc,x,y,width,4,grid);box(dc,x,y+7,width,4,grid);
    box(dc,x,y,(int)(width*a/limit),4,muted);box(dc,x,y+7,(int)(width*b/limit),4,blue);
}
static void classMetrics(HDC dc){
    char s[120];
    labHeader(dc,"Per-class performance","FP32   /   Select a digit to inspect its most frequent error in the confusion matrix.");
    button(dc,LAB_ACTION,40,257,244,labBusy?"Stop evaluation":"Evaluate 10,000 digits",!running||hold);
    if(!analysisReady)return;
    const char *names[]={"Digit","Support","Precision","Recall","F1","Most frequent miss"};
    const int xs[]={40,150,279,539,797,970};
    for(int j=0;j<6;j++)label(dc,xs[j],319,small,muted,names[j]);
    for(int i=0;i<10;i++){
        int row=0,col=0,wrong=i?0:1,y=351+39*i;
        for(int j=0;j<10;j++){
            row+=confusion[i][j];col+=confusion[j][i];
            if(i!=j&&confusion[i][j]>confusion[i][wrong])wrong=j;
        }
        double p=col?(double)confusion[i][i]/col:0,r=row?(double)confusion[i][i]/row:0;
        target(40,y,1120,36);
        box(dc,40,y+36,1120,1,grid);
        sprintf(s,"%d",i);label(dc,54,y+8,normal,inkColor,s);
        sprintf(s,"%d",row);label(dc,150,y+8,normal,muted,s);
        for(int k=0;k<2;k++){
            double v=k?r:p;int x=xs[2+k];COLORREF c=k?purple:blue;
            box(dc,x,y+15,137,6,grid);box(dc,x,y+15,(int)(137*v),6,c);
            sprintf(s,"%.2f%%",100*v);label(dc,x+149,y+9,small,c,s);
        }
        sprintf(s,"%.2f%%",p+r?200*p*r/(p+r):0);label(dc,797,y+9,small,inkColor,s);
        if(confusion[i][wrong])sprintf(s,"%d -> %d    %d images",i,wrong,confusion[i][wrong]);
        else strcpy(s,"None");
        label(dc,970,y+9,small,rust,s);
    }
    label(dc,40,761,small,muted,"Bars: 0 - 100%    /    Support = true examples    /    Zero denominator scores are shown as 0.");
}
static void gradientPlot(HDC dc){
    if(!probeN)return;
    int n=tapCount(),start=isConv(labLayer)?0:tapBase;
    n=min(25,n-start);if(n<1)return;
    double peak=0;float v[25];char s[64];
    for(int i=0;i<n;i++){
        v[i]=sumGrad[tapSlot(start+i)]/probeN;
        peak=fmax(peak,fabs(v[i]));
    }
    label(dc,910,615,small,muted,"Mean gradient by tap");
    box(dc,910,691,235,1,muted);
    for(int i=0;i<n;i++){
        int h=peak>0?(int)(45*fabs(v[i])/peak):0;
        int x=910+i*235/n,w=235/n-2;
        if(h)box(dc,x,v[i]<0?692:691-h,w,h,v[i]<0?rust:blue);
        if(start+i==labTap)box(dc,x,742,w,2,inkColor);
    }
    sprintf(s,"Taps %d-%d   max |g| %.3g",start,start+n-1,peak);
    label(dc,910,753,small,muted,s);
}
