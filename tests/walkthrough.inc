sampleState=318;app=hwnd;ww=WIDTH;hh=HEIGHT;
 click(240,30);click(700,115);snap("trainset.bmp");click(870,115);click(1030,110);click(870,180);snap("dataset.bmp");click(870,232);snap("picked.bmp");
 click(332,32);click(530,115);snap("model.bmp");
 click(427,257);snap("width.bmp");click(880,110);
 emitMouse(WM_LBUTTONDOWN,590,330);emitMouse(WM_MOUSEMOVE,780,330);Sleep(400);emitMouse(WM_LBUTTONUP,780,330);snap("invalid.bmp");click(880,110);
 click(946,170);snap("table.bmp");click(946,170);click(242,170);snap("settings.bmp");click(375,170);click(427,255);snap("reg.bmp");click(1100,110);
 click(100,110);click(245,170);click(254,487);snap("tiny.bmp");
 click(1080,38);click(1080,38);snap("pause.bmp");click(1080,38);while(running&&!hold)SendMessage(hwnd,WM_TIMER,3,0);snap("trained.bmp");
 click(332,30);click(530,110);click(424,30);click(68,451);
 emitMouse(WM_LBUTTONDOWN,100,195);
 for(int i=0;i<=150;i++){emitMouse(WM_MOUSEMOVE,100+i,195+i/12);}
 for(int i=0;i<=165;i++){emitMouse(WM_MOUSEMOVE,250-i*2/3,207+i);}
 emitMouse(WM_LBUTTONUP,140,372);snap("ink.bmp");
 click(268,750);snap("epoch0.bmp");click(328,638);snap("epoch4.bmp");click(1100,750);snap("epoch8.bmp");
 click(410,212);snap("zoom.bmp");click(872,110);click(842,110);snap("compare.bmp");click(1080,110);
 click(949,506);click(1090,506);click(356,506);snap("quant.bmp");click(356,506);click(949,506);click(1090,506);
 click(516,30);snap("trends.bmp");click(1040,160);snap("ranking.bmp");click(142,266);snap("rows.bmp");click(1095,747);snap("final.bmp");click(1050,110);snap("custom.bmp");click(810,109);snap("checks.bmp");click(610,109);snap("port.bmp");click(380,109);snap("paths.bmp");
 click(608,32);click(1000,391);snap("gradient.bmp");click(310,110);click(107,275);snap("bench.bmp");
 click(473,110);click(107,275);while(labBusy)SendMessage(hwnd,WM_TIMER,4,0);snap("matrix.bmp");click(900,110);snap("classes.bmp");
 click(190,446);snap("error.bmp");click(925,442);snap("mask.bmp");click(700,110);snap("int8.bmp");
 click(700,32);seqRng=318;click(230,405);snap("sequence.bmp");
 click(88,405);
 {int strokes[][6]={{150,172,150,350,150,350},{330,172,268,292,392,292},{362,205,362,350,362,350},{462,182,592,182,500,352},{690,180,760,176,700,262},{700,262,770,300,690,352}};
  for(int k=0;k<6;k++){int *q=strokes[k];emitMouse(WM_LBUTTONDOWN,q[0],q[1]);
   for(int t=1;t<=24;t++)emitMouse(WM_MOUSEMOVE,q[0]+(q[2]-q[0])*t/24,q[1]+(q[3]-q[1])*t/24);
   for(int t=1;t<=24;t++)emitMouse(WM_MOUSEMOVE,q[2]+(q[4]-q[2])*t/24,q[3]+(q[5]-q[3])*t/24);
   emitMouse(WM_LBUTTONUP,q[4],q[5]);}}
 snap("sequence-ink.bmp");
 FILE *cm=fopen("confusion.csv","w");if(!cm||!analysisReady)return 4;
 for(int i=0;i<10;i++)for(int j=0;j<10;j++)fprintf(cm,"%d%c",confusion[i][j],j==9?'\n':',');
 fclose(cm);return 0;
