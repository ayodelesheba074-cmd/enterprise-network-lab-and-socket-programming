/* tcp_server.c - Receives text messages ("MSG") or files ("FILE") over TCP */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 4096

static ssize_t read_all(int fd, void *buf, size_t len) {
    size_t total = 0;
    char *p = (char *)buf;
    while (total < len) {
        ssize_t n = recv(fd, p + total, len - total, 0);
        if (n <= 0) return n;
        total += (size_t)n;
    }
    return (ssize_t)total;
}

static int read_line(int fd, char *out, size_t max_len) {
    size_t idx = 0;
    while (idx + 1 < max_len) {
        char c;
        ssize_t n = recv(fd, &c, 1, 0);
        if (n <= 0) return -1;
        if (c == '\n') break;
        out[idx++] = c;
    }
    out[idx] = '\0';
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    int srv_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (srv_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(srv_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons((uint16_t)port);

    if (bind(srv_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(srv_fd);
        return 1;
    }

    if (listen(srv_fd, 10) < 0) {
        perror("listen");
        close(srv_fd);
        return 1;
    }

    printf("Server listening on port %d...\n", port);

    while (1) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof(cli_addr);
        int cli_fd = accept(srv_fd, (struct sockaddr *)&cli_addr, &cli_len);
        if (cli_fd < 0) {
            perror("accept");
            continue;
        }

        char cli_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &cli_addr.sin_addr, cli_ip, sizeof(cli_ip));

        char header[512];
        if (read_line(cli_fd, header, sizeof(header)) == 0) {
            uint32_t net_len = 0;
            if (strcmp(header, "MSG") == 0 && read_all(cli_fd, &net_len, sizeof(net_len)) == sizeof(net_len)) {
                uint32_t msg_len = ntohl(net_len);
                char *msg = malloc(msg_len + 1);
                if (msg && read_all(cli_fd, msg, msg_len) == (ssize_t)msg_len) {
                    msg[msg_len] = '\0';
                    printf("[Message from %s]: %s\n", cli_ip, msg);
                }
                free(msg);
            } else if (strncmp(header, "FILE ", 5) == 0 && read_all(cli_fd, &net_len, sizeof(net_len)) == sizeof(net_len)) {
                const char *raw_name = header + 5;
                const char *slash = strrchr(raw_name, '/');
                const char *base_name = slash ? slash + 1 : raw_name;
                if (*base_name == '\0') base_name = "upload.bin";

                char out_name[600];
                snprintf(out_name, sizeof(out_name), "received_%s", base_name);

                uint32_t file_size = ntohl(net_len);
                FILE *fp = fopen(out_name, "wb");
                if (!fp) {
                    perror("fopen");
                } else {
                    uint32_t remaining = file_size;
                    char buf[BUF_SIZE];
                    while (remaining > 0) {
                        size_t chunk = remaining < BUF_SIZE ? remaining : BUF_SIZE;
                        ssize_t n = recv(cli_fd, buf, chunk, 0);
                        if (n <= 0) break;
                        fwrite(buf, 1, (size_t)n, fp);
                        remaining -= (uint32_t)n;
                    }
                    fclose(fp);
                    printf("[File from %s]: saved '%s' (%u/%u bytes)\n",
                           cli_ip, out_name, file_size - remaining, file_size);
                }
            }
        }

        close(cli_fd);
    }

    close(srv_fd);
    return 0;
}
