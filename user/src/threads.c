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
  return -1;
}

int spinlock_acquire(struct spinlock *s) {
  return -1;
}

int spinlock_release(struct spinlock *s) {
  return -1;
}

int mutex_init(struct mutex *m) {
  if (m == 0) {
    return -1;
  }

  m->locked = 0;
  m->chan = m;
  return 0;
}

int mutex_acquire(struct mutex *m) {
  if (m == 0) {
    return -1;
  }
  // fast path -> try to get the mutex immediately
  if (__sync_bool_compare_and_swap(&m->locked, 0, 1)) {
    return 0;
  }
  // slow path -> need to sleep, and wait till we can cop mutex
  while (1) {
    setpark(m->chan);
    // check if mutex was released after we decided to sleep
    if (__sync_bool_compare_and_swap(&m->locked, 0, 1)) {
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

  if (!m->locked) {
    return -1;
  }

  m->locked = 0;
  // wake up one waiting thread (if one exists)
  unpark(m->chan);
  return 0;
}

int cond_init(struct condvar *cond) {
  return -1;
}

int cond_wait(struct condvar *cond, struct mutex *m) {
  return -1;
}

int cond_signal(struct condvar *cond) {
  return -1;
}