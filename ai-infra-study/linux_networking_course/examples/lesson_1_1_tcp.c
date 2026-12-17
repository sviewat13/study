#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static void fail(const char *s) { perror(s); exit(EXIT_FAILURE); }
static void transfer(int fd, char *buf, size_t len, int sending) {
    while (len) {
        ssize_t n = sending ? send(fd, buf, len, 0) : recv(fd, buf, len, 0);
        if (n < 0 && errno == EINTR) continue;
        if (n < 0) fail(sending ? "send" : "recv");
        if (n == 0) { fprintf(stderr, "Unexpected end of stream\n"); exit(EXIT_FAILURE); }
        buf += n; len -= (size_t)n;
    }
}
int main(int argc, char **argv) {
    if (argc != 3 || (strcmp(argv[1], "server") && strcmp(argv[1], "client"))) {
        fprintf(stderr, "Usage: %s server|client IPv4-address\n", argv[0]); return 1;
    }
    signal(SIGPIPE, SIG_IGN);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) fail("socket");
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(18081);
    if (inet_pton(AF_INET, argv[2], &addr.sin_addr) != 1) { fprintf(stderr, "Invalid IPv4 address\n"); return 1; }
    char data[5] = {'H','e','l','l','o'};
    if (!strcmp(argv[1], "server")) {
        int yes = 1;
        if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0) fail("setsockopt");
        if (bind(fd, (struct sockaddr *)&addr, sizeof addr) < 0) fail("bind");
        if (listen(fd, 8) < 0) fail("listen");
        puts("Listening on TCP port 18081"); fflush(stdout);
        int peer = accept(fd, NULL, NULL);
        if (peer < 0) fail("accept");
        transfer(peer, data, sizeof data, 0);
        printf("Received: %.*s\n", (int)sizeof data, data);
        transfer(peer, data, sizeof data, 1);
        close(peer);
    } else {
        if (connect(fd, (struct sockaddr *)&addr, sizeof addr) < 0) fail("connect");
        transfer(fd, data, sizeof data, 1);
        transfer(fd, data, sizeof data, 0);
        printf("Echo: %.*s\n", (int)sizeof data, data);
    }
    close(fd); return 0;
}
