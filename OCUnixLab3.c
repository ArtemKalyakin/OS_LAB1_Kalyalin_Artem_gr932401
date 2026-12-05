#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <openssl/sha.h>

struct FileNode {
    char *path;
    unsigned char hash[20];
    struct FileNode *next;
};

int get_sha1(const char *path, unsigned char *hash) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;

    SHA_CTX ctx;
    SHA1_Init(&ctx);
    
    char buf[4096];
    ssize_t bytes;
    while ((bytes = read(fd, buf, sizeof(buf))) > 0) {
        SHA1_Update(&ctx, buf, bytes);
    }
    
    SHA1_Final(hash, &ctx);
    close(fd);
    return 1;
}

void scan_dir(const char *dir, struct FileNode **head) {
    DIR *d = opendir(dir);
    if (!d) return;

    struct dirent *entry;
    while ((entry = readdir(d)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;

        char *path = malloc(strlen(dir) + strlen(entry->d_name) + 2);
        sprintf(path, "%s/%s", dir, entry->d_name);

        struct stat st;
        if (lstat(path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                scan_dir(path, head);
                free(path);
            } else if (S_ISREG(st.st_mode)) {
                unsigned char hash[20];
                if (get_sha1(path, hash)) {
                    struct FileNode *new_node = malloc(sizeof(struct FileNode));
                    new_node->path = strdup(path);
                    memcpy(new_node->hash, hash, 20);
                    new_node->next = *head;
                    *head = new_node;
                }
                free(path);
            } else {
                free(path);
            }
        } else {
            free(path);
        }
    }
    closedir(d);
}

void find_duplicates(struct FileNode *head) {
    struct FileNode *i, *j;
    for (i = head; i != NULL; i = i->next) {
        if (i->path == NULL) continue;

        for (j = i->next; j != NULL; j = j->next) {
            if (j->path == NULL) continue;

            if (memcmp(i->hash, j->hash, 20) == 0) {
                printf("Нашел одинаковые: %s и %s\n", i->path, j->path);
                
                if (unlink(j->path) == 0) {
                    if (link(i->path, j->path) == 0) {
                        printf("Сделал ссылку на %s\n", i->path);
                    } else {
                        printf("Не смог создать ссылку для %s\n", j->path);
                    }
                } else {
                    printf("Не смог удалить %s\n", j->path);
                }
                
                free(j->path);
                j->path = NULL;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Мало аргментов. Надо чтобы так было: %s <папка>\n", argv[0]);
        return 1;
    }

    struct FileNode *head = NULL;
    scan_dir(argv[1], &head);
    
    printf("Ищу дубли\n");
    find_duplicates(head);

    struct FileNode *curr = head;
    while (curr != NULL) {
        struct FileNode *next = curr->next;
        if (curr->path) free(curr->path);
        free(curr);
        curr = next;
    }

    printf("Все, готово.\n");
    return 0;
}
