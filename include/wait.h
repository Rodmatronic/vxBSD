#ifndef __WAIT_H
#define __WAIT_H

struct wait_queue {
    struct task_struct * task;
    struct wait_queue * next;
};

struct semaphore {
    int count;
    struct wait_queue * wait;
};

#define MUTEX ((struct semaphore) { 1, NULL })

struct select_table_entry {
    struct wait_queue wait;
    struct wait_queue ** wait_address;
};

typedef struct select_table_struct {
    int nr;
    struct select_table_entry * entry;
} select_table;


#endif
