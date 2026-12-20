// Studio controls use a finite schema shared by the editor and checkpoint validator.
typedef struct {const char *name;int count;int val[10];const char *text[10];} Option;
static const Option options[NSET]={
 {"Conv 1 channels",3,{4,8,16}},{"Conv 2 channels",4,{0,8,16,32},{"Off"}},
 {"Kernel 1",2,{3,5}},{"Kernel 2",2,{3,5}},
 {"Pool 1",2,{1,2},{"Average","Max"}},{"Pool 2",2,{1,2},{"Average","Max"}},
 {"Dense width",4,{0,32,64,128},{"Off"}},
 {"Activation",6,{0,1,2,3,4,5},{"ReLU","Leaky","PReLU","ELU","GELU ~","SiLU"}},
 {"Optimizer",3,{0,1,2},{"SGD","Momentum","Adam"}},
 {"Initial LR",8,{1,2,3,5,10,20,30,50}},
 {"Batch",5,{16,32,50,64,128}},
 {"Epochs",6,{1,2,4,8,12,20}},
 {"LR schedule",6,{0,1,2,3,4,5},{"Fixed","Step","Exp","Cosine","Warm cos","Plateau"}},
 {"Init",4,{0,1,2,3},{"He U","Xavier U","He N","Xavier N"}},
 {"Dense dropout",4,{0,10,20,40}},{"L2 penalty",4,{0,1,5,10}},
 {"Smoothing",4,{0,1,5,10}},{"Grad clip",4,{0,1,2,5},{"Off"}},
 {"Augmentation",4,{0,1,2,3},{"Off","Shift","Affine","Rich"}},
 {"Early stop",3,{0,2,3},{"Off","2 epochs","3 epochs"}},
 {"CPU workers",3,{1,2,4}},{"SIMD",2,{0,1},{"SSE","Auto"}}
};
static int optionIndex(int i,int v){
 for(int j=0;j<options[i].count;j++)if(options[i].val[j]==v)return j;
 return -1;
}
