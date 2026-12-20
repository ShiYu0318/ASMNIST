sampleState=318;app=hwnd;ww=WIDTH;hh=HEIGHT;
 click(246,30);click(700,115);snap("trainset.bmp");click(870,115);click(1030,110);click(870,180);snap("dataset.bmp");click(870,232);snap("picked.bmp");
 click(362,32);click(530,115);snap("model.bmp");
 click(427,257);snap("width.bmp");click(880,110);
 emitMouse(WM_LBUTTONDOWN,590,330);emitMouse(WM_MOUSEMOVE,780,330);Sleep(400);emitMouse(WM_LBUTTONUP,780,330);snap("invalid.bmp");click(880,110);
 click(946,170);snap("table.bmp");click(946,170);click(242,170);snap("settings.bmp");click(375,170);click(427,255);snap("reg.bmp");click(1100,110);
 click(100,110);click(245,170);click(254,487);snap("tiny.bmp");
 click(1080,38);click(1080,38);snap("pause.bmp");click(1080,38);while(running&&!hold)SendMessage(hwnd,WM_TIMER,3,0);snap("trained.bmp");
 click(360,30);click(530,110);click(471,30);click(68,451);
 emitMouse(WM_LBUTTONDOWN,100,195);
 for(int i=0;i<=150;i++){emitMouse(WM_MOUSEMOVE,100+i,195+i/12);}
 for(int i=0;i<=165;i++){emitMouse(WM_MOUSEMOVE,250-i*2/3,207+i);}
 emitMouse(WM_LBUTTONUP,140,372);snap("ink.bmp");
 click(268,750);snap("epoch0.bmp");click(328,638);snap("epoch4.bmp");click(1100,750);snap("epoch8.bmp");
 click(410,212);snap("zoom.bmp");click(872,110);click(842,110);snap("compare.bmp");click(1080,110);
 click(949,506);click(1090,506);click(356,506);snap("quant.bmp");click(356,506);click(949,506);click(1090,506);
 click(578,30);snap("trends.bmp");click(1040,160);snap("ranking.bmp");click(142,266);snap("rows.bmp");click(1095,747);snap("final.bmp");click(1050,110);snap("custom.bmp");click(810,109);snap("checks.bmp");click(610,109);snap("port.bmp");click(380,109);snap("paths.bmp");
 click(686,32);click(1000,391);snap("gradient.bmp");click(310,110);click(107,275);snap("bench.bmp");
 click(473,110);click(107,275);while(labBusy)SendMessage(hwnd,WM_TIMER,4,0);snap("matrix.bmp");click(900,110);snap("classes.bmp");
 click(190,446);snap("error.bmp");click(925,442);snap("mask.bmp");click(700,110);snap("int8.bmp");
 FILE *cm=fopen("confusion.csv","w");if(!cm||!analysisReady)return 4;
 for(int i=0;i<10;i++)for(int j=0;j<10;j++)fprintf(cm,"%d%c",confusion[i][j],j==9?'\n':',');
 fclose(cm);return 0;
