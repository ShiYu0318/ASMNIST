DWORD pid; HWND app;int ww,hh;
void emitMouse(int m,int x,int y){SendMessageA(app,m,m==WM_LBUTTONUP?0:MK_LBUTTON,MAKELPARAM(x*ww/1200,y*hh/804));}
void click(int x,int y){emitMouse(WM_LBUTTONDOWN,x,y);emitMouse(WM_LBUTTONUP,x,y);}
void snap(char *file){
 HDC dc=GetDC(app),mem=CreateCompatibleDC(dc);HBITMAP b=CreateCompatibleBitmap(dc,ww,hh);HGDIOBJ old=SelectObject(mem,b);
 draw(mem);GdiFlush();
 SelectObject(mem,old);BITMAPINFO info={0};info.bmiHeader=(BITMAPINFOHEADER){40,ww,-hh,1,32,BI_RGB};void *p=malloc(ww*hh*4);
 GetDIBits(mem,b,0,hh,p,&info,DIB_RGB_COLORS);BITMAPFILEHEADER fh={0x4d42,54+ww*hh*4,0,0,54};
 FILE *f=fopen(file,"wb");fwrite(&fh,14,1,f);fwrite(&info,40,1,f);fwrite(p,4,ww*hh,f);fclose(f);free(p);DeleteObject(b);DeleteDC(mem);ReleaseDC(app,dc);puts(file);fflush(stdout);
}
