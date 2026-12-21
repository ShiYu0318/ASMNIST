// Convert only when painting. Stored model names, numeric formats, keyboard
// shortcuts and the on-disk CSV schema stay the same in both languages.
#include <wchar.h>
static int traditionalChinese,hasChineseFont;
static HFONT zhSmall,zhNormal,zhHeading,zhTitle;
static WCHAR preferenceFile[MAX_PATH];
typedef struct {const char *key;const WCHAR *value;} Translation;
static const Translation translations[]={
#include "zh_tw.h"
};
enum { UI_CHARS=512, TERM_COUNT=sizeof translations/sizeof translations[0] };
static int firstTerm[256],nextTerm[TERM_COUNT];

static void initLanguage(HWND hwnd){
    for(int i=0;i<TERM_COUNT;i++){
        unsigned char initial=translations[i].key[0];
        nextTerm[i]=firstTerm[initial];
        firstTerm[initial]=i+1;
    }
    // Wine on macOS exposes PingFang rather than the Windows UI fonts.
    static const WCHAR *faces[]={L"Microsoft JhengHei UI",L"Microsoft JhengHei",
        L"PingFang TC",L"Noto Sans CJK TC",L"Noto Sans TC",L"Microsoft YaHei UI",L"Microsoft YaHei",
        L"Arial Unicode MS",L"PMingLiU",L"MingLiU",L"SimSun",L"Heiti TC"};
    const WCHAR *face=faces[0];
    HDC dc=GetDC(hwnd);
    for(int i=0;i<sizeof faces/sizeof faces[0];i++){
        HFONT f=CreateFontW(-16,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,faces[i]);
        if(!f)continue;
        HFONT prev=SelectObject(dc,f);
        WORD glyphs[3];
        int ok=GetGlyphIndicesW(dc,L"體訓練",3,glyphs,GGI_MARK_NONEXISTING_GLYPHS)==3 &&
            glyphs[0]!=0xffff&&glyphs[1]!=0xffff&&glyphs[2]!=0xffff;
        SelectObject(dc,prev);DeleteObject(f);
        if(ok){face=faces[i];hasChineseFont=1;break;}
    }
    ReleaseDC(hwnd,dc);
    zhSmall=CreateFontW(-14,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
    zhNormal=CreateFontW(-16,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
    zhHeading=CreateFontW(-18,0,0,0,600,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
    zhTitle=CreateFontW(-26,0,0,0,700,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
#if !defined(ASMNIST_QA) && !defined(ASMNIST_CAPTURE)
    DWORD len=GetEnvironmentVariableW(L"LOCALAPPDATA",preferenceFile,MAX_PATH);
    if(len&&len+16<MAX_PATH){
        wcscat(preferenceFile,L"\\ASMNIST.ini");
        traditionalChinese=hasChineseFont&&GetPrivateProfileIntW(L"UI",L"zhTW",0,preferenceFile)==1;
    }else preferenceFile[0]=0;
#endif
}
static void toggleLanguage(HWND hwnd){
    if(!traditionalChinese&&!hasChineseFont){
        MessageBoxW(hwnd,L"Install a Traditional Chinese font such as Microsoft JhengHei or Noto Sans CJK TC, then restart ASMNIST.",L"Traditional Chinese",MB_OK|MB_ICONINFORMATION);
        return;
    }
    traditionalChinese=!traditionalChinese;
    if(*preferenceFile)WritePrivateProfileStringW(L"UI",L"zhTW",traditionalChinese?L"1":L"0",preferenceFile);
    InvalidateRect(hwnd,NULL,FALSE);
}
static int wordChar(char c){
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_';
}
// Prefer the longest complete phrase. A composed status line can contain
// several labels interleaved with numbers and experiment identifiers.
static int translateUI(const char *s,WCHAR *out){
    int count=0,matched=0;
    for(const char *p=s;*p;){
        const Translation *best=NULL;size_t length=0;
        if(p==s||!wordChar(p[-1])){
            for(int j=firstTerm[(unsigned char)*p];j;j=nextTerm[j-1]){
                const Translation *t=translations+j-1;
                size_t n=strlen(t->key);
                if(n>length&&!strncmp(p,t->key,n)&&!wordChar(p[n])){
                    length=n;best=t;
                }
            }
        }
        if(best){
            for(const WCHAR *v=best->value;*v;v++){
                if(count==UI_CHARS-1)return 0;
                out[count++]=*v;
            }
            p+=length;matched=1;
        }else{
            if(count==UI_CHARS-1)return 0;
            out[count++]=(unsigned char)*p++;
        }
    }
    out[count]=0;
    return matched;
}
static HFONT translatedFont(HDC dc){
    HFONT f=GetCurrentObject(dc,OBJ_FONT);
    return f==small?zhSmall:f==heading?zhHeading:f==title?zhTitle:zhNormal;
}
static void drawUIString(HDC dc,const char *s,RECT *r,UINT flags){
    WCHAR wide[UI_CHARS];
    int languageButton=!strcmp(s,"zh-TW");
    if(languageButton)wcscpy(wide,hasChineseFont?L"中文":L"ZH");
    if(languageButton||(traditionalChinese&&translateUI(s,wide))){
        HFONT old=SelectObject(dc,translatedFont(dc));
        if(flags)DrawTextW(dc,wide,-1,r,flags|DT_NOPREFIX);
        else TextOutW(dc,r->left,r->top,wide,(int)wcslen(wide));
        SelectObject(dc,old);
    }else if(flags)DrawTextA(dc,s,-1,r,flags|DT_NOPREFIX);
    else TextOutA(dc,r->left,r->top,s,(int)strlen(s));
}
static int uiDialog(HWND hwnd,const char *message,const char *caption,UINT flags){
    WCHAR m[UI_CHARS],c[UI_CHARS];
    if(traditionalChinese&&translateUI(message,m)&&translateUI(caption,c))
        return MessageBoxW(hwnd,m,c,flags);
    return MessageBoxA(hwnd,message,caption,flags);
}
