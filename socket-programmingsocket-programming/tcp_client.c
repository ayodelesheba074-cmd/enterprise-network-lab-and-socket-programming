/* tcp_client.c - Sends a text message or file to a TCP server */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUF_SIZE 4096

static int send_all(int fd, const void *buf, size_t len) {
    size_t total = 0;
    const char *p = (const char *)buf;
    while (total < len) {
        ssize_t n = send(fd, p + total, len - total, 0);
        if (n <= 0) return -1;
        total += (size_t)n;
    }
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc != 5) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <msg|file> <message_or_filepath>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    const char *mode = argv[3];
    const char *payload = argv[4];

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in srv_addr;
    memset(&srv_addr, 0, sizeof(srv_addr));
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, server_ip, &srv_addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid server IP: %s\n", server_ip);
        close(sock_fd);
        return 1;
    }

    if (connect(sock_fd, (struct sockaddr *)&srv_addr, sizeof(srv_addr)) < 0) {
        perror("connect");
        close(sock_fd);
        return 1;
    }

    if (strcmp(mode, "msg") == 0) {
        uint32_t msg_len = (uint32_t)strlen(payload);
        uint32_t net_len = htonl(msg_len);
        if (send_all(sock_fd, "MSG\n", 4) < 0 ||
            send_all(sock_fd, &net_len, sizeof(net_len)) < 0 ||
            send_all(sock_fd, payload, msg_len) < 0) {
            perror("send message");
            close(sock_fd);
            return 1;
        }
        printf("Sent message (%u bytes) to %s:%d\n", msg_len, server_ip, port);
    } else if (strcmp(mode, "file") == 0) {
        FILE *fp = fopen(payload, "rb");
        if (!fp) {
            perror("fopen");
            close(sock_fd);
            return 1;
        }

        if (fseek(fp, 0, SEEK_END) != 0) {
            perror("fseek");
            fclose(fp);
            close(sock_fd);
            return 1;
        }
        long sz = ftell(fp);
        rewind(fp);
        if (sz < 0) {
            perror("ftell");
            fclose(fp);
            close(sock_fd);
            return 1;
        }

        const char *slash = strrchr(payload, '/');
        const char *base_name = slash ? slash + 1 : payload;

        char file_hdr[600];
        int hdr_len = snprintf(file_hdr, sizeof(file_hdr), "FILE %s\n", base_name);
        uint32_t net_size = htonl((uint32_t)sz);

        if (send_all(sock_fd, file_hdr, (size_t)hdr_len) < 0 ||
            send_all(sock_fd, &net_size, sizeof(net_size)) < 0) {
            perror("send file header");
            fclose(fp);
            close(sock_fd);
            return 1;
        }

        char buf[BUF_SIZE];
        size_t nread;
        while ((nread = fread(buf, 1, sizeof(buf), fp)) > 0) {
            if (send_all(sock_fd, buf, nread) < 0) {
                perror("send file data");
                fclose(fp);
                close(sock_fd);
                return 1;
            }
        }

        fclose(fp);
        printf("Sent file '%s' (%ld bytes) to %s:%d\n", base_name, sz, server_ip, port);
    } else {
        fprintf(stderr, "Mode must be 'msg' or 'file'\n");
        close(sock_fd);
        return 1;
    }

    close(sock_fd);
    return 0;
}
