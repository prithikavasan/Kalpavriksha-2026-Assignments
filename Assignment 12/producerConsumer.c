#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

int *buffer;
int capacity;
int front=0;
int rear=0;
int count=0;

int N, P, C;
int *input;
int consumedCount=0;
long long sum=0;

pthread_mutex_t mutex;
pthread_cond_t not_full;
pthread_cond_t not_empty;

typedef struct {
    int start;
    int end;
} ProducerData;

void initializeBuffer(int size){
    capacity=size;
    buffer=(int *)malloc(capacity*sizeof(int));
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&not_full, NULL);
    pthread_cond_init(&not_empty, NULL);
}

void insert(int value){
    pthread_mutex_lock(&mutex);
    while(count==capacity) {
        pthread_cond_wait(&not_full, &mutex);
    }
    buffer[rear] = value;
    rear = (rear + 1) % capacity;
    count++;
    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&mutex);
}

int removeElement() {
    pthread_mutex_lock(&mutex);
    while (count == 0) {
        pthread_cond_wait(&not_empty, &mutex);
    }
    int value = buffer[front];
    front = (front + 1) % capacity;
    count--;
    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&mutex);
    return value;
}

void *produce(void *arg) {
    ProducerData *data = (ProducerData *)arg;
    for (int i = data->start; i < data->end; i++) {
        insert(input[i]);
    }
    return NULL;
}

void *consume(void *arg) {
    int total = *(int *)arg;
    for (int i = 0; i < total; i++) {
        int value = removeElement();
        pthread_mutex_lock(&mutex);
        consumedCount++;
        sum += value;
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

void destroyBuffer() {
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_full);
    pthread_cond_destroy(&not_empty);
    free(buffer);
    free(input);
}

int main() {
    scanf("%d %d %d %d", &N, &P, &C, &capacity);
    input = (int *)malloc(N * sizeof(int));
    for (int i = 0; i < N; i++) {
        scanf("%d", &input[i]);
    }
    initializeBuffer(capacity);
    pthread_t producers[P];
    pthread_t consumers[C];
    ProducerData producerData[P];
    int consumerData[C];
    int base = N / P;
    int remainder = N % P;
    int start = 0;
    for (int i = 0; i < P; i++) {
        int elements = base;
        if (i < remainder) {
            elements++;
        }
        producerData[i].start = start;
        producerData[i].end = start + elements;
        start += elements;
    }
    int consumeBase = N / C;
    int consumeRemainder = N % C;
    for (int i = 0; i < C; i++) {
        consumerData[i] = consumeBase;
        if (i < consumeRemainder) {
            consumerData[i]++;
        }
    }
    for (int i = 0; i < C; i++) {
        pthread_create(&consumers[i], NULL, consume, &consumerData[i]);
    }
    for (int i = 0; i < P; i++) {
        pthread_create(&producers[i], NULL, produce, &producerData[i]);
    }
    for (int i = 0; i < P; i++) {
        pthread_join(producers[i], NULL);
    }
    for (int i = 0; i < C; i++) {
        pthread_join(consumers[i], NULL);
    }
    printf("Total elements consumed: %d\n", consumedCount);
    printf("Sum of elements: %lld\n", sum);
    destroyBuffer();
    return 0;
}
