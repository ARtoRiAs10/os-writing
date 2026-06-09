/* ch07-processes/process.h */
#ifndef PROCESS_H
#define PROCESS_H

#define MAX_PROCESSES  8
#define STACK_SIZE     4096   /* 4 KB per process stack */
#define PROC_NAME_LEN  32

#define IRQ0_SCHED     0      /* Timer IRQ used for preemption */

/* Process states */
typedef enum {
    PROC_DEAD    = 0,   /* Slot is free */
    PROC_READY   = 1,   /* Waiting to run */
    PROC_RUNNING = 2,   /* Currently on CPU */
    PROC_BLOCKED = 3,   /* Waiting for I/O or event */
    PROC_ZOMBIE  = 4,   /* Finished but not yet cleaned up */
} proc_state_t;

/* Saved CPU register state for context switch */
typedef struct {
    unsigned int eax, ebx, ecx, edx;
    unsigned int esi, edi;
    unsigned int ebp, esp;
    unsigned int eip;
    unsigned int eflags;
    unsigned int cs, ds, ss;
} cpu_state_t;

/* Process Control Block (PCB) */
typedef struct {
    int           pid;
    proc_state_t  state;
    char          name[PROC_NAME_LEN];
    cpu_state_t   cpu;          /* Saved CPU state */
    unsigned int  stack_base;   /* Bottom of stack */
    unsigned int  stack_size;
    unsigned int  ticks_used;   /* CPU time consumed */
} process_t;

/* Public API */
void init_scheduler  (void);
int  create_process  (void (*entry)(void), const char *name);
void exit_process    (void);
void schedule        (void);
void block_process   (int pid);
void unblock_process (int pid);
void list_processes  (void);
int  get_current_pid (void);
int  get_process_count(void);

#endif
