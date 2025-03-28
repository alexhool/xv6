#include "asm/x86.h"
#include "types.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "mmu.h"
#include "proc.h"
#include "spinlock.h"
#include "sched.h"

struct {
  struct spinlock lock;
  struct proc proc[NPROC];
} ptable;

static struct proc *initproc;

int nextpid = 1;
extern void forkret(void);
extern void trapret(void);

static void updateschedinfo(struct proc *p, enum procstate state);
static void wakeup1(void *chan);

void
pinit(void)
{
  initlock(&ptable.lock, "ptable");
}

// Must be called with interrupts disabled
int
cpuid() {
  return mycpu()-cpus;
}

// Must be called with interrupts disabled to avoid the caller being
// rescheduled between reading lapicid and running through the loop.
struct cpu*
mycpu(void)
{
  int apicid, i;

  if(readeflags()&FL_IF)
    panic("mycpu called with interrupts enabled\n");

  apicid = lapicid();
  // APIC IDs are not guaranteed to be contiguous. Maybe we should have
  // a reverse map, or reserve a register to store &cpus[i].
  for (i = 0; i < ncpu; ++i) {
    if (cpus[i].apicid == apicid)
      return &cpus[i];
  }
  panic("unknown apicid\n");
}

// Disable interrupts so that we are not rescheduled
// while reading proc from the cpu structure
struct proc*
myproc(void) {
  struct cpu *c;
  struct proc *p;
  pushcli();
  c = mycpu();
  p = c->proc;
  popcli();
  return p;
}

static void
updateschedinfo(struct proc *p, enum procstate state)
{
  if (p->state == RUNNING) {
    p->info.execution_time += ticks - p->state_ticks;
  } else if (p->state == RUNNABLE) {
    p->info.wait_time += ticks - p->state_ticks;
  } else if (p->state == SLEEPING) {
    p->info.io_time += ticks - p->state_ticks;
  }

  if (state == ZOMBIE) {
    p->info.exit_time = ticks;
    p->info.response_time = ticks - p->info.creation_time;
  }
  p->state = state;
  p->state_ticks = ticks;
}

//PAGEBREAK: 32
// Look in the process table for an UNUSED proc.
// If found, change state to EMBRYO and initialize
// state required to run in the kernel.
// Otherwise return 0.
static struct proc*
allocproc(void)
{
  struct proc *p;
  char *sp;

  acquire(&ptable.lock);

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++)
    if(p->state == UNUSED)
      goto found;

  release(&ptable.lock);
  return 0;

found:
  p->state = EMBRYO;
  p->pid = nextpid++;
  p->policy = SCHED_RR;
  p->priority = 0;

  p->info.creation_time = ticks;
  p->info.exit_time = 0;
  p->info.response_time = 0;
  p->info.execution_time = 0;
  p->info.wait_time = 0;
  p->info.io_time = 0;
  p->state_ticks = ticks;

  release(&ptable.lock);

  // Allocate kernel stack.
  if((p->kstack = kalloc()) == 0){
    p->state = UNUSED;
    return 0;
  }
  sp = p->kstack + KSTACKSIZE;

  // Leave room for trap frame.
  sp -= sizeof *p->tf;
  p->tf = (struct trapframe*)sp;

  // Set up new context to start executing at forkret,
  // which returns to trapret.
  sp -= 4;
  *(uint*)sp = (uint)trapret;

  sp -= sizeof *p->context;
  p->context = (struct context*)sp;
  memset(p->context, 0, sizeof *p->context);
  p->context->eip = (uint)forkret;

  return p;
}

//PAGEBREAK: 32
// Set up first user process.
void
userinit(void)
{
  struct proc *p;
  extern char _binary_initcode_start[], _binary_initcode_size[];

  p = allocproc();
  
  initproc = p;
  if((p->pgdir = setupkvm()) == 0)
    panic("userinit: out of memory?");
  inituvm(p->pgdir, _binary_initcode_start, (int)_binary_initcode_size);
  p->sz = PGSIZE;
  p->owner = p;
  p->thread = 0;
  initlock(&p->lock, "threadlock");
  memset(p->tf, 0, sizeof(*p->tf));
  p->tf->cs = (SEG_UCODE << 3) | DPL_USER;
  p->tf->ds = (SEG_UDATA << 3) | DPL_USER;
  p->tf->es = p->tf->ds;
  p->tf->ss = p->tf->ds;
  p->tf->eflags = FL_IF;
  p->tf->esp = PGSIZE;
  p->tf->eip = 0;  // beginning of initcode.S

  safestrcpy(p->name, "initcode", sizeof(p->name));
  p->cwd = namei("/");

  // this assignment to p->state lets other cores
  // run this process. the acquire forces the above
  // writes to be visible, and the lock is also needed
  // because the assignment might not be atomic.
  acquire(&ptable.lock);

  updateschedinfo(p, RUNNABLE);

  release(&ptable.lock);
}

