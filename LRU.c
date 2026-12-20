
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HASH_SIZE 2003
#define DATA_SIZE 100

typedef struct Node{
    int key;
    char data[DATA_SIZE];
    struct Node *prev;
    struct Node *next;
} Node;

typedef struct HashEntry{
    int key;
    Node *node;
    struct HashEntry *next;
} HashEntry;

typedef struct{
    int capacity;
    int size;
    Node *head;
    Node *tail;
    HashEntry *table[HASH_SIZE];
} LRUCache;

int hashFunction(int key){
    return key % HASH_SIZE;
}

HashEntry *findEntry(LRUCache *cache, int key){
    int index=hashFunction(key);
    HashEntry *current=cache->table[index];
    while(current!=NULL){
        if(current->key==key){
            return current;
        }
        current=current->next;
    }
    return NULL;
}

void insertHash(LRUCache *cache, int key, Node *node){
    int index=hashFunction(key);
    HashEntry *entry=malloc(sizeof(HashEntry));
    entry->key=key;
    entry->node=node;
    entry->next=cache->table[index];
    cache->table[index]=entry;
}

void deleteHash(LRUCache *cache, int key){
    int index=hashFunction(key);
    HashEntry *current=cache->table[index];
    HashEntry *prev=NULL;
    while(current!=NULL) {
        if(current->key==key) {
            if (prev==NULL){
                cache->table[index]=current->next;
            }
            else{
                prev->next = current->next;
            }
            free(current);
            return;
        }
        prev=current;
        current=current->next;
    }
}

void removeNode(LRUCache *cache, Node *node){
    if(node->prev!=NULL)
        node->prev->next=node->next;
    else
        cache->head=node->next;

    if(node->next!=NULL)
        node->next->prev=node->prev;
    else
        cache->tail=node->prev;

    node->prev=NULL;
    node->next=NULL;
}

void addToFront(LRUCache *cache, Node *node){
    node->prev=NULL;
    node->next=cache->head;

    if(cache->head!=NULL)
        cache->head->prev=node;
    else
        cache->tail=node;

    cache->head=node;
}

void moveToFront(LRUCache *cache, Node *node) {
    if (cache->head==node)
        return;
    removeNode(cache, node);
    addToFront(cache, node);
}

LRUCache *createCache(int capacity){
    if (capacity<=0)
        return NULL;
    LRUCache *cache=calloc(1, sizeof(LRUCache));
    cache->capacity=capacity;
    cache->size=0;
    cache->head=NULL;
    cache->tail=NULL;
    return cache;
}

char *get(LRUCache *cache, int key) {
    HashEntry *entry=findEntry(cache, key);
    if(entry==NULL)
        return NULL;

    Node *node=entry->node;
    moveToFront(cache, node);
    return node->data;
}

void put(LRUCache *cache, int key, char *data){
    HashEntry *entry=findEntry(cache, key);
    if(entry!=NULL){
        strcpy(entry->node->data, data);
        moveToFront(cache, entry->node);
        return;
    }
    if (cache->size==cache->capacity){
        Node *lru=cache->tail;
        deleteHash(cache, lru->key);
        removeNode(cache, lru);
        free(lru);
        cache->size--;
    }
    Node *node=malloc(sizeof(Node));
    node->key=key;
    strcpy(node->data, data);
    addToFront(cache, node);
    insertHash(cache, key, node);
    cache->size++;
}

int main() {
    LRUCache *cache=NULL;
    char command[20];
    char data[DATA_SIZE];
    int capacity, key;
    while(scanf("%19s", command)==1) {
        if(strcmp(command, "createCache")==0){
            scanf("%d", &capacity);
            cache=createCache(capacity);
        }
        else if(strcmp(command, "put")==0){
            scanf("%d %99s", &key, data);
            if(cache!=NULL)
                put(cache, key, data);
        }
        else if(strcmp(command, "get")==0){
            scanf("%d", &key);
            if(cache==NULL){
                printf("NULL\n");
            }
            else{
                char *result=get(cache, key);
                if(result==NULL)
                    printf("NULL\n");
                else
                    printf("%s\n", result);
            }
        }
        else if(strcmp(command, "exit")==0){
            break;
        }
    }
    return 0;
}