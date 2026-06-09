/* ============================================================
 * ch07-processes/process.c
 * Simple Round-Robin Process Scheduler
 *
 * CONCEPTS:
 *   Process = a running program with its own:
 *     - Stack (private memory for local variables, function calls)
 *     - Register state (snapshot of CPU when not running)
 *     - State (RUNNING, READY, BLOCKED, ZOMBIE)
 *     - PID (unique identifier)
 *
 *   Scheduler = decides which process runs next.
 *   Context Switch = save one process's CPU state, load another's.
 *
 * THIS IMPLEMENTATION:
 *   - Cooperative & preemptive (timer IRQ triggers switch)
 *   - Round-Robin scheduling (processes take turns in order)
 *   - Each process gets one timer tick per turn (simple)
 *   - Up to MAX_PROCESSES concurrent processes
 *
 * CONTEXT SWITCH (the heart of multitasking):
 *   When IRQ0 fires, we:
 *     1. Save current process's EIP, ESP, EBP, EFLAGS, general regs
 *     2. Pick the next READY process
 *     3. Load that process's saved state
 *     4. Return from interrupt into the new process
 * ============================================================ */

#include "process.h"
#include "../ch06-drivers/screen/screen.h"
#include "../ch06-drivers/interrupts.h"
#include "../ch06-drivers/low_level.h"

/* ---- Process Table ---- */
static process_t process_table[MAX_PROCESSES];
static int       current_pid   = -1;   /* PID of running process */
static int       process_count = 0;

/* Each process gets its own stack (statically allocated here).
 * In a real OS, stacks would be dynamically allocated.           */
static unsigned char stacks[MAX_PROCESSES][STACK_SIZE];

/* ---- Internal helpers ---- */

static process_t *get_process(int pid) {
    int i;
    for (i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].pid == pid &&
            process_table[i].state != PROC_DEAD) {
            return &process_table[i];
        }
    }
    return 0;
}

static int next_free_slot(void) {
    int i;
    for (i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state == PROC_DEAD) return i;
    }
    return -1;
}

static int next_ready_pid(void) {
    if (process_count == 0) return -1;

    /* Round-robin: find the next READY process after current_pid */
    int start = (current_pid + 1) % MAX_PROCESSES;
    int i;
    for (i = 0; i < MAX_PROCESSES; i++) {
        int idx = (start + i) % MAX_PROCESSES;
        if (process_table[idx].state == PROC_READY ||
            process_table[idx].state == PROC_RUNNING) {
            return process_table[idx].pid;
        }
    }
    return -1;
}

/* ---- Context Switch (assembly helper) ----
 * Saves current CPU state into 'old', loads state from 'new'.
 * This is the only place in our OS where we directly manipulate ESP.
 *
 * The C signature looks like a regular function, but the implementation
 * must be in assembly to control exactly which registers are saved/restored.
 */
extern void do_context_switch(cpu_state_t *old_state, cpu_state_t *new_state);

/* ---- Timer IRQ Handler (preemption trigger) ---- */
static void scheduler_tick(registers_t *regs) {
    (void)regs;

    /* Mark current process as READY (it will run again later) */
    if (current_pid >= 0) {
        process_t *cur = get_process(current_pid);
        if (cur && cur->state == PROC_RUNNING) {
            cur->state = PROC_READY;
        }
    }

    schedule();
}

/* ---- Scheduler ---- */
void schedule(void) {
    int next_pid = next_ready_pid();
    if (next_pid < 0) return;          /* No ready processes */
    if (next_pid == current_pid) return; /* Same process, no switch needed */

    process_t *old_proc = get_process(current_pid);
    process_t *new_proc = get_process(next_pid);

    if (!new_proc) return;

    new_proc->state = PROC_RUNNING;
    int old_pid = current_pid;
    current_pid = next_pid;

    if (old_proc && old_proc->state != PROC_DEAD) {
        /* Save old context and switch to new */
        do_context_switch(&old_proc->cpu, &new_proc->cpu);
    } else {
        /* No old process — just load new context */
        do_context_switch(0, &new_proc->cpu);
    }

    (void)old_pid;
}