// Grow current process's memory by n bytes.
// Return 0 on success, -1 on failure.
int
growproc(int n)
{
  uint sz;
  struct proc *curproc = myproc();
  acquire(&curproc->owner->lock);
  sz = curproc->owner->sz;
  if(n > 0){
    if((sz = allocuvm(curproc->pgdir, sz, sz + n)) == 0) {
      release(&curproc->owner->lock);
      return -1;
    }
  } else if(n < 0){
    if((sz = deallocuvm(curproc->pgdir, sz, sz + n)) == 0) {
      release(&curproc->owner->lock);
      return -1;
    }
  }
  curproc->owner->sz = sz;
  curproc->sz = sz;
  switchuvm(curproc);
  release(&curproc->owner->lock);
  return 0;
}

// Create a new process copying p as the parent.
// Sets up stack to return as if from system call.
// Caller must set state of returned proc to RUNNABLE.
int
fork(void)
{
  int i, pid;
  struct proc *np;
  struct proc *curproc = myproc();

  // Allocate process.
  if((np = allocproc()) == 0){
    return -1;
  }

  acquire(&curproc->owner->lock);

  // Copy process state from proc.
  if((np->pgdir = copyuvm(curproc->pgdir, curproc->owner->sz)) == 0){
    release(&curproc->owner->lock);
    kfree(np->kstack);
    np->kstack = 0;
    np->state = UNUSED;
    return -1;
  }
  np->sz = curproc->owner->sz;
  np->parent = curproc;
  np->owner = np;
  np->thread = 0;
  initlock(&np->lock, "threadlock");
  *np->tf = *curproc->tf;

  // Clear %eax so that fork returns 0 in the child.
  np->tf->eax = 0;

  for(i = 0; i < NOFILE; i++)
    if(curproc->owner->ofile[i])
      np->ofile[i] = filedup(curproc->owner->ofile[i]);
  np->cwd = idup(curproc->owner->cwd);

  release(&curproc->owner->lock);

  safestrcpy(np->name, curproc->name, sizeof(curproc->name));

  pid = np->pid;

  acquire(&ptable.lock);

  updateschedinfo(np, RUNNABLE);

  release(&ptable.lock);

  // checkpreempt();

  return pid;
}

int
clone(void *stack, int stack_size)
{
  int i, pid;
  uint ebp, *bp;
  struct proc *np;
  struct proc *curproc = myproc();
  uint parent_bottom = curproc->tf->esp;
  uint parent_size = PGROUNDUP(parent_bottom) - parent_bottom;
  uint stack_top = (uint) stack + stack_size;
  uint stack_bottom = stack_top - parent_size;
  int stack_offset = stack_bottom - parent_bottom;

  if (stack == 0 || stack_size < parent_size) {
    return -1;
  }

  // Allocate process.
  if ((np = allocproc()) == 0) {
    return -1;
  }

  acquire(&curproc->owner->lock);

  // Share process state from proc.
  np->pgdir = curproc->pgdir;
  np->sz = curproc->owner->sz;
  np->parent = curproc;
  np->owner = curproc->owner;
  np->thread = 1;
  *np->tf = *curproc->tf;

  // Setup stack stuff.
  memmove((void*) stack_bottom, (void*) parent_bottom, parent_size);
  ebp = curproc->tf->ebp;
  // do {
  //   bp = (uint*) (ebp + stack_offset);
  //   ebp = *(uint*) ebp;
  //   *bp = ebp + stack_offset;
  // } while (*((uint*) bp + 1) != 0xFFFFFFFF); // idk if frame 1 saved_ebp should be updated
  while (*((uint*) ebp + 1) != 0xFFFFFFFF) {
    bp = (uint*) (ebp + stack_offset);
    ebp = *(uint*) ebp;
    *bp = ebp + stack_offset;
  }
  np->tf->esp = stack_bottom;
  np->tf->ebp = curproc->tf->ebp + stack_offset;

  // Clear %eax so that fork returns 0 in the child.
  np->tf->eax = 0;

  for (i = 0; i < NOFILE; i++) {
    if (curproc->owner->ofile[i]) {
      np->ofile[i] = curproc->owner->ofile[i];
    }
  }
  np->cwd = curproc->owner->cwd;

  release(&curproc->owner->lock);

  safestrcpy(np->name, curproc->name, sizeof(curproc->name));

  pid = np->pid;

  acquire(&ptable.lock);

  updateschedinfo(np, RUNNABLE);

  release(&ptable.lock);

  // checkpreempt();

  return pid;
}

