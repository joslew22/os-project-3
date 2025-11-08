#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>
#include <sys/wait.h>
#include <time.h>
#include <signal.h>
#include <errno.h>

// Semaphore operations structure
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// Global variables for cleanup
int shmid = -1;
int semid = -1;
int *shm_ptr = NULL;

// Signal handler for cleanup
void cleanup_handler(int sig) {
    printf("\nReceived signal %d, cleaning up...\n", sig);
    
    // Kill all child processes
    kill(0, SIGTERM);
    
    // Wait a bit for children to terminate
    sleep(1);
    
    // Cleanup shared memory
    if (shm_ptr != NULL) {
        shmdt(shm_ptr);
    }
    if (shmid != -1) {
        shmctl(shmid, IPC_RMID, NULL);
    }
    
    // Cleanup semaphore
    if (semid != -1) {
        semctl(semid, 0, IPC_RMID);
    }
    
    printf("Cleanup complete\n");
    exit(0);
}

// P operation (wait/lock)
void sem_wait(int semid) {
    struct sembuf sb = {0, -1, 0};
    if (semop(semid, &sb, 1) == -1) {
        if (errno != EINTR) {  // Ignore interrupted system call
            perror("semop wait");
        }
    }
}

// V operation (signal/unlock)
void sem_signal(int semid) {
    struct sembuf sb = {0, 1, 0};
    if (semop(semid, &sb, 1) == -1) {
        if (errno != EINTR) {
            perror("semop signal");
        }
    }
}

// Dear Old Dad Process
void dear_old_dad_process(int *BankAccount, int semid) {
    int localBalance;
    int amount;
    int random_num;
    
    // Seed random number generator
    srand(time(NULL) + getpid());
    
    while (1) {
        // Sleep random 0-5 seconds
        sleep(rand() % 6);
        
        printf("Dear Old Dad: Attempting to Check Balance\n");
        
        // Generate random number for even/odd check
        random_num = rand() % 100;
        
        // Critical section - access BankAccount
        sem_wait(semid);
        localBalance = *BankAccount;
        
        if (random_num % 2 == 0) {
            // Even - check if deposit needed
            if (localBalance < 100) {
                // Generate deposit amount 1-100
                amount = (rand() % 100) + 1;
                
                // Generate another random for deposit decision
                int deposit_check = rand() % 100;
                
                if (deposit_check % 2 == 0) {
                    // Even - make deposit
                    localBalance += amount;
                    *BankAccount = localBalance;
                    printf("Dear old Dad: Deposits $%d / Balance = $%d\n", 
                           amount, localBalance);
                } else {
                    // Odd - no money
                    printf("Dear old Dad: Doesn't have any money to give\n");
                }
            } else {
                printf("Dear old Dad: Thinks Student has enough Cash ($%d)\n", 
                       localBalance);
            }
        } else {
            // Odd - just check balance
            printf("Dear Old Dad: Last Checking Balance = $%d\n", localBalance);
        }
        
        sem_signal(semid);
        // End critical section
    }
}

// Lovable Mom Process (Extra Credit)
void lovable_mom_process(int *BankAccount, int semid) {
    int localBalance;
    int amount;
    
    // Seed random number generator
    srand(time(NULL) + getpid());
    
    while (1) {
        // Sleep random 0-10 seconds
        sleep(rand() % 11);
        
        printf("Loveable Mom: Attempting to Check Balance\n");
        
        // Critical section - access BankAccount
        sem_wait(semid);
        localBalance = *BankAccount;
        
        if (localBalance <= 100) {
            // Generate deposit amount 1-125
            amount = (rand() % 125) + 1;
            localBalance += amount;
            *BankAccount = localBalance;
            printf("Lovable Mom: Deposits $%d / Balance = $%d\n", 
                   amount, localBalance);
        } else {
            printf("Lovable Mom: Thinks Student has enough Cash ($%d)\n", 
                   localBalance);
        }
        
        sem_signal(semid);
        // End critical section
    }
}

