    #define AT(x,y) MAKELPARAM(((x)*(view.right-view.left)+WIDTH-1)/WIDTH+view.left,((y)*(view.bottom-view.top)+HEIGHT-1)/HEIGHT+view.top)
    #define CLICK(x,y) SendMessage(hwnd,WM_LBUTTONDOWN,0,AT(x,y))
    #define VERIFY(cond) do { if(!(cond)) { fprintf(stderr,"Failed check line %d %s\n",__LINE__,#cond); return 2; } } while(0)
    #define FOCUS_AT(cx,cy) do {draw(canvas);focusIndex=0;while(focusIndex<controlCount&&(controls[focusIndex].x!=(cx)||controls[focusIndex].y!=(cy)))focusIndex++;VERIFY(focusIndex<controlCount);} while(0)
    #define KEY(k) SendMessage(hwnd,WM_KEYDOWN,k,0)
    RECT view=viewport(hwnd);
    HDC screen=GetDC(hwnd);
    BITMAPINFO info={0};
    info.bmiHeader.biSize=40;
    info.bmiHeader.biWidth=WIDTH;
    info.bmiHeader.biHeight=-HEIGHT;
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    void *bits;
    HBITMAP pic=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&bits,NULL,0);
    HDC canvas=CreateCompatibleDC(screen);
    SelectObject(canvas,pic);
    #define CAPTURE(name) do { draw(canvas); GdiFlush(); FILE *picOut=fopen(name,"wb"); VERIFY(picOut); fwrite(bits,4,WIDTH*HEIGHT,picOut); fclose(picOut); } while(0)
    CLICK(332,32);VERIFY(page==0 && frameSource==3 && pointsN==400);
    CAPTURE("builder.rgb");
    WCHAR translated[UI_CHARS];
    for(int i=0;i<TERM_COUNT;i++){
        VERIFY(translateUI(translations[i].key,translated));
        VERIFY(!wcscmp(translated,translations[i].value));
    }
    VERIFY(translateUI("Layer 2 / 4",translated)&&!wcscmp(translated,L"層 2 / 4"));
    VERIFY(translateUI("Input ch 5",translated)&&!wcscmp(translated,L"輸入通道 5"));
    VERIFY(!translateUI("PReLU",translated));
    // The test runner uses an isolated temporary directory, never user settings.
    VERIFY(GetFullPathNameW(L"qa-language.ini",MAX_PATH,preferenceFile,NULL)>0);
    CLICK(870,35);VERIFY(traditionalChinese&&audioEnabled&&!dirty&&frameSource==3);
    VERIFY(GetPrivateProfileIntW(L"UI",L"zhTW",0,preferenceFile)==1);
    CAPTURE("zh-builder.rgb");
    FOCUS_AT(LANG_X,18);KEY(VK_RETURN);VERIFY(!traditionalChinese&&audioEnabled);
    VERIFY(GetPrivateProfileIntW(L"UI",L"zhTW",1,preferenceFile)==0);
    preferenceFile[0]=0;
    KEY('L');VERIFY(traditionalChinese);
    SendMessage(hwnd,WM_KEYDOWN,'L',1L<<30);VERIFY(traditionalChinese);
    puts("Language button, keyboard, repeat guard and dynamic text passed.");
    for(int i=0;i<FX_COUNT;i++){
        int len=makeTone(i);VERIFY(len>44&&len<=sizeof waveBank[i]&&!memcmp(waveBank[i],"RIFF",4));
        char out[40];sprintf(out,"cue-%02d.wav",i);FILE *wav=fopen(out,"wb");VERIFY(wav);
        VERIFY(fwrite(waveBank[i],1,len,wav)==(size_t)len);fclose(wav);
    }
    CLICK(792,35);VERIFY(!audioEnabled);KEY('M');VERIFY(audioEnabled);
    printf("Audio: %d procedural WAVs, toggle and M passed. WinMM accepted playback: %d\n",FX_COUNT,played);
    stopCue();
    unsigned detected=localMask;
    for(int i=0;i<FX_COUNT;i++)if(detected&(1u<<i)){
        // Exercise playback without the input-event rate limiter.
        playCue(i);
        if(!played || !(localMask&(1u<<i)))fprintf(stderr,"Audio failure: %s\n",localCues[i]);
        VERIFY(played && (localMask&(1u<<i)));stopCue();
    }
    printf("Local audio mask verified: %03x\n",localMask);
    audioEnabled=0;
    VERIFY(!tableView&&draftOK&&graphMACs()==758592);
    // Finish pending activation/capture changes before simulated dragging.
    MSG q;
    for(int tick=0;tick<15;tick++){
        while(PeekMessageA(&q,NULL,0,0,PM_REMOVE))DispatchMessageA(&q);
        Sleep(20);
    }
    view=viewport(hwnd);
    CLICK(580,330);SendMessage(hwnd,WM_MOUSEMOVE,MK_LBUTTON,AT(780,330));
    VERIFY(drop==1);SendMessage(hwnd,WM_LBUTTONUP,0,AT(780,330));
    VERIFY(selected==1&&draft[0].n==32&&!draftOK);
    CLICK(881,110);VERIFY(draftOK&&!dirty);
    CLICK(580,330);SendMessage(hwnd,WM_LBUTTONUP,0,AT(972,330));VERIFY(!dirty);
    BYTE original[256],shiftKeys[256];VERIFY(GetKeyboardState(original));
    memcpy(shiftKeys,original,256);shiftKeys[VK_SHIFT]=128;
    FOCUS_AT(GRAPH_LEFT,GRAPH_Y);VERIFY(SetKeyboardState(shiftKeys));
    KEY(VK_DOWN);VERIFY(selected==1&&!draftOK);KEY(VK_UP);VERIFY(selected==0&&draftOK);
    VERIFY(SetKeyboardState(original));KEY(VK_RETURN);VERIFY(controls[focusIndex].x==FIELD_X);
    puts("3D selection, MAC count, type constraint, drag, undo and keyboard reorder passed.");
    CLICK(424,32);VERIFY(page==1);
    CAPTURE("live.rgb");
    FOCUS_AT(354,147);KEY(VK_RETURN);VERIFY(layoutView==DETAIL&&selectedTap==4);
    KEY(VK_RIGHT);VERIFY(selectedTap==5);KEY(VK_TAB);
    KEY(VK_RIGHT);KEY(VK_DOWN);VERIFY(selectedPixel==14);
    CLICK(840,456);VERIFY(selectedOut==1);CLICK(850,283);
    VERIFY(selectedPixel==6*13+9);CAPTURE("zoom.rgb");
    KEY(VK_ESCAPE);VERIFY(layoutView==OVERVIEW);
    CLICK(516,181);VERIFY(layoutView==DETAIL&&mapSelected);
    CLICK(90,760);VERIFY(playing);SendMessage(hwnd,WM_TIMER,1,0);
    VERIFY(frameNumber==1&&layoutView==DETAIL);CLICK(95,751);CLICK(1100,755);
    VERIFY(frameNumber==8&&!playing);CLICK(860,110);
    SendMessage(hwnd,WM_RBUTTONDOWN,0,AT(420,219));
    VERIFY(page==6&&labTap==4);CLICK(424,32);
    FOCUS_AT(354,147);KEY(VK_SPACE);KEY(VK_RETURN);VERIFY(page==6&&labTap==4);
    CLICK(424,32);CLICK(390,156);VERIFY(selectedTap==-1);CLICK(580,454);VERIFY(page==6&&labTap==-1);
    CLICK(424,32);
    BYTE initialKeys[256],hotkeys[256];VERIFY(GetKeyboardState(initialKeys));
    memcpy(hotkeys,initialKeys,256);hotkeys[VK_CONTROL]=0x80;VERIFY(SetKeyboardState(hotkeys));
    KEY('5');VERIFY(page==1&&layoutView==COMPARE);
    KEY('6');VERIFY(page==6&&labOpen);KEY('3');VERIFY(page==1&&layoutView==OVERVIEW);
    VERIFY(SetKeyboardState(initialKeys));
    puts("Ctrl+5 compare, Ctrl+6 Lab, Ctrl+3 overview passed.");
    puts("Monitor detail: keyboard grids, direct gradient, bias, zoom and replay passed.");
    CLICK(240,32);CAPTURE("dataset.rgb");VERIFY(page==DATA_PAGE&&browseReady);
    KEY(VK_TAB);KEY(VK_RIGHT);VERIFY(focusIndex==1);KEY(VK_LEFT);KEY(VK_RETURN);
    for(int split=1;split>=0;split--){
        CLICK(650+split*170,115);VERIFY(splitTest==split);
        for(int d=0;d<10;d++)for(int r=0;r<ROWS;r++){
            int id=recordId[r][d];
            VERIFY((split?testLabels:labels)[id]==d);
            for(int k=0;k<r;k++)VERIFY(id!=recordId[k][d]);
        }
        int other=recordId[0][1];
        CLICK(80,175);VERIFY(other==recordId[0][1]);
        CLICK(1040,112);KEY('R');draw(canvas);
        focusIndex=0;
        while(focusIndex<controlCount&&controls[focusIndex].y!=209)focusIndex++;
        VERIFY(focusIndex<controlCount);
        KEY(VK_RIGHT);KEY(VK_DOWN);KEY(VK_RETURN);
        VERIFY(page==1&&chosenDigit==1&&chosenRow==1&&!memcmp(input,split?testImages[recordId[1][1]]:images[recordId[1][1]],784));
        CLICK(240,32);
    }
    CLICK(424,32);CLICK(63,454);FOCUS_AT(LEFT,TOP);
    KEY(VK_RETURN);VERIFY(penMode);KEY(VK_RIGHT);KEY(VK_SPACE);KEY(VK_ESCAPE);
    VERIFY(!penMode&&penX==147&&!example&&ink[140*SIDE+147]);
    CLICK(332,32);
    #define APPLY() CLICK(1060,748)
    #define NODE(i) do {Control nr=nodeRect(i);CLICK(nr.x+12,nr.y+12);SendMessage(hwnd,WM_LBUTTONUP,0,AT(nr.x+12,nr.y+12));}while(0)
    #define INC(i) CLICK(427,257+53*(i))
    #define DEC(i) CLICK(217,257+53*(i))
    #define GROUP(i) CLICK(100+133*(i),171)
    memcpy(refTheta,theta,total*4);
    for(int g=0;g<3;g++){
        GROUP(g);VERIFY(modelGroup==g);
        for(int r=0;r<rowCount[g];r++){
            int f=fields[g][r],before=*fieldValue(f);
            INC(r);VERIFY(*fieldValue(f)!=before);
            DEC(r);VERIFY(*fieldValue(f)==before&&!dirty);
        }
    }
    memcpy(input,testImages[0],784);example=1;sourceInfo[0]=0;
    GROUP(1);CAPTURE("training.rgb");
    FOCUS_AT(FIELD_X,ROW_Y+ROW_H);KEY(VK_RIGHT);VERIFY(draftCfg.v[LR]==2&&V(LR)==1);
    KEY(VK_LEFT);VERIFY(!dirty);
    CLICK(263,327);SendMessage(hwnd,WM_MOUSEMOVE,MK_LBUTTON,AT(399,327));
    SendMessage(hwnd,WM_LBUTTONUP,0,AT(399,327));VERIFY(dragRow==-1&&draftCfg.v[LR]==50);
    CLICK(881,110);VERIFY(!dirty);CLICK(991,110);VERIFY(dirty&&draftCfg.v[LR]==50);
    CLICK(424,32);CLICK(332,32);VERIFY(dirty&&draftCfg.v[LR]==50);
    CLICK(1100,111);VERIFY(!dirty&&!memcmp(refTheta,theta,total*4));
    memcpy(input,testImages[0],784);example=1;sourceInfo[0]=0;
    GROUP(2);INC(0);CAPTURE("regularization.rgb");DEC(0);
    VERIFY(!dirty&&frameSource==3);
    CLICK(530,115);CLICK(424,32);memcpy(input,testImages[0],784);
    puts("Dataset, selectors, drag, keyboard, undo/redo and draft isolation passed.");
    example=1;sourceInfo[0]=0;CLICK(370,506);VERIFY(intMode);CAPTURE("intstudio.rgb");
    VERIFY(qBytes>0&&qBytes<total*4&&classifyNet(input,0)==7);
    CLICK(230,506);VERIFY(!fused);CLICK(230,506);CLICK(370,506);
    // Compare the SSSE3 and signed SSE2 kernels on the same checkpoint.
    unsigned savedCaps=caps;
    intMode=1;
    int qref[128];
    for(int k=0;k<128;k++)qref[k]=classifyNet(testImages[k],0);
    caps&=~1;qDirty=1;
    for(int k=0;k<128;k++)VERIFY(qref[k]==classifyNet(testImages[k],0));
    caps=savedCaps;intMode=0;qDirty=1;
    CLICK(332,32);VERIFY(page==0&&draftN==3);
    FOCUS_AT(FIELD_X,ROW_Y+ROW_H);KEY(VK_RETURN);VERIFY(draft[0].k==5);
    KEY(VK_RETURN);KEY(VK_RETURN);VERIFY(draft[0].k==3);
    CLICK(95,539);VERIFY(draftN==4&&draft[1].k==1);
    CLICK(162,539);VERIFY(draftN==5&&draftOK);
    CLICK(1040,175);VERIFY(firstNode()==0);CLICK(1120,175);VERIFY(firstNode()==3);
    FOCUS_AT(GRAPH_LEFT,GRAPH_Y);KEY(VK_LEFT);VERIFY(selected==2);
    KEY(VK_RIGHT);VERIFY(selected==3);
    CLICK(940,170);VERIFY(tableView);
    NODE(4);VERIFY(selected==4);CLICK(249,539);VERIFY(selected==3);
    CLICK(310,539);VERIFY(selected==4);NODE(3);VERIFY(selected==3);
    INC(0);VERIFY(draft[3].n==48);
    SendMessage(hwnd,WM_RBUTTONDOWN,0,AT(330,257));VERIFY(draft[3].n==32);
    CLICK(395,539);VERIFY(draftN==4);
    CLICK(162,539);VERIFY(draftN==5&&draftOK);
    NODE(0);INC(2);VERIFY(draft[0].pool==0);DEC(2);VERIFY(draft[0].pool==2);
    NODE(3);VERIFY(selected==3);
    CAPTURE("editor.rgb");
    APPLY();VERIFY(specCount==5&&depth==6&&page==0&&!dirty);
    CLICK(424,32);CAPTURE("dense.rgb");
    CLICK(415,220);VERIFY(layoutView==DETAIL&&!isConv(focusLayer));
    CLICK(800,506);VERIFY(inspectInput==25);CAPTURE("densezoom.rgb");CLICK(870,109);
    CLICK(410,220);CLICK(584,453);VERIFY(labTap>=25&&labLayer==focusLayer);CLICK(424,32);
    // Verify deep stacks, multiple dropout masks, signed activations and replay.
    for(int ai=0;ai<6;ai++){
        V(ACT)=ai;V(BS)=16;fused=0;resetNet();timedBatch(60000);
        memcpy(bestW,theta,total*4);
        fused=1;resetNet();timedBatch(60000);
        VERIFY(!memcmp(bestW,theta,total*4));
        intMode=1;int guess=classifyNet(input,0);VERIFY(guess>=0&&guess<10);
        intMode=0;
    }
    CLICK(332,32);
    for(int k=0;k<10;k++)CLICK(162,538);
    CLICK(1040,174);VERIFY(selected<7);
    CAPTURE("deep.rgb");FOCUS_AT(1090,155);KEY(VK_RETURN);VERIFY(selected==7);
    FOCUS_AT(NODE_X,NODE_Y);KEY(VK_UP);VERIFY(selected==6);KEY(VK_DOWN);VERIFY(selected==7);
    VERIFY(draftN==15&&draftOK);APPLY();VERIFY(depth==16);
    V(ACT)=2;resetNet();timedBatch(60000);VERIFY(isfinite(sumCE));
    CLICK(1040,175);NODE(0);INC(2);CLICK(1100,110);VERIFY(page==0&&!dirty);
    CLICK(940,170);VERIFY(!tableView);
    CLICK(100,114);APPLY();VERIFY(!specCount);
    CLICK(95,539);CLICK(95,539);CLICK(162,539);CLICK(162,539);
    APPLY();VERIFY(depth==6&&specCount==5);
    V(EP)=1;V(THREADS)=4;V(OPT)=2;V(LR)=2;V(BS)=64;V(SCHED)=3;
    CLICK(1080,45);VERIFY(running);
    CLICK(865,32);VERIFY(!traditionalChinese&&running&&!hold);
    KEY('L');VERIFY(traditionalChinese&&running&&!hold);CAPTURE("zh-running.rgb");
    while(running)SendMessage(hwnd,WM_TIMER,3,0);
    VERIFY(frameSource==4&&frameLast==1);
    int hfp=scoreNet(1,10000,0);
    intMode=1;int hq=scoreNet(1,10000,0);intMode=0;
    printf("Stack 6: train %.4fs FP32 %d INT8 %d slots %d bytes %d\n",elapsed,hfp,hq,total,qBytes);
    VERIFY(hfp>8500&&hq>8500);
    CLICK(332,32);CLICK(693,115);VERIFY(frameSource==4&&depth==6);
    CLICK(424,32);CLICK(274,755);VERIFY(frameNumber==0);
    CLICK(877,755);VERIFY(frameNumber==1&&scoreNet(1,10000,0)==hfp);
    CLICK(608,32);VERIFY(page==6&&depth==6);
    CLICK(1050,390);VERIFY(probeTrial&&probeN==64&&!memcmp(beforeW,theta,total*4));
    CLICK(300,265);CLICK(122,269);CLICK(111,315);CLICK(310,268);VERIFY(labLayer==1&&labIn==1&&labUnit==1);
    CLICK(305,315);VERIFY(labTap==-1);
    CLICK(120,267);CLICK(120,267);VERIFY(labLayer==3&&!isConv(labLayer));
    CLICK(120,315);VERIFY(tapBase==25);CLICK(57,373);VERIFY(labTap==25);
    CLICK(122,267);CLICK(122,267);VERIFY(labLayer==5&&unitCount()==10);
    CLICK(122,267);CLICK(60,377);CAPTURE("gradient.rgb");
    CLICK(315,110);CLICK(120,275);VERIFY(benchmarkReady);
    VERIFY(experiment.scalarUs>0&&experiment.sseUs>0&&benchN==64);
    printf("Layer error %g update error %g\n",experiment.mapDifference,experiment.updateDifference);
    VERIFY(experiment.mapDifference==0&&experiment.updateDifference==0&&!memcmp(beforeW,theta,total*4));
    printf("Six-layer scalar/SSE us: %.3f / %.3f ; batch ms: %.3f / %.3f\n",experiment.fullScalarUs,experiment.fullSseUs,experiment.trainScalarMs,experiment.trainSseMs);
    CAPTURE("benchmark.rgb");
    CLICK(473,110);CLICK(96,274);VERIFY(labBusy);
    while(labBusy)SendMessage(hwnd,WM_TIMER,4,0);
    VERIFY(analysisReady&&caseIndex>=0&&actualDigit!=outputDigit);
    VERIFY(experiment.fpHits==hfp&&experiment.int8Hits==hq);
    int nTest=0,diag=0;
    for(int a=0;a<10;a++)for(int b=0;b<10;b++){nTest+=confusion[a][b];if(a==b)diag+=confusion[a][b];}
    VERIFY(nTest==10000&&diag==hfp);
    CLICK(705,651);FOCUS_AT(849,370);KEY(VK_RETURN);VERIFY(maskMode);
    int oldMask=maskX;KEY(VK_LEFT);VERIFY(maskX==oldMask-1);KEY(VK_ESCAPE);
    CLICK(925,442);CAPTURE("confusion.rgb");CLICK(918,647);VERIFY(maskX<0&&!memcmp(originalScores,maskedScores,sizeof originalScores));
    CLICK(115,371);VERIFY(actualDigit==0&&outputDigit==0);
    CLICK(710,110);VERIFY(labTab==LAB_INT8);CAPTURE("int8.rgb");
    FOCUS_AT(836,98);KEY(VK_RETURN);VERIFY(labTab==LAB_CLASSES);CAPTURE("classes.rgb");
    FOCUS_AT(40,351+39*3);KEY(VK_RETURN);VERIFY(labTab==LAB_ERRORS&&actualDigit==3&&caseIndex>=0);
    for(int j=0;j<10;j++)if(j!=3)VERIFY(confusion[3][j]<=confusion[3][outputDigit]);
    puts("Class metrics drill-down passed.");
    CLICK(424,32);CLICK(274,755);VERIFY(!analysisReady&&!benchmarkReady&&!probeN);
    puts("Custom six-layer Lab timings, gradients, confusion, mask and INT8 passed.");
    CLICK(332,32);CLICK(530,115);CLICK(424,32);
    VERIFY(frameSource==3&&depth==4);
    CLICK(332,32);CLICK(240,115);APPLY();VERIFY(V(C1)==8&&V(C2)==16);
    CLICK(360,115);APPLY();VERIFY(V(C1)==16&&V(C2)==32);
    CLICK(1080,40);VERIFY(running);
    CLICK(920,40);VERIFY(!running);
    CLICK(332,32);CLICK(530,115);CLICK(424,32);
    puts("Stack editing, 16-layer update, 6-layer training/reload, fusion and INT8 OK");
    CLICK(265,755);VERIFY(frameNumber==0);CLICK(1100,755);VERIFY(frameNumber==8);
    VERIFY(classifyNet(input,0)==7);
    CLICK(493,507);VERIFY(focusLayer==1);CLICK(645,509);VERIFY(offsetMap==4);
    CLICK(813,502);VERIFY(inspectInput==1);
    CLICK(953,501);CLICK(1100,501);VERIFY(fixedScale&&ranked);CAPTURE("ranked.rgb");
    CLICK(953,501);CLICK(1100,501);
    CLICK(420,219);VERIFY(page==1&&layoutView==DETAIL&&selectedOut==0&&selectedTap==4);
    CLICK(590,455);VERIFY(page==6&&labLayer==1&&labUnit==4&&labTap==4&&labIn==1);
    CLICK(424,32);CLICK(521,229);VERIFY(page==1&&layoutView==DETAIL&&mapSelected&&inspectInput==1&&focusLayer==1&&offsetMap==4);
    CLICK(334,631);VERIFY(frameNumber==4&&inspectInput==1);
    CLICK(1154,621);VERIFY(frameNumber==8);
    VERIFY(layoutView==DETAIL);CLICK(860,110);VERIFY(layoutView==OVERVIEW);
    FOCUS_AT(1040,490);KEY(VK_RETURN);VERIFY(ranked);KEY(VK_RETURN);VERIFY(!ranked);
    puts("Monitor charts, input slice, in-place zoom, parameter link, scale and ranking passed.");
    CLICK(100,509);VERIFY(modeNet==1);
    CLICK(100,509);VERIFY(modeNet==2);
    CLICK(100,509);VERIFY(modeNet==0);
    CLICK(223,452);VERIFY(example);
    CLICK(69,452);VERIFY(!example);
    CLICK(516,32);VERIFY(charts&&!customTable);CAPTURE("trends.rgb");
    CLICK(1040,160);VERIFY(customTable==5);CAPTURE("ranking.rgb");
    VERIFY(trialCount==26);for(int t=1;t<trialCount;t++)VERIFY(trials[t-1].run.hits>=trials[t].run.hits);printf("Ranked %d trials, best %s %d of 2000\n",trialCount,trials[0].run.name,trials[0].run.hits);
    FOCUS_AT(40,248);KEY(VK_RETURN);VERIFY(!charts&&!customTable&&highlightRow==trials[0].index);
    CLICK(130,110);VERIFY(charts);
    CLICK(1050,110);VERIFY(customTable==1);CAPTURE("customtrend.rgb");
    CLICK(1050,110);FOCUS_AT(40,93);KEY(VK_RETURN);VERIFY(!charts);
    CAPTURE("results.rgb");CLICK(1100,750);CAPTURE("final.rgb");
    CLICK(810,109);VERIFY(customTable==2);CAPTURE("checks.rgb");
    CLICK(610,109);VERIFY(customTable==3);CAPTURE("port.rgb");
    CLICK(380,109);VERIFY(customTable==4);CAPTURE("paths.rgb");
    CLICK(1050,110);VERIFY(customTable==0);
    CLICK(1050,110);VERIFY(customTable==1);
    CLICK(1050,110);VERIFY(customTable==0);
    pageRow=0;draw(canvas);CLICK(930,743);VERIFY(pageRow==13);
    CLICK(770,743);VERIFY(pageRow==0);
    CLICK(332,32);CLICK(100,114);APPLY();VERIFY(V(C1)==4);
    INC(0);VERIFY(draft[0].n==8);DEC(0);VERIFY(!dirty);
    V(EP)=1;CLICK(1080,45);VERIFY(running);
    SendMessage(hwnd,WM_TIMER,3,0);
    CLICK(530,211);VERIFY(layoutView==DETAIL&&running);CLICK(1080,40);VERIFY(hold&&seen);CLICK(855,110);CAPTURE("paused.rgb");CLICK(1080,40);
    while(running) SendMessage(hwnd,WM_TIMER,3,0);
    VERIFY(frameSource==4&&frameLast==1&&hitN>40000);
    memcpy(input,testImages[0],784);example=1;CAPTURE("custom.rgb");
    CLICK(332,32);CLICK(692,117);VERIFY(frameSource==4 && pointsN==50);CLICK(424,32);CLICK(855,110);VERIFY(page==1&&layoutView==COMPARE);
    CLICK(90,762);VERIFY(playing);SendMessage(hwnd,WM_TIMER,1,0);VERIFY(frameNumber==1&&!playing);
    CLICK(424,32);CLICK(95,754);VERIFY(playing);CLICK(95,754);VERIFY(!playing);
    puts("Studio replay, custom train, pause, resume and reload OK");
    // Exercise the holdout path on Tiny and simulate two non-improving rounds.
    cfg=presets[0];V(EP)=4;V(STOP)=2;V(SCHED)=5;
    resetNet();validN=validHits=0;
    while(seen<55000)timedBatch(55000);
    while(validN<5000)validateSlice();
    VERIFY(bestN==1 && validHits>4000 && !finishEpoch());
    extern void validation(int);
    validation(validHits);VERIFY(!finishEpoch());
    validation(validHits);VERIFY(finishEpoch() && !memcmp(theta,bestW,total*4));
    puts("Holdout scoring, plateau and checkpoint restore passed.");

    CLICK(332,32);CLICK(530,115);CLICK(424,32);CLICK(850,114);
    CLICK(65,453);CLICK(96,200);
    SendMessage(hwnd,WM_MOUSEMOVE,MK_LBUTTON,AT(250,200));
    SendMessage(hwnd,WM_LBUTTONUP,0,AT(143,368));
    VERIFY(classifyNet(input,0)==7);
    for(int e=0;e<=8;e++){CLICK(265+103*e,760);VERIFY(frameNumber==e);}
    CAPTURE("compare.rgb");
    CLICK(819,475);VERIFY(layoutView==DETAIL&&selectedOut==3);KEY(VK_ESCAPE);
    VERIFY(layoutView==COMPARE);
    CLICK(520,690);CLICK(643,690);CLICK(820,690);VERIFY(focusLayer==1&&offsetMap==4&&inspectInput==1);
    CLICK(608,32);CLICK(470,110);CLICK(100,275);VERIFY(labBusy);
    SendMessage(hwnd,WM_TIMER,4,0);VERIFY(evalAt==64);
    CLICK(100,275);VERIFY(!labBusy&&!analysisReady);
    CLICK(100,110);SetWindowTextA(seedEditor,"777");CLICK(1050,442);
    VERIFY(running&&hold&&seen==64&&probeN==64&&netSeed==777);
    CLICK(1050,390);VERIFY(probeTrial&&seen==64);
    memcpy(refTheta,afterW,total*4);CLICK(1050,442);
    VERIFY(seen==128&&!probeTrial&&!memcmp(theta,refTheta,total*4));
    CLICK(1080,40);VERIFY(!hold);CLICK(920,40);VERIFY(!running);
    puts("Paused Adam preview and actual step match exactly.");
    CLICK(332,32);CLICK(100,114);APPLY();CLICK(608,32);
    CLICK(1050,390);VERIFY(probeN==50);
    for(int i=0;i<total;i++)VERIFY(fabsf(beforeW[i]-probeRate*sumGrad[i]/50-afterW[i])<1e-6);
    CLICK(332,32);V(ACT)=2;resetNet();CLICK(608,32);
    CLICK(101,650);VERIFY(labTap==-2&&tapSlot(labTap)==layers[0].alpha);
    CLICK(1050,390);VERIFY(probeN==50&&isfinite(sumGrad[tapSlot(labTap)]));
    puts("SGD, bias, PReLU and dense gradient inspection passed.");
    CLICK(332,32);CLICK(110,115);INC(1);APPLY();CLICK(424,32);
    VERIFY(layers[0].k==5);CAPTURE("kernel5.rgb");
    SendMessage(hwnd,WM_MOUSEMOVE,0,AT(476,269));VERIFY(hoverPanel==0&&hoverTap==24);
    CAPTURE("hover5.rgb");
    CLICK(476,269);VERIFY(layoutView==DETAIL&&selectedTap==24);
    CAPTURE("zoom5.rgb");CLICK(582,454);VERIFY(page==6&&labTap==24);
    CLICK(332,32);CLICK(360,115);INC(0);INC(0);
    VERIFY(dirty&&!draftOK);memcpy(refTheta,theta,total*4);
    APPLY();CLICK(1070,38);VERIFY(!running&&!memcmp(refTheta,theta,total*4));CAPTURE("invalid.rgb");
    VERIFY(SetKeyboardState(hotkeys));KEY('Z');VERIFY(draftOK);KEY('Y');VERIFY(!draftOK);
    VERIFY(SetKeyboardState(initialKeys));
    CLICK(1100,110);CLICK(100,114);GROUP(1);INC(4);CLICK(1080,40);
    VERIFY(running&&page==1&&!dirty&&V(EP)==20);CLICK(920,40);VERIFY(!running);
    puts("Invalid draft guard, Ctrl+Z/Y and Apply + train passed.");
    // Sequence page: tab, synthetic sample, drawing and clear.
    CLICK(700,32);VERIFY(page==SEQ_PAGE&&seqReady());
    CLICK(230,405);VERIFY(seqSampleMode&&seqHasResult&&seqTruthN>0);
    SendMessage(hwnd,WM_LBUTTONDOWN,0,AT(300,190));
    SendMessage(hwnd,WM_MOUSEMOVE,MK_LBUTTON,AT(300,340));
    SendMessage(hwnd,WM_LBUTTONUP,0,AT(300,345));
    VERIFY(!seqSampleMode&&seqPtN>0&&seqHasResult&&!seqDrawing);
    int savedPoints=seqPtN;
    KEY('L');VERIFY(!traditionalChinese&&seqPtN==savedPoints&&seqHasResult);
    CLICK(870,35);VERIFY(traditionalChinese&&seqPtN==savedPoints&&seqHasResult);
    CLICK(88,405);VERIFY(!seqPtN&&!seqHasResult);
    VERIFY(SetKeyboardState(hotkeys));KEY('1');VERIFY(page==DATA_PAGE);KEY('7');VERIFY(page==SEQ_PAGE);
    VERIFY(SetKeyboardState(initialKeys));
    KEY('R');VERIFY(seqSampleMode&&seqHasResult);
    CAPTURE("zh-sequence.rgb");
    KEY('L');VERIFY(!traditionalChinese&&seqSampleMode);
    KEY('C');VERIFY(!seqHasResult&&!seqSampleMode);
    puts("Sequence sample, drawing, Ctrl+7, R and C passed.");
    return 0;