// Exit the current process.  Does not return.
// An exited process remains in the zombie state
// until its parent calls wait() to find out it exited.
void
exit(void)
{
  struct proc *curproc = myproc();
  struct proc *p;
  int fd;

  if(curproc == initproc)
    panic("init exiting");

  // Close all open files.
  if (!curproc->thread) {
    for(fd = 0; fd < NOFILE; fd++){
      if(curproc->ofile[fd]){
        fileclose(curproc->ofile[fd]);
        curproc->ofile[fd] = 0;
      }
    }

    begin_op();
    iput(curproc->cwd);
    end_op();
    curproc->cwd = 0;
  }

  acquire(&ptable.lock);

  // Parent might be sleeping in wait().
  wakeup1(curproc->parent);

  // Pass abandoned children to init.
  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    if(p->parent == curproc){
      p->parent = initproc;
      if(p->state == ZOMBIE)
        wakeup1(initproc);
    }
  }

  // Jump into the scheduler, never to return.
  updateschedinfo(curproc, ZOMBIE);
  sched();
  panic("zombie exit");
}

// Wait for a child process to exit and return its pid.
// Return -1 if this process has no children.
int
wait(void)
{
  struct proc *p;
  int havekids, pid;
  struct proc *curproc = myproc();

  acquire(&ptable.lock);
  for(;;){
    // Scan through table looking for exited children.
    havekids = 0;
    for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
      if(p->parent != curproc)
        continue;
      havekids = 1;
      if(p->state == ZOMBIE){
        // Found one.
        pid = p->pid;
        kfree(p->kstack);
        p->kstack = 0;
        if (!p->thread) {
          freevm(p->pgdir);
        }
        p->pid = 0;
        p->parent = 0;
        p->owner = 0;
        p->thread = 0;
        p->name[0] = 0;
        p->killed = 0;
        p->state = UNUSED;
        release(&ptable.lock);
        return pid;
      }
    }

    // No point waiting if we don't have any children.
    if(!havekids || curproc->killed){
      release(&ptable.lock);
      return -1;
    }

    // Wait for children to exit.  (See wakeup1 call in proc_exit.)
    sleep(curproc, &ptable.lock);  //DOC: wait-sleep
  }
}

int
waitinfo(struct schedinfo *info)
{
  struct proc *p;
  int havekids, pid;
  struct proc *curproc = myproc();

  acquire(&ptable.lock);
  for(;;){
    // Scan through table looking for exited children.
    havekids = 0;
    for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
      if(p->parent != curproc)
        continue;
      havekids = 1;
      if(p->state == ZOMBIE){
        // Found one.
        pid = p->pid;
        kfree(p->kstack);
        p->kstack = 0;
        if (!p->thread) {
          freevm(p->pgdir);
        }
        p->pid = 0;
        p->parent = 0;
        p->owner = 0;
        p->thread = 0;
        p->name[0] = 0;
        p->killed = 0;
        p->state = UNUSED;
        info->creation_time = p->info.creation_time;
        info->exit_time = p->info.exit_time;
        info->response_time = p->info.response_time;
        info->execution_time = p->info.execution_time;
        info->wait_time = p->info.wait_time;
        info->io_time = p->info.io_time;
        release(&ptable.lock);
        return pid;
      }
    }

    // No point waiting if we don't have any children.
    if(!havekids || curproc->killed){
      release(&ptable.lock);
      return -1;
    }

    // Wait for children to exit.  (See wakeup1 call in proc_exit.)
    sleep(curproc, &ptable.lock);  //DOC: wait-sleep
  }
}

