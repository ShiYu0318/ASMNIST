// Screen geometry is shared by painting, pointer capture and keyboard navigation.
enum { GRAPH_Y=205, GRAPH_H=319, GRAPH_LEFT=528, GRAPH_W=562, GRAPH_PAGE=3 };
static int tableView,grab=-1,drop=-1;
static int pageSize(void){return tableView?PAGE_ROWS:GRAPH_PAGE;}
static int firstNode(void){return selected/pageSize()*pageSize();}
static int visibleNodes(void){return min(pageSize(),draftN-firstNode());}
static Control nodeRect(int i){
    int r=i-firstNode(),n=visibleNodes();
    if(tableView)return (Control){NODE_X,NODE_Y+r*NODE_H,507,45};
    int x=GRAPH_LEFT+GRAPH_W*r/n;
    return (Control){x,GRAPH_Y,GRAPH_LEFT+GRAPH_W*(r+1)/n-x-3,GRAPH_H};
}
static int nodeAt(int x,int y){
    for(int r=0;r<visibleNodes();r++){
        Control a=nodeRect(firstNode()+r);
        if(x>=a.x&&x<a.x+a.w&&y>=a.y&&y<a.y+a.h)return firstNode()+r;
    }
    return -1;
}
static int compatible(int i,int j){
    return !running&&i>=0&&j>=0&&i<draftN&&j<draftN&&!!draft[i].k==!!draft[j].k;
}
static void reorderNode(int from,int to){
    if(from==to||!compatible(from,to))return;
    selected=from;markLocation();
    Spec s=draft[from];
    if(to>from)memmove(draft+from,draft+from+1,(to-from)*sizeof s);
    else memmove(draft+to+1,draft+to,(from-to)*sizeof s);
    draft[to]=s;selected=to;saveRevision(0);
}
static void endGrab(int dest){
    int src=grab;grab=drop=-1;
    if(src>=0){reorderNode(src,dest);ReleaseCapture();}
}
static void plotLine(HDC dc,int x,int y,int u,int v,COLORREF color){
    HGDIOBJ old=SelectObject(dc,GetStockObject(DC_PEN));SetDCPenColor(dc,color);
    MoveToEx(dc,x,y,NULL);LineTo(dc,u,v);SelectObject(dc,old);
}
static void drawPlane(HDC dc,int x,int y,int w,int h,int tilt,COLORREF fill,COLORREF edge){
    POINT p[]={{x,y},{x+w,y-tilt},{x+w,y+h-tilt},{x,y+h}};
    HGDIOBJ pen=SelectObject(dc,GetStockObject(DC_PEN)),brush=SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCPenColor(dc,edge);SetDCBrushColor(dc,fill);Polygon(dc,p,4);
    SelectObject(dc,pen);SelectObject(dc,brush);
}
static void tensor(HDC dc,int cx,int side,int channels,int window,int inputPlane){
    int h=20+side*3,w=h*53/100,d=0;
    for(int i=0;i<layerOptions[0].count;i++)if(channels>=layerOptions[0].val[i])d+=4;
    int x=cx-(w+d)/2,y=344-h/2+w/4;
    COLORREF c=inputPlane?muted:blue;
    for(int i=d;i>0;i-=3)drawPlane(dc,x+i,y,w,h,w/2,mix(paper,c,.36f),mix(paper,c,.79f));
    drawPlane(dc,x,y,w,h,w/2,mix(paper,c,inputPlane?.09f:.25f),c);
    for(int i=1;i<side;i++){
        int a=i*w/side,b=i*h/side;
        COLORREF g=mix(paper,c,inputPlane?.22f:.42f);
        plotLine(dc,x+a,y-a/2,x+a,y+h-a/2,g);
        plotLine(dc,x,y+b,x+w,y+b-w/2,g);
    }
    if(inputPlane)for(int j=0;j<28;j++)for(int i=0;i<28;i++){
        int v=input[28*j+i],a=i*w/28;
        if(v>25)box(dc,x+a,y+j*h/28-a/2,2,4,mix(paper,inkColor,v/255.f));
    }
    if(window>0&&window<=side){
        int a=(side-window)/2*w/side,b=max(2,w*window/side);
        drawPlane(dc,x+a,y+(side-window)/3*h/side-a/2,b,max(3,h*window/side),b/2,mix(grid,rust,.65f),rust);
    }
}
static void unitsPlot(HDC dc,int x,int n,COLORREF color){
    int m=n==10?10:4;
    if(n!=10)for(int i=1;i<layerOptions[0].count;i++)if(n>=layerOptions[0].val[i])m+=2;
    for(int j=0;j<m;j++)box(dc,x-10,344-m*3+j*6,20,5,mix(grid,color,.72f));
}
static double graphMACs(void){
    double mac=0;
    for(int i=0;i<=draftN;i++){
        Layer a=shape[i];
        mac+=(double)a.out*a.out*a.fan*(i==draftN?10:a.n);
    }
    return mac;
}
static void graphView(HDC dc){
    char s[100];int start=firstNode(),end=start+visibleNodes();
    label(dc,463,163,heading,inkColor,"Network");
    sprintf(s,"%d hidden",draftN);label(dc,567,166,small,muted,s);
    label(dc,710,166,small,rust,"Filter window");
    box(dc,462,344,691,1,grid);
    centered(dc,458,220,69,22,small,muted,start?"Prev":"Input");
    if(!start){
        tensor(dc,493,28,1,draft[0].k,1);
        centered(dc,458,437,69,20,small,muted,"28x28x1");
    }else centered(dc,458,300,69,20,normal,muted,"...");
    for(int i=start;i<end;i++){
        Control a=nodeRect(i);Spec l=draft[i];int x=a.x,w=a.w,c=x+w/2;
        COLORREF tone=i>=failedAt?rust:l.k?blue:purple;
        target(x,a.y,w,a.h);
        if(i==selected){
            box(dc,x,a.y,w,a.h,mix(paper,tone,.08f));box(dc,x,a.y,w,2,tone);
            box(dc,x,344,w,1,grid);
        }
        if(i==drop&&grab!=drop)outline(dc,x,a.y,w,a.h);
        chevron(dc,x+7,344,1,muted);
        if(l.k)sprintf(s,"%02d  Conv %dx%d",i+1,l.k,l.k);
        else sprintf(s,"%02d  Dense",i+1);
        centered(dc,x,218,w,23,normal,tone,s);
        if(i>=failedAt)centered(dc,x,300,w,22,normal,rust,i==failedAt?"Invalid":"--");
        else{
            Layer b=shape[i];int next=i+1<draftN?draft[i+1].k:0;
            if(l.k){
                int u=l.pool?c-w/4:c;
                tensor(dc,u,b.out,l.n,l.pool?2:next,0);
                sprintf(s,"%dx%dx%d",b.out,b.out,l.n);
                centered(dc,u-45,437,90,20,small,tone,s);
                if(l.pool){
                    u=c+w/4;tensor(dc,u,b.out/2,l.n,next,0);
                    centered(dc,u-45,255,90,20,small,muted,l.pool==2?"Max 2x2":"Mean 2x2");
                    sprintf(s,"%dx%dx%d",b.out/2,b.out/2,l.n);
                    centered(dc,u-45,437,90,20,small,tone,s);
                }
            }else{
                unitsPlot(dc,c,l.n,tone);sprintf(s,"%d units",l.n);centered(dc,x,437,w,20,small,tone,s);
            }
            int slots=(i+1<failedAt?shape[i+1].base:draftSlots)-b.base;
            sprintf(s,"%d slots",slots);centered(dc,x,461,w,20,small,muted,s);
            if(draftOK){box(dc,c-50,486,100,2,grid);box(dc,c-50,486,max(1,100*slots/draftSlots),2,tone);}
        }
        for(int t=-2;t<=2;t++)box(dc,c+5*t,502,2,10,i==selected?tone:muted);
    }
    centered(dc,1090,220,70,22,small,muted,end<draftN?"Next":"Softmax");
    if(end==draftN){
        unitsPlot(dc,1125,10,muted);centered(dc,1090,437,70,20,small,muted,"10-way");
        if(draftOK){sprintf(s,"%d",draftSlots-shape[draftN].base);centered(dc,1090,461,70,20,small,muted,s);}
    }
    label(dc,463,539,small,grab>=0?purple:muted,grab>=0?"Release over a layer of the same type to move it.":"Select to edit   /   Drag or Shift + Up / Down to reorder   /   Schematic view");
    box(dc,463,570,697,1,grid);
    if(!draftOK){
        if(failedAt>=draftN)strcpy(s,"Softmax exceeds memory limits");
        else sprintf(s,"Layer %d exceeds spatial or memory limits",failedAt+1);
        label(dc,463,607,normal,rust,s);return;
    }
    const int xx[]={463,650,815,1006};
    const char *head[]={"FP32 slots","Weights","MACs / image","Capacity"};
    for(int i=0;i<4;i++)label(dc,xx[i],592,small,muted,head[i]);
    sprintf(s,"%d",draftSlots);label(dc,463,619,value,inkColor,s);
    sprintf(s,"%.1f KiB",draftSlots/256.);label(dc,650,619,value,inkColor,s);
    sprintf(s,"%.0f",graphMACs());label(dc,815,619,value,inkColor,s);
    sprintf(s,"%.1f%%",100.*draftSlots/LIMIT);label(dc,1006,619,value,blue,s);
    box(dc,463,660,697,4,grid);box(dc,463,660,697*draftSlots/LIMIT,4,blue);
    label(dc,463,675,small,muted,"400,000 slots including padding   /   MACs exclude padding and bias");
}
