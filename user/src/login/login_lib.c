#include "types.h"
#include "user.h"
#include "login.h"
#include "crypto.h"
#include "fcntl.h"

/**
 * Hook into user/src/login/login_init.c in order to intialize any files or
 * data structures necessary for the login system
 * 
 * Called once per boot of xv6
 */
void init_hook() {
  int fd, i;
  uint t;
  char salt[17];
  char salted[6 + 17];
  uchar hash[SHA256_SIZE_BYTES];

  if (does_user_exist("root") < 0) {
    if (mkdir("/etc") < 0) {
      return;
    }

    if ((fd = open("/etc/passwd", O_CREATE | O_WRONLY)) < 0) {
      return;
    }
    write(fd, "root\0", 5);   // username
    write(fd, "0\n", 2);      // uid
    close(fd);

    if ((fd = open("/etc/shadow", O_CREATE | O_WRONLY)) < 0) {
      return;
    }
    t = uptime();
    for (i = 0; i < 16; i++) {
      salt[i] = (t % 94) + 33;   // ASCII 33 to 126
      t = t * 17 + i;
    }
    salt[16] = '\0';
    strcpy(salted, "admin");
    strcpy((salted + 6), salt);
    sha256(salted, 6 + 17, hash);
    write(fd, "root\0", 5);              // username
    write(fd, salt, 17);                 // salt
    write(fd, hash, SHA256_SIZE_BYTES);  // password
    write(fd, "\n", 1);
    close(fd);
  }
}

/**
 * Check if user exists in system 
 * 
 * @param username A null-terminated string representing the username
 * @return 0 on success if user exists, -1 for failure otherwise
 */
int does_user_exist(char *username) {
  int fd, n, exists;
  int i, j, k;
  char buf[512];
  char name[MAX_INPUT_SIZE];

  if ((fd = open("/etc/passwd", O_RDONLY)) < 0) {
    return -1;
  }

  // "user1\0uid\n"
  // "user2\0uid\n"
  // "\0uid\n"
  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    i = 0;
    while (i < n) {
      j = 0;
      // retrieve username
      while (i < n && buf[i] != '\0' && j < MAX_INPUT_SIZE - 1) {
        name[j++] = buf[i++];
      }

      // buffer boundaries
      if (i >= n || buf[i] != '\0') {
        break;
      }

      name[j] = '\0';
      while (i < n && buf[i++] != '\n'); // go to next entry

      exists = 1;
      for (k = 0; name[k] != '\0' || username[k] != '\0'; k++) {
        if (name[k] != username[k]) {
          exists = 0;
          break;
        }
      }
      if (exists) {
        close(fd);
        return 0;
      }
    }
  }
  close(fd);
  return -1;
}

/**
 * Create a user in the system associated with the username and password. Cannot
 * overwrite an existing username with a new password. Expectation is for
 * created users to have a unique non-root uid.
 * 
 * @param username A null-terminated string representing the username
 * @param password A null-terminated string representing the password
 * @return 0 on success, -1 for failure
 */
int create_user(char *username, char *password) {
  return -1;
}

/**
 * Login a user in the system associated with the username and password. Launch
 * the shell under the right permissions for the user. If no such user exists
 * or the password is incorrect, then login will fail.
 * 
 * @param username A null-terminated string representing the username
 * @param password A null-terminated string representing the password
 * @return no return on success, -1 for failure
 */
int login_user(char *username, char *password) {
  return -1;
}
