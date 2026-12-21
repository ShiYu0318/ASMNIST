#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

extern void announce(const char*);
#include "core/dataset.h"
#include "lab/statistics.h"
enum { SIDE=280, LEFT=40, TOP=144, WIDTH=1200, HEIGHT=804 };
static unsigned char ink[SIDE*SIDE], input[784];
static int example=1, lastX, lastY, drawing, playing;
static HWND seedEditor;
static HFONT normal, heading, title, large, small, value;
static const COLORREF paper=RGB(12,14,19), inkColor=RGB(238,241,248);
static const COLORREF grid=RGB(47,53,67), muted=RGB(165,174,193);
static const COLORREF blue=RGB(117,169,245), rust=RGB(243,127,145);

extern void normalizeInk(const unsigned char*,unsigned char*);

static void stroke(int x,int y) {
    x=max(0,min(SIDE-1,x)); y=max(0,min(SIDE-1,y));
    int dx=x-lastX,dy=y-lastY;
    int n=max(1,max(abs(dx),abs(dy)));
    for(int i=1;i<=n;i++) {
        int a=lastX+dx*i/n,b=lastY+dy*i/n;
        for(int j=max(0,b-13);j<=min(SIDE-1,b+13);j++)
            for(int k=max(0,a-13);k<=min(SIDE-1,a+13);k++)
                if((j-b)*(j-b)+(k-a)*(k-a)<=169) ink[j*SIDE+k]=255;
    }
    lastX=x; lastY=y;
}

static void box(HDC dc,int x,int y,int w,int h,COLORREF color) {
    RECT r={x,y,x+w,y+h};
    SetDCBrushColor(dc,color);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}

#include "ui/language.h"
static void label(HDC dc,int x,int y,HFONT font,COLORREF color,const char *s) {
    SelectObject(dc,font);
    SetTextColor(dc,color);
    RECT at={x,y,x,y};
    drawUIString(dc,s,&at,0);
}

static COLORREF mix(COLORREF a,COLORREF b,float t) {
    t=fminf(1,fmaxf(0,t));
    return RGB(GetRValue(a)*(1-t)+GetRValue(b)*t,
               GetGValue(a)*(1-t)+GetGValue(b)*t,
               GetBValue(a)*(1-t)+GetBValue(b)*t);
}

