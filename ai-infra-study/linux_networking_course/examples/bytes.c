#include <stdio.h>
#include <stdint.h>
#include <arpa/inet.h>
int main(void) {
    const unsigned char msg[] = "Hello";
    for (size_t i=0; i<sizeof msg-1; ++i) printf("%02x ", (unsigned)msg[i]);
    uint16_t port = htons(502);
    const unsigned char *p = (const unsigned char *)&port;
    printf("\nport bytes: %02x %02x\n", (unsigned)p[0], (unsigned)p[1]);
    return 0;
}
