unsigned char images[60000][784], labels[60000];

static int loadData(const char *file, void *buffer, size_t bytes) {
    FILE *f = fopen(file,"rb");
    if (!f) return 0;
    int ok = fread(buffer,1,bytes,f)==bytes && fgetc(f)==EOF;
    fclose(f);
    return ok;
}


enum { TEST_IMAGES=10000 };
unsigned char testImages[TEST_IMAGES][784], testLabels[TEST_IMAGES];
static int trainLoaded;

static int parseSeed(const char *text,unsigned *value) {
    if(*text<'0' || *text>'9') return 0;
    char *end;
    errno=0;
    unsigned long number=strtoul(text,&end,10);
    if(errno || *end || !number || number>UINT32_MAX) return 0;
    *value=(unsigned)number;
    return 1;
}

static int readSplit(int test) {
    int n=test?10000:60000;
    unsigned char *answers=test?testLabels:labels;
    if (!loadData(test?"data/t10k-images":"data/train-images",test?testImages:images,n*784)
        || !loadData(test?"data/t10k-labels":"data/train-labels",answers,n)) return 0;
    for(int i=0;i<n;i++) if(answers[i]>9) return 0;
    return 1;
}

