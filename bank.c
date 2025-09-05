#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ---------------- Structures ----------------
typedef struct Transaction {
    char time[30];
    char sender[50];
    char receiver[50];
    float amount;
    char type[20]; // deposit, withdraw, transfer
    struct Transaction* next;
} Transaction;

typedef struct User {
    char name[50];
    float balance;
    Transaction* transactions;
    struct User* next;
} User;

User* userHead = NULL;

// ---------------- Function Prototypes ----------------
void saveData();
void loadData();
void freeAll();
User* findUser(char* name);
void createUser(char* name);
void addTransaction(User* user, char* type, float amount, char* receiver);
void depositMoney(char* username, float amount);
void withdrawMoney(char* username, float amount);
void transferMoney(char* senderName, char* receiverName, float amount);
void checkBalance(char* username);
void viewTransactions(char* username);
void getTime(char* buffer);

// ---------------- Persistence ----------------
void saveData() {
    FILE* f = fopen("bankdata.txt", "w");
    if (!f) return;

    User* u = userHead;
    while (u) {
        fprintf(f, "USER %s %.2f\n", u->name, u->balance);
        Transaction* t = u->transactions;
        while (t) {
            fprintf(f, "TXN %s %s %s %f %s\n",
                    t->time, t->type, t->receiver,
                    t->amount, t->sender);
            t = t->next;
        }
        u = u->next;
    }
    fclose(f);
}

void loadData() {
    FILE* f = fopen("bankdata.txt", "r");
    if (!f) return;

    char tag[10];
    while (fscanf(f, "%s", tag) != EOF) {
        if (strcmp(tag, "USER") == 0) {
            char name[50];
            float balance;
            fscanf(f, "%s %f", name, &balance);
            createUser(name);
            User* u = findUser(name);
            u->balance = balance;
        } else if (strcmp(tag, "TXN") == 0) {
            char time[30], type[20], receiver[50], sender[50];
            float amount;
            fscanf(f, "%s %s %s %f %s", time, type, receiver, &amount, sender);
            User* u = findUser(sender);
            if (u) {
                Transaction* newT = malloc(sizeof(Transaction));
                strcpy(newT->time, time);
                strcpy(newT->type, type);
                strcpy(newT->receiver, receiver);
                strcpy(newT->sender, sender);
                newT->amount = amount;
                newT->next = u->transactions;
                u->transactions = newT;
            }
        }
    }
    fclose(f);
}

void freeAll() {
    User* u = userHead;
    while (u) {
        Transaction* t = u->transactions;
        while (t) {
            Transaction* tmpT = t;
            t = t->next;
            free(tmpT);
        }
        User* tmpU = u;
        u = u->next;
        free(tmpU);
    }
}

// ---------------- Core Helpers ----------------
void getTime(char* buffer) {
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    sprintf(buffer, "%02d-%02d-%04d %02d:%02d:%02d", 
            tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900, 
            tm.tm_hour, tm.tm_min, tm.tm_sec);
}

User* findUser(char* name) {
    User* temp = userHead;
    while (temp) {
        if (strcmp(temp->name, name) == 0) return temp;
        temp = temp->next;
    }
    return NULL;
}

void createUser(char* name) {
    if (findUser(name)) {
        printf("User already exists.\n");
        return;
    }
    User* newUser = (User*)malloc(sizeof(User));
    strcpy(newUser->name, name);
    newUser->balance = 0;
    newUser->transactions = NULL;
    newUser->next = userHead;
    userHead = newUser;
    printf("User '%s' created successfully.\n", name);
}

void addTransaction(User* user, char* type, float amount, char* receiver) {
    Transaction* newT = (Transaction*)malloc(sizeof(Transaction));
    getTime(newT->time);
    strcpy(newT->type, type);
    strcpy(newT->sender, user->name);
    strcpy(newT->receiver, receiver);
    newT->amount = amount;
    newT->next = user->transactions;
    user->transactions = newT;
}

