static int isConv(int i){return i<depth-1&&(specCount?specs[i].k!=0:layers[i].pool!=0);}
static int tapCount(void){return isConv(labLayer)?layers[labLayer].k*layers[labLayer].k:layers[labLayer].fan;}
static int unitCount(void){return labLayer==depth-1?10:layers[labLayer].n;}
static int tapSlot(int tap){
    Layer l=layers[labLayer];
    if(tap==-2)return l.alpha+labUnit;
    int row=tap==-1?l.fan:isConv(labLayer)?tap*l.in+labIn:tap;
    return l.base+row*l.n+labUnit;
}
static void drawGradient(HDC dc){
    char s[180];
    int conv=isConv(labLayer),ready=!running||hold;
    Layer l=layers[labLayer];
    sprintf(s,"%s    /    %s    /    batch %d    /    %d training samples    /    FP32",
        options[OPT].text[V(OPT)],options[ACT].text[V(ACT)],V(BS),labCount());
    labHeader(dc,"Parameter update",s);
    sprintf(s,"L%d / %d   %s",labLayer+1,depth,conv?"Conv":labLayer==depth-1?"Softmax":"Dense");
    button(dc,110,40,249,188,s,1);
    sprintf(s,"Output %d",labUnit);button(dc,111,238,249,147,s,1);
    sprintf(s,conv?"Input ch %d":"Inputs %d+",conv?labIn:tapBase);
    button(dc,112,40,298,188,s,conv?l.in>1:l.fan>25);
    button(dc,113,238,298,147,"Bias",1);
    int cols=conv?l.k:5,n=min(25,tapCount()-tapBase);
    for(int j=0;j<n;j++){
        int t=tapBase+j,x=40+70*(j%cols),y=357+52*(j/cols);
        float v=probeN?sumGrad[tapSlot(t)]/probeN:theta[tapSlot(t)];
        target(x,y,67,49);box(dc,x,y,67,49,mix(grid,v<0?rust:blue,.13f+fminf(.55f,fabsf(v)*8)));
        if(t==labTap)outline(dc,x,y,67,49);
        sprintf(s,"%d",t);label(dc,x+6,y+4,small,muted,s);
        sprintf(s,"%+.4f",v);label(dc,x+4,y+23,small,inkColor,s);
    }
    if(V(ACT)==2&&labLayer<depth-1)button(dc,114,40,632,188,"PReLU alpha",1);
    label(dc,40,687,small,muted,probeN?"Cells show mean gradients":"Cells show current weights");
    label(dc,40,713,small,muted,"Enter / Shift+Enter to cycle");
    int ix=tapSlot(labTap);
    sprintf(s,"%s  /  slot %d",labTap==-1?"Bias":labTap==-2?"PReLU":"Weight",ix);
    label(dc,425,255,heading,blue,s);
    const char *keys[]={"Before","Gradient sum","Mean gradient","Learning rate","After","Change"};
    float vals[]={probeN?beforeW[ix]:theta[ix],sumGrad[ix],probeN?sumGrad[ix]/probeN:0,probeRate,afterW[ix],afterW[ix]-beforeW[ix]};
    for(int i=0;i<6;i++){
        int y=316+i*52;
        label(dc,425,y,normal,muted,keys[i]);
        if(i&&!probeN)strcpy(s,"--");else sprintf(s,"%+.9g",vals[i]);
        label(dc,636,y,normal,i==4?blue:inkColor,s);
        box(dc,425,y+30,416,1,grid);
    }
    if(probeN)sprintf(s,"%s    /    %d samples",probeTrial?"Preview only":"Applied",probeN);
    else strcpy(s,"Preview a batch to inspect gradients");
    label(dc,425,651,normal,blue,s);
    label(dc,425,694,small,muted,"Raw gradients precede clipping and L2.");
    label(dc,425,719,small,muted,"Change includes the optimizer update.");
    label(dc,910,249,heading,inkColor,"Run controls");
    label(dc,910,288,small,muted,"Seed for new training");
    if(!running)target(910,318,235,29);
    button(dc,115,910,370,235,"Preview batch",ready);
    button(dc,116,910,424,235,running?"Step batch":"Train new + step",ready);
    label(dc,910,495,small,muted,"Preview restores weights,");
    label(dc,910,518,small,muted,"optimizer and random state.");
    if(!running)label(dc,910,568,small,muted,"New training resets weights.");
    if(running){
        sprintf(s,"Epoch %d   /   %d seen",epochN+1,seen);
        label(dc,910,568,small,blue,s);
    }
}
static int wrapIndex(int i,int n){return (i+n)%n;}
static void gradientClick(HWND hwnd,int x,int y,int dir){
    if(y>=249&&y<287){
        if(x>=40&&x<228){labLayer=wrapIndex(labLayer+dir,depth);labTap=labUnit=labIn=tapBase=0;}
        if(x>=238&&x<385)labUnit=wrapIndex(labUnit+dir,unitCount());
    }else if(y>=298&&y<336){
        if(x>=40&&x<228){
            if(isConv(labLayer))labIn=wrapIndex(labIn+dir,layers[labLayer].in);
            else labTap=tapBase=25*wrapIndex(tapBase/25+dir,(tapCount()+24)/25);
        }
        if(x>=238&&x<385)labTap=-1;
    }else if(y>=632&&y<670&&x>=40&&x<228&&V(ACT)==2&&labLayer<depth-1)labTap=-2;
    else if(x>=40&&x<390&&y>=357&&y<617){
        int col=(x-40)/70,cols=isConv(labLayer)?layers[labLayer].k:5;
        int t=tapBase+(y-357)/52*cols+col;
        if(col<cols&&t<tapCount())labTap=t;
    }else if(x>=910&&x<1145&&(!running||hold)){
        if(y>=370&&y<408){
            if(labData())probeBatch();else strcpy(statusNet,"Training data unavailable");
        }else if(y>=424&&y<462){
            int l=labLayer,u=labUnit,t=labTap,b=tapBase,c=labIn;
            if(!running){runStudio(hwnd);page=6;}
            if(running){
                hold=singleUpdate=1;tickStudio(hwnd);singleUpdate=0;
                labLayer=l;labUnit=u;labTap=t;tapBase=b;labIn=c;
                if(running)strcpy(statusNet,"Paused after step");
            }
        }
    }
}