int
waitpid(int pid)
{
  struct proc *p;
  int found;
  struct proc *curproc = myproc();

  if (pid < 1) {
    return -1;
  }

  acquire(&ptable.lock);
  for(;;) {
    found = 0;
    for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
      if (p->parent != curproc || p->pid != pid) {
        continue;
      }
      found = 1;
      if (p->state == ZOMBIE) {
        kfree(p->kstack);
        p->kstack = 0;
        if (!p->thread) {
          freevm(p->pgdir);
        }
        p->pid = 0;
        p->parent = 0;
        p->owner = 0;
        p->thread = 0;
        p->name[0] = 0;
        p->killed = 0;
        p->state = UNUSED;
        release(&ptable.lock);
        return 0;
      }
    }

    if (!found || curproc->killed) {
      release(&ptable.lock);
      return -1;
    }

    sleep(curproc, &ptable.lock);
  }
}

//PAGEBREAK: 42
void
checkpreempt(void)
{
  struct proc *p;
  struct proc *curproc = myproc();
  int preempted = 0;

  acquire(&ptable.lock);
  if (curproc && curproc->state == RUNNING) {
    for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
      if (p->state == RUNNABLE) { // && p != curproc) {
        if (p->policy < curproc->policy ||
            (p->policy == curproc->policy && p->priority > curproc->priority) ||
            (p->policy == SCHED_RR && curproc->policy == SCHED_RR && p->priority == curproc->priority)) {
          release(&ptable.lock);
          yield();
          preempted = 1;
          break;
        }
      }
    }
  }
  if (!preempted) {
    release(&ptable.lock);
  }
}

int
setscheduler(int pid, int policy, int priority)
{
  struct proc *p;
  struct proc *curproc = myproc();
  int validpid = 0;

  if (pid < 1 || (policy != SCHED_FIFO && policy != SCHED_RR && policy != SCHED_OTHER) || priority < 0) {
    return -1;
  }

  // make sure any priority above 2 is ceilinged at 2
  if (policy == SCHED_OTHER && priority > 2) {
    priority = 2;
  }

  acquire(&ptable.lock);
  for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
    if (p->pid == pid && (p == curproc || p->parent == curproc)) {
      p->policy = policy;
      p->priority = priority;
      validpid = 1;
      // cprintf("[setsched] policy: %d, priority: %d\n", p->policy, p->priority);
      break;
    }
  }
  release(&ptable.lock);

  checkpreempt();

  if (!validpid) {
    return -1;
  }

  return 0;
}

// Per-CPU process scheduler.
// Each CPU calls scheduler() after setting itself up.
// Scheduler never returns.  It loops, doing:
//  - choose a process to run
//  - swtch to start running that process
//  - eventually that process transfers control
//      via swtch back to the scheduler.
void
scheduler(void)
{
  struct proc *p, *topproc, *toprr;
  struct cpu *c = mycpu();
  static struct proc *prevrr = 0;
  static struct proc *prevother1 = 0; // for RR on queue 1
  static struct proc *prevother2 = 0; // for RR on queue 2
  c->proc = 0;

  for(;;){
    // Enable interrupts on this processor.
    sti();

    // Loop over process table looking for process to run.
    topproc = 0;
    toprr = 0;
    acquire(&ptable.lock);
    // SCHED_FIFO
    for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
      if (p->state != RUNNABLE || p->policy != SCHED_FIFO) {
        continue;
      }
      if (topproc == 0 || p->priority > topproc->priority) {
        topproc = p;
      }
    }

    // SCHED_RR
    if (!topproc) {
      p = prevrr ? prevrr + 1 : ptable.proc;
      for (int i = 0; i < NPROC; i++) {
        if (p >= &ptable.proc[NPROC]) {
          p = ptable.proc;
        }
        if (p->state == RUNNABLE && p->policy == SCHED_RR) {
          if (toprr == 0 || p->priority > toprr->priority) {
            toprr = p;
          }
        }
        p++;
      }
      if (toprr) {
        topproc = toprr;
        prevrr = toprr;
      }
    }

    // SCHED_OTHER - Multi-level feedback queue
    if (!topproc) {
      struct proc *queue0proc = 0;  // FIFO for priority 0
      struct proc *queue1proc = 0;  // RR for priority 1
      struct proc *queue2proc = 0;  // RR for priority 2
      
      // check for any priority 2 processes, capped at 2 via setscheudler 
      p = prevother2 ? prevother2 + 1 : ptable.proc;
      for (int i = 0; i < NPROC; i++) {
        if (p >= &ptable.proc[NPROC]) {
          p = ptable.proc;
        }
        if (p->state == RUNNABLE && p->policy == SCHED_OTHER && p->priority == 2) {
          queue2proc = p;
          prevother2 = p;
          break; // found queue 2 proc
        }
        p++;
      }
      
      // if no queue 2 procs ->check for queue 1 procs
      if (!queue2proc) {
        p = prevother1 ? prevother1 + 1 : ptable.proc;
        for (int i = 0; i < NPROC; i++) {
          if (p >= &ptable.proc[NPROC]) {
            p = ptable.proc;
          }
          if (p->state == RUNNABLE && p->policy == SCHED_OTHER && p->priority == 1) {
            queue1proc = p;
            prevother1 = p;
            break; // found queue 1 proc
          }
          p++;
        }
      }
      
      // if no priority 2 or 1 processes -> check for priority 0 processes
      if (!queue2proc && !queue1proc) {
        for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
          if (p->state != RUNNABLE || p->policy != SCHED_OTHER || p->priority != 0) {
            continue;
          }
          
          // for queu 0, use FIFO
          if (queue0proc == 0 || p->info.creation_time < queue0proc->info.creation_time) {
            queue0proc = p;
          }
        }
      }
      
      // select the highest priority process available
      if (queue2proc) {
        topproc = queue2proc;
      } else if (queue1proc) {
        topproc = queue1proc;
      } else if (queue0proc) {
        topproc = queue0proc;
      }
    }

    if (topproc) {
      // Switch to chosen process.  It is the process's job
      // to release ptable.lock and then reacquire it
      // before jumping back to us.
      c->proc = topproc;
      switchuvm(topproc);
      updateschedinfo(topproc, RUNNING);

      swtch(&(c->scheduler), topproc->context);
      switchkvm();

      // Process is done running for now.
      // It should have changed its p->state before coming back.
      c->proc = 0;
    }
    release(&ptable.lock);
  }
}

// Enter scheduler.  Must hold only ptable.lock
// and have changed proc->state. Saves and restores
// intena because intena is a property of this
// kernel thread, not this CPU. It should
// be proc->intena and proc->ncli, but that would
// break in the few places where a lock is held but
// there's no process.
void
sched(void)
{
  int intena;
  struct proc *p = myproc();

  if(!holding(&ptable.lock))
    panic("sched ptable.lock");
  if(mycpu()->ncli != 1)
    panic("sched locks");
  if(p->state == RUNNING)
    panic("sched running");
  if(readeflags()&FL_IF)
    panic("sched interruptible");
  intena = mycpu()->intena;
  swtch(&p->context, mycpu()->scheduler);
  mycpu()->intena = intena;
}

// Give up the CPU for one scheduling round.
void
yield(void)
{
  acquire(&ptable.lock);  //DOC: yieldlock
  updateschedinfo(myproc(), RUNNABLE);
  sched();
  release(&ptable.lock);
}

// A fork child's very first scheduling by scheduler()
// will swtch here.  "Return" to user space.
void
forkret(void)
{
  static int first = 1;
  // Still holding ptable.lock from scheduler.
  release(&ptable.lock);

  if (first) {
    // Some initialization functions must be run in the context
    // of a regular process (e.g., they call sleep), and thus cannot
    // be run from main().
    first = 0;
    iinit(ROOTDEV);
    initlog(ROOTDEV);
  }

  // Return to "caller", actually trapret (see allocproc).
}

// Atomically release lock and sleep on chan.
// Reacquires lock when awakened.
void
sleep(void *chan, struct spinlock *lk)
{
  struct proc *p = myproc();

  if(p == 0)
    panic("sleep");

  if(lk == 0)
    panic("sleep without lk");

  // Must acquire ptable.lock in order to
  // change p->state and then call sched.
  // Once we hold ptable.lock, we can be
  // guaranteed that we won't miss any wakeup
  // (wakeup runs with ptable.lock locked),
  // so it's okay to release lk.
  if(lk != &ptable.lock){  //DOC: sleeplock0
    acquire(&ptable.lock);  //DOC: sleeplock1
    release(lk);
  }
  // Go to sleep.
  p->chan = chan;
  updateschedinfo(p, SLEEPING);

  sched();

  // Tidy up.
  p->chan = 0;

  // Reacquire original lock.
  if(lk != &ptable.lock){  //DOC: sleeplock2
    release(&ptable.lock);
    acquire(lk);
  }
}

