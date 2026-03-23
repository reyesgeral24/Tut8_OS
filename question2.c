#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MEMORY 1024

typedef struct proc {
    char name[256];
    int priority;
    pid_t pid;
    int address;
    int memory;
    int runtime;
    bool suspended;
} proc;

typedef struct node {
    proc data;
    struct node *next;
} node;

typedef struct queue {
    node *front;
    node *rear;
} queue;

void init_queue(queue *q) {
    q->front = NULL;
    q->rear = NULL;
}

bool is_empty(queue *q) {
    return q->front == NULL;
}

void push(queue *q, proc p) {
    node *new_node = malloc(sizeof(node));
    if (!new_node) {
        perror("malloc");
        exit(1);
    }

    new_node->data = p;
    new_node->next = NULL;

    if (q->rear == NULL) {
        q->front = q->rear = new_node;
    } else {
        q->rear->next = new_node;
        q->rear = new_node;
    }
}

proc pop(queue *q) {
    if (is_empty(q)) {
        fprintf(stderr, "Queue underflow\n");
        exit(1);
    }

    node *temp = q->front;
    proc p = temp->data;
    q->front = q->front->next;

    if (q->front == NULL) {
        q->rear = NULL;
    }

    free(temp);
    return p;
}

int avail_mem[MEMORY] = {0};

int allocate_memory(int size) {
    int count = 0;
    int start = -1;

    for (int i = 0; i < MEMORY; i++) {
        if (avail_mem[i] == 0) {
            if (count == 0) {
                start = i;
            }
            count++;

            if (count == size) {
                for (int j = start; j < start + size; j++) {
                    avail_mem[j] = 1;
                }
                return start;
            }
        } else {
            count = 0;
            start = -1;
        }
    }

    return -1;
}

void free_memory(int start, int size) {
    for (int i = start; i < start + size && i < MEMORY; i++) {
        avail_mem[i] = 0;
    }
}

void print_process(proc p) {
    printf("Name: %s | Priority: %d | PID: %d | Memory: %d | Runtime: %d | Address: %d | Suspended: %s\n",
           p.name, p.priority, p.pid, p.memory, p.runtime, p.address,
           p.suspended ? "true" : "false");
}

int main(void) {
    FILE *fp = fopen("processes_q2.txt", "r");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    queue priority_q, secondary_q;
    init_queue(&priority_q);
    init_queue(&secondary_q);

    char line[512];
    proc p;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, " %255[^,], %d, %d, %d",
                   p.name, &p.priority, &p.memory, &p.runtime) == 4) {
            p.pid = 0;
            p.address = 0;
            p.suspended = false;

            if (p.priority == 0) {
                push(&priority_q, p);
            } else {
                push(&secondary_q, p);
            }
        }
    }

    fclose(fp);

    /* Run all priority-0 processes first */
    while (!is_empty(&priority_q)) {
        p = pop(&priority_q);

        int addr = allocate_memory(p.memory);
        if (addr == -1) {
            printf("Not enough memory for %s\n", p.name);
            continue;
        }

        p.address = addr;

        pid_t pid = fork();

        if (pid == 0) {
            char runtime_str[16];
            sprintf(runtime_str, "%d", p.runtime);
            execl("./process", "process", runtime_str, (char *)NULL);
            perror("execl failed");
            exit(1);
        } else if (pid > 0) {
            p.pid = pid;
            print_process(p);

            /* Let the process finish naturally */
            waitpid(pid, NULL, 0);

            free_memory(p.address, p.memory);
        } else {
            perror("fork failed");
            free_memory(p.address, p.memory);
        }
    }

    /* Run secondary queue in round-robin */
    while (!is_empty(&secondary_q)) {
        p = pop(&secondary_q);

        if (p.pid == 0) {
            int addr = allocate_memory(p.memory);
            if (addr == -1) {
                printf("Not enough memory for %s, re-queueing...\n", p.name);
                push(&secondary_q, p);
                sleep(1);
                continue;
            }

            p.address = addr;

            pid_t pid = fork();
            if (pid == 0) {
                char runtime_str[16];
                sprintf(runtime_str, "%d", p.runtime);
                execl("./process", "process", runtime_str, (char *)NULL);
                perror("execl failed");
                exit(1);
            } else if (pid > 0) {
                p.pid = pid;
                print_process(p);
            } else {
                perror("fork failed");
                free_memory(p.address, p.memory);
                continue;
            }
        } else if (p.suspended) {
            kill(p.pid, SIGCONT);
            p.suspended = false;
            print_process(p);
        }

        if (p.runtime <= 1) {
            sleep(1);
            kill(p.pid, SIGINT);
            waitpid(p.pid, NULL, 0);
            free_memory(p.address, p.memory);
        } else {
            sleep(1);
            kill(p.pid, SIGTSTP);
            waitpid(p.pid, NULL, WUNTRACED);
            p.runtime -= 1;
            p.suspended = true;
            push(&secondary_q, p);
        }
    }

    return 0;
}