#include "user.h"
#include "threads.h"

struct condvar cv;
struct mutex m;
int shared_data = 0;

void idk(void) {}


void *waiting_thread(void *arg) {
    mutex_acquire(&m);
    while (shared_data == 0) {
        printf(1, "Thread %d waiting...\n", getpid());
        cond_wait(&cv, &m);
    }
    printf(1, "Thread %d unblocked, shared_data: %d\n", getpid(), shared_data);
    mutex_release(&m);
    exit();
    return 0;
}

void *signaling_thread(void *arg) {
    sleep(1);  // Ensure the waiting thread gets to wait first
    mutex_acquire(&m);
    shared_data = 1;
    printf(1, "Signaling thread %d signaling condition variable.\n", getpid());
    cond_signal(&cv);
    mutex_release(&m);
    exit();
    return 0;
}

void test_cond_basic() {
    printf(1, "Basic condition variable test\n");
    shared_data = 0;
    int pid1 = thread_create(waiting_thread, (void*)0);
    int pid2 = thread_create(signaling_thread, (void*)0);
    
    if (pid1 > 0 && pid2 > 0) {
        printf(1, "Success: threads created\n");
    } else {
        printf(1, "Fail: thread creation failed\n");
    }
    
    thread_wait(pid1);
    thread_wait(pid2);
    printf(1, "Test complete.\n");
}

void test_cond_multiple_waiters() {
    printf(1, "Multiple threads waiting on condition variable\n");
    shared_data = 0;
    int pid1 = thread_create(waiting_thread, (void*) 0);
    int pid2 = thread_create(waiting_thread, (void*)0);
    int pid3 = thread_create(signaling_thread, (void*)0);
    
    thread_wait(pid1);
    thread_wait(pid2);
    thread_wait(pid3);
    
    printf(1, "Test complete.\n");
}

int main() {
    printf(1, "\nTest 1 - ");
    test_cond_basic();
    
    printf(1, "\nTest 2 - ");
    test_cond_multiple_waiters();
    
    exit();
}
