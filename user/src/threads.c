#include "threads.h"
#include "atomics.h"
#include "user.h"
#include "free_stack_and_exit.h"

int thread_create(void *(*start_routine)(void *), void *arg) {
  void *stack;
  int pid;

  if (start_routine == 0) {
    return -1;
  }

  if ((stack = malloc(4096)) == 0) {
    return -1;
  }

  pid = clone(stack, 4096);
  if (pid == 0) {
    start_routine(arg);
    free_stack_and_exit(stack);
  } else if (pid < 0) {
    free(stack);
  }
  return pid;
}

int thread_wait(int pid) {
  return waitpid(pid) == 0 ? pid : -1;
}

int spinlock_init(struct spinlock *s) {
  if (s == 0) {
    return -1;
  }

  if (s->pid != 0) {
    return -1;
  }

  atomic_init(&s->locked, 0);
  s->pid = getpid();
  return 0;
}

int spinlock_acquire(struct spinlock *s) {
  int expected = 0;

  if (s == 0) {
    return -1;
  }

  if (s->pid == getpid() && atomic_load(&s->locked)) {
    return -1;
  }

  while (!atomic_compare_exchange_strong(&s->locked, &expected, 1)) {
    expected = 0;
  }

  return 0;
}

int spinlock_release(struct spinlock *s) {
  if (s == 0) {
    return -1;
  }

  if (s->pid != getpid()) {
    return -1;
  }

  if (!atomic_load(&s->locked)) {
    return -1;
  }

  atomic_store(&s->locked, 0);
  s->pid = 0;
  return 0;
}

int mutex_init(struct mutex *m) {
  if (m == 0) {
    return -1;
  }

  atomic_init(&m->locked, 0);
  m->chan = m;
  return 0;
}
 
int mutex_acquire(struct mutex *m) {
  int expected = 0;

  if (m == 0) {
    return -1;
  }

  // fast path -> try to get the mutex immediately
  if (atomic_compare_exchange_strong(&m->locked, &expected, 1)) {
    return 0;
  }

  // slow path -> need to sleep, and wait till we can cop mutex
  while (1) {
    setpark(m->chan);
    // check if mutex was released after we decided to sleep
    expected = 0;
    if (atomic_compare_exchange_strong(&m->locked, &expected, 1)) {
      return 0;
    }
    park(m->chan);
    // when we wake up, try to acquire again (may loop if multiple sleepers)
    // stay in the loop of setpark and park 
  }
}

int mutex_release(struct mutex *m) {
  if (m == 0) {
    return -1;
  }

  if (!atomic_load(&m->locked)) {
    return -1;
  }

  atomic_store(&m->locked, 0);
  // wake up one waiting thread (if one exists)
  unpark(m->chan);
  return 0;
}

// producer consumer type
int cond_init(struct condvar *cond) {
  if (cond == 0) {
    return -1;
  }

  cond->chan = (void *) cond; // same as mutex -> use addy of cond val as chan id
  return 0;
}

int cond_wait(struct condvar *cond, struct mutex *m) {
  if (cond == 0 || m == 0) {
    return -1;
  }
  
  void *chan = cond->chan;
  
  // release mutex and park
  mutex_release(m);
  
  // park the current thread via cond channel
  park(chan);

  // stuff happens
  
  // when unparked, reacquire the mutex
  // make sure this call doesn't fail silently
  if (mutex_acquire(m) < 0) {
    return -1;
  }
  return 0;
}

int cond_signal(struct condvar *cond) {
  if (cond == 0) {
    return -1;
  }

  // unpark one thread waiting via this conditions channel
  unpark(cond->chan);
  return 0;
}