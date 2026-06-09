/* final-os/processes/process.c — Round-Robin Scheduler */
#include "process.h"
#include "../drivers/screen/screen.h"
#include "../drivers/interrupts.h"
#include "../drivers/low_level.h"
#include "../drivers/timer.h"

static process_t process_table[MAX_PROCESSES];
static int       current_pid   = -1;
static int       process_count = 0;
static unsigned char stacks[MAX_PROCESSES][STACK_SIZE];

extern void do_context_switch(cpu_state_t *old_state, cpu_state_t *new_state);

static process_t *get_proc(int pid) {
    int i; for (i=0;i<MAX_PROCESSES;i++)
        if (process_table[i].pid==pid && process_table[i].state!=PROC_DEAD)
            return &process_table[i];
    return 0;
}
static int free_slot(void) {
    int i; for(i=0;i<MAX_PROCESSES;i++)
        if(process_table[i].state==PROC_DEAD) return i;
    return -1;
}
static int next_ready(void) {
    if(!process_count) return -1;
    int start=(current_pid+1)%MAX_PROCESSES,i;
    for(i=0;i<MAX_PROCESSES;i++){
        int idx=(start+i)%MAX_PROCESSES;
        if(process_table[idx].state==PROC_READY||
           process_table[idx].state==PROC_RUNNING)
            return process_table[idx].pid;
    }
    return -1;
}

static void sched_tick(registers_t *regs) {
    timer_tick();
    (void)regs;
    if(current_pid>=0){
        process_t *cur=get_proc(current_pid);
        if(cur&&cur->state==PROC_RUNNING){ cur->state=PROC_READY; cur->ticks_used++; }
    }
    schedule();
}

void schedule(void) {
    int nxt=next_ready();
    if(nxt<0||nxt==current_pid) return;
    process_t *old=get_proc(current_pid);
    process_t *nw =get_proc(nxt);
    if(!nw) return;
    nw->state=PROC_RUNNING;
    current_pid=nxt;
    if(old&&old->state!=PROC_DEAD)
        do_context_switch(&old->cpu,&nw->cpu);
    else
        do_context_switch(0,&nw->cpu);
}

int create_process(void (*entry)(void), const char *name) {
    int slot=free_slot();
    if(slot<0){ print("[PROC] Table full!\n"); return -1; }
    static int pid_ctr=1;
    process_t *p=&process_table[slot];
    p->pid=pid_ctr++;
    p->state=PROC_READY;
    int i; for(i=0;name[i]&&i<PROC_NAME_LEN-1;i++) p->name[i]=name[i];
    p->name[i]='\0';
    unsigned char *top=stacks[slot]+STACK_SIZE;
    top-=4; *((unsigned int*)top)=(unsigned int)entry;
    top-=4; *((unsigned int*)top)=0;
    p->cpu.esp=(unsigned int)top;
    p->cpu.ebp=0; p->cpu.eip=(unsigned int)entry;
    p->cpu.eflags=0x200;
    p->cpu.eax=p->cpu.ebx=p->cpu.ecx=p->cpu.edx=0;
    p->cpu.esi=p->cpu.edi=0;
    p->stack_base=(unsigned int)stacks[slot];
    p->stack_size=STACK_SIZE; p->ticks_used=0;
    process_count++;
    print("[PROC] Created: "); print(p->name);
    print(" (PID "); kprint_int(p->pid); print(")\n");
    return p->pid;
}

void exit_process(void) {
    if(current_pid<0) return;
    process_t *p=get_proc(current_pid);
    if(!p) return;
    p->state=PROC_DEAD; process_count--;
    print("[PROC] Exited: "); print(p->name); print("\n");
    current_pid=-1; schedule();
}

void block_process(int pid) {
    process_t *p=get_proc(pid); if(p) p->state=PROC_BLOCKED;
}
void unblock_process(int pid) {
    process_t *p=get_proc(pid);
    if(p&&p->state==PROC_BLOCKED) p->state=PROC_READY;
}

void init_scheduler(void) {
    int i; for(i=0;i<MAX_PROCESSES;i++){
        process_table[i].state=PROC_DEAD;
        process_table[i].pid=-1;
    }
    process_count=0; current_pid=-1;
    register_interrupt_handler(IRQ0_SCHED, sched_tick);
    print("Scheduler initialised (Round-Robin).\n");
}

void list_processes(void) {
    print("\n PID  State    Name\n");
    print(" ---  -------  ----\n");
    int i;
    for(i=0;i<MAX_PROCESSES;i++){
        if(process_table[i].state==PROC_DEAD) continue;
        print("  "); kprint_int(process_table[i].pid); print("  ");
        switch(process_table[i].state){
            case PROC_READY:   print("READY  "); break;
            case PROC_RUNNING: print("RUN    "); break;
            case PROC_BLOCKED: print("BLOCK  "); break;
            default:           print("?      "); break;
        }
        print("  "); print(process_table[i].name);
        print(" ("); kprint_int((int)process_table[i].ticks_used);
        print(" ticks)\n");
    }
    print("\n");
}

int get_current_pid(void)   { return current_pid; }
int get_process_count(void) { return process_count; }
