// The left controls and network diagram both edit the same staged configuration.
enum { FIELD_X=207, FIELD_W=230, ROW_Y=239, ROW_H=53, NODE_X=653, NODE_Y=244, NODE_H=51 };
static const int editX[]={40,127,221,279,357,447};
static const COLORREF purple=RGB(193,158,255);
static void centered(HDC dc,int x,int y,int w,int h,HFONT font,COLORREF c,const char *text){
    RECT r={x,y,x+w,y+h};SelectObject(dc,font);SetTextColor(dc,c);
    drawUIString(dc,text,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
}
static void chevron(HDC dc,int x,int y,int dir,COLORREF c){
    for(int j=0;j<=6;j++){
        box(dc,x-dir*j,y-j,2,2,c);box(dc,x-dir*j,y+j,2,2,c);
    }
}
static void selector(HDC dc,int row){
    int f=fields[modelGroup][row],k=fieldIndex(f),v=*fieldValue(f),enabled=fieldEnabled(f);
    const Option *o=fieldOption(f);
    int y=ROW_Y+row*ROW_H,x=FIELD_X,w=FIELD_W;
    int changed=f<NSET?draftCfg.v[f]!=V(f):0;
    COLORREF accent=enabled?(changed?purple:blue):grid;
    char s[64];
    const char *name=f==WIDTH_FIELD?(draft[selected].k?"Output channels":"Units"):o->name;
    label(dc,48,y+10,normal,enabled?inkColor:muted,traditionalChinese&&f==ACT?"Activation function":name);
    if(enabled)target(x,y,w,43);
    box(dc,x,y,w,43,enabled?RGB(21,27,38):RGB(16,19,25));
    chevron(dc,x+14,y+18,-1,accent);chevron(dc,x+w-16,y+18,1,accent);
    if(!draft[selected].k&&(f==KERNEL_FIELD||f==POOL_FIELD))strcpy(s,"--");
    else if(k>=0&&o->text[k])strcpy(s,o->text[k]);
    else if(f==LR)sprintf(s,"%.3f",v*.001);
    else if(f==DROP||f==SMOOTH)sprintf(s,"%d %%",v);
    else if(f==REG)sprintf(s,"%.4f",v*.0001);
    else sprintf(s,"%d",v);
    centered(dc,x,y+1,w,31,normal,enabled?inkColor:muted,s);
    int n=o->count;
    int numeric=f==WIDTH_FIELD||f==LR||f==BS||f==EP||f==DROP||f==REG||f==SMOOTH||f==CLIP||f==THREADS||f==STOP;
    if(numeric)box(dc,x+36,y+36,w-72,2,grid);
    for(int i=0;i<n;i++){
        int left=x+36+i*(w-72)/n,right=x+36+(i+1)*(w-72)/n;
        if(numeric){
            int mid=(left+right)/2;
            if(i==k){
                box(dc,x+36,y+36,mid-x-36,2,accent);
                box(dc,mid-5,y+33,10,8,accent);
            }else box(dc,mid-1,y+34,2,6,i<k?accent:muted);
        }else box(dc,left,y+36,right-left-3,3,i==k?accent:grid);
    }
}
#include "network_graph.h"
static void diagram(HDC dc){
    button(dc,178,887,155,112,tableView?"3D view":"Table",1);
    if(!tableView){
        if(draftN>GRAPH_PAGE){button(dc,176,1010,155,70,"Prev",firstNode()>0);button(dc,177,1090,155,70,"Next",firstNode()+GRAPH_PAGE<draftN);}
        graphView(dc);return;
    }
    char s[100];int start=selected/PAGE_ROWS*PAGE_ROWS;
    label(dc,NODE_X,163,heading,inkColor,"Network");
    sprintf(s,"%d hidden",draftN);
    label(dc,754,166,small,muted,s);
    if(draftN>PAGE_ROWS){
        button(dc,176,1010,155,70,"Prev",start>0);
        button(dc,177,1090,155,70,"Next",start+PAGE_ROWS<draftN);
    }
    label(dc,666,210,small,muted,start?"...":"IN");
    label(dc,718,210,small,muted,start?"Previous layers":"Image    28 x 28 x 1");
    label(dc,918,210,small,muted,"Output");label(dc,1086,210,small,muted,"Slots");
    int visible=min(PAGE_ROWS,draftN-start);
    for(int r=0;r<visible;r++){
        int i=start+r,y=NODE_Y+r*NODE_H;
        Spec a=draft[i];COLORREF tone=i>=failedAt?rust:a.k?blue:purple;
        target(NODE_X,y,507,45);
        if(i==drop&&grab!=drop)outline(dc,NODE_X,y,507,45);
        if(i==selected){
            box(dc,NODE_X,y,507,45,mix(paper,tone,.13f));
            box(dc,NODE_X,y,3,45,tone);
        }else box(dc,NODE_X,y+44,507,1,grid);
        box(dc,701,y-11,1,16,muted);
        if(a.k){
            int len=i<failedAt?min(23,11+shape[i].out/2):16;
            for(int z=2;z>=0;z--){
                int x=699-len/2+z*3,top=y+25-len/2-z*3;
                box(dc,x,top,len,len,tone);box(dc,x+1,top+1,len-2,len-2,mix(paper,tone,.22f));
            }
        }else for(int k=0;k<4;k++){
            box(dc,689+7*k,y+15,5,5,tone);box(dc,689+7*k,y+24,5,5,tone);
        }
        sprintf(s,"%02d",i+1);label(dc,661,y+14,small,muted,s);
        if(a.k)sprintf(s,"Conv %dx%d  %s",a.k,a.k,a.pool==2?"Max":a.pool?"Mean":"");
        else sprintf(s,"Dense   %d",a.n);
        label(dc,728,y+13,normal,tone,s);
        if(i<failedAt){
            Layer l=shape[i];int side=l.out/(l.pool?2:1);
            if(a.k)sprintf(s,"%d x %d x %d",side,side,l.n);else sprintf(s,"%d units",l.n);
            label(dc,918,y+14,small,inkColor,s);
            int slots=(i+1<failedAt?shape[i+1].base:draftSlots)-l.base;
            sprintf(s,"%7d",slots);
            if(draftOK){
                box(dc,1079,y+34,69,2,grid);
                box(dc,1079,y+34,1+68*slots/draftSlots,2,tone);
            }
            label(dc,1078,y+14,small,muted,s);
        }else label(dc,918,y+14,small,rust,i==failedAt?"Invalid":"--");
    }
    int y=NODE_Y+visible*NODE_H;
    box(dc,701,y-9,1,25,muted);box(dc,698,y+13,7,7,muted);
    if(start+visible<draftN)label(dc,728,y+7,small,muted,"Continues on next page");
    else{
        label(dc,728,y+7,normal,inkColor,"Softmax");label(dc,918,y+8,small,muted,"10 classes");
        if(draftOK){sprintf(s,"%7d",draftSlots-shape[draftN].base);label(dc,1078,y+8,small,muted,s);}
    }
    if(draftOK){
        sprintf(s,"%d / %d slots    FP32 %.1f KiB",draftSlots,LIMIT,draftSlots/256.);
        label(dc,NODE_X,649,normal,inkColor,s);
        sprintf(s,"%.1f%%",100.*draftSlots/LIMIT);label(dc,1090,649,normal,blue,s);
        box(dc,NODE_X,681,507,5,grid);box(dc,NODE_X,681,507*draftSlots/LIMIT,5,blue);
    }else{
        sprintf(s,"L%d exceeds spatial or memory limits",failedAt+1);
        label(dc,NODE_X,649,normal,rust,s);box(dc,NODE_X,681,507,5,rust);
    }
}
static void buildView(HDC dc){
    const char *preset[]={"Tiny","Base","Pro","Load study","Load custom"};
    const char *groups[]={"Layers","Training","Regularization"};
    const char *actions[]={"+ Conv","+ Dense","Up","Down","Delete"};
    char s[132];
    for(int j=0;j<5;j++)button(dc,100+j,40+j*148,98,138,preset[j],!running);
    button(dc,150,836,98,98,"Undo",!running&&cursorRev>0);
    button(dc,151,944,98,98,"Redo",!running&&cursorRev<lastRev);
    button(dc,152,1052,98,108,"Discard",!running&&dirty);
    for(int i=0;i<3;i++){
        int x=40+i*133;
        target(x,155,131,39);
        centered(dc,x,155,131,37,normal,i==modelGroup?inkColor:muted,groups[i]);
        box(dc,x,192,131,2,i==modelGroup?blue:grid);
    }
    box(dc,449,158,1,532,grid);
    if(modelGroup==LAYERS)sprintf(s,"LAYER %02d    /    %s",selected+1,draft[selected].k?"CONVOLUTION":"DENSE");
    else strcpy(s,modelGroup==TRAINING?"OPTIMIZATION  /  SCHEDULE  /  CPU":"AUGMENTATION  /  REGULARIZATION");
    label(dc,48,207,small,blue,s);
    for(int r=0;r<rowCount[modelGroup];r++)selector(dc,r);
    if(modelGroup==LAYERS){
        for(int i=0;i<5;i++)button(dc,160+i,editX[i],521,editX[i+1]-editX[i]-5,actions[i],canEdit(i));
        label(dc,48,586,small,muted,"LAYER TRANSFORM");
        if(selected<failedAt){
            Layer l=shape[selected];int side=l.out/(l.pool?2:1);
            if(draft[selected].k&&!l.pool)sprintf(s,"%dx%dx%d   ->   %dx%dx%d",l.side,l.side,l.in,l.out,l.out,l.n);
            else if(draft[selected].k)sprintf(s,"%dx%dx%d   ->   %dx%dx%d   ->   %dx%dx%d",l.side,l.side,l.in,l.out,l.out,l.n,side,side,l.n);
            else sprintf(s,"%d inputs    ->    %d units",l.fan,l.n);
            label(dc,48,615,normal,inkColor,s);
        }else label(dc,48,615,normal,rust,"Check kernel, pool and width.");
        label(dc,48,663,small,muted,"Activation and init apply to all hidden layers.");
    }else if(modelGroup==REGULARIZATION){
        unsigned char image[784];float pixels[784];unsigned rng=2468;
        transform(pixels,input,draftCfg.v[AUG],&rng,0);
        for(int i=0;i<784;i++)image[i]=(unsigned char)(255*pixels[i]);
        label(dc,48,537,small,muted,"Source");showDigit(dc,116,526,input,3);
        label(dc,211,537,small,muted,"Augmented");showDigit(dc,335,526,image,3);
        label(dc,48,664,small,muted,fieldEnabled(DROP)?"Preview uses a fixed random seed.":"Dropout requires a hidden Dense layer.");
    }else{
        sprintf(s,"CPU   %s   /   %s",caps&1?"SSSE3":"SSE2",draftCfg.v[VEC]&&(caps&2)?"AVX":"SSE FP32");
        label(dc,48,668,small,muted,s);
    }
    diagram(dc);
    box(dc,40,710,1120,1,grid);
    int holdout=draftCfg.v[STOP]||draftCfg.v[SCHED]==5;
    label(dc,40,729,normal,holdout?purple:blue,holdout?"55,000 training   /   5,000 validation":"60,000 training   /   no holdout");
    label(dc,40,759,small,muted,running?"Settings locked while training.":"Up / Down: select    Left / Right: adjust    Ctrl+Z / Y: undo / redo");
    label(dc,667,740,small,dirty?purple:muted,dirty?"Apply initializes new weights":"Active model");
    button(dc,170,940,730,220,"Apply model",dirty&&draftOK&&!running);
}
static int trackIndex(int f,int x){
    int n=fieldOption(f)->count;
    return max(0,min(n-1,(x-FIELD_X-36)*n/(FIELD_W-72)));
}
static int dragSaved;
static void dragField(int x){
    int f=fields[modelGroup][dragRow],i=trackIndex(f,x);
    if(i!=fieldIndex(f)){setField(f,i,dragSaved);dragSaved=1;}
}
static void modelClick(HWND hwnd,int x,int y,int dir,int mouse){
    if(y>=155&&y<194&&x>=40&&x<439){modelGroup=(x-40)/133;return;}
    if(y>=155&&y<193&&x>=887&&x<999){tableView=!tableView;return;}
    if(y>=155&&y<193&&x>=1010&&x<1160){
        int start=firstNode(),n=pageSize();
        if(x<1080&&start)selected=start-n;
        if(x>=1090&&start+n<draftN)selected=start+n;
        return;
    }
    int node=nodeAt(x,y);
    if(node>=0){
        selected=node;modelGroup=LAYERS;
        if(!running&&mouse&&dir>0){grab=drop=node;SetCapture(hwnd);}
        return;
    }
    if(running)return;
    if(y>=98&&y<136){
        if(x>=40&&x<780&&(x-40)%148<138){
            int preset=(x-40)/148;
            if(preset<3){
                markLocation();draftCfg=presets[preset];draftN=presetLayers(draftCfg,draft);
                selected=modelGroup=0;saveRevision(0);
            }else{
                if(dirty&&uiDialog(hwnd,"Replace your draft with the saved model?","Load model",MB_YESNO|MB_DEFBUTTON2)!=IDYES)return;
                selectNet(preset);
                if(strcmp(statusNet,"Checkpoint unavailable"))beginModel();
            }
        }else if(x>=836&&x<934)restoreRevision(-1);
        else if(x>=944&&x<1042)restoreRevision(1);
        else if(x>=1052&&x<1160&&dirty)beginModel();
    }else if(x>=FIELD_X&&x<FIELD_X+FIELD_W&&y>=ROW_Y&&y<ROW_Y+rowCount[modelGroup]*ROW_H&&(y-ROW_Y)%ROW_H<43){
        int row=(y-ROW_Y)/ROW_H,f=fields[modelGroup][row];
        if(!fieldEnabled(f))return;
        if(mouse&&dir>0&&x>=FIELD_X+36&&x<FIELD_X+FIELD_W-36&&(y-ROW_Y)%ROW_H>=28){
            dragRow=row;dragSaved=0;SetCapture(hwnd);dragField(x);
        }else cycleRow(row,x<FIELD_X+36?-1:dir);
    }else if(modelGroup==LAYERS&&y>=521&&y<559){
        for(int i=0;i<5;i++)if(x>=editX[i]&&x<editX[i+1]-10)editLayer(i);
    }else if(x>=940&&x<1160&&y>=730&&y<768)applyModel();
}
static int modelKey(int key,int dx,int dy){
    if(GetKeyState(VK_CONTROL)<0&&(key=='Z'||key=='Y')){
        restoreRevision(key=='Z'?-1:1);return 1;
    }
    if(focusIndex<0||focusIndex>=controlCount)return 0;
    Control a=controls[focusIndex];
    if(a.x==FIELD_X&&a.w==FIELD_W&&dx){
        cycleRow((a.y-ROW_Y)/ROW_H,dx);focusAfterDraw(a.x,a.y);return 1;
    }
    int node=nodeAt(a.x,a.y);
    if(node>=0){
        if(key==VK_RETURN||key==VK_SPACE){
            selected=node;modelGroup=LAYERS;
            if(!running)focusAfterDraw(FIELD_X,ROW_Y);
            return 1;
        }
        if(dy||(!tableView&&dx)){
            int i=node+dx+dy;
            if(GetKeyState(VK_SHIFT)<0){if(!compatible(node,i))return 1;reorderNode(node,i);}
            if(i>=0&&i<draftN){
                selected=i;modelGroup=LAYERS;Control next=nodeRect(i);
                focusAfterDraw(next.x,next.y);return 1;
            }
        }
    }
    return 0;
}
