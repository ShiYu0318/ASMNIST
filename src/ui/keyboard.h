static void switchTab(HWND hwnd,int tab){
    if(dragRow>=0){dragRow=-1;ReleaseCapture();}
    if(tab==1&&page!=0&&!dirty)beginModel();
    stopReplay(hwnd);
    labOpen=tab==4;
    layoutView=OVERVIEW;pendingFocusX=-1;
    page=tab==0?DATA_PAGE:tab==4?6:tab==5?SEQ_PAGE:tab-1;
    if(tab==0&&!browseReady)indexData(splitTest);
    hoverPanel=hoverTap=-1;penMode=maskMode=0;
    if(keyClick)focusIndex=tab;
    updateSeedEditor(hwnd);
}
static void keyboardClick(HWND hwnd,int x,int y,int reverse){
    RECT r=viewport(hwnd);
    int px=r.left+x*(r.right-r.left)/WIDTH;
    int py=r.top+y*(r.bottom-r.top)/HEIGHT;
    keyClick=1;
    SendMessage(hwnd,reverse?WM_RBUTTONDOWN:WM_LBUTTONDOWN,0,MAKELPARAM(px,py));
    keyClick=0;
}
static int navigateKey(HWND hwnd,int key){
    int dx=(key==VK_RIGHT)-(key==VK_LEFT);
    int dy=(key==VK_DOWN)-(key==VK_UP);
    int shift=GetKeyState(VK_SHIFT)<0;
    if(grab>=0){if(key==VK_ESCAPE){endGrab(-1);InvalidateRect(hwnd,NULL,FALSE);}return 1;}
    if(!controlCount||dragRow>=0)return 0;
    if((GetKeyState(VK_CONTROL)<0)&&key>='1'&&key<='7'){
        int tab=key=='5'?2:key=='6'?4:key=='7'?5:key-'1';
        if(page!=1||tab!=2)switchTab(hwnd,tab);
        if(page==1&&tab==2){
            layoutView=key=='5'?COMPARE:OVERVIEW;
            penMode=maskMode=0;
        }
        focusIndex=section();
    }else if(key==VK_ESCAPE){
        if(!penMode&&!maskMode){
            if(page==1&&layoutView!=OVERVIEW)closeDetail();
        }
        focusIndex=-1;penMode=maskMode=0;
    }else if(key==VK_TAB){
        penMode=maskMode=0;
        if(focusIndex<0)focusIndex=shift?controlCount-1:0;
        else focusIndex=(focusIndex+controlCount+(shift?-1:1))%controlCount;
    }else if(page==0&&modelKey(key,dx,dy)){
        // Arrow keys on a selector change its value without leaving the row.
    }else if(page==SEQ_PAGE&&!seqDrawing&&GetKeyState(VK_CONTROL)>=0&&(key=='C'||key=='R')){
        seqClick(hwnd,key=='C'?88:230,405);
    }else if(key=='R'&&page==DATA_PAGE){
        keyboardClick(hwnd,1030,116,0);
    }else if(penMode){
        int oldX=penX,oldY=penY;
        penX=max(0,min(279,penX+dx*7));penY=max(0,min(279,penY+dy*7));
        if(key==VK_SPACE||((dx||dy)&&(GetKeyState(VK_SPACE)<0))){
            example=0;lastX=oldX;lastY=oldY;stroke(penX,penY);normalizeInk(ink,input);refresh(hwnd);
        }
        if(key==VK_RETURN)penMode=0;
    }else if(maskMode){
        if(key==VK_RETURN)maskMode=0;
        else if(dx||dy){
            maskX=max(0,min(27,maskX+dx));maskY=max(0,min(27,maskY+dy));updateMask();
        }
    }else if((dx||dy)&&detailArrow(dx,dy)){
        // Tab exits the grid, arrow keys move within the tensor.
    }else if(dx||dy){
        if(focusIndex<0||focusIndex>=controlCount)focusIndex=section();
        else{
            Control a=controls[focusIndex];
            int best=INT_MAX,next=focusIndex;
            for(int i=0;i<controlCount;i++){
                Control b=controls[i];
                int x=b.x+b.w/2-a.x-a.w/2,y=b.y+b.h/2-a.y-a.h/2;
                int along=x*dx+y*dy,across=abs(y*dx+x*dy);
                if(along<=0)continue;
                int score=along+across*3;
                if(score<best){next=i;best=score;}
            }
            focusIndex=next;
        }
    }else if(key==VK_RETURN||key==VK_SPACE){
        if(focusIndex<0||focusIndex>=controlCount)focusIndex=section();
        Control a=controls[focusIndex];
        if(page==1&&layoutView==DETAIL&&a.w==GRID_SIZE&&a.y==CELL_Y){
            if(a.x==WEIGHT_X)gradientAt(hwnd,selectedOut,selectedTap);
            else closeDetail();
        }else if(a.w==SIDE&&a.h==SIDE){penMode=1;penX=penY=140;}
        else if(a.x==910&&a.y==318)SetFocus(seedEditor);
        else{
            int tab=section(),oldPage=page,oldLayout=layoutView;
            keyboardClick(hwnd,a.x+a.w/2,a.y+a.h/2,shift&&a.y>81&&page!=DATA_PAGE);
            if(a.x==849&&a.y==370)maskMode=1;
            if(section()!=tab||oldPage!=page)focusIndex=section();
            else if(oldLayout==layoutView){
                // Inserting a row or enabling a button can change tab order.
                UpdateWindow(hwnd);
                for(int i=0;i<controlCount;i++){
                    if(controls[i].x==a.x&&controls[i].y==a.y){focusIndex=i;break;}
                }
            }
        }
    }else return 0;
    InvalidateRect(hwnd,NULL,FALSE);
    UpdateWindow(hwnd);
    return 1;
}
