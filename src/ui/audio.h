// Original procedural earcons. Static WAV storage remains valid for async WinMM.
#include <mmsystem.h>
enum { FX_TICK, FX_PAGE, FX_SLIDE, FX_INK, FX_OPEN, FX_START, FX_PAUSE,
       FX_CANCEL, FX_INVALID, FX_DONE, FX_EPOCH, FX_COUNT, FX_HZ=22050 };
typedef struct { int ms; double base,end,echo; } Tone;
static const Tone tones[FX_COUNT]={
    {32,1280,690,0},{107,340,720,1050},{47,620,880,0},
    {87,930,540,1170},{107,480,980,1480},{215,164,492,984},
    {112,810,405,305},{144,392,110,196},{174,190,145,213},
    {305,440,660,1320},{74,550,825,0}
};
static unsigned char waveBank[FX_COUNT][44+FX_HZ];
static int audioEnabled=1,audioBusy,played;
static void writeLE(unsigned char *p,unsigned x,int n){
    for(int j=0;j<n;j++)p[j]=(unsigned char)(x>>(8*j));
}
static int makeTone(int id){
    Tone t=tones[id];int n=t.ms*FX_HZ/1000;
    unsigned char *p=waveBank[id];
    memcpy(p,"RIFF",4);writeLE(p+4,36+2*n,4);memcpy(p+8,"WAVEfmt ",8);
    writeLE(p+16,16,4);writeLE(p+20,1,2);writeLE(p+22,1,2);
    writeLE(p+24,FX_HZ,4);writeLE(p+28,2*FX_HZ,4);writeLE(p+32,2,2);
    writeLE(p+34,16,2);memcpy(p+36,"data",4);writeLE(p+40,2*n,4);
    unsigned noise=97+id;
    double phase=0;
    for(int i=0;i<n;i++){
        double u=(double)i/n,sec=(double)i/FX_HZ;
        double f=t.base+(t.end-t.base)*(1-(1-u)*(1-u));
        phase+=6.283185307*f/FX_HZ;
        noise=noise*1664525u+1013904223u;
        double env=fmin(1.,sec*520)*(1-u)*(1-u);
        double v=env*(sin(phase+.5*sin(phase*2.01))+.13*sin(phase*3.02)
                   +.25*((noise>>16)/32768.-1)*exp(-sec*430));
        if(t.echo&&u>.38){
            double k=(u-.38)/.62;
            v+=.48*sin(6.283185307*t.echo*(u-.38)*n/FX_HZ)*sin(3.14159265*k)*(1-k);
        }
        writeLE(p+44+2*i,(unsigned)(int)(5100*v),2);
    }
    return 44+2*n;
}
static void stopCue(void){
    if(played)PlaySoundA(NULL,NULL,0);
    played=0;
}
// Optional local PCM cues. Files are never added to release packages.
static const char *const localCues[FX_COUNT]={
    "local-audio/click.wav","local-audio/page.wav","local-audio/slider.wav",
    "local-audio/ink.wav","local-audio/open.wav","local-audio/start.wav",
    "local-audio/pause.wav","local-audio/cancel.wav","local-audio/invalid.wav",
    "local-audio/done.wav","local-audio/epoch.wav"
};
static unsigned localMask;
static void prepareCues(void){
    for(int i=0;i<FX_COUNT;i++){
        makeTone(i);
        if(GetFileAttributesA(localCues[i])!=INVALID_FILE_ATTRIBUTES)localMask|=1u<<i;
    }
}
static void playCue(int id);
static void cue(int id){
    static ULONGLONG last;ULONGLONG now=GetTickCount64();
    if(!audioEnabled||audioBusy||labBusy)return;
    if((id==FX_TICK||id==FX_SLIDE)&&now-last<65)return;
    last=now;
    playCue(id);
}
static void playCue(int id){
    if(localMask&(1u<<id)){
        played=PlaySoundA(localCues[id],NULL,SND_ASYNC|SND_FILENAME|SND_NODEFAULT);
        if(played)return;
        localMask&=~(1u<<id);
    }
    played=PlaySoundA((LPCSTR)waveBank[id],NULL,SND_ASYNC|SND_MEMORY|SND_NODEFAULT);
}
static void toggleAudio(HWND hwnd){
    audioEnabled=!audioEnabled;
    if(audioEnabled)cue(FX_OPEN);else stopCue();
    InvalidateRect(hwnd,NULL,FALSE);
}
