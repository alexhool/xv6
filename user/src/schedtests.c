#include "user.h"
#include "sched.h"

void resettest() {
  int pid;

  printf(1, "\nTesting scheduler reset policies\n");
  printf(1, "Default: policy: %d, priority: %d\n", SCHED_RR, 0);

  // Test fork reset
  printf(1, "\nBefore fork: policy: %d, priority: %d\n", SCHED_FIFO, 10);
  printf(1, "Expected: [fork] policy: %d, priority: %d\n", SCHED_RR, 0);
  setscheduler(getpid(), SCHED_FIFO, 10);
  if ((pid = fork()) < 0) {
    printf(1, "fork failed\n");
  } else if (pid == 0) {
    exit();
  } else {
    wait();
  }

  // Test exec reset
  if ((pid = fork()) < 0) {
    printf(1, "fork failed\n");
  } else if (pid == 0) {
    printf(1, "\nBefore exec: policy: %d, priority: %d\n", SCHED_OTHER, 15);
    printf(1, "Expected: [exec] policy: %d, priority: %d\n", SCHED_RR, 0);
    setscheduler(getpid(), SCHED_OTHER, 15);
    exec("echo", (char*[]){0});
    printf(1, "exec failed\n");
    exit();
  } else {
    wait();
  }

  // Test clone reset
  printf(1, "\nBefore clone: policy: %d, priority: %d\n", SCHED_FIFO, 20);
  printf(1, "Expected: [clone] policy: %d, priority: %d\n", SCHED_RR, 0);
  setscheduler(getpid(), SCHED_FIFO, 20);

  void *stack = malloc(4096);
  if (!stack) {
    printf(1, "malloc failed\n");
    return;
  }

  if ((pid = clone(stack, 4096)) < 0) {
    printf(1, "clone failed\n");
  } else if (pid == 0) {
    exit();
  } else {
    wait();
  }
  free(stack);
}

void fifotest() {
  int pid;

  printf(1, "\nTesting FIFO order\n");

  setscheduler(getpid(), SCHED_FIFO, 10);
  if ((pid = fork()) < 0) {
    printf(1, "fork failed\n");
  } else if (pid == 0) {
    setscheduler(getpid(), SCHED_FIFO, 15);
    exit();
  } else {
    wait();
  }
}

int main() {
  resettest();
  printf(1, "Tests completed\n");
  exit();
}