// Poor Student Process
void poor_student_process(int *BankAccount, int semid, int student_id) {
    int localBalance;
    int need;
    int random_num;
    char student_name[50];
    
    // Create student identifier
    if (student_id == 0) {
        sprintf(student_name, "Poor Student");
    } else {
        sprintf(student_name, "Poor Student %d", student_id);
    }
    
    // Seed random number generator
    srand(time(NULL) + getpid());
    
    while (1) {
        // Sleep random 0-5 seconds
        sleep(rand() % 6);
        
        printf("%s: Attempting to Check Balance\n", student_name);
        
        // Generate random number for even/odd check
        random_num = rand() % 100;
        
        // Critical section - access BankAccount
        sem_wait(semid);
        localBalance = *BankAccount;
        
        if (random_num % 2 == 0) {
            // Even - attempt to withdraw
            // Generate withdrawal need 1-50
            need = (rand() % 50) + 1;
            printf("%s needs $%d\n", student_name, need);
            
            if (need <= localBalance) {
                // Sufficient funds
                localBalance -= need;
                *BankAccount = localBalance;
                printf("%s: Withdraws $%d / Balance = $%d\n", 
                       student_name, need, localBalance);
            } else {
                // Insufficient funds
                printf("%s: Not Enough Cash ($%d)\n", 
                       student_name, localBalance);
            }
        } else {
            // Odd - just check balance
            printf("%s: Last Checking Balance = $%d\n", 
                   student_name, localBalance);
        }
        
        sem_signal(semid);
        // End critical section
    }
}

int main(int argc, char *argv[]) {
    int num_parents = 1;  // Default: 1 parent (Dad only)
    int num_students = 1; // Default: 1 student
    pid_t pid;
    union semun sem_val;
    
    // Parse command line arguments for extra credit
    if (argc >= 2) {
        num_parents = atoi(argv[1]);
        if (num_parents < 1 || num_parents > 2) {
            printf("Number of parents must be 1 or 2\n");
            printf("Usage: %s [num_parents] [num_students]\n", argv[0]);
            printf("Example: %s 2 3  (for Mom+Dad and 3 students)\n", argv[0]);
            exit(1);
        }
    }
    
    if (argc >= 3) {
        num_students = atoi(argv[2]);
        if (num_students < 1) {
            printf("Number of students must be at least 1\n");
            exit(1);
        }
    }
    
    printf("Starting with %d parent(s) and %d student(s)\n\n", 
           num_parents, num_students);
    
    // Set up signal handler
    signal(SIGINT, cleanup_handler);
    signal(SIGTERM, cleanup_handler);
    
    // Create shared memory for BankAccount
    shmid = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
    if (shmid < 0) {
        perror("shmget");
        exit(1);
    }
    
    // Attach shared memory
    shm_ptr = (int *)shmat(shmid, NULL, 0);
    if (shm_ptr == (int *)-1) {
        perror("shmat");
        exit(1);
    }
    
    // Initialize BankAccount to 0
    *shm_ptr = 0;
    
    // Create semaphore for mutual exclusion
    semid = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
    if (semid < 0) {
        perror("semget");
        exit(1);
    }
    
    // Initialize semaphore to 1 (binary semaphore/mutex)
    sem_val.val = 1;
    if (semctl(semid, 0, SETVAL, sem_val) < 0) {
        perror("semctl");
        exit(1);
    }
    
    printf("Shared memory and semaphore initialized\n");
    printf("Initial BankAccount = $%d\n\n", *shm_ptr);
    
    // Fork Dear Old Dad process
    pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(1);
    } else if (pid == 0) {
        // Child process - Dear Old Dad
        dear_old_dad_process(shm_ptr, semid);
        exit(0);
    }
    
    // Fork Lovable Mom process if requested (extra credit)
    if (num_parents == 2) {
        pid = fork();
        if (pid < 0) {
            perror("fork");
            exit(1);
        } else if (pid == 0) {
            // Child process - Lovable Mom
            lovable_mom_process(shm_ptr, semid);
            exit(0);
        }
    }
    
    // Fork Poor Student process(es)
    for (int i = 0; i < num_students; i++) {
        pid = fork();
        if (pid < 0) {
            perror("fork");
            exit(1);
        } else if (pid == 0) {
            // Child process - Poor Student
            poor_student_process(shm_ptr, semid, i);
            exit(0);
        }
    }
    
    // Parent process waits indefinitely
    printf("Main process waiting... (Press Ctrl+C to terminate)\n\n");
    
    // Wait for signal
    while (1) {
        pause();
    }
    
    return 0;
}