//PAGEBREAK!
// Wake up all processes sleeping on chan.
// The ptable lock must be held.
static void
wakeup1(void *chan)
{
  struct proc *p;

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++)
    if(p->state == SLEEPING && p->chan == chan)
      updateschedinfo(p, RUNNABLE);
}

// Wake up all processes sleeping on chan.
void
wakeup(void *chan)
{
  acquire(&ptable.lock);
  wakeup1(chan);
  release(&ptable.lock);
}

// Kill the process with the given pid.
// Process won't exit until it returns
// to user space (see trap in trap.c).
int
kill(int pid)
{
  struct proc *p;

  acquire(&ptable.lock);
  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    if(p->pid == pid){
      p->killed = 1;
      // Wake process from sleep if necessary.
      if(p->state == SLEEPING) {
        updateschedinfo(p, RUNNABLE);
        release(&ptable.lock);
        checkpreempt();
      } else {
        release(&ptable.lock);
      }
      return 0;
    }
  }
  release(&ptable.lock);
  return -1;
}

int
park(void *chan)
{
  struct proc *curproc = myproc();

  if (chan == 0) {
    return -1;
  }

  acquire(&ptable.lock);

  // check if theres a pending wakeup for this process
  if (curproc->pending_wakeup && curproc->park_chan == chan) {
    // consume the wakeup wo sleeping
    curproc->pending_wakeup = 0;
    curproc->park_chan = 0;
    release(&ptable.lock);
    return 0;
  }

  // no pending wakeup, so sleep
  curproc->chan = chan;
  curproc->park_chan = chan;
  updateschedinfo(curproc, SLEEPING);
  curproc->park_intention = 0;

  sched();

  release(&ptable.lock);

  return 0;
}

int
setpark(void *chan)
{
  struct proc *curproc = myproc();

  if (chan == 0) {
    return -1;
  }

  acquire(&ptable.lock);
  // update sleep channel and flagg intention to sleep
  curproc->park_chan = chan;
  curproc->park_intention = 1;
  // clear pending wakeup
  curproc->pending_wakeup = 0;
  release(&ptable.lock);

  return 0;
}

int
unpark(void *chan)
{
  struct proc *p;
  int found = 0;

  if (chan == 0) {
    return -1;
  }

  acquire(&ptable.lock);

  // try to find a sleeping process on this channel
  for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
    if (p->state == SLEEPING && p->chan == chan) {
      // wake up this sleeping process
      updateschedinfo(p, RUNNABLE);
      found = 1;
      break;  // UNO proc
    }
  }
  // if no sleeping process found,
  // try to find a process with sleep intention
  if (!found) {
    for (p = ptable.proc; p < &ptable.proc[NPROC]; p++) {
      if (p->park_intention && p->park_chan == chan) {
        // process is not sleeping yet but has made intention to sleep
        p->pending_wakeup = 1;
        found = 1;
        break;  // UNO proc
      }
    }
  }
  release(&ptable.lock);

  return found; //shjould be just one based on lab spec
}

//PAGEBREAK: 36
// Print a process listing to console.  For debugging.
// Runs when user types ^P on console.
// No lock to avoid wedging a stuck machine further.
void
procdump(void)
{
  static char *states[] = {
  [UNUSED]    "unused",
  [EMBRYO]    "embryo",
  [SLEEPING]  "sleep ",
  [RUNNABLE]  "runble",
  [RUNNING]   "run   ",
  [ZOMBIE]    "zombie"
  };
  int i;
  struct proc *p;
  char *state;
  uint pc[10];

  for(p = ptable.proc; p < &ptable.proc[NPROC]; p++){
    if(p->state == UNUSED)
      continue;
    if(p->state >= 0 && p->state < NELEM(states) && states[p->state])
      state = states[p->state];
    else
      state = "???";
    cprintf("%d %s %s", p->pid, state, p->name);
    if(p->state == SLEEPING){
      getcallerpcs((uint*)p->context->ebp+2, pc);
      for(i=0; i<10 && pc[i] != 0; i++)
        cprintf(" %p", pc[i]);
    }
    cprintf("\n");
  }
}