/* ---- Process Creation ---- */
int create_process(void (*entry)(void), const char *name) {
    int slot = next_free_slot();
    if (slot < 0) {
        print("[PROC] Too many processes!\n");
        return -1;
    }

    process_t *proc = &process_table[slot];

    /* Assign PID */
    static int next_pid_counter = 1;
    proc->pid   = next_pid_counter++;
    proc->state = PROC_READY;

    /* Copy name */
    int i;
    for (i = 0; name[i] && i < PROC_NAME_LEN - 1; i++)
        proc->name[i] = name[i];
    proc->name[i] = '\0';

    /* Set up initial stack.
     * We set up the stack as if the process was just interrupted.
     * When do_context_switch loads this state, it will return to 'entry'.
     *
     * Stack layout (grows down):
     *   [top]  entry address  ← the function to call (ret address)
     *          0              ← dummy EBP
     */
    unsigned char *stack_top = stacks[slot] + STACK_SIZE;

    /* Place entry address at top of stack (as return address) */
    stack_top -= 4;
    *((unsigned int*)stack_top) = (unsigned int)entry;

    /* Place dummy EBP */
    stack_top -= 4;
    *((unsigned int*)stack_top) = 0;

    /* Set initial CPU state */
    proc->cpu.esp    = (unsigned int)stack_top;
    proc->cpu.ebp    = 0;
    proc->cpu.eip    = (unsigned int)entry;
    proc->cpu.eflags = 0x200;  /* Enable interrupts (IF flag) */
    proc->cpu.eax    = 0;
    proc->cpu.ebx    = 0;
    proc->cpu.ecx    = 0;
    proc->cpu.edx    = 0;
    proc->cpu.esi    = 0;
    proc->cpu.edi    = 0;

    proc->stack_base  = (unsigned int)stacks[slot];
    proc->stack_size  = STACK_SIZE;
    proc->ticks_used  = 0;

    process_count++;

    print("[PROC] Created: ");
    print(proc->name);
    print(" (PID ");
    kprint_int(proc->pid);
    print(")\n");

    return proc->pid;
}

/* Terminate the current process */
void exit_process(void) {
    if (current_pid < 0) return;

    process_t *proc = get_process(current_pid);
    if (!proc) return;

    proc->state = PROC_DEAD;
    process_count--;

    print("[PROC] Process exited: ");
    print(proc->name);
    print("\n");

    current_pid = -1;
    schedule();  /* Switch to next process */
}

/* Block a process (waiting for I/O, etc.) */
void block_process(int pid) {
    process_t *proc = get_process(pid);
    if (proc) proc->state = PROC_BLOCKED;
}

/* Unblock a process (I/O completed, etc.) */
void unblock_process(int pid) {
    process_t *proc = get_process(pid);
    if (proc && proc->state == PROC_BLOCKED) {
        proc->state = PROC_READY;
    }
}

/* ---- Scheduler Initialisation ---- */
void init_scheduler(void) {
    int i;
    for (i = 0; i < MAX_PROCESSES; i++) {
        process_table[i].state = PROC_DEAD;
        process_table[i].pid   = -1;
    }
    process_count = 0;
    current_pid   = -1;

    /* Hook the timer IRQ to trigger scheduling */
    register_interrupt_handler(IRQ0_SCHED, scheduler_tick);

    print("Scheduler initialised (Round-Robin).\n");
}

/* ---- Process Info ---- */
void list_processes(void) {
    print("\n PID  State    Name\n");
    print(" ---  -------  ----\n");
    int i;
    for (i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state == PROC_DEAD) continue;
        print("  ");
        kprint_int(process_table[i].pid);
        print("  ");
        switch (process_table[i].state) {
            case PROC_READY:   print("READY  "); break;
            case PROC_RUNNING: print("RUN    "); break;
            case PROC_BLOCKED: print("BLOCK  "); break;
            default:           print("?      "); break;
        }
        print("  ");
        print(process_table[i].name);
        print("\n");
    }
}

int get_current_pid(void) { return current_pid; }
int get_process_count(void) { return process_count; }
