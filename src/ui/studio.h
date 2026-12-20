#include "editor.h"
#include "model.h"
extern float displayQ(const Layer*,int,int);
#include "pathview.h"
#include "trends.h"
static int rowsTotal;
static void resultsView(HDC dc){
 button(dc,92,40,93,248,customTable>=2?"Study charts":charts?"View data table":"View charts",1);
 button(dc,96,957,93,203,customTable?"Study log":"Custom log",1);
 button(dc,97,729,93,206,"Kernel checks",1);
 button(dc,98,512,93,206,"MASM comparison",1);
 button(dc,99,304,93,196,"FP32 / INT8",1);
 if(customTable==5){validationView(dc);return;}
 if(customTable<2&&charts){trendsView(dc);return;}
 label(dc,40,143,normal,muted,customTable?"Custom run: 60k train, or 55k train + 5k validation with early stopping / plateau.":"Validation: first 6,000 train, last 2,000 held out.   Test: all 60,000 train, 10,000 official test.");
 label(dc,40,173,small,muted,"Cumulative train time excludes scoring.   Loss is unsmoothed cross entropy.   FullTrain has no evaluation.");
 const int xx[]={40,190,300,420,565,690,835,960,1070};
 const char *heads[]={"Run","Split","Epoch","Train CE","Train %","Eval %","Train s","Eval ms","Slots"};
 for(int j=0;j<9;j++)label(dc,xx[j],216,small,muted,heads[j]);
 if(customTable==4){pathsView(dc);return;}
 if(customTable>=2){
  box(dc,40,138,1120,110,paper);
  label(dc,40,152,normal,muted,"Reference run   /   x86 under Wine   /   identical inputs, single CPU environment");
  FILE *report=fopen(customTable==3?"models/port.txt":"models/checks.txt","r");char row[160];
  if(!report){label(dc,40,218,normal,muted,"No report available");return;}
  for(int j=0;j<19&&fgets(row,sizeof row,report);j++){
   row[strcspn(row,"\r\n")]=0;
   int y=204+30*j;
   if(customTable==3&&strchr(row,'|')){
    const int colX[]={40,280,471,662,855,1020};
    int header=j==1||j==9;
    if(header)box(dc,40,y-5,1120,1,grid);
    char *cell=row;
    for(int c=0;c<6&&cell;c++){
     char *end=strchr(cell,'|');if(end)*end=0;
     label(dc,colX[c],y,header?small:normal,header?muted:c==3?blue:inkColor,cell);
     cell=end?end+1:NULL;
    }
   }else label(dc,40,y,normal,customTable==3?(j==0||j==8?blue:muted):(j%2?inkColor:blue),row);
  }
  fclose(report);return;
 }
 FILE *f=fopen(customTable?"models/custom.csv":"models/study.csv","r");rowsTotal=0;
 char line[256],name[32],s[9][48];
 if(f){
  while(fgets(line,sizeof line,f)){
   LogRow record;if(!parseLog(line,&record))continue;
   int n=record.n,m=record.m,e=record.epoch,h=record.hits,slots=record.slots;
   double ce=record.ce,p=record.acc,t=record.seconds,dt=record.eval;
   strcpy(name,record.name);
   int row=rowsTotal++-pageRow;if(row<0||row>=13)continue;
   int y=251+row*34;if(pageRow+row==highlightRow)box(dc,40,y-7,1120,33,mix(paper,blue,.16f));box(dc,40,y-8,1120,1,grid);
   strcpy(s[0],name);strcpy(s[1],!m?"Train":n==60000?"Test":"Val");
   sprintf(s[2],"%d",e);sprintf(s[3],"%.4f",ce);sprintf(s[4],"%.2f",p);
   if(m)sprintf(s[5],"%.2f",100.*h/m);else strcpy(s[5],"--");
   sprintf(s[6],"%.3f",t);sprintf(s[7],"%.1f",1000*dt);sprintf(s[8],"%d",slots);
   if(customTable){strcpy(s[7],"--");strcpy(s[8],"--");}
   for(int j=0;j<9;j++)label(dc,xx[j],y,normal,j==5?blue:j==3?rust:inkColor,s[j]);
  }
  fclose(f);
 }
 sprintf(line,"%d runs / epochs    |    rows %d - %d",rowsTotal,pageRow+1,min(pageRow+13,rowsTotal));
 label(dc,40,736,normal,muted,rowsTotal?line:customTable?"Complete a Studio training run first.":"Run ASMNIST.exe study to populate this table.");
 button(dc,93,705,728,145,"Previous",pageRow>0);button(dc,94,860,728,145,"Next",pageRow+13<rowsTotal);
 button(dc,95,1015,728,145,"Final test",rowsTotal>0);
}
static void studioView(HDC dc){
 if(page==0)buildView(dc);else resultsView(dc);
}
