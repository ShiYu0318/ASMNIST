typedef struct {
    double scalarUs,sseUs,fpUs,int8Us;
    double fullScalarUs,fullSseUs,trainScalarMs,trainSseMs;
    float mapDifference,updateDifference;
    int fpHits,int8Hits,disagreements;
} Experiment;
static Experiment experiment;
static int benchmarkReady, analysisReady;
static int confusion[10][10];
static int predictions[TEST_IMAGES];

static double medianTime(double *runs) {
    for(int i=1;i<5;i++) {
        double value=runs[i];
        int j=i;
        while(j && runs[j-1]>value) {
            runs[j]=runs[j-1];
            j--;
        }
        runs[j]=value;
    }
    return runs[2];
}

