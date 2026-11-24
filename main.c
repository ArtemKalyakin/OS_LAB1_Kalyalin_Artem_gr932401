#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define N 5

typedef struct {
    int id;
    int value;
} Event;

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    int ready;
    void* data;
} Monitor;

Monitor monitor = {
    PTHREAD_MUTEX_INITIALIZER,
    PTHREAD_COND_INITIALIZER,
    0,
    NULL
};

void* producer(void* arg)
{
    (void)arg;

    for (int i = 1; i <= N; i++) {

        sleep(1);

        Event* event = malloc(sizeof(Event));
        if (!event) {
            fprintf(stderr, "Нет памяти\n");
            exit(1);
        }

        event->id = i;
        event->value = i * 10;

        pthread_mutex_lock(&monitor.mutex);

        while (monitor.ready) {
            pthread_cond_wait(&monitor.condition, &monitor.mutex);
        }

        monitor.data = event;
        monitor.ready = 1;

        printf("Поставщик: отправил событие %d\n", event->id);

        pthread_cond_signal(&monitor.condition);
        pthread_mutex_unlock(&monitor.mutex);
    }

    return NULL;
}

void* consumer(void* arg)
{
    (void)arg;

    for (int i = 1; i <= N; i++) {

        pthread_mutex_lock(&monitor.mutex);

        while (!monitor.ready) {
            pthread_cond_wait(&monitor.condition, &monitor.mutex);
        }
        
        Event* event = (Event*)monitor.data;

        printf("Потребитель: обработал событие %d\n", event->id);

        monitor.data = NULL;
        monitor.ready = 0;

        pthread_cond_signal(&monitor.condition);
        pthread_mutex_unlock(&monitor.mutex);

        free(event);
    }

    return NULL;
}


int main(void)
{
    pthread_t prod, cons;

    pthread_create(&prod, NULL, producer, NULL);
    pthread_create(&cons, NULL, consumer, NULL);

    pthread_join(prod, NULL);
    pthread_join(cons, NULL);

    pthread_cond_destroy(&monitor.condition);
    pthread_mutex_destroy(&monitor.mutex);

    return 0;
}