#include "ui/navigation.h"
enum { START=1, RESET, CLEAR_PAD, SAMPLE, REPLAY, FIRST_STAGE=10 };
static void button(HDC dc,int id,int x,int y,int w,const char *text,int enabled) {
    if(enabled)target(x,y,w,38);
    COLORREF accent=id==START?blue:inkColor;
    int filled=enabled && id==START;
    box(dc,x,y,w,38,enabled?accent:grid);
    box(dc,x+1,y+1,w-2,36,filled?accent:paper);
    RECT area={x,y,x+w,y+38};
    SelectObject(dc,normal);
    SetTextColor(dc,!enabled?muted:filled?paper:inkColor);
    drawUIString(dc,text,&area,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
}

static char sourceInfo[80];
static void drawInput(HDC dc) {
    label(dc,40,96,heading,inkColor,"Input");
    label(dc,40,120,small,penMode?blue:muted,penMode?"Space: draw   Esc: finish":example&&sourceInfo[0]?sourceInfo:"28 x 28 grayscale  /  uint8");
    target(LEFT,TOP,SIDE,SIDE);
    box(dc,LEFT,TOP,SIDE,SIDE,RGB(0,0,0));
    if(example) {
        for(int i=0;i<784;i++) {
            int c=input[i];
            if(c) box(dc,LEFT+i%28*10,TOP+i/28*10,10,10,RGB(c,c,c));
        }
    } else {
        for(int y=0;y<SIDE;y++) for(int x=0;x<SIDE;x++) {
            if(!ink[y*SIDE+x]) continue;
            int start=x;
            while(x<SIDE && ink[y*SIDE+x]) x++;
            box(dc,LEFT+start,TOP+y,x-start,1,inkColor);
        }
    }
    button(dc,CLEAR_PAD,40,437,96,"Clear",1);
    button(dc,SAMPLE,146,437,174,"MNIST sample",1);
}

static void drawWordmark(HDC dc) {
    const COLORREF asmColor=RGB(234,125,148);
    const COLORREF sharedColor=RGB(
        (GetRValue(asmColor)+GetRValue(blue))/2,
        (GetGValue(asmColor)+GetGValue(blue))/2,
        (GetBValue(asmColor)+GetBValue(blue))/2);
    SelectObject(dc,title);
    SIZE as,m;
    GetTextExtentPoint32A(dc,"AS",2,&as);
    GetTextExtentPoint32A(dc,"M",1,&m);
    label(dc,40,25,title,asmColor,"AS");
    label(dc,40+as.cx,25,title,sharedColor,"M");
    label(dc,40+as.cx+m.cx,25,title,blue,"NIST");
}

#include "core/network.h"
static void stopReplay(HWND);
static void command(HWND,int);
static void replay(HWND);
static void showDigit(HDC,int,int,const unsigned char*,int);
#include "lab/lab_state.h"
#include "core/options.h"
#include "core/session.h"
static int keyClick;
static void focusAfterDraw(int,int);
#include "ui/audio.h"
#include "ui/studio.h"
#include "lab/lab.h"
#include "ui/monitor.h"
#include "sequence/sequence.h"
#include "ui/explorer.h"
static void drawPage(HDC dc) {
    SetBkMode(dc,TRANSPARENT);
    box(dc,0,0,WIDTH,HEIGHT,paper);
    drawWordmark(dc);
    topBar(dc);
    if(page==SEQ_PAGE)seqView(dc);
    else if(page==DATA_PAGE)browseView(dc);
    else if(page==6)drawLab(dc);
    else if(page==1)monitorView(dc);
    else studioView(dc);
}

static void draw(HDC dc){
    controlCount=0;
    drawPage(dc);
    if(pendingFocusX>=0){
        for(int i=0;i<controlCount;i++)if(controls[i].x==pendingFocusX&&controls[i].y==pendingFocusY){focusIndex=i;break;}
        pendingFocusX=-1;
    }
    focusView(dc);
}

static void refresh(HWND hwnd) {
    InvalidateRect(hwnd,NULL,FALSE);
}

static void stopReplay(HWND hwnd) {
    KillTimer(hwnd,1);
    playing=0;
}

static void command(HWND hwnd,int id) {
    if(id==CLEAR_PAD||id==SAMPLE){
        memset(ink,0,sizeof ink);
        sourceInfo[0]=0;example=id==SAMPLE;
        if(example)memcpy(input,testImages[rand()%10000],784);
        else memset(input,0,sizeof input);
    }
}
static void replay(HWND hwnd){
    if(playing)stopReplay(hwnd);
    else if(frameSource){showFrame(0);playing=1;SetTimer(hwnd,1,700,NULL);}
}

static RECT viewport(HWND hwnd) {
    RECT r;
    GetClientRect(hwnd,&r);
    int w=max(1,min(r.right,r.bottom*WIDTH/HEIGHT));
    int h=max(1,w*HEIGHT/WIDTH);
    int x=(r.right-w)/2,y=(r.bottom-h)/2;
    return (RECT){x,y,x+w,y+h};
}

static void updateSeedEditor(HWND hwnd) {
    if(!seedEditor) return;
    RECT view=viewport(hwnd);
    int w=view.right-view.left, h=view.bottom-view.top;
    MoveWindow(seedEditor,view.left+910*w/WIDTH,view.top+318*h/HEIGHT,235*w/WIDTH,29*h/HEIGHT,TRUE);
    ShowWindow(seedEditor,labOpen && labTab==LAB_GRAD?SW_SHOW:SW_HIDE);
    EnableWindow(seedEditor,!running);
}

static void studioClick(HWND hwnd,int x,int y,int dir){
 int prevPage=page,prevLayout=layoutView,wasValid=draftOK,oldFrame=frameNumber;
 int measuring=page==6&&labTab!=LAB_GRAD&&x>=40&&x<285&&y>=249&&y<295;
 if(measuring){stopCue();audioBusy=1;}
 if(page==SEQ_PAGE){
  seqClick(hwnd,x,y);InvalidateRect(hwnd,NULL,FALSE);return;
 }else if(page==6){
  labCommand(hwnd,x,y,dir);updateSeedEditor(hwnd);
 }else if(page==DATA_PAGE){
  browseClick(hwnd,x,y);
 }else if(page==0){
  modelClick(hwnd,x,y,dir,!keyClick);
 }else if(page==1){
  monitorClick(hwnd,x,y,dir);
 }else if(page==2&&y>=93&&y<131){
  highlightRow=-1;
  if(x>=40&&x<288){
   if(customTable>=2){customTable=0;charts=1;}
   else charts=!charts;
  }else if(x>=304&&x<500)customTable=4;
  else if(x>=512&&x<718)customTable=3;
  else if(x>=729&&x<935)customTable=2;
  else if(x>=957&&x<1160)customTable=!customTable;
  pageRow=0;
 }else if(page==2&&customTable==0&&charts&&x>=938&&x<1160&&y>=144&&y<182){
  customTable=5;
 }else if(page==2&&customTable==5&&x>=40&&x<1152&&y>=248&&y<729&&(x-40)%572<540&&(y-248)%37<34){
  int j=(x-40)/572*13+(y-248)/37;
  if(j<trialCount){
   highlightRow=trials[j].index;pageRow=highlightRow/13*13;customTable=charts=0;
   focusAfterDraw(40,93);
  }
 }else if(page==2&&customTable<2&&!charts&&y>=728&&y<766){
  if(x>=705&&x<850)pageRow=max(0,pageRow-13);
  if(x>=860&&x<1005&&pageRow+13<rowsTotal)pageRow+=13;
  if(x>=1015&&x<1160&&rowsTotal)pageRow=(rowsTotal-1)/13*13;
 }
 audioBusy=0;
 if(page==0&&wasValid&&!draftOK)cue(FX_INVALID);
 else if(prevPage!=page)cue(FX_PAGE);
 else if(layoutView!=prevLayout)cue(FX_OPEN);
 else if(frameNumber!=oldFrame)cue(FX_EPOCH);
 else if(measuring&&!labBusy)cue(FX_DONE);
 else if(page==0&&x>=FIELD_X&&y>=ROW_Y&&y<ROW_Y+ROW_H*rowCount[modelGroup])cue(FX_SLIDE);
 else if(grab<0&&!drawing)cue(FX_TICK);
 InvalidateRect(hwnd,NULL,FALSE);
}

#include "ui/keyboard.h"
static LRESULT CALLBACK events(HWND hwnd,UINT msg,WPARAM key,LPARAM pos) {
    RECT view=viewport(hwnd);
    int x=(GET_X_LPARAM(pos)-view.left)*WIDTH/(view.right-view.left);
    int y=(GET_Y_LPARAM(pos)-view.top)*HEIGHT/(view.bottom-view.top);
    switch(msg) {
    case WM_KEYDOWN:
        if(key=='L'&&!(GetKeyState(VK_CONTROL)&0x8000)){
            if(!(pos&(1L<<30))){toggleLanguage(hwnd);cue(FX_TICK);}
            return 0;
        }
        if(key=='M'&&!(GetKeyState(VK_CONTROL)&0x8000)){
            if(!(pos&(1L<<30)))toggleAudio(hwnd);return 0;
        }
        {int old=page,valid=draftOK;
        if(navigateKey(hwnd,(int)key)){
            if(key!=VK_RETURN&&key!=VK_SPACE)
                cue(page!=old?FX_PAGE:page==0&&valid&&!draftOK?FX_INVALID:FX_TICK);
            return 0;
        }}
        return DefWindowProcA(hwnd,msg,key,pos);
    case WM_RBUTTONDOWN:
        if(grab>=0)return 0;
        if(y>81&&page!=DATA_PAGE)studioClick(hwnd,x,y,-1);
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        if(!keyClick){focusIndex=-1;penMode=maskMode=0;}
        if(y<82){
            if(x>=NAV_X&&x<NAV_END&&y>=12&&y<50){
                switchTab(hwnd,(x-NAV_X)/NAV_STEP);cue(FX_PAGE);
            }else if(y>=18&&y<56){
                if(x>=SOUND_X&&x<SOUND_X+SOUND_W){toggleAudio(hwnd);return 0;}
                if(x>=LANG_X&&x<LANG_X+LANG_W){toggleLanguage(hwnd);cue(FX_TICK);return 0;}
                if(x>=CANCEL_X&&x<CANCEL_X+CANCEL_W&&running){cue(FX_CANCEL);stopStudio(hwnd);strcpy(statusNet,"Stopped");}
                if(x>=998&&x<1160&&page!=SEQ_PAGE){
                    if(page==0&&dirty&&!running){if(!draftOK){cue(FX_INVALID);return 0;}applyModel();}
                    if(running){hold=!hold;if(labBusy)evalAt=labBusy=0;strcpy(statusNet,hold?"Paused":"Training");}
                    else {runStudio(hwnd);labOpen=page==6;}
                    cue(!running?FX_INVALID:hold?FX_PAUSE:FX_START);
                }
            }
            updateSeedEditor(hwnd);
            break;
        }
        if(page==SEQ_PAGE&&!keyClick&&x>=SEQ_X&&x<SEQ_X+SEQ_W&&y>=SEQ_Y&&y<SEQ_Y+SEQ_H){
            seqDrawing=1;SetCapture(hwnd);seqStroke(x-SEQ_X,y-SEQ_Y,1);InvalidateRect(hwnd,NULL,FALSE);
        }else if(page==1&&x>=LEFT&&x<LEFT+SIDE&&y>=TOP&&y<TOP+SIDE){
            example=0;drawing=1;SetCapture(hwnd);lastX=x-LEFT;lastY=y-TOP;
            stroke(lastX,lastY);InvalidateRect(hwnd,NULL,FALSE);
        }else studioClick(hwnd,x,y,1);
        return 0;
    case WM_MOUSEWHEEL:
        if(page==0&&dragRow<0&&grab<0){
            POINT pt={GET_X_LPARAM(pos),GET_Y_LPARAM(pos)};ScreenToClient(hwnd,&pt);
            int mx=(pt.x-view.left)*WIDTH/(view.right-view.left);
            int my=(pt.y-view.top)*HEIGHT/(view.bottom-view.top);
            cue(FX_SLIDE);
            int dir=GET_WHEEL_DELTA_WPARAM(key)>0?-1:1;
            if(mx>=449){selected=max(0,min(draftN-1,selected+dir));focusIndex=-1;}
            else if(my>=ROW_Y&&my<ROW_Y+rowCount[modelGroup]*ROW_H)cycleRow((my-ROW_Y)/ROW_H,-dir);
            InvalidateRect(hwnd,NULL,FALSE);
        }
        return 0;
    case WM_MOUSEMOVE:
        if(grab>=0){
            int i=nodeAt(x,y);drop=compatible(grab,i)?i:-1;
            SetCursor(LoadCursor(NULL,drop<0?IDC_NO:IDC_SIZEALL));
            InvalidateRect(hwnd,NULL,FALSE);return 0;
        }
        if(dragRow>=0){int prev=fieldIndex(fields[modelGroup][dragRow]),ok=draftOK;dragField(x);if(prev!=fieldIndex(fields[modelGroup][dragRow]))cue(ok&&!draftOK?FX_INVALID:FX_SLIDE);InvalidateRect(hwnd,NULL,FALSE);return 0;}
        if(seqDrawing){seqStroke(x-SEQ_X,y-SEQ_Y,0);InvalidateRect(hwnd,NULL,FALSE);return 0;}
        if(!drawing) {
            if(page==1&&layoutView==OVERVIEW)pointAtWeight(hwnd,x,y);
            for(int i=0;i<controlCount;i++){
                Control c=controls[i];
                if(x>=c.x&&x<c.x+c.w&&y>=c.y&&y<c.y+c.h){
                    SetCursor(LoadCursor(NULL,IDC_HAND));break;
                }
            }
            return 0;
        }
        stroke(x-LEFT,y-TOP);
        InvalidateRect(hwnd,NULL,FALSE);
        return 0;
    case WM_LBUTTONUP:
    case WM_CAPTURECHANGED:
        if(grab>=0){int dest=msg==WM_LBUTTONUP?nodeAt(x,y):-1,ok=compatible(grab,dest);endGrab(dest);cue(ok&&draftOK?FX_OPEN:FX_INVALID);InvalidateRect(hwnd,NULL,FALSE);return 0;}
        if(dragRow>=0){dragRow=-1;if(msg==WM_LBUTTONUP)ReleaseCapture();return 0;}
        if(seqDrawing){
            if(msg==WM_LBUTTONUP)seqStroke(x-SEQ_X,y-SEQ_Y,0);
            seqDrawing=0;ReleaseCapture();seqUpdate();cue(FX_INK);break;
        }
        if(!drawing) return 0;
        if(msg==WM_LBUTTONUP) stroke(x-LEFT,y-TOP);
        drawing=0;
        ReleaseCapture();
        normalizeInk(ink,input);cue(FX_INK);
        break;
    case WM_TIMER:
        if(key==4){int busy=labBusy;evaluationSlice(hwnd);if(busy&&analysisReady)cue(FX_DONE);}
        else if(key==3&&running&&!hold){int old=epochN;tickStudio(hwnd);if(!running)cue(frameSource?FX_DONE:FX_INVALID);else if(old!=epochN)cue(FX_EPOCH);updateSeedEditor(hwnd);}
        else if(key==1&&playing){
            if(frameSource&&frameNumber<frameLast){showFrame(frameNumber+1);cue(FX_EPOCH);}
            if(!frameSource||frameNumber>=frameLast)stopReplay(hwnd);
        }else return 0;
        break;
    case WM_SIZE:
        updateSeedEditor(hwnd);
        InvalidateRect(hwnd,NULL,FALSE);
        return 0;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        if((HWND)pos==seedEditor) {
            HDC dc=(HDC)key;
            SetTextColor(dc,inkColor);
            SetBkColor(dc,grid);
            SetDCBrushColor(dc,grid);
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        return DefWindowProcA(hwnd,msg,key,pos);
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(hwnd,&ps);
        HDC memory=CreateCompatibleDC(dc);
        HBITMAP bitmap=CreateCompatibleBitmap(dc,WIDTH,HEIGHT);
        HGDIOBJ old=SelectObject(memory,bitmap);
        draw(memory);
        RECT client;
        GetClientRect(hwnd,&client);
        ExcludeClipRect(dc,view.left,view.top,view.right,view.bottom);
        box(dc,0,0,client.right,client.bottom,paper);
        SelectClipRgn(dc,NULL);
        SetStretchBltMode(dc,HALFTONE);
        SetBrushOrgEx(dc,0,0,NULL);
        StretchBlt(dc,view.left,view.top,view.right-view.left,view.bottom-view.top,
                   memory,0,0,WIDTH,HEIGHT,SRCCOPY);
        SelectObject(memory,old);
        DeleteObject(bitmap);
        DeleteDC(memory);
        EndPaint(hwnd,&ps);
        return 0;
    }
    case WM_DESTROY:
        stopCue();
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(hwnd,msg,key,pos);
    }
    refresh(hwnd);
    return 0;
}

static HFONT font(int size,int weight) {
    return CreateFontA(-size,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,weight==500?"Consolas":"Arial");
}

#ifdef ASMNIST_CAPTURE
#include "../tests/capture.h"
#endif
static int gui(void) {
    prepareCues();
    WNDCLASSA wc={0};
    wc.lpfnWndProc=events;
    wc.hInstance=GetModuleHandleA(NULL);
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.lpszClassName="ASMNIST";
    RegisterClassA(&wc);
    RECT area;
    SystemParametersInfo(SPI_GETWORKAREA,0,&area,0);
    int w=min(WIDTH,min(area.right-area.left-32,(area.bottom-area.top-75)*WIDTH/HEIGHT));
    RECT r={0,0,w,w*HEIGHT/WIDTH};
    AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    HWND hwnd=CreateWindowA(wc.lpszClassName,"ASMNIST | x86 CNN",WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,wc.hInstance,NULL);
    if(!hwnd) return 1;
    initLanguage(hwnd);
    normal=font(16,500); title=font(27,800); large=font(75,800);
    heading=font(18,600); small=font(14,500); value=font(22,500);
    char seedText[24];
    sprintf(seedText,"%u",netSeed);
    seedEditor=CreateWindowExA(0,"EDIT",seedText,WS_CHILD|WS_TABSTOP|WS_BORDER|ES_NUMBER,
        0,0,0,0,hwnd,NULL,wc.hInstance,NULL);
    if(!seedEditor) return 1;
    SendMessage(seedEditor,EM_SETLIMITTEXT,10,0);
    SendMessage(seedEditor,WM_SETFONT,(WPARAM)normal,TRUE);
    memcpy(input,testImages[0],784);
    refresh(hwnd);
    ShowWindow(hwnd,SW_SHOW);
#ifdef ASMNIST_CAPTURE
#include "../tests/walkthrough.inc"
#elif defined(ASMNIST_QA)
#include "../tests/gui.inc"
#endif
    MSG msg;
    while(GetMessage(&msg,NULL,0,0)>0) {
        if(msg.hwnd==seedEditor&&msg.message==WM_KEYDOWN&&(msg.wParam=='L'||msg.wParam=='M')){
            SendMessage(hwnd,WM_KEYDOWN,msg.wParam,msg.lParam);
            continue;
        }
        if(msg.hwnd==seedEditor&&msg.message==WM_KEYDOWN&&
           (msg.wParam==VK_TAB||msg.wParam==VK_RETURN||msg.wParam==VK_ESCAPE)){
            SetFocus(hwnd);
            navigateKey(hwnd,VK_TAB);
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    DeleteObject(zhSmall);DeleteObject(zhNormal);DeleteObject(zhHeading);DeleteObject(zhTitle);
    DeleteObject(normal); DeleteObject(title); DeleteObject(large);
    DeleteObject(heading); DeleteObject(small); DeleteObject(value);
    return 0;
}

#include "cli.h"
int main(int argc,char **argv) {
    wchar_t path[MAX_PATH];
    DWORD len=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!len || len>=MAX_PATH) return 1;
    wchar_t *end=wcsrchr(path,L'\\');
    if(!end) return 1;
    *end=0;
    if(!SetCurrentDirectoryW(path) || !readSplit(1)) return 1;
    if(!startPool())return 1;
#ifdef ASMNIST_ABLATION
#include "../tests/ablation.inc"
#endif
    if(argc>1&&strcmp(argv[1],"run"))return consoleCommand(argc,argv);
    sampleState=GetTickCount();page=1;
    selectNet(1);selectNet(GetFileAttributesA("models/custom.bin")!=INVALID_FILE_ATTRIBUTES?4:3);
    return gui();
}
