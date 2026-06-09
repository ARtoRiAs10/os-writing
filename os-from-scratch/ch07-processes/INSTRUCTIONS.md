# Chapter 7 — Implementing Processes

## Key Concepts

### What is a Process?
A process is a running instance of a program. Each process has:
- **PID** (Process ID) — unique identifier
- **State** — READY, RUNNING, BLOCKED, or DEAD
- **CPU context** — snapshot of all registers when not running
- **Stack** — private memory for local variables and function calls
- **Name** — human-readable label

### Single Processing vs Multi-processing

#### Single Processing (bare loop)
```c
void main() {
    while (1) {
        // Do task A
        // Do task B  ← B can't run until A is done
    }
}
```
Simple, but only one thing happens at a time.

#### Multi-processing (with scheduler)
```
Time:  0    1    2    3    4    5    6   (ticks)
CPU:  [A]  [B]  [C]  [A]  [B]  [C]  [A]
```
Each process gets a slice of CPU time. From each process's perspective, it runs continuously.

---

### Process Control Block (PCB)
The OS keeps a **Process Control Block** for each process:
```c
typedef struct {
    int          pid;        // Unique ID
    proc_state_t state;      // READY / RUNNING / BLOCKED / DEAD
    char         name[32];   // Human-readable name
    cpu_state_t  cpu;        // Saved CPU registers
    unsigned int stack_base; // Where stack lives
    unsigned int ticks_used; // CPU time consumed
} process_t;
```

### Process States & Transitions
```
          create()
             │
             ▼
           READY ◄──────────────────┐
             │                      │
    scheduler picks it              │ scheduler preempts
             │                      │
             ▼                      │
          RUNNING ──────────────────┘
             │
             │ wait for I/O
             ▼
          BLOCKED
             │
             │ I/O complete
             ▼
           READY
             │
          exit()
             │
             ▼
            DEAD
```

---

### Context Switch — The Core of Multitasking

A context switch saves the running process's CPU state and loads another's:

```
Process A running:
  EAX=5, EBX=3, ESP=0x8FFE, EIP=0x1045, EFLAGS=0x206

Timer fires → save A's state:
  A.cpu = {eax:5, ebx:3, esp:0x8FFE, eip:0x1045, ...}

Load process B's saved state:
  EAX=2, EBX=7, ESP=0x9FFC, EIP=0x10C2, EFLAGS=0x202

CPU resumes at EIP=0x10C2 → B continues where it left off
```

Why assembly? C cannot directly set `ESP` or jump to an arbitrary `EIP`.

### Initial Stack Layout for a New Process
```
High address  [stack_top]
              ┌──────────────┐
              │ entry address│  ← return address (where process starts)
              ├──────────────┤
              │ 0 (dummy EBP)│
              └──────────────┘
                    ▲
                   ESP on first switch
```
When the context switch does `ret`, it pops `entry` and jumps there.

---

### Round-Robin Scheduling
Each process takes one turn per timer tick in order:
```
Process table: [A:READY] [B:READY] [C:READY]

Tick 1: A runs → becomes READY
Tick 2: B runs → becomes READY
Tick 3: C runs → becomes READY
Tick 4: A runs → ...
```

**Advantages:**
- Fair: every process gets CPU time
- Simple to implement
- Predictable latency

**Disadvantages:**
- All processes have equal priority
- Long tasks hurt short ones (no priority preemption)
- No I/O awareness

### Priority Scheduling (extension idea)
Assign each process a priority (0=lowest, 255=highest):
- Always pick the highest-priority READY process
- Equal priority → round-robin among them

---

### Preemption
**Cooperative** scheduling: processes voluntarily call `yield()` to give up the CPU.
```c
void compute_heavy_task() {
    for (...) {
        // Do work...
        yield();  // Let other processes run
    }
}
```

**Preemptive** scheduling: timer IRQ forcibly switches processes.
```c
// Timer IRQ handler
void scheduler_tick(registers_t *regs) {
    // Automatically called every tick — process has no choice
    schedule();
}
```
Our OS uses **preemptive** scheduling — more realistic and fair.

---

### Process Creation Flow
```c
int pid = create_process(my_function, "my_task");
```
1. Find a free slot in `process_table[]`
2. Assign a new PID
3. Set up initial stack with `entry` as the return address
4. Set `cpu.esp` to point to the prepared stack
5. Mark state as `PROC_READY`
6. Process will run next time the scheduler picks it

---

### Blocking / Unblocking
```c
// Process waiting for keyboard input
block_process(current_pid);   // Mark as BLOCKED, schedule another
// ... time passes, IRQ fires ...
unblock_process(pid);         // Mark as READY again
```
Blocking prevents wasted CPU cycles spent spin-waiting.

---

### Simple Shell (user interaction)
```c
void shell_process(void) {
    char buf[64];
    while (1) {
        print("OS> ");
        kb_readline(buf, 64);
        if (strcmp(buf, "ps") == 0) list_processes();
        else if (strcmp(buf, "help") == 0) print_help();
        else print("Unknown command.\n");
    }
}
```

## Files in This Chapter
| File | Purpose |
|------|---------|
| `process.c/h` | Process table, scheduler, create/exit/block |
| `context_switch.asm` | Low-level register save/restore |

## Build
```bash
nasm context_switch.asm -f elf -o context_switch.o
gcc -ffreestanding -m32 -c process.c -o process.o
```

## Common Mistakes
1. **Stack grows down** — push base address, not top: `stack_top = stack_base + STACK_SIZE`.
2. **Forgetting EFLAGS** — new processes need `IF` flag set (0x200) or interrupts never fire for them.
3. **Wrong EIP** — must save the return address (where execution resumes), not the current instruction.
4. **Segment registers** — must also be saved/restored; forgetting `DS` leads to crashes.
5. **Interrupts during switch** — disable interrupts (`cli`) during critical sections of the switch.
