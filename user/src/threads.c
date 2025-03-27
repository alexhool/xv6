#include "threads.h"
#include "atomics.h"
#include "user.h"
#include "free_stack_and_exit.h"
#include "types.h"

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

int spinlock_init(struct spinlock* s) {
  return -1;
}

int spinlock_acquire(struct spinlock* s) {
  return -1;
}

int spinlock_release(struct spinlock* s) {
  return -1;
}

int mutex_init(struct mutex* m) {
  return -1;
}

int mutex_acquire(struct mutex* m) {
  return -1;
}

int mutex_release(struct mutex* m) {
  return -1;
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