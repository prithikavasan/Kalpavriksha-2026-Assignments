#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define MAX 100
#define READY 1
#define WAITING 2
#define TERMINATED 3
#define RUNNING 4
typedef struct {
    char name[30];
    int pid;
    int burstTime;
    int remainingTime;
    int ioStart;
    int ioDuration;
    int ioRemaining;
    int executed;
    int ioTime;
    int completionTime;
    int waitingTime;
    int state;
    int ioDone;
    int killed;
} PCB;

typedef struct Node {
    int pid;
    struct Node *next;
} Node;

typedef struct {
    int pid;
    int killTime;
    int applied;
} KillEvent;

PCB hashMap[MAX];
Node *readyFront = NULL;
Node *readyRear = NULL;
Node *waitingFront = NULL;
Node *waitingRear = NULL;
Node *terminatedFront = NULL;
Node *terminatedRear = NULL;
KillEvent events[MAX];
int processCount = 0;
int eventCount = 0;
int systemTime = 0;

int hash(int pid) {
    return pid % MAX;
}

int insertPCB(PCB p) {
    int index = hash(p.pid);
    for (int i = 0; i < MAX; i++) {
        if (hashMap[index].pid == p.pid)
            return 0;

        if (hashMap[index].pid == 0) {
            hashMap[index] = p;
            return 1;
        }
        index = (index + 1) % MAX;
    }
    return 0;
}

PCB *searchPCB(int pid) {
    int index = hash(pid);
    for (int i = 0; i < MAX; i++) {
        if (hashMap[index].pid == 0)
            return NULL;
        if (hashMap[index].pid == pid)
            return &hashMap[index];

        index = (index + 1) % MAX;
    }
    return NULL;
}

void enqueue(Node **front, Node **rear, int pid) {
    Node *newNode = malloc(sizeof(Node));
    if (newNode == NULL) {
        printf("Memory allocation failed\n");
        exit(1);
    }
    newNode->pid = pid;
    newNode->next = NULL;
    if (*rear == NULL) {
        *front = newNode;
        *rear = newNode;
    } else {
        (*rear)->next = newNode;
        *rear = newNode;
    }
}

int dequeue(Node **front, Node **rear) {
    if (*front == NULL)
        return -1;

    Node *temp = *front;
    int pid = temp->pid;
    *front = (*front)->next;
    if (*front == NULL)
        *rear = NULL;

    free(temp);
    return pid;
}

void removePID(Node **front, Node **rear, int pid) {
    Node *temp = *front;
    Node *prev = NULL;
    while (temp != NULL) {
        if (temp->pid == pid) {
            if (prev == NULL)
                *front = temp->next;
            else
                prev->next = temp->next;

            if (temp == *rear)
                *rear = prev;

            free(temp);
            return;
        }
        prev = temp;
        temp = temp->next;
    }
}

void terminateProcess(PCB *p, int time, int killed) {
    if (p == NULL || p->state == TERMINATED)
        return;

    removePID(&readyFront, &readyRear, p->pid);
    removePID(&waitingFront, &waitingRear, p->pid);
    p->state = TERMINATED;
    p->completionTime = time;
    p->killed = killed;
    enqueue(&terminatedFront, &terminatedRear, p->pid);
    if (killed)
        printf("Time %d: PID %d KILLED\n", time, p->pid);
    else
        printf("Time %d: PID %d COMPLETED\n", time, p->pid);
}

void checkKillEvents(int time, int *runningPID) {
    for (int i = 0; i < eventCount; i++) {
        if (events[i].killTime == time && !events[i].applied) {
            PCB *p = searchPCB(events[i].pid);
            if (p != NULL && p->state != TERMINATED) {
                terminateProcess(p, time, 1);

                if (*runningPID == events[i].pid)
                    *runningPID = -1;
            }
            events[i].applied = 1;
        }
    }
}

void updateIO() {
    Node *temp = waitingFront;
    Node *prev = NULL;
    while (temp != NULL) {
        Node *next = temp->next;
        PCB *p = searchPCB(temp->pid);
        if (p != NULL && p->state == WAITING) {
            p->ioRemaining--;
            p->ioTime++;
            if (p->ioRemaining == 0) {
                p->state = READY;
                printf("Time %d: PID %d I/O COMPLETED\n", systemTime, p->pid);
                enqueue(&readyFront, &readyRear, p->pid);
                if (prev == NULL)
                    waitingFront = next;
                else
                    prev->next = next;

                if (temp == waitingRear)
                    waitingRear = prev;

                free(temp);
            } else {
                prev = temp;
            }
        } else {
            prev = temp;
        }
        temp = next;
    }
}

void scheduler() {
    int runningPID = -1;
    while (runningPID != -1 || readyFront != NULL || waitingFront != NULL) {
        checkKillEvents(systemTime, &runningPID);
        if (runningPID == -1)
            runningPID = dequeue(&readyFront, &readyRear);

        if (runningPID == -1) {
            if (waitingFront == NULL)
                break;
            systemTime++;
            updateIO();
            continue;
        }
        PCB *p = searchPCB(runningPID);
        if (p == NULL || p->state == TERMINATED) {
            runningPID = -1;
            continue;
        }
        p->state = RUNNING;
        printf("Time %d: PID %d RUNNING\n", systemTime, p->pid);
        sleep(1);
        p->remainingTime--;
        p->executed++;
        systemTime++;
        updateIO();
        if (p->remainingTime == 0) {
            terminateProcess(p, systemTime, 0);
            runningPID = -1;
            continue;
        }
        if (!p->ioDone && p->ioStart > 0 && p->executed == p->ioStart) {
            p->ioDone = 1;
            p->ioRemaining = p->ioDuration;
            if (p->ioDuration > 0) {
                p->state = WAITING;
                printf("Time %d: PID %d BLOCKED FOR I/O\n", systemTime, p->pid);
                enqueue(&waitingFront, &waitingRear, p->pid);
                runningPID = -1;
            }
        }
    }
}

void displayResults() {
    printf("\n----------- PROCESS SUMMARY -----------\n");
    printf("%-8s %-12s %-10s %-10s %-15s %-10s\n", "PID", "Name", "CPU Time", "IO Time", "Turnaround", "Waiting");
    while (terminatedFront != NULL) {
        int pid = dequeue(&terminatedFront, &terminatedRear);
        PCB *p = searchPCB(pid);
        if (p != NULL) {
            int turnaround = p->completionTime;
            int waiting = turnaround - p->executed - p->ioTime;
            if (waiting < 0)
                waiting = 0;

            p->waitingTime = waiting;
            printf("%-8d %-12s %-10d %-10d %-15d %-10d\n", p->pid, p->name, p->burstTime, p->ioTime, turnaround, waiting);
        }
    }
}

int main() {
    printf("Enter number of processes: ");
    if (scanf("%d", &processCount) != 1 ||
        processCount < 1 || processCount > MAX) {
        printf("Invalid process count\n");
        return 1;
    }
    for (int i = 0; i < processCount; i++) {
        PCB p = {0};
        printf("Enter name PID CPU_Burst IO_Start IO_Duration:\n");
        if (scanf("%29s %d %d %d %d", p.name, &p.pid, &p.burstTime, &p.ioStart, &p.ioDuration) != 5) {
            printf("Invalid process input\n");
            return 1;
        }
        if (p.pid <= 0 || p.burstTime <= 0 || p.ioStart < 0 || p.ioDuration < 0 || (p.ioDuration > 0 && (p.ioStart == 0 || p.ioStart >= p.burstTime))) {
            printf("Invalid process details\n");
            return 1;
        }
        p.remainingTime = p.burstTime;
        p.state = READY;
        if (!insertPCB(p)) {
            printf("Duplicate PID or HashMap full\n");
            return 1;
        }
        enqueue(&readyFront, &readyRear, p.pid);
    }
    printf("Enter number of KILL events: ");
    if (scanf("%d", &eventCount) != 1 || eventCount < 0 || eventCount > MAX) {
        printf("Invalid event count\n");
        return 1;
    }
    for (int i = 0; i < eventCount; i++) {
        if (scanf("%d %d", &events[i].pid, &events[i].killTime) != 2 || events[i].killTime < 0) {
            printf("Invalid KILL event\n");
            return 1;
        }
    }
    printf("\n----------- EXECUTION STARTED -----------\n");
    scheduler();
    displayResults();
    return 0;
}