// ---------------- Banking Operations ----------------
void depositMoney(char* username, float amount) {
    User* user = findUser(username);
    if (!user) {
        printf("Error: User '%s' not found.\n", username);
        return;
    }
    user->balance += amount;
    addTransaction(user, "Deposit", amount, "-");
    printf("Amount deposited successfully. New balance: %.2f\n", user->balance);
}

void withdrawMoney(char* username, float amount) {
    User* user = findUser(username);
    if (!user) {
        printf("Error: User '%s' not found.\n", username);
        return;
    }
    if (user->balance < amount) {
        printf("Insufficient balance!\n");
        return;
    }
    user->balance -= amount;
    addTransaction(user, "Withdraw", amount, "-");
    printf("Amount withdrawn successfully. New balance: %.2f\n", user->balance);
}

void transferMoney(char* senderName, char* receiverName, float amount) {
    User* sender = findUser(senderName);
    User* receiver = findUser(receiverName);
    if (!sender) {
        printf("Error: Sender '%s' not found.\n", senderName);
        return;
    }
    if (!receiver) {
        printf("Error: Receiver '%s' not found.\n", receiverName);
        return;
    }
    if (sender->balance < amount) {
        printf("Insufficient balance!\n");
        return;
    }
    sender->balance -= amount;
    receiver->balance += amount;
    addTransaction(sender, "Transfer", amount, receiver->name);
    addTransaction(receiver, "Received", amount, sender->name);
    printf("Transfer successful. Sender balance: %.2f\n", sender->balance);
}

void checkBalance(char* username) {
    User* user = findUser(username);
    if (!user) {
        printf("Error: User '%s' not found.\n", username);
        return;
    }
    printf("Current balance for %s: %.2f\n", username, user->balance);
}

void viewTransactions(char* username) {
    User* user = findUser(username);
    if (!user) {
        printf("Error: User '%s' not found.\n", username);
        return;
    }
    Transaction* t = user->transactions;
    printf("Transaction history for %s:\n", username);
    while (t) {
        printf("%s | %s | To/From: %s | Amount: %.2f\n",
               t->time, t->type, t->receiver, t->amount);
        t = t->next;
    }
}

// ---------------- Main ----------------
int main() {
    int choice;
    char username[50], receiver[50];
    float amount;

    loadData(); // Load saved accounts at start

    while (1) {
        printf("\n--- Banking Menu ---\n");
        printf("1. Create Account\n2. Deposit\n3. Withdraw\n4. Transfer\n5. Check Balance\n6. View Transactions\n7. Exit\n");
        printf("Enter choice: ");
        scanf("%d", &choice);
        getchar(); // Clear buffer

        switch (choice) {
            case 1:
                printf("Enter username: ");
                fgets(username, 50, stdin);
                username[strcspn(username, "\n")] = 0;
                createUser(username);
                break;
            case 2:
                printf("Enter your username: ");
                fgets(username, 50, stdin);
                username[strcspn(username, "\n")] = 0;
                printf("Enter amount to deposit: ");
                scanf("%f", &amount);
                depositMoney(username, amount);
                break;
            case 3:
                printf("Enter your username: ");
                fgets(username, 50, stdin);
                username[strcspn(username, "\n")] = 0;
                printf("Enter amount to withdraw: ");
                scanf("%f", &amount);
                withdrawMoney(username, amount);
                break;
            case 4:
                printf("Enter sender username: ");
                fgets(username, 50, stdin);
                username[strcspn(username, "\n")] = 0;
                printf("Enter receiver username: ");
                fgets(receiver, 50, stdin);
                receiver[strcspn(receiver, "\n")] = 0;
                printf("Enter amount to transfer: ");
                scanf("%f", &amount);
                transferMoney(username, receiver, amount);
                break;
            case 5:
                printf("Enter username: ");
                fgets(username, 50, stdin);
                username[strcspn(username, "\n")] = 0;
                checkBalance(username);
                break;
            case 6:
                printf("Enter username: ");
                fgets(username, 50, stdin);
                username[strcspn(username, "\n")] = 0;
                viewTransactions(username);
                break;
            case 7:
                printf("Exiting...\n");
                saveData();   // Save before quitting
                freeAll();
                return 0;
            default:
                printf("Invalid choice.\n");
        }
    }
    return 0;
}
