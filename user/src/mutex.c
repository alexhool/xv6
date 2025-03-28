#include "user.h"
#include "threads.h"

// Global variables 
struct mutex m;
struct condvar cv;
int shared_data = 0;
int wait_count = 0;
int signal_count = 0;
int broadcast_done = 0;

void idk(void) {}


// Test 1: Basic wait and signal
void *waiter(void *arg) {
  int id = (int)arg;
  printf(1, "Waiter %d: Starting\n", id);
  
  mutex_acquire(&m);
  printf(1, "Waiter %d: Acquired mutex\n", id);
  
  while (shared_data < id + 1) {
    printf(1, "Waiter %d: Waiting for shared_data >= %d (current: %d)\n", 
           id, id + 1, shared_data);
    
    wait_count++;
    cond_wait(&cv, &m);
    printf(1, "Waiter %d: Woke up, shared_data is now %d\n", id, shared_data);
  }
  
  printf(1, "Waiter %d: Condition met\n", id);
  mutex_release(&m);
  
  printf(1, "Waiter %d: Exiting\n", id);
  exit();
  return 0;
}

void *signaler(void *arg) {
  printf(1, "Signaler: Starting\n");
  
  // Wait to make sure waiters have time to wait
  sleep(20);
  
  for (int i = 1; i <= 3; i++) {
    sleep(10);
    
    mutex_acquire(&m);
    printf(1, "Signaler: Acquired mutex\n");
    
    shared_data = i;
    printf(1, "Signaler: Incremented shared_data to %d, signaling\n", i);
    
    signal_count++;
    cond_signal(&cv);
    
    mutex_release(&m);
    printf(1, "Signaler: Released mutex\n");
  }
  
  printf(1, "Signaler: Exiting\n");
  exit();
  return 0;
}

// Test 2: Multiple waiters with broadcast
void *broadcast_waiter(void *arg) {
  int id = (int)arg;
  printf(1, "Broadcast Waiter %d: Starting\n", id);
  
  mutex_acquire(&m);
  
  while (!broadcast_done) {
    printf(1, "Broadcast Waiter %d: Waiting for broadcast\n", id);
    wait_count++;
    cond_wait(&cv, &m);
    printf(1, "Broadcast Waiter %d: Woke up\n", id);
  }
  
  printf(1, "Broadcast Waiter %d: Broadcast received\n", id);
  mutex_release(&m);
  
  printf(1, "Broadcast Waiter %d: Exiting\n", id);
  exit();
  return 0;
}

void *broadcaster(void *arg) {
  printf(1, "Broadcaster: Starting\n");
  
  // Wait to make sure waiters have time to wait
  sleep(30);
  
  mutex_acquire(&m);
  printf(1, "Broadcaster: Acquired mutex\n");
  
  broadcast_done = 1;
  printf(1, "Broadcaster: Setting broadcast flag, signaling all waiters\n");
  
  // Signal multiple times to wake up all waiters
  for (int i = 0; i < 3; i++) {
    cond_signal(&cv);
    signal_count++;
  }
  
  mutex_release(&m);
  printf(1, "Broadcaster: Released mutex\n");
  
  printf(1, "Broadcaster: Exiting\n");
  exit();
  return 0;
}

// Test 3: Lost wakeup prevention
void *early_wakeup_waiter(void *arg) {
  printf(1, "Early Wakeup Waiter: Starting\n");
  
  mutex_acquire(&m);
  printf(1, "Early Wakeup Waiter: Acquired mutex\n");
  
  // Set a flag for the signaler
  shared_data = 1;
  
  // Hold the mutex for a while to ensure the signaler has to wait
  printf(1, "Early Wakeup Waiter: Holding mutex briefly\n");
  sleep(10);
  
  printf(1, "Early Wakeup Waiter: About to wait\n");
  wait_count++;
  cond_wait(&cv, &m);
  printf(1, "Early Wakeup Waiter: Woke up\n");
  
  mutex_release(&m);
  printf(1, "Early Wakeup Waiter: Exiting\n");
  exit();
  return 0;
}

