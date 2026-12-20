// All layouts use the same input, selected layer and playback cursor.
static int ranked,fixedScale;
static int hoverPanel=-1,hoverTap=-1;
// Return the row of the displayed weight, excluding blank cells in a final page.
static int weightTap(int x,int y){
    if(x<0||x>=134||y<26||y>=129)return -1;
    Layer l=layers[focusLayer];
    int conv=isConv(focusLayer),k=conv?l.k:5;
    int row=((y-25)*k-1)/103,col=((x+1)*k-1)/135;
    int tap=row*k+col;
    return conv||tap+inspectInput<l.fan?tap:-1;
}
static void pointAtWeight(HWND hwnd,int x,int y){
    int panel=-1,tap=-1;
    for(int i=0;i<4;i++){
        int t=weightTap(x-354-i%2*288,y-147-i/2*148);
        if(t>=0){panel=i;tap=t;break;}
    }
    if(panel!=hoverPanel||tap!=hoverTap){
        hoverPanel=panel;hoverTap=tap;
        InvalidateRect(hwnd,NULL,FALSE);
    }
}
static void switchTab(HWND,int);
#include "details.h"
static const int toolX[]={40,184,320,442,586,754,894,1040,1170};
static void changeLayer(int dir){
    if(depth>2){
        focusLayer=wrapIndex(focusLayer+dir,depth-1);
        offsetMap=inspectInput=0;
    }
}
static void changeInput(int dir){
    Layer l=layers[focusLayer];
    inspectInput=isConv(focusLayer)?wrapIndex(inspectInput+dir,l.in):
        25*wrapIndex(inspectInput/25+dir,(l.fan+24)/25);
}
static void monitorTools(HDC dc,int y){
    Layer l=layers[focusLayer];
    int conv=isConv(focusLayer);
    char layer[32],channels[32],source[32];
    sprintf(layer,"Layer %d / %d",focusLayer+1,depth-1);
    sprintf(channels,"Out %d - %d",offsetMap,offsetMap+3);
    sprintf(source,conv?"Input ch %d":"Inputs %d+",inspectInput);
    const char *text[]={modeNames[modeNet],fused?"Fused":"Separate",intMode?"INT8":"FP32",
        layer,channels,source,fixedScale?"Scale 4":"Auto scale",ranked?"Ranked":"Digit 0-9"};
    for(int i=0;i<8;i++){
        int enabled=i==3?depth>2:i==4?l.n>4:i==5?(conv?l.in>1:l.fan>25):1;
        int x=toolX[i],w=toolX[i+1]-10-x;
        if(enabled)target(x,y,w,33);
        box(dc,x,y,w,33,RGB(21,26,36));
        RECT r={x,y,x+w,y+33};
        SelectObject(dc,normal);SetTextColor(dc,!enabled?muted:i==2||i==3?blue:inkColor);
        DrawTextA(dc,text[i],-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
    }
}
static void scorePanel(HDC dc,int pred,int hasInk){
    float *p=preview.a+plane[depth]/4;
    char s[48];int ids[10];
    label(dc,953,96,heading,inkColor,"Classification");
    label(dc,953,120,small,muted,"Softmax  /  10 classes");
    for(int i=0;i<10;i++){
        int j=i;
        while(ranked&&j&&p[ids[j-1]]<p[i]){ids[j]=ids[j-1];j--;}
        ids[j]=i;
    }
    sprintf(s,"%d",pred);label(dc,953,137,large,inkColor,hasInk?s:"-");
    sprintf(s,"%.2f%%",100*p[pred]);label(dc,1016,165,value,blue,hasInk?s:"--");
    for(int j=0;j<10;j++){
        int i=ids[j],y=226+25*j;
        COLORREF c=hasInk&&i==pred?blue:muted;
        sprintf(s,"%d",i);label(dc,953,y,normal,c,s);
        box(dc,976,y+5,105,9,grid);
        if(hasInk)box(dc,976,y+5,(int)(105*p[i]+.5f),9,c);
        sprintf(s,"%6.2f%%",100*p[i]);label(dc,1087,y,normal,c,hasInk?s:"    --");
    }
}
static void featurePanel(HDC dc){
    char s[128];
    Layer l=layers[focusLayer];
    int conv=isConv(focusLayer),side=l.out/(l.pool?2:1);
    sprintf(s,"%s weights and %s activations",conv?"Convolution":"Dense",options[ACT].text[V(ACT)]);
    label(dc,354,96,heading,inkColor,s);
    if(conv)sprintf(s,"%d x %d kernels   /   %d x %d maps   /   %s",l.k,l.k,side,side,
        l.pool==2?"max pool":l.pool?"mean pool":"no pool");
    else sprintf(s,"%d inputs   /   %d units   /   weights and output",l.fan,l.n);
    label(dc,354,120,small,muted,s);
    button(dc,214,800,96,118,"Compare",1);
    char detail[128]="";
    for(int z=0;z<4;z++){
        int ch=offsetMap+z,x=354+z%2*288,y=147+z/2*148;
        int cols=conv?l.k:5,count=conv?l.k*l.k:min(25,l.fan-inspectInput);
        target(x,y,134,130);target(x+144,y,128,128);
        sprintf(s,"%s%d  b %+.3f",conv?"K":"U",ch,theta[l.base+l.fan*l.n+ch]);
        label(dc,x,y,small,inkColor,s);
        for(int j=0;j<count;j++){
            int row=conv?j*l.in+inspectInput:j+inspectInput;
            float v=intMode?displayQ(&l,row,ch):theta[l.base+row*l.n+ch];
            int left=x+j%cols*135/cols,top=y+26+j/cols*103/cols;
            int w=(j%cols+1)*135/cols-j%cols*135/cols-1;
            int h=(j/cols+1)*103/cols-j/cols*103/cols-1;
            box(dc,left,top,w,h,mix(grid,v<0?rust:blue,fabsf(v)/1.6f));
            if(hoverPanel==z&&hoverTap==j){
                outline(dc,left,top,w,h);
                sprintf(detail,"Out %d    /    weight %d    /    %+.7g    /    click to enlarge",ch,row,v);
            }
            if(cols<5){
                sprintf(s,"%.2f",v);
                RECT r={left,top,left+w,top+h};
                SelectObject(dc,small);SetTextColor(dc,inkColor);
                DrawTextA(dc,s,-1,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
            }
        }
        float *a=preview.a+plane[focusLayer+1]/4+ch;
        float hi=fixedScale?4.f:1e-8f;
        if(!fixedScale)for(int i=0;i<side*side;i++)hi=fmaxf(hi,fabsf(a[i*l.n]));
        if(conv){
            for(int i=0;i<side*side;i++){
                int c=i%side,r=i/side;
                float v=a[i*l.n];
                box(dc,x+144+c*128/side,y+r*128/side,(c+1)*128/side-c*128/side,
                    (r+1)*128/side-r*128/side,mix(RGB(0,0,0),v<0?rust:inkColor,fabsf(v)/hi));
            }
        }else{
            label(dc,x+151,y+28,small,muted,"Activation");
            sprintf(s,"%+.5g",*a);label(dc,x+151,y+54,normal,inkColor,s);
            box(dc,x+151,y+84,111,6,grid);
            box(dc,x+151,y+84,(int)(111*fminf(1.f,fabsf(*a)/(fixedScale?4.f:1.f))),6,*a<0?rust:blue);
        }
    }
    if(detail[0]){label(dc,354,450,small,blue,detail);return;}
    label(dc,354,450,small,muted,"Weight  -1.6");
    for(int i=0;i<96;i++)box(dc,460+i,453,1,10,mix(grid,i<48?rust:blue,fabsf(i-47.5f)/47.5f));
    label(dc,564,450,small,muted,"+1.6");
    label(dc,640,450,small,muted,"|Activation| 0");
    for(int i=0;i<81;i++)box(dc,766+i,453,1,10,mix(RGB(0,0,0),inkColor,i/80.f));
    label(dc,856,450,small,muted,fixedScale?"4":conv?"peak":"1");
}
static void monitorChart(HDC dc,int metric){
    int x=40+576*metric,top=577,w=495,h=108,epochs=frameSource?frameLast:V(EP);
    int cursor=frameSource?min(pointsN,frameNumber*50):pointsN;
    COLORREF color=metric?blue:rust;
    float hi=metric?1.f:2.f;
    if(!metric)for(int i=0;i<pointsN;i++)hi=fmaxf(hi,ceilf(curves[0][i]*2)/2);
    char s[48];
    label(dc,x,539,heading,inkColor,metric?"Training accuracy (%)":"Cross-entropy loss");
    if(cursor)sprintf(s,metric?"%6.2f%%":"%.4f",curves[metric][cursor-1]*(metric?100:1));
    else strcpy(s,"--");
    label(dc,x+443,536,value,color,s);
    for(int j=0;j<=4;j++){
        int y=top+j*h/4;
        sprintf(s,metric?"%3.0f":"%.2f",hi*(4-j)/4*(metric?100:1));
        label(dc,x,y-7,small,muted,s);box(dc,x+45,y,w,1,grid);
    }
    x+=45;
    for(int i=0;i<=epochs;i++){
        int u=x+i*w/epochs;
        box(dc,u,top+h,1,4,muted);
        sprintf(s,"%d",i);label(dc,u-(i>=10?8:4),top+h+8,small,muted,s);
    }
    if(frameSource)box(dc,x+w*frameNumber/epochs,top,1,h,muted);
    POINT pts[1200];
    for(int i=0;i<pointsN;i++)pts[i]=(POINT){x+w*(i+1)/(epochs*50),top+h-(int)(h*curves[metric][i]/hi)};
    HPEN pen=CreatePen(PS_SOLID,2,color);HGDIOBJ old=SelectObject(dc,pen);
    if(pointsN>1)Polyline(dc,pts,pointsN);
    SelectObject(dc,old);DeleteObject(pen);
    if(cursor)box(dc,pts[cursor-1].x-3,pts[cursor-1].y-3,7,7,color);
}
static void monitorView(HDC dc){
    static const unsigned char blank[784];
    double t=stamp();int pred=classifyNet(input,modeNet);double us=(stamp()-t)*1e6;
    int hasInk=memcmp(input,blank,784)!=0;
    drawInput(dc);
    if(layoutView==COMPARE){
        drawComparison(dc,pred,hasInk);
        monitorTools(dc,674);
    }else{
        if(layoutView==DETAIL)drawDetail(dc);else featurePanel(dc);
        scorePanel(dc,pred,hasInk);
        box(dc,336,96,1,379,grid);box(dc,938,96,1,379,grid);
        monitorTools(dc,490);monitorChart(dc,0);monitorChart(dc,1);
    }
    box(dc,40,723,1120,1,grid);
    char s[160];
    if(frameSource){
        button(dc,REPLAY,40,739,106,playing?"Pause":"Replay",1);
        label(dc,165,749,normal,muted,"Epoch");
        int pitch=928/(frameLast+1);
        for(int i=0;i<=frameLast;i++){
            int x=232+pitch*i;
            target(x,739,pitch-4,38);
            if(frameNumber==i)box(dc,x,739,pitch-4,38,RGB(184,151,250));
            sprintf(s,"%02d",i);label(dc,x+pitch/2-12,749,normal,frameNumber==i?paper:inkColor,s);
        }
        box(dc,232,785,928,2,grid);box(dc,232,785,928*frameNumber/frameLast,2,blue);
    }else{
        sprintf(s,"Epoch %02d / %02d    %05d / %d    LR %.6f    %.1f s    %.0f img/s",
            epochN+1,V(EP),seen,labCount(),eta,elapsed,elapsed?(epochN*labCount()+seen)/elapsed:0);
        label(dc,40,746,normal,inkColor,s);
        int n=labCount();
        box(dc,40,780,1120,3,grid);box(dc,40,780,(int)(1120LL*(epochN*n+seen)/(V(EP)*n)),3,blue);
    }
    sprintf(s,"%.1f us   /   %d B",us,intMode?qBytes:total*4);
    label(dc,925,57,small,muted,s);
}
static void monitorClick(HWND hwnd,int x,int y,int dir){
    Layer l=layers[focusLayer];
    if(y>=437&&y<475&&x>=40&&x<320)command(hwnd,x<140?CLEAR_PAD:SAMPLE);
    int toolsY=layoutView==COMPARE?674:490;
    if(y>=toolsY&&y<toolsY+33)for(int i=0;i<8;i++)if(x>=toolX[i]&&x<toolX[i+1]-10){
        switch(i){
        case 0: modeNet=wrapIndex(modeNet+dir,3);analysisReady=evalAt=labBusy=0;break;
        case 1: fused^=1;analysisReady=evalAt=labBusy=0;break;
        case 2: intMode^=1;break;
        case 3: changeLayer(dir);selectedTap=selectedPixel=0;break;
        case 4: offsetMap=wrapIndex(offsetMap+4*dir,l.n);break;
        case 5: changeInput(dir);selectedTap=0;break;
        case 6: fixedScale^=1;break;
        case 7: ranked^=1;break;
        }
    }
    if(layoutView==DETAIL){
        if(x>=821&&x<918&&y>=94&&y<132){closeDetail();return;}
        if(y>=CELL_Y&&y<CELL_Y+GRID_SIZE){
            if(x>=WEIGHT_X&&x<WEIGHT_X+GRID_SIZE){
                int t=gridCell(x-WEIGHT_X,y-CELL_Y,detailColumns(),GRID_SIZE);
                if(t<detailCount()){
                    selectedTap=t;mapSelected=0;focusAfterDraw(WEIGHT_X,CELL_Y);
                    if(dir<0)gradientAt(hwnd,selectedOut,t);
                }
            }
            if(x>=MAP_X&&x<MAP_X+GRID_SIZE){
                selectedPixel=gridCell(x-MAP_X,y-CELL_Y,mapSide(),GRID_SIZE);
                mapSelected=1;focusAfterDraw(MAP_X,CELL_Y);
            }
        }
        if(y>=436&&y<474){
            if(x>=354&&x<520){selectedTap=-1;mapSelected=0;}
            if(x>=529&&x<657)gradientAt(hwnd,selectedOut,selectedTap);
            if(x>=803&&x<918)selectedOut=wrapIndex(selectedOut+dir,4);
        }
    }else if(layoutView==COMPARE){
        if(x>=1032&&x<1160&&y>=96&&y<134){closeDetail();return;}
        for(int i=0;i<4;i++){
            int u=x-356-406*(i%2),v=y-148-258*(i/2);
            if(u<0||u>=390||v<0||v>=244)continue;
            int k=detailColumns(),step=216/k;
            int tap=v<25?-1:min(detailCount()-1,min(k-1,(v-25)/step)*k+min(k-1,u/step));
            if(u>=228)openDetail(i,1,gridCell(min(159,u-228),max(0,min(159,v-25)),mapSide(),160));
            else if(dir<0)gradientAt(hwnd,i,tap);
            else openDetail(i,0,tap);
            return;
        }
    }else{
        if(x>=800&&x<918&&y>=96&&y<134){
            layoutView=COMPARE;focusAfterDraw(356,148);return;
        }
        for(int i=0;i<4;i++){
            int u=x-354-288*(i%2),v=y-147-148*(i/2);
            if(v<0||v>=129||u<0||u>=272)continue;
            if(u<134){
                int tap=weightTap(u,v);
                if(v>=26&&tap<0)return;
                if(dir<0)gradientAt(hwnd,i,tap);
                else openDetail(i,0,tap);
            }else if(u>=144&&v<128)openDetail(i,1,gridCell(u-144,v,mapSide(),128));
            return;
        }
    }
    if(!frameSource)return;
    if(y>=739&&y<777&&x>=40&&x<146)replay(hwnd);
    if(y>=739&&y<777&&x>=232&&x<1160){
        stopReplay(hwnd);showFrame(min(frameLast,(x-232)/(928/(frameLast+1))));
    }
    if(layoutView!=COMPARE&&y>=577&&y<=711)for(int m=0;m<2;m++){
        int delta=x-85-576*m;
        if(delta>=0&&delta<=495){stopReplay(hwnd);showFrame((delta*frameLast+247)/495);}
    }
}
