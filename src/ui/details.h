// The three Monitor layouts use the same forward pass and timeline.
enum { OVERVIEW, DETAIL, COMPARE };
static int layoutView,returnView,selectedOut,selectedTap,selectedPixel,mapSelected;
enum { WEIGHT_X=354, MAP_X=654, CELL_Y=155, GRID_SIZE=264 };
static int detailColumns(void){return isConv(focusLayer)?layers[focusLayer].k:5;}
static int detailCount(void){
    Layer l=layers[focusLayer];
    return isConv(focusLayer)?l.k*l.k:min(25,l.fan-inspectInput);
}
static int mapSide(void){
    Layer l=layers[focusLayer];
    return l.out/(l.pool?2:1);
}
static int gridCell(int x,int y,int n,int size){
    return ((y+1)*n-1)/size*n+((x+1)*n-1)/size;
}
static int pendingFocusX=-1,pendingFocusY;
static void focusAfterDraw(int x,int y){
    pendingFocusX=x;pendingFocusY=y;focusIndex=-1;
}
static void openDetail(int panel,int map,int index){
    returnView=layoutView;
    layoutView=DETAIL;selectedOut=panel;mapSelected=map;
    selectedPixel=map?index:0;selectedTap=map?0:index;
    hoverPanel=hoverTap=-1;
    focusAfterDraw(map?MAP_X:WEIGHT_X,CELL_Y);
}
static void closeDetail(void){
    layoutView=layoutView==DETAIL?returnView:OVERVIEW;
    if(layoutView==COMPARE)focusAfterDraw(356+406*(selectedOut%2),148+258*(selectedOut/2));
    else focusAfterDraw(354+288*(selectedOut%2)+(mapSelected?144:0),147+148*(selectedOut/2));
}
static void gradientAt(HWND hwnd,int panel,int tap){
    int conv=isConv(focusLayer);
    labLayer=focusLayer;labUnit=offsetMap+panel;labTab=LAB_GRAD;
    labIn=conv?inspectInput:0;tapBase=conv?0:inspectInput;
    labTap=tap<0?-1:tapBase+tap;
    switchTab(hwnd,4);
}
static int detailArrow(int dx,int dy){
    if(page!=1||layoutView!=DETAIL||focusIndex<0||focusIndex>=controlCount)return 0;
    Control c=controls[focusIndex];
    if(c.y!=CELL_Y||c.w!=GRID_SIZE)return 0;
    mapSelected=c.x==MAP_X;
    int n=mapSelected?mapSide():detailColumns();
    int *cell=mapSelected?&selectedPixel:&selectedTap;
    int count=mapSelected?n*n:detailCount();
    int k=max(0,*cell);
    int row=max(0,min(n-1,k/n+dy)),col=max(0,min(n-1,k%n+dx));
    *cell=min(count-1,row*n+col);
    return 1;
}
static float weightAt(Layer l,int ch,int tap){
    int row=isConv(focusLayer)?tap*l.in+inspectInput:tap+inspectInput;
    return intMode?displayQ(&l,row,ch):theta[l.base+row*l.n+ch];
}
static void drawDetail(HDC dc){
    Layer l=layers[focusLayer];
    int ch=offsetMap+selectedOut,cols=detailColumns(),side=mapSide();
    int conv=isConv(focusLayer);
    char s[120];
    float *a=preview.a+plane[focusLayer+1]/4+ch,peak=0;
    for(int j=0;j<side*side;j++)peak=fmaxf(peak,fabsf(a[j*l.n]));
    float hi=fixedScale?4.f:fmaxf(peak,1e-8f);
    sprintf(s,"Output %d    /    %s",ch,conv?"Kernel":"Dense");
    label(dc,354,95,heading,inkColor,s);
    sprintf(s,"%s   %d x %d",conv?"Map":"Activation",side,side);
    label(dc,654,95,heading,inkColor,s);
    button(dc,210,821,94,97,"Back",1);
    if(selectedTap<0)sprintf(s,"Bias   %+.7g",theta[l.base+l.fan*l.n+ch]);
    else sprintf(s,"W[%d]   %+.7g",conv?selectedTap*l.in+inspectInput:inspectInput+selectedTap,weightAt(l,ch,selectedTap));
    label(dc,354,125,small,blue,s);
    sprintf(s,"[%d,%d]   %+.7g",selectedPixel/side,selectedPixel%side,a[selectedPixel*l.n]);
    label(dc,654,125,small,blue,s);
    target(WEIGHT_X,CELL_Y,GRID_SIZE,GRID_SIZE);
    target(MAP_X,CELL_Y,GRID_SIZE,GRID_SIZE);
    for(int j=0;j<detailCount();j++){
        int c=j%cols,r=j/cols,x=WEIGHT_X+c*GRID_SIZE/cols,y=CELL_Y+r*GRID_SIZE/cols;
        int w=WEIGHT_X+(c+1)*GRID_SIZE/cols-x-2,h=CELL_Y+(r+1)*GRID_SIZE/cols-y-2;
        float v=weightAt(l,ch,j);
        box(dc,x,y,w,h,mix(grid,v<0?rust:blue,fminf(.8f,fabsf(v)*2)));
        sprintf(s,cols==5?"%.3f":"%.5f",v);
        RECT rect={x,y,x+w,y+h};SelectObject(dc,cols==5?small:normal);SetTextColor(dc,inkColor);
        DrawTextA(dc,s,-1,&rect,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        if(j==selectedTap)outline(dc,x,y,w,h);
    }
    if(!conv){
        float scale=fixedScale?4.f:1.f;
        box(dc,MAP_X,CELL_Y,GRID_SIZE,GRID_SIZE,RGB(19,24,34));
        label(dc,MAP_X+24,CELL_Y+65,small,muted,"Neuron output");
        sprintf(s,"%+.7g",*a);
        label(dc,MAP_X+24,CELL_Y+94,title,inkColor,s);
        box(dc,MAP_X+24,CELL_Y+146,216,9,grid);
        box(dc,MAP_X+24,CELL_Y+146,(int)(216*fminf(fabsf(*a)/scale,1.f)),9,*a<0?rust:blue);
        label(dc,MAP_X+24,CELL_Y+166,small,muted,"0");
        label(dc,MAP_X+230,CELL_Y+166,small,muted,fixedScale?"4":"1");
    }else for(int j=0;j<side*side;j++){
        int c=j%side,r=j/side,x=MAP_X+c*GRID_SIZE/side,y=CELL_Y+r*GRID_SIZE/side;
        int w=MAP_X+(c+1)*GRID_SIZE/side-x,h=CELL_Y+(r+1)*GRID_SIZE/side-y;
        float v=a[j*l.n];
        box(dc,x,y,w,h,mix(RGB(0,0,0),v<0?rust:inkColor,fabsf(v)/hi));
        if(j==selectedPixel)outline(dc,x,y,w,h);
    }
    sprintf(s,"Bias %+.5g",theta[l.base+l.fan*l.n+ch]);
    button(dc,211,354,436,166,s,1);
    button(dc,212,529,436,128,"Gradient",1);
    sprintf(s,"Peak %.5g",peak);label(dc,666,447,small,muted,conv?s:"Dense output");
    button(dc,213,803,436,115,"Next out",1);
}
static void drawComparison(HDC dc,int pred,int hasInk){
    Layer l=layers[focusLayer];
    int cols=detailColumns(),side=mapSide(),conv=isConv(focusLayer);
    char s[100];
    sprintf(s,"Layer %d   /   %s   /   %s",focusLayer+1,conv?"Convolution":"Dense",modeNames[modeNet]);
    label(dc,356,103,heading,inkColor,s);
    label(dc,700,105,small,muted,"Select a panel to enlarge");
    button(dc,210,1032,96,128,"Back",1);
    for(int z=0;z<4;z++){
        int x=356+406*(z%2),y=148+258*(z/2),ch=offsetMap+z;
        target(x,y,390,244);
        sprintf(s,"Output %d",ch);label(dc,x,y,normal,blue,s);
        sprintf(s,"Bias %+.5g",theta[l.base+l.fan*l.n+ch]);label(dc,x+108,y,small,muted,s);
        for(int j=0;j<detailCount();j++){
            int step=216/cols,u=x+j%cols*step,v=y+25+j/cols*step;
            float w=weightAt(l,ch,j);
            box(dc,u,v,step-2,step-2,mix(grid,w<0?rust:blue,fminf(.8f,fabsf(w)*3)));
            sprintf(s,cols==5?"%.2f":"%.4f",w);
            label(dc,u+2,v+step/2-8,small,inkColor,s);
        }
        float *a=preview.a+plane[focusLayer+1]/4+ch,peak=0;
        for(int j=0;j<side*side;j++)peak=fmaxf(peak,fabsf(a[j*l.n]));
        float hi=fixedScale?4.f:fmaxf(peak,1e-8f);
        if(conv)for(int j=0;j<side*side;j++){
            int c=j%side,r=j/side;
            float val=a[j*l.n];
            box(dc,x+228+c*160/side,y+25+r*160/side,(c+1)*160/side-c*160/side,
                (r+1)*160/side-r*160/side,mix(RGB(0,0,0),val<0?rust:inkColor,fabsf(val)/hi));
        }
        sprintf(s,conv?"Peak %.6g":"a = %+.6g",conv?peak:*a);
        label(dc,x+228,y+200,small,blue,s);
    }
    float *p=preview.a+plane[depth]/4;int ids[10];
    for(int i=0;i<10;i++){
        int j=i;
        while(ranked&&j&&p[ids[j-1]]<p[i]){ids[j]=ids[j-1];j--;}
        ids[j]=i;
    }
    for(int i=0;i<10;i++){
        int d=ids[i],y=488+i*17;
        if(hasInk)sprintf(s,"%d  %6.2f%%",d,100*p[d]);else sprintf(s,"%d   --",d);
        label(dc,40,y,small,hasInk&&d==pred?blue:muted,s);
        box(dc,142,y+4,178,8,grid);
        if(hasInk)box(dc,142,y+4,178*p[d],8,d==pred?blue:muted);
    }
}
