#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <signal.h>

#define PORT 8080
#define BUF_SIZE 1024

void handle_client(int client_fd) {
    char buffer[BUF_SIZE];
    ssize_t bytes;

    while (1) {
        memset(buffer, 0, BUF_SIZE);
        bytes = recv(client_fd, buffer, BUF_SIZE, 0);

        if (bytes <= 0) {
            printf("Client disconnected.\n");
            break;
        }

        printf("Client says: %s", buffer);

        // echo back
        send(client_fd, buffer, strlen(buffer), 0);
    }

    close(client_fd);
    exit(0);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);

    signal(SIGCHLD, SIG_IGN); // prevent zombie processes

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr *)&server_addr, addr_len) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen");
        exit(1);
    }

    printf("Server running on port %d...\n", PORT);

    while (1) {
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        printf("New client connected.\n");

        if (fork() == 0) {
            close(server_fd);      // child doesn’t need listener
            handle_client(client_fd);
        }

        close(client_fd);          // parent doesn’t need client socket
    }

    close(server_fd);
    return 0;
}