void *early_signaler(void *arg) {
  printf(1, "Early Signaler: Starting\n");
  
  // Wait for waiter to set the flag
  while (1) {
    mutex_acquire(&m);
    if (shared_data == 1) {
      printf(1, "Early Signaler: Flag detected, will signal soon\n");
      mutex_release(&m);
      break;
    }
    mutex_release(&m);
    sleep(1);
  }
  
  // Signal before the waiter is actually waiting
  printf(1, "Early Signaler: Signaling before waiter calls cond_wait\n");
  mutex_acquire(&m);
  shared_data = 2;
  signal_count++;
  cond_signal(&cv);
  mutex_release(&m);
  
  printf(1, "Early Signaler: Exiting\n");
  exit();
  return 0;
}

void run_test1() {
  printf(1, "\n=== Test 1: Basic Wait and Signal ===\n");
  
  wait_count = 0;
  signal_count = 0;
  shared_data = 0;
  
  // Initialize synchronization primitives
  if (mutex_init(&m) < 0 || cond_init(&cv) < 0) {
    printf(1, "Failed to initialize synchronization primitives\n");
    return;
  }
  
  // Create waiter threads
  int waiter_tids[3];
  for (int i = 0; i < 3; i++) {
    waiter_tids[i] = thread_create(waiter, (void*)i);
    if (waiter_tids[i] < 0) {
      printf(1, "Failed to create waiter thread %d\n", i);
      return;
    }
  }
  
  // Create signaler thread
  int signaler_tid = thread_create(signaler, 0);
  if (signaler_tid < 0) {
    printf(1, "Failed to create signaler thread\n");
    return;
  }
  
  // Wait for all threads to complete
  for (int i = 0; i < 3; i++) {
    thread_wait(waiter_tids[i]);
  }
  thread_wait(signaler_tid);
  
  printf(1, "Test 1: Completed. Wait count: %d, Signal count: %d\n", 
         wait_count, signal_count);
}

void run_test2() {
  printf(1, "\n=== Test 2: Multiple Waiters with Broadcast ===\n");
  
  wait_count = 0;
  signal_count = 0;
  broadcast_done = 0;
  
  // Initialize synchronization primitives
  if (mutex_init(&m) < 0 || cond_init(&cv) < 0) {
    printf(1, "Failed to initialize synchronization primitives\n");
    return;
  }
  
  // Create broadcast waiter threads
  int waiter_tids[3];
  for (int i = 0; i < 3; i++) {
    waiter_tids[i] = thread_create(broadcast_waiter, (void*)i);
    if (waiter_tids[i] < 0) {
      printf(1, "Failed to create broadcast waiter thread %d\n", i);
      return;
    }
  }
  
  // Create broadcaster thread
  int broadcaster_tid = thread_create(broadcaster, 0);
  if (broadcaster_tid < 0) {
    printf(1, "Failed to create broadcaster thread\n");
    return;
  }
  
  // Wait for all threads to complete
  for (int i = 0; i < 3; i++) {
    thread_wait(waiter_tids[i]);
  }
  thread_wait(broadcaster_tid);
  
  printf(1, "Test 2: Completed. Wait count: %d, Signal count: %d\n", 
         wait_count, signal_count);
}

void run_test3() {
  printf(1, "\n=== Test 3: Lost Wakeup Prevention ===\n");
  
  wait_count = 0;
  signal_count = 0;
  shared_data = 0;
  
  // Initialize synchronization primitives
  if (mutex_init(&m) < 0 || cond_init(&cv) < 0) {
    printf(1, "Failed to initialize synchronization primitives\n");
    return;
  }
  
  // Create the early waiter and signaler
  int waiter_tid = thread_create(early_wakeup_waiter, 0);
  if (waiter_tid < 0) {
    printf(1, "Failed to create early wakeup waiter thread\n");
    return;
  }
  
  int signaler_tid = thread_create(early_signaler, 0);
  if (signaler_tid < 0) {
    printf(1, "Failed to create early signaler thread\n");
    return;
  }
  
  // Wait for both threads to complete
  thread_wait(waiter_tid);
  thread_wait(signaler_tid);
  
  printf(1, "Test 3: Completed. Wait count: %d, Signal count: %d\n", 
         wait_count, signal_count);
}

int main() {
  printf(1, "Starting Comprehensive Condition Variable Tests\n");
  
  run_test1();  // Basic wait and signal
  run_test2();  // Multiple waiters with broadcast
  run_test3();  // Lost wakeup prevention
  
  printf(1, "\nAll tests completed!\n");
  exit();
}