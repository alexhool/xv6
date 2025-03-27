#include "user.h"
#include "threads.h"

int value;

void idk(void) {}

void *thread_func(void *arg) {
  int val = (int) arg;
  printf(1, "Thread created with arg: %d\n", val);
  exit();
  return 0;
}

void *inc_func(void *arg) {
  value += (int) arg;
  exit();
  return 0;
}

void testbasicthread() {
  printf(1, "Basic thread creation and waiting\n");

  int pid = thread_create(thread_func, (void *) 1);
  if (pid > 0) {
    printf(1, "Success: creation\n");
  } else {
    printf(1, "Fail: creation\n");
  } 

  int result = thread_wait(pid);
  if (result == pid) {
    printf(1, "Success: waiting\n");
  } else {
    printf(1, "Fail: waiting\n");
  }
}

void testnullfunction() {
  printf(1, "NULL function pointer\n");

  int pid = thread_create(0, (void *) 1);
  if (pid == -1) {
    printf(1, "Success: creation rejected invalid func\n");
  } else {
    printf(1, "Fail: creation accepted invalid func\n");
  }

  int result = thread_wait(pid);
  if (result == -1) {
    printf(1, "Success: waiting rejected invalid pid %d\n", pid);
  } else {
    printf(1, "Fail: waiting accepted invalid pid %d\n", pid);
  }
}

void testsharedmemory() {
  printf(1, "Threads sharing memory\n");
  value = 0;

  int pid1 = thread_create(inc_func, (void *) 5);
  int pid2 = thread_create(inc_func, (void *) 10);

  if (pid1 > 0 && pid2 > 0) {
    printf(1, "Success: creation for shared memory\n");
  } else {
    printf(1, "Fail: creation for shared memory\n");
  }

  thread_wait(pid1);
  thread_wait(pid2);

  printf(1, "Value after thread: %d (expected: 15)\n", value);
  if (value == 15) {
    printf(1, "Success: shared memory\n");
  } else {
    printf(1, "Fail: shared memory\n");
  }
}

void testmultiplethreads() {
  printf(1, "Multiple thread creation and waiting\n");
  int n = 5;
  int pids[n];
  int results[n];
  int success = 1;

  for (int i = 0; i < n; i++) {
    pids[i] = thread_create(thread_func, (void *) i);
    if (pids[i] <= 0) {
      success = 0;
    }
  }

  if (success) {
    printf(1, "Success: multiple creation\n");
  } else {
    printf(1, "Fail: multiple creation\n");
  }

  success = 1;
  for (int i = 0; i < n; i++) {
    results[i] = thread_wait(pids[i]);
    if (results[i] != pids[i]) {
      success = 0;
    }
  }

  if (success) {
    printf(1, "Success: multiple waiting\n");
  } else {
    printf(1, "Fail: multiple waiting\n");
  }
}

void testinvalidwait() {
  printf(1, "Waiting on invalid thread pid\n");

  int result = thread_wait(999);
  if (result == -1) {
    printf(1, "Success: rejected invalid wait\n");
  } else {
    printf(1, "Fail: accepted invalid wait\n");
  }
}

void testinvalidselfwait() {
  printf(1, "Waiting on self\n");

  int self_pid = getpid();
  int result = thread_wait(self_pid);

  if (result == -1) {
    printf(1, "Success: rejected self wait\n");
  } else {
    printf(1, "Fail: accepted self wait\n");
  }
}

int main() {
  printf(1, "\nTest 1 - ");
  testbasicthread();

  printf(1, "\nTest 2 - ");
  testnullfunction();

  printf(1, "\nTest 3 - ");
  testsharedmemory();

  printf(1, "\nTest 4 - ");
  testmultiplethreads();

  printf(1, "\nTest 5 - ");
  testinvalidwait();

  printf(1, "\nTest 6 - ");
  testinvalidselfwait();

  exit();
}