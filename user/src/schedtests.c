#include "user.h"
#include "sched.h"

void testbasicscheduler() {
  printf(1, "Basic setscheduler functionality\n");
  
  int result = setscheduler(getpid(), SCHED_RR, 5);
  if (result < 0) {
    printf(1, "Fail: setscheduler RR 5\n");
  } else {
    printf(1, "Success: setscheduler RR 5\n");
  }
  
  sleep(1);
  
  result = setscheduler(getpid(), SCHED_FIFO, 10);
  if (result < 0) {
    printf(1, "Fail: setscheduler FIFO 10\n");
  } else {
    printf(1, "Success: setscheduler FIFO 10\n");
  }
  
  sleep(1);
  
  result = setscheduler(getpid(), SCHED_RR, 0);
  if (result < 0) {
    printf(1, "Fail: reset setscheduler defaults\n");
  }
}

void testinvalidinputs() {
  printf(1, "Invalid inputs for setscheduler\n");
  
  int result = setscheduler(0, SCHED_RR, 5);
  if (result < 0) {
    printf(1, "Success: rejected invalid pid 0\n");
  } else {
    printf(1, "Fail: accepted invalid pid 0\n");
  }
  
  result = setscheduler(getpid(), 999, 5);
  if (result < 0) {
    printf(1, "Success: rejected invalid policy 999\n");
  } else {
    printf(1, "Fail: accepted invalid policy 999\n");
  }
  
  result = setscheduler(getpid(), SCHED_RR, -1);
  if (result < 0) {
    printf(1, "Success: rejected negative priority -1\n");
  } else {
    printf(1, "Fail: accepted negative priority -1\n");
  }
}

void testpermissions() {
  printf(1, "Scheduler permission restrictions\n");
  
  int childpid = fork();
  if (childpid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }
  
  if (childpid == 0) {
    int result = setscheduler(1, SCHED_FIFO, 10);
    if (result < 0) {
      printf(1, "[PID %d] Success: child failed setscheduler on init\n", getpid());
    } else {
      printf(1, "[PID %d] Fail: child setscheduler on init\n", getpid());
    }
    exit();
  } else {
    int result = setscheduler(childpid, SCHED_FIFO, 5);
    if (result >= 0) {
      printf(1, "[PID %d] Success: parent setscheduler on child\n", getpid());
    } else {
      printf(1, "[PID %d] Fail: parent setscheduler on child\n", getpid());
    }
    
    wait();
  }
}

void testfifocompletion() {
  printf(1, "FIFO process completion\n");
  
  int childpid = fork();
  if (childpid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }
  
  if (childpid == 0) {
    setscheduler(getpid(), SCHED_FIFO, 5);
    
    printf(1, "[PID %d] Start: FIFO child\n", getpid());
    
    int i;
    for (i = 0; i < 3; i++) {
      int j;
      for (j = 0; j < 5000000; j++);
      
      printf(1, "[PID %d] Progress: FIFO child %d/3\n", getpid(), i+1);
      
      if (i < 2) sleep(1);
    }
    
    printf(1, "[PID %d] Complete: FIFO child\n", getpid());
    exit();
  } else {
    wait();
    printf(1, "[PID %d] Success: parent detected child completion\n", getpid());
  }
}

void testprioritypreemption() {
  printf(1, "Priority preemption\n");
  
  setscheduler(getpid(), SCHED_RR, 1);
  
  int lowpripid = fork();
  if (lowpripid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }
  
  if (lowpripid == 0) {
    setscheduler(getpid(), SCHED_RR, 2);
    
    printf(1, "[PID %d] Start: medium priority child\n", getpid());
    
    int i;
    for (i = 0; i < 5; i++) {
      int j;
      for (j = 0; j < 5000000; j++);
      
      printf(1, "[PID %d] Progress: medium priority %d/5\n", getpid(), i+1);
      sleep(1);
    }
    
    printf(1, "[PID %d] Complete: medium priority child\n", getpid());
    exit();
  } else {
    sleep(2);
    
    int highpripid = fork();
    if (highpripid < 0) {
      printf(1, "Fork failed\n");
      exit();
    }
    
    if (highpripid == 0) {
      setscheduler(getpid(), SCHED_RR, 10);
      
      printf(1, "[PID %d] Start: high priority child (should preempt medium)\n", getpid());
      
      int i;
      for (i = 0; i < 3; i++) {
        int j;
        for (j = 0; j < 5000000; j++);
        
        printf(1, "[PID %d] Progress: high priority %d/3\n", getpid(), i+1);
        if (i < 2) sleep(1);
      }
      
      printf(1, "[PID %d] Complete: high priority child\n", getpid());
      exit();
    } else {
      wait();
      wait();
      printf(1, "[PID %d] Success: parent detected all children completed\n", getpid());
      
      setscheduler(getpid(), SCHED_RR, 0);
    }
  }
}

void testfifoverrr() {
  printf(1, "FIFO priority over RR\n");
  
  int fifopid = fork();
  if (fifopid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }
  
  if (fifopid == 0) {
    setscheduler(getpid(), SCHED_FIFO, 1);
    
    printf(1, "[PID %d] Start: low priority FIFO child\n", getpid());
    
    int i;
    for (i = 0; i < 2; i++) {
      int j;
      for (j = 0; j < 5000000; j++);
      
      printf(1, "[PID %d] Progress: low priority FIFO %d/2\n", getpid(), i+1);
      if (i < 1) sleep(1);
    }
    
    printf(1, "[PID %d] Complete: low priority FIFO child\n", getpid());
    exit();
  } else {
    int rrpid = fork();
    if (rrpid < 0) {
      printf(1, "Fork failed\n");
      exit();
    }
    
    if (rrpid == 0) {
      setscheduler(getpid(), SCHED_RR, 10);
      
      printf(1, "[PID %d] Start: high priority RR child\n", getpid());
      
      int i;
      for (i = 0; i < 2; i++) {
        int j;
        for (j = 0; j < 5000000; j++);
        
        printf(1, "[PID %d] Progress: high priority RR %d/2\n", getpid(), i+1);
        if (i < 1) sleep(1);
      }
      
      printf(1, "[PID %d] Complete: high priority RR child\n", getpid());
      exit();
    } else {
      wait();
      wait();
      printf(1, "[PID %d] Success: parent detected all children completed\n", getpid());
    }
  }
}

void testrr() {
  printf(1, "RR scheduling with equal priorities\n");
  
  int pid1 = fork();
  if (pid1 < 0) {
    printf(1, "Fork failed\n");
    exit();
  }
  
  if (pid1 == 0) {
    setscheduler(getpid(), SCHED_RR, 5);
    
    printf(1, "[PID %d] Start: RR child 1\n", getpid());
    
    int i;
    for (i = 0; i < 3; i++) {
      int j;
      for (j = 0; j < 5000000; j++);
      
      printf(1, "[PID %d] Progress: RR child 1 %d/3\n", getpid(), i+1);
      if (i < 2) sleep(2);
    }
    
    printf(1, "[PID %d] Complete: RR child 1\n", getpid());
    exit();
  } else {
    int pid2 = fork();
    if (pid2 < 0) {
      printf(1, "Fork failed\n");
      exit();
    }
    
    if (pid2 == 0) {
      setscheduler(getpid(), SCHED_RR, 5);
      
      printf(1, "[PID %d] Start: RR child 2\n", getpid());
      
      int i;
      for (i = 0; i < 3; i++) {
        int j;
        for (j = 0; j < 5000000; j++);
        
        printf(1, "[PID %d] Progress: RR child 2 %d/3\n", getpid(), i+1);
        if (i < 2) sleep(2);
      }
      
      printf(1, "[PID %d] Complete: RR child 2\n", getpid());
      exit();
    } else {
      int pid3 = fork();
      if (pid3 < 0) {
        printf(1, "Fork failed\n");
        exit();
      }
      
      if (pid3 == 0) {
        setscheduler(getpid(), SCHED_RR, 5);
        
        printf(1, "[PID %d] Start: RR child 3\n", getpid());
        
        int i;
        for (i = 0; i < 3; i++) {
          int j;
          for (j = 0; j < 5000000; j++);
          
          printf(1, "[PID %d] Progress: RR child 3 %d/3\n", getpid(), i+1);
          if (i < 2) sleep(1);
        }
        
        printf(1, "[PID %d] Complete: RR child 3\n", getpid());
        exit();
      } else {
        wait();
        wait();
        wait();
        printf(1, "[PID %d] Success: parent detected all children completed\n", getpid());
      }
    }
  }
}

int main() {
  printf(1, "\nTest 1 - ");
  testbasicscheduler();
  
  printf(1, "\nTest 2 - ");
  testinvalidinputs();
  
  printf(1, "\nTest 3 - ");
  testpermissions();
  
  printf(1, "\nTest 4 - ");
  testfifocompletion();
  
  printf(1, "\nTest 5 - ");
  testprioritypreemption();
  
  printf(1, "\nTest 6 - ");
  testfifoverrr();
  
  printf(1, "\nTest 7 - ");
  testrr();
  
  printf(1, "\nTests Completed\n");
  
  exit();
}