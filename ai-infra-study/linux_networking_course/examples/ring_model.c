/* Single-threaded conceptual model, not a DMA/AF_XDP implementation. */
#include <stdio.h>
#include <stddef.h>
#define N 4
int main(void) {
    unsigned ring[N] = {0}; size_t head=0, tail=0, count=0;
    for (unsigned i=0; i<6; ++i) {
        if (count==N) { puts("full: cannot overwrite owned slot"); break; }
        ring[tail]=i; tail=(tail+1)%N; ++count;
    }
    while(count) { printf("consume %u\n",ring[head]); head=(head+1)%N; --count; }
    return 0;
}
