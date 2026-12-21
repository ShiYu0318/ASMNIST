// Render recorded timings only. Measurements are taken by "compare" with
// the graphics loop stopped. Median time excludes INT8 preparation.
static double trainingSeconds(const char *path){
 FILE *f=fopen(path,"r");double result=0;char line[240];
 if(f){
  while(fgets(line,sizeof line,f))
   if(sscanf(line,"Final,%*d,%*d,%*d,%*f,%*f,%*d,%lf",&result)==1)break;
  fclose(f);
 }
 return result;
}
static void pathsView(HDC dc){
 double t[4][3]={{0}},med[4],slow=0;
 int hits[4]={0},bytes[4]={0},change[4]={0},peak=0;
 char line[256];FILE *f=fopen("models/paths.csv","r");
 if(f){
  int r,p,q,h,n,b,d;double dt;
  while(fgets(line,sizeof line,f)){
   if(sscanf(line,"%d,%d,%d,%d,%d,%lf,%d,%d",&r,&p,&q,&h,&n,&dt,&b,&d)!=8||
      (unsigned)r>=3||(unsigned)p>1||(unsigned)q>1||n!=10000||!isfinite(dt)||dt<=0||b<1)continue;
   int i=p+2*q;
   t[i][r]=dt;hits[i]=h;bytes[i]=b;change[i]=d;peak=max(peak,b);
  }
  fclose(f);
 }
 box(dc,40,137,1120,644,paper);
 label(dc,40,159,heading,inkColor,"Studio checkpoint    /    Standard inference");
 label(dc,40,195,normal,muted,"MNIST test set    10,000 images    /    median of three runs    /    weight packing excluded");
 for(int i=0;i<4;i++){
  if(!t[i][0]||!t[i][1]||!t[i][2]){
   label(dc,40,263,normal,rust,"Run ASMNIST.exe compare to record all four paths.");return;
  }
  double a=t[i][0],b=t[i][1],c=t[i][2];
  med[i]=max(min(a,b),min(max(a,b),c));slow=fmax(slow,med[i]);
 }
 int x[]={40,180,348,476,620,920};
 const char *h[]={"Numeric precision","Conv + pool","Accuracy","Changed","Time per image","Parameter bytes"};
 for(int j=0;j<6;j++)label(dc,x[j],251,small,muted,h[j]);
 for(int i=0;i<4;i++){
  int y=300+i*73;COLORREF color=i>=2?RGB(192,154,245):blue;
  box(dc,40,y-15,1120,1,grid);
  label(dc,x[0],y,value,color,i>=2?"INT8":"FP32");
  label(dc,x[1],y+3,normal,inkColor,i&1?"Fused":"Separate");
  sprintf(line,"%.2f%%",hits[i]/100.);label(dc,x[2],y+3,normal,inkColor,line);
  sprintf(line,"%d",change[i]);label(dc,x[3],y+3,normal,inkColor,line);
  sprintf(line,"%.2f us",med[i]*100);label(dc,x[4],y,normal,inkColor,line);
  sprintf(line,"%d B",bytes[i]);label(dc,x[5],y,normal,inkColor,line);
  box(dc,x[4],y+30,245,5,grid);box(dc,x[4],y+30,(int)(245*med[i]/slow),5,color);
  box(dc,x[5],y+30,216,5,grid);box(dc,x[5],y+30,(int)(216.*bytes[i]/peak),5,color);
 }
 double sep=trainingSeconds("models/reference.csv"),joint=trainingSeconds("models/study.csv");
 label(dc,40,608,heading,inkColor,"Training    /    FP32");
 if(sep>0&&joint>0){
  sprintf(line,"Separate    %.2f s        Fused    %.2f s        Ratio    %.2fx",sep,joint,sep/joint);
  label(dc,40,651,value,blue,line);
 }
 label(dc,40,714,small,muted,"Changed = predicted classes differing from separate FP32.   Parameter bytes exclude scratch memory and the source checkpoint.");
 label(dc,40,747,small,muted,"INT8 uses signed weights and INT32 accumulation.   Bias, scales, nonlinear functions and softmax remain FP32.");
}
