// Layers are edited in a draft. The assembly layout pass validates dimensions,
// activation arena and parameter capacity without touching the active weights.
static Spec draft[MAXDEPTH],savedSpecs[MAXDEPTH];
static Layer shape[MAXDEPTH];
static int draftN,selected,draftOK,draftSlots,failedAt;
static int validSpecs(Spec *s,int n){
 int dense=0;
 if(n<1||n>=MAXDEPTH)return 0;
 for(int i=0;i<n;i++){
  if(s[i].n<4||s[i].n>128||s[i].n%4||(unsigned)s[i].pool>2)return 0;
  if(!s[i].k){if(s[i].pool)return 0;dense=1;}
  else if(dense||(s[i].k!=1&&s[i].k!=3&&s[i].k!=5))return 0;
 }
 return 1;
}

enum { LAYERS, TRAINING, REGULARIZATION, PAGE_ROWS=7, HISTORY_LIMIT=20 };
enum { WIDTH_FIELD=NSET, KERNEL_FIELD, POOL_FIELD };
static Config draftCfg;
static int modelGroup,dirty,dragRow=-1;
static const int fields[3][8]={
    {WIDTH_FIELD,KERNEL_FIELD,POOL_FIELD,ACT,INIT},
    {OPT,LR,SCHED,BS,EP,STOP,THREADS,VEC},
    {AUG,DROP,REG,SMOOTH,CLIP}
};
static const int rowCount[]={5,8,5};
static const Option layerOptions[]={
    {"Width",10,{4,8,12,16,24,32,48,64,96,128}},
    {"Kernel",3,{1,3,5},{"1 x 1","3 x 3","5 x 5"}},
    {"Pooling",3,{0,1,2},{"None","Mean","Max"}}
};
static const Option *fieldOption(int f){return f<NSET?options+f:layerOptions+(f-NSET);}
static int fieldEnabled(int f){
    if(running)return 0;
    if(f==KERNEL_FIELD||f==POOL_FIELD)return draft[selected].k!=0;
    if(f==DROP){
        for(int i=0;i<draftN;i++)if(!draft[i].k)return 1;
        return 0;
    }
    return 1;
}
static int *fieldValue(int f){
    if(f<NSET)return &draftCfg.v[f];
    return f==WIDTH_FIELD?&draft[selected].n:f==KERNEL_FIELD?&draft[selected].k:&draft[selected].pool;
}
static int fieldIndex(int f){
    const Option *o=fieldOption(f);
    for(int i=0;i<o->count;i++)if(o->val[i]==*fieldValue(f))return i;
    return -1;
}
typedef struct {Config config;int n,index,group;Spec stack[MAXDEPTH];} Revision;
static Revision revisions[HISTORY_LIMIT];
static int cursorRev,lastRev;
static int presetLayers(Config c,Spec *out){
    int n=0;
    for(int i=0;i<2;i++)if(c.v[i])out[n++]=(Spec){c.v[i],c.v[K1+i],c.v[P1+i]};
    if(c.v[FC])out[n++]=(Spec){c.v[FC],0,0};
    return n;
}
static int matchesPresetShape(Config c){
    Spec plan[3];int n=presetLayers(c,plan);
    return n==draftN&&!memcmp(plan,draft,n*sizeof(Spec));
}
static void inspectDraft(void){
    Config base=cfg;
    int old=specCount,packedDirty=qDirty;
    memcpy(savedSpecs,specs,old*sizeof(Spec));
    cfg=draftCfg;memcpy(specs,draft,draftN*sizeof(Spec));specCount=draftN;
    draftOK=layout();failedAt=depth;draftSlots=total;
    memcpy(shape,layers,depth*sizeof(Layer));
    cfg=base;specCount=old;memcpy(specs,savedSpecs,old*sizeof(Spec));layout();qDirty=packedDirty;
    dirty=memcmp(&cfg,&draftCfg,sizeof cfg)!=0||
        (specCount?(specCount!=draftN||memcmp(specs,draft,draftN*sizeof(Spec))):!matchesPresetShape(cfg));
}
static void saveRevision(int first){
    if(first)cursorRev=0;
    else if(cursorRev+1==HISTORY_LIMIT)
        memmove(revisions,revisions+1,(HISTORY_LIMIT-1)*sizeof(Revision));
    else cursorRev++;
    lastRev=cursorRev;
    Revision *r=&revisions[cursorRev];
    r->config=draftCfg;r->n=draftN;r->index=selected;r->group=modelGroup;
    memcpy(r->stack,draft,draftN*sizeof(Spec));
    inspectDraft();
}
static void restoreRevision(int dir){
    int next=cursorRev+dir;
    if(running||next<0||next>lastRev)return;
    Revision *r=&revisions[cursorRev=next];
    draftCfg=r->config;draftN=r->n;selected=r->index;modelGroup=r->group;
    memcpy(draft,r->stack,draftN*sizeof(Spec));
    inspectDraft();
}
static void beginModel(void){
    draftCfg=cfg;
    if(specCount){draftN=specCount;memcpy(draft,specs,draftN*sizeof(Spec));}
    else draftN=presetLayers(cfg,draft);
    selected=0;modelGroup=LAYERS;saveRevision(1);
}
static void applyModel(void){
    if(!dirty||!draftOK||running)return;
    cfg=draftCfg;specCount=matchesPresetShape(cfg)?0:draftN;
    memcpy(specs,draft,specCount*sizeof(Spec));
    invalidateLab();resetNet();pointsN=frameSource=offsetMap=0;eta=0;
    focusLayer=selected;strcpy(statusNet,"Model initialized");saveRevision(1);
}
static void markLocation(void){
    revisions[cursorRev].index=selected;revisions[cursorRev].group=modelGroup;
}
static void setField(int f,int index,int merge){
    const Option *o=fieldOption(f);
    if(!fieldEnabled(f)||index<0||index>=o->count||o->val[index]==*fieldValue(f))return;
    if(!merge)markLocation();
    *fieldValue(f)=o->val[index];
    if(merge)cursorRev--;
    saveRevision(0);
}
static void cycleRow(int row,int dir){
    int f=fields[modelGroup][row],i=fieldIndex(f),n=fieldOption(f)->count;
    if(i<0)i=dir>0?-1:0;
    setField(f,(i+n+dir)%n,0);
}
static int canEdit(int action){
    if(running)return 0;
    if(action<2)return draftN<MAXDEPTH-1;
    if(action==4)return draftN>1;
    int other=selected+(action==2?-1:1);
    return other>=0&&other<draftN&&!!draft[other].k==!!draft[selected].k;
}
static void editLayer(int action){
    if(!canEdit(action))return;
    markLocation();
    if(action<2){
        int split=0;while(split<draftN&&draft[split].k)split++;
        int k=action==0?min(selected+1,split):max(selected+1,split);
        memmove(draft+k+1,draft+k,(draftN-k)*sizeof(Spec));
        draft[k]=action==0?(Spec){8,1,0}:(Spec){32,0,0};draftN++;selected=k;
    }else if(action==4){
        memmove(draft+selected,draft+selected+1,(draftN-selected-1)*sizeof(Spec));
        selected=min(selected,draftN-2);draftN--;
    }else{
        int other=selected+(action==2?-1:1);
        Spec temp=draft[selected];draft[selected]=draft[other];draft[other]=temp;selected=other;
    }
    saveRevision(0);
}
