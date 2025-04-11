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
  char salted[6 + 16];
  uchar hash[SHA256_SIZE_BYTES];

  if (does_user_exist("root") < 0) {
    if (mkdir("/etc") < 0) {
      return;
    }

    if ((fd = open("/etc/passwd", O_CREATE | O_WRONLY)) < 0) {
      return;
    }
    write(fd, "root\0", 5);             // username\0
    write(fd, "0\n", 2);                // uid\n
    close(fd);

    if ((fd = open("/etc/shadow", O_CREATE | O_WRONLY)) < 0) {
      return;
    }
    t = uptime();
    for (i = 0; i < 16; i++) {
      salt[i] = (t % 94) + 33;  // ASCII 33 to 126
      t = t * 17 + i;
    }
    salt[16] = '\0';
    strcpy(salted, "admin");
    strcpy(salted + strlen("admin"), salt);
    sha256(salted, strlen("admin") + strlen(salt), hash);
    write(fd, "root\0", 5);             // username\0
    write(fd, salt, 17);                // salt\0
    write(fd, hash, SHA256_SIZE_BYTES); // password
    write(fd, "\n", 1);                 // \n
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
  int fd, n, i, j;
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
      // read username
      while (i < n && buf[i] != '\0' && j < MAX_INPUT_SIZE - 1) {
        name[j++] = buf[i++];
      }
      if (i >= n || buf[i] != '\0') break;  // buffer boundaries
      name[j] = '\0';
      while (i < n && buf[i++] != '\n');  // go to next entry

      // check username
      if (strcmp(name, username) == 0) {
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
  int fd, n, uid, i, j;
  int uidtemp = 0, numdigits = 0;
  uint t;
  int digits[5];
  char buf[512];
  char uidchars[6];
  char salt[17];
  char salted[MAX_INPUT_SIZE + 16];
  uchar hash[SHA256_SIZE_BYTES];

  if (does_user_exist(username) == 0) {
    return -1;
  }

  if ((fd = open("/etc/passwd", O_RDWR)) < 0) {
    return -1;
  }
  // find new uid
  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    i = 0;
    while (i < n) {
      while (i < n && buf[i++] != '\0');  // skip username
      if (i >= n) break;  // buffer boundaries

      // read uid
      j = 0;
      uid = 0;
      while (i < n && buf[i] != '\n' && j < sizeof(uidchars) - 1) {
        uidchars[j++] = buf[i++];
      }
      uidchars[j] = '\0';
      uid = atoi(uidchars);
      if (uid > uidtemp) {
        uidtemp = uid;
      }
      while (i < n && buf[i++] != '\n');  // go to next entry
    }
  }
  uid = uidtemp + 1;
  if (uid <= 0x0 || uid > 0xFFFF) {
    close(fd);
    return -1;
  }
  // back to string
  i = 0;
  uidtemp = uid;
  if (uidtemp == 0) {
    uidchars[i++] = '0';
  } else {
    while (uidtemp > 0) {
      digits[numdigits++] = uidtemp % 10;
      uidtemp /= 10;
    }
    for (j = numdigits - 1; j >= 0; j--) {
      uidchars[i++] = digits[j] + '0';
    }
  }
  uidchars[i++] = '\n';
  write(fd, username, strlen(username) + 1);  // username\0
  write(fd, uidchars, i);                     // uid\n
  close(fd);

  if ((fd = open("/etc/shadow", O_RDWR)) < 0) {
    return -1;
  }
  while ((n = read(fd, buf, sizeof(buf))) > 0); // go to end
  t = uptime();
  for (i = 0; i < 16; i++) {
    salt[i] = (t % 94) + 33;  // ASCII 33 to 126
    t = t * 17 + i;
  }
  salt[16] = '\0';
  strcpy(salted, password);
  strcpy(salted + strlen(password), salt);
  sha256(salted, strlen(password) + strlen(salt), hash);
  write(fd, username, strlen(username) + 1);  // username\0
  write(fd, salt, 17);                        // salt\0
  write(fd, hash, SHA256_SIZE_BYTES);         // password
  write(fd, "\n", 1);                         // \n
  close(fd);
  return 0;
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
  int fd, n, i, j;
  int uid = -1;
  char buf[512];
  char name[MAX_INPUT_SIZE];
  char uidchars[6];
  char salt[17];
  char salted[MAX_INPUT_SIZE + 16];
  uchar hash[SHA256_SIZE_BYTES];
  uchar hashed[SHA256_SIZE_BYTES];
  char *argv[] = { "sh", 0 };

  if ((fd = open("/etc/passwd", O_RDONLY)) < 0) {
    return -1;
  }
  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    i = 0;
    while (i < n) {
      // read username
      j = 0;
      while (i < n && buf[i] != '\0' && j < MAX_INPUT_SIZE - 1) {
        name[j++] = buf[i++];
      }
      if (i >= n || buf[i] != '\0') break;  // buffer boundaries
      name[j] = '\0';
      i++;

      // check username
      if (strcmp(name, username) == 0) {
        // read uid
        j = 0;
        while (i < n && buf[i] != '\n' && j < sizeof(uidchars) - 1) {
          uidchars[j++] = buf[i++];
        }
        uidchars[j] = '\0';
        uid = atoi(uidchars);
        break;
      }
      while (i < n && buf[i++] != '\n');  // go to next entry
    }
  }
  close(fd);
  if (uid == -1) {
    return -1;
  }

  if ((fd = open("/etc/shadow", O_RDONLY)) < 0) {
    return -1;
  }
  while ((n = read(fd, buf, sizeof(buf))) > 0) {
    i = 0;
    while (i < n) {
      // read username
      j = 0;
      while (i < n && buf[i] != '\0' && j < MAX_INPUT_SIZE - 1) {
        name[j++] = buf[i++];
      }
      if (i >= n || buf[i] != '\0') break;  // buffer boundaries
      name[j] = '\0';
      i++;

      // check username
      if (strcmp(name, username) == 0) {
        // read salt
        if (i + 17 > n) break;
        for (j = 0; j < 17; j++) {
          salt[j] = buf[i + j];
        }
        i += 17;

        // read hashed password
        if (i + SHA256_SIZE_BYTES > n) break;
        for (j = 0; j < SHA256_SIZE_BYTES; j++) {
          hashed[j] = buf[i + j];
        }

        // check password
        strcpy(salted, password);
        strcpy(salted + strlen(password), salt);
        sha256(salted, strlen(password) + strlen(salt), hash);
        for (j = 0; j < SHA256_SIZE_BYTES; j++) {
          if (hash[j] != hashed[j]) {
            close(fd);
            return -1;
          }
        }
        close(fd);
        if (setuid(uid) < 0) {
          return -1;
        }
        exec("sh", argv);
        return -1;
      }
      while (i < n && buf[i++] != '\n');  // go to next entry
    }
  }
  close(fd);
  return -1;
}
