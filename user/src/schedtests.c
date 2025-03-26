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

  result = setscheduler(getpid(), SCHED_FIFO, 10);
  if (result < 0) {
    printf(1, "Fail: setscheduler FIFO 10\n");
  } else {
    printf(1, "Success: setscheduler FIFO 10\n");
  }

  result = setscheduler(getpid(), SCHED_RR, 0);
  if (result < 0) {
    printf(1, "Fail: reset setscheduler defaults\n");
  }
}

void testinvalidinputs() {
  printf(1, "Invalid setscheduler inputs\n");

  int result = setscheduler(0, SCHED_RR, 5);
  if (result < 0) {
    printf(1, "Success: rejected invalid pid 0\n");
  } else {
    printf(1, "Fail: accepted invalid pid 0\n");
  }

  result = setscheduler(getpid(), 3, 5);
  if (result < 0) {
    printf(1, "Success: rejected invalid policy 3\n");
  } else {
    printf(1, "Fail: accepted invalid policy 3\n");
  }

  result = setscheduler(getpid(), SCHED_FIFO, -1);
  if (result < 0) {
    printf(1, "Success: rejected negative priority -1\n");
  } else {
    printf(1, "Fail: accepted negative priority -1\n");
  }
}

void testpermissions() {
  printf(1, "Scheduler permissions\n");

  int pid = fork();
  if (pid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }

  if (pid == 0) {
    int result = setscheduler(1, SCHED_FIFO, 10);
    if (result < 0) {
      printf(1, "[PID %d] Success: child failed setscheduler on init\n", getpid());
    } else {
      printf(1, "[PID %d] Fail: child setscheduler on init\n", getpid());
    }
    exit();
  } else {
    int result = setscheduler(pid, SCHED_FIFO, 5);
    if (result >= 0) {
      printf(1, "[PID %d] Success: parent setscheduler on child\n", getpid());
    } else {
      printf(1, "[PID %d] Fail: parent setscheduler on child\n", getpid());
    }
    wait();
  }
}

void testrrpreempt() {
  printf(1, "RR priority preemption\n");

  setscheduler(getpid(), SCHED_RR, 1);

  int lowpripid = fork();
  if (lowpripid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }

  if (lowpripid == 0) {
    setscheduler(getpid(), SCHED_RR, 2);

    printf(1, "[PID %d] Start: low priority\n", getpid());

    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5000000; j++) {};
      printf(1, "[PID %d] Progress: low priority %d/3\n", getpid(), i + 1);
      sleep(1);
    }
    printf(1, "[PID %d] Complete: low priority\n", getpid());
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

      printf(1, "[PID %d] Start: high priority (should preempt low)\n", getpid());

      for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5000000; j++) {};
        printf(1, "[PID %d] Progress: high priority %d/3\n", getpid(), i + 1);
        if (i < 2) {
          sleep(1);
        }
      }
      printf(1, "[PID %d] Complete: high priority\n", getpid());
      exit();
    } else {
      wait();
      wait();
      printf(1, "Success: test done\n");

      setscheduler(getpid(), SCHED_RR, 0);
    }
  }
}

void testfifopreemptrr() {
  printf(1, "FIFO preempts RR \n");

  int rrpid = fork();
  if (rrpid < 0) {
    printf(1, "Fork failed\n");
    exit();
  }

  if (rrpid == 0) {
    setscheduler(getpid(), SCHED_RR, 10);

    printf(1, "[PID %d] Start: high priority RR\n", getpid());

    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5000000; j++) {};
      printf(1, "[PID %d] Progress: high priority RR %d/3\n", getpid(), i + 1);
      if (i < 1) {
        sleep(2);
      }
    }
    printf(1, "[PID %d] Complete: high priority RR\n", getpid());
    exit();
  } else {
    int fifopid = fork();
    if (fifopid < 0) {
      printf(1, "Fork failed\n");
      exit();
    }

    if (fifopid == 0) {
      setscheduler(getpid(), SCHED_FIFO, 1);

      printf(1, "[PID %d] Start: low priority FIFO\n", getpid());

      for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5000000; j++) {};
        printf(1, "[PID %d] Progress: low priority FIFO %d/3\n", getpid(), i + 1);
        if (i < 1) {
          sleep(1);
        }
      }
      printf(1, "[PID %d] Complete: low priority FIFO\n", getpid());
      exit();
    } else {
      wait();
      wait();
      printf(1, "Success: test done\n");
    }
  }
}

void testrr() {
  printf(1, "RR equal priorities\n");

  int pid1 = fork();
  if (pid1 < 0) {
    printf(1, "Fork failed\n");
    exit();
  }

  if (pid1 == 0) {
    setscheduler(getpid(), SCHED_RR, 5);

    printf(1, "[PID %d] Start: RR 1\n", getpid());

    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 5000000; j++) {};
      printf(1, "[PID %d] Progress: RR 1 %d/3\n", getpid(), i + 1);
      if (i < 2) {
        sleep(2);
      }
    }
    printf(1, "[PID %d] Complete: RR 1\n", getpid());
    exit();
  } else {
    int pid2 = fork();
    if (pid2 < 0) {
      printf(1, "Fork failed\n");
      exit();
    }

    if (pid2 == 0) {
      setscheduler(getpid(), SCHED_RR, 5);

      printf(1, "[PID %d] Start: RR 2\n", getpid());

      for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 5000000; j++) {};
        printf(1, "[PID %d] Progress: RR 2 %d/3\n", getpid(), i + 1);
        if (i < 2) {
          sleep(2);
        }
      }
      printf(1, "[PID %d] Complete: RR 2\n", getpid());
      exit();
    } else {
      int pid3 = fork();
      if (pid3 < 0) {
        printf(1, "Fork failed\n");
        exit();
      }

      if (pid3 == 0) {
        setscheduler(getpid(), SCHED_RR, 5);

        printf(1, "[PID %d] Start: RR 3\n", getpid());

        for (int i = 0; i < 3; i++) {
          for (int j = 0; j < 5000000; j++) {};
          printf(1, "[PID %d] Progress: RR 3 %d/3\n", getpid(), i + 1);
          if (i < 2) {
            sleep(1);
          }
        }
        printf(1, "[PID %d] Complete: RR 3\n", getpid());
        exit();
      } else {
        wait();
        wait();
        wait();
        printf(1, "Success: test done\n");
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
  testrrpreempt();

  printf(1, "\nTest 5 - ");
  testfifopreemptrr();

  printf(1, "\nTest 6 - ");
  testrr();

  exit();
}