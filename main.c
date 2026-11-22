
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

#define EVENTS_COUNT 5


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


void* producer(void* arg) {

    for (int i = 1; i <= EVENTS_COUNT; i++) {

        sleep(1);

        
        Event* event = malloc(sizeof(Event));

        if (event == NULL) {
            perror("Memory allocation error");
            exit(EXIT_FAILURE);
        }

        event->id = i;
        event->value = i * 10;

        pthread_mutex_lock(&monitor.mutex);

        
        while (monitor.ready) {
            pthread_cond_wait(
                &monitor.condition,
                &monitor.mutex
            );
        }

        
        monitor.data = event;
        monitor.ready = 1;

        printf("Producer: sent event #%d\n",
               event->id);

        
        pthread_cond_signal(&monitor.condition);

        pthread_mutex_unlock(&monitor.mutex);
    }

    return NULL;
}


void* consumer(void* arg) {

    for (int i = 1; i <= EVENTS_COUNT; i++) {

        pthread_mutex_lock(&monitor.mutex);

        
        while (!monitor.ready) {
            pthread_cond_wait(
                &monitor.condition,
                &monitor.mutex
            );
        }

        
        Event* event = (Event*)monitor.data;

        printf("Consumer: received event #%d\n",
               event->id);

        
        printf("Consumer: processed event #%d "
               "(value = %d)\n",
               event->id, event->value);

        
        monitor.data = NULL;
        monitor.ready = 0;

        
        pthread_cond_signal(&monitor.condition);

        pthread_mutex_unlock(&monitor.mutex);

        
        free(event);
    }

    return NULL;
}


int main() {

    pthread_t producer_thread;
    pthread_t consumer_thread;

    printf("Starting program...\n\n");

    
    pthread_create(
        &producer_thread,
        NULL,
        producer,
        NULL
    );

    pthread_create(
        &consumer_thread,
        NULL,
        consumer,
        NULL
    );

    
    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    
    pthread_cond_destroy(&monitor.condition);
    pthread_mutex_destroy(&monitor.mutex);

    printf("\nProgram finished successfully.\n");

    return 0;
}
