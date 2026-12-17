#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    if(argc!=3) { fprintf(stderr,"usage: rate COUNT SECONDS\n"); return 1; }
    double count=strtod(argv[1],NULL), seconds=strtod(argv[2],NULL);
    if(seconds<=0 || count<0) return 1;
    printf("%.3f events/s\n",count/seconds); return 0;
}
