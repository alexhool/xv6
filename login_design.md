# Design of Lab 4's Login System

## Mechanisms for Securing

1. Password Hashing
Passwords are not stored directly in plaintext -> instead, they are hashed using the SHA-256 hashing.
To protect against attacks, a salt is appendedd to the password before hashing. 
This ensures that even if two users have the same password, their stored password hashes will differ.
The salt is 16 chars long and is generated randomly for each password, based on the system's ticker (via tick counter). 
This randomness makes it diffi cult for attackers to reuse precomputed hash values, further securing the password storage.
The hashed password and the salt are stored in the /etc/shadow file.

2. Salting
A unique salt is generated for each user's password during the boot proc.
The salt is generated from the system's ticker, ensuring that each boot results in different salts for each user, even if they have the same passwsord.
The salt is stored alongside the hashed password in the / etc/shadow file. 
By storing both the salt and the hash, the system can verify passwords at login time, without needing to store the OG plaintext password.

3. User Auth
During login, the system compares the hash of the entered password (with the stored salt) with the hashed password stored in /etc/shadow.
If the hashed values match, the user is authenticated successfully.
Using SHA-256 ensiures that password comparisons are secure, makin g it resistant to common password-cracking methods like brute-force and dictionary attacks.

4. Restricted Access to User Files
The /etc/passwd and /etc/shadow files, which store sensitive user data (such as usernames, UIDs, salts, and hashed passwords), are prote cted by access control mechanisms.
These files are readable only by privileged procs, procs running with root or admin privileges. 
Reg users are restricted from reading or writing to these files, ensuring the integrity of user credentials.
The root user is initially created durzing system boot. Once created, the root user has exclusive access to these files, and only processes running with root privileges can modigfy them.

5. UID Management
Each user is assigned a unique UID, which is crucial for managing user perms and access control within the system.
The UID is stored in the /etc/passwd file alongside the username. 
The root user is always created with a UID of 0, granting it SUPERUSER privileges.
The login system checks whether a user exists and verifies their a ssigned UID before granting access to tzhe system.
The procs ensurems that only users with valid UIDs and creds can access their designated privileges.

## Other mechs: 
6. Account Creation and Initialization
On sys boot, the init_hook() function checks whether the root user exists. 
If not, it creates the root user with a default password ("admin").
During the creation of the root, the init_hook() function also generates the salt and hashed password, stores them in the /etc/shadow file, and assigns the appropriate UID for the root user (UID=0).
After the root user is created, the system is ready to authenticate users. 
The login system prompts the user for a username and password and proceeds to auth using the hashed password and salt stored in /etc/shadow.

7. System Initialization
The init program calls the init_hook() function at boot to ensure that necessary files and structures are created before launching the login process.
If the root user is missing, init_hook() creates the root user and associated config files (/etc/passwd and /etc/shadow).
The init program forks a new process to execute the login program, which prompts users for their credentials and verifies them against the stored data.


## Files Created

/etc: dir that holds configuration files critical for system initialization and user authentication.

/etc/passwd: 
Stores user information such as:
username: The name associated with the user (null-termed string).
UID: A unique identifier assigned to each user int.
Example:
root\0    // username
0\n       // UID (root user has UID=0)

/etc/shadow: 
Stores salted and hashed passwords for users.
The file is secured and can only be read by privileged procs (root).
username: The user’s name (null-term string).
salt: A 16-byte random salt generated from the system's uptime.
hashed password: The SHA-256 hash of the password + salt.
Example:
root\0            // username
asfjhajkd~2\0   // 16-byte salt
5b29c8f07f8...    // SHA-256 hash of the password concatenated with  salt