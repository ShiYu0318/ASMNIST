typedef struct {int x,y,w,h;} Control;
static Control controls[300];
static int controlCount,focusIndex=-1,penMode,penX=140,penY=140,maskMode;
static void target(int x,int y,int w,int h){
    if(controlCount<300)controls[controlCount++]=(Control){x,y,w,h};
}
static void outline(HDC dc,int x,int y,int w,int h){
    COLORREF c=RGB(197,164,255);
    box(dc,x,y,w,2,c);box(dc,x,y+h-2,w,2,c);
    box(dc,x,y,2,h,c);box(dc,x+w-2,y,2,h,c);
}
static void focusView(HDC dc){
    if(focusIndex>=controlCount)focusIndex=-1;
    if(focusIndex<0)return;
    Control a=controls[focusIndex];
    outline(dc,a.x-2,a.y-2,a.w+4,a.h+4);
    if(penMode){
        outline(dc,LEFT+penX-5,TOP+penY-5,11,11);

    }
}
