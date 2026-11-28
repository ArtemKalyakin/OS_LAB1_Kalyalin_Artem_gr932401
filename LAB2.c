#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define PORT 8080
#define BUF_SIZE 1024

volatile sig_atomic_t was_sighup = 0;

static void sighup_handler(int signal_number) {
    (void)signal_number;
    was_sighup = 1;
}

int main() {
    int server_fd;
    int client_fd = -1;
    int new_fd;
    int max_fd;
    int ret;
    int opt = 1;
    ssize_t received;
    char buffer[BUF_SIZE];

    struct sockaddr_in address;
    struct sigaction action;
    sigset_t blocked_mask;
    sigset_t original_mask;
    fd_set read_fds;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        printf("Ошибка socket\n");
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) == -1) {
        printf("Ошибка bind\n");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 16) == -1) {
        printf("Ошибка listen\n");
        close(server_fd);
        return 1;
    }

    printf("Сервер запущен на порту %d\n", PORT);

    memset(&action, 0, sizeof(action));
    action.sa_handler = sighup_handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    if (sigaction(SIGHUP, &action, NULL) == -1) {
        printf("Ошибка sigaction\n");
        close(server_fd);
        return 1;
    }

    sigemptyset(&blocked_mask);
    sigaddset(&blocked_mask, SIGHUP);

    if (sigprocmask(SIG_BLOCK, &blocked_mask, &original_mask) == -1) {
        printf("Ошибка sigprocmask\n");
        close(server_fd);
        return 1;
    }

    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);
        max_fd = server_fd;

        if (client_fd != -1) {
            FD_SET(client_fd, &read_fds);
            if (client_fd > max_fd) {
                max_fd = client_fd;
            }
        }

        ret = pselect(max_fd + 1, &read_fds, NULL, NULL, NULL, &original_mask);

        if (ret == -1) {
            if (errno == EINTR) {
                if (was_sighup) {
                    printf("Сервер: получен SIGHUP\n");
                    was_sighup = 0;
                }
                continue;
            } else {
                printf("Ошибка pselect\n");
                break;
            }
        }

        if (FD_ISSET(server_fd, &read_fds)) {
            new_fd = accept(server_fd, NULL, NULL);

            if (new_fd == -1) {
                printf("Ошибка accept\n");
            } else if (client_fd == -1) {
                client_fd = new_fd;
                printf("Сервер: принято новое соединение\n");
            } else {
                close(new_fd);
                printf("Сервер: соединение закрыто, уже есть одно\n");
            }
        }

        if (client_fd != -1 && FD_ISSET(client_fd, &read_fds)) {
            received = recv(client_fd, buffer, sizeof(buffer), 0);

            if (received > 0) {
                printf("Сервер: получено %zd байт\n", received);
            } else if (received == 0) {
                close(client_fd);
                client_fd = -1;
                printf("Сервер: клиент отключился\n");
            } else {
                printf("Сервер: ошибка recv\n");
                close(client_fd);
                client_fd = -1;
            }
        }
    }

    if (client_fd != -1) {
        close(client_fd);
    }
    close(server_fd);

    return 0;
}
