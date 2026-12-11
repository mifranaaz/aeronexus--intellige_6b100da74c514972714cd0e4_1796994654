
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ID 30
#define MAX_MESSAGE 250
#define STACK_SIZE 10
#define MAX_BLACKLIST 100

/* Transaction Linked List */

typedef struct Transaction {
    int id;
    char sender[MAX_ID];
    char receiver[MAX_ID];
    double amount;
    int international;
    int failedAttempts;
    int risk;
    struct Transaction *next;
} Transaction;

/* Recent Transactions Stack */

typedef struct {
    int items[STACK_SIZE];
    int top;
} Stack;

/* Fraud Alerts Queue */

typedef struct Alert {
    int transactionID;
    int risk;
    struct Alert *next;
} Alert;

/* Global Variables */

Transaction *head = NULL;
Transaction *tail = NULL;

Stack recent = {{0}, -1};

Alert *front = NULL;
Alert *rear = NULL;

char blacklist[MAX_BLACKLIST][MAX_ID];
int blacklistCount = 0;

int nextID = 1001;
int totalTransactions = 0;

/* Input Functions */

void readLine(const char *message, char *buffer, int size) {
    int ch;
    size_t len;

    printf("%s", message);

    if (fgets(buffer, size, stdin) == NULL) {
        printf("\nInput ended.\n");
        exit(0);
    }

    len = strlen(buffer);

    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else {
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
}

int readInt(const char *message, int min, int max) {
    char input[100];
    char *end;
    long value;

    while (1) {
        readLine(message, input, sizeof(input));

        value = strtol(input, &end, 10);

        while (isspace((unsigned char)*end))
            end++;

        if (end != input && *end == '\0' &&
            value >= min && value <= max) {
            return (int)value;
        }

        printf("Invalid input. Try again.\n");
    }
}

double readAmount(const char *message) {
    char input[100];
    char *end;
    double value;

    while (1) {
        readLine(message, input, sizeof(input));

        value = strtod(input, &end);

        while (isspace((unsigned char)*end))
            end++;

        if (end != input && *end == '\0' &&
            value >= 1 && value <= 1000000000.0) {
            return value;
        }

        printf("Enter a valid amount.\n");
    }
}

void readID(const char *message, char id[]) {
    char input[100];
    int i;
    size_t len;

    while (1) {
        readLine(message, input, sizeof(input));
        len = strlen(input);

        if (len > 0 && len < MAX_ID &&
            strpbrk(input, " \t") == NULL)
            break;

        printf("Enter an ID with 1-29 characters and no spaces.\n");
    }

    for (i = 0; i < (int)len; i++) {
        id[i] = (char)toupper((unsigned char)input[i]);
    }

    id[len] = '\0';
}

/* Find Transaction */

Transaction *findTransaction(int id) {
    Transaction *temp = head;

    while (temp != NULL) {
        if (temp->id == id)
            return temp;

        temp = temp->next;
    }

    return NULL;
}

/* Check Blacklist */

int isBlacklisted(const char *id) {
    int i;

    for (i = 0; i < blacklistCount; i++) {
        if (strcmp(blacklist[i], id) == 0)
            return 1;
    }

    return 0;
}

/* Calculate Risk */

int calculateRisk(Transaction *t) {
    int risk = 0;

    if (t->amount >= 100000)
        risk += 40;
    else if (t->amount >= 50000)
        risk += 25;
    else if (t->amount >= 20000)
        risk += 10;

    if (t->international)
        risk += 20;

    if (t->failedAttempts >= 3)
        risk += 25;
    else if (t->failedAttempts >= 1)
        risk += 10;

    if (isBlacklisted(t->sender) ||
        isBlacklisted(t->receiver))
        risk += 40;

    if (risk > 100)
        risk = 100;

    return risk;
}

/* Queue: Add Fraud Alert */

void enqueueAlert(int id, int risk) {
    Alert *newAlert;

    newAlert = (Alert *)malloc(sizeof(Alert));

    if (newAlert == NULL) {
        printf("Memory allocation failed.\n");
        return;
    }

    newAlert->transactionID = id;
    newAlert->risk = risk;
    newAlert->next = NULL;

    if (rear == NULL) {
        front = rear = newAlert;
    } else {
        rear->next = newAlert;
        rear = newAlert;
    }
}

/* Queue: Display and Remove Alerts */

void viewAlerts(void) {
    Alert *temp;

    if (front == NULL) {
        printf("\nNo fraud alerts available.\n");
        return;
    }

    printf("\n========== FRAUD ALERTS ==========\n");

    while (front != NULL) {
        temp = front;

        printf("Transaction ID: %d\n", temp->transactionID);
        printf("Risk Score: %d/100\n", temp->risk);

        if (temp->risk >= 70)
            printf("Status: HIGH RISK\n");
        else
            printf("Status: MEDIUM RISK\n");

        printf("----------------------------------\n");

        front = front->next;
        free(temp);
    }

    rear = NULL;
}

/* Stack: Push Recent Transaction */

void pushRecent(int id) {
    int i;

    if (recent.top == STACK_SIZE - 1) {
        for (i = 0; i < STACK_SIZE - 1; i++) {
            recent.items[i] = recent.items[i + 1];
        }
        recent.top--;
    }

    recent.items[++recent.top] = id;
}

/* Stack: Display Recent Transactions */

void viewRecent(void) {
    int i;

    if (recent.top == -1) {
        printf("\nNo recent transactions.\n");
        return;
    }

    printf("\n====== RECENT TRANSACTIONS ======\n");

    for (i = recent.top; i >= 0; i--) {
        printf("Transaction ID: %d\n", recent.items[i]);
    }
}

/* Add Transaction */

void addTransaction(void) {
    Transaction *newNode;
    char sender[MAX_ID];
    char receiver[MAX_ID];

    if (nextID == 2147483647) {
        printf("Transaction ID limit reached.\n");
        return;
    }

    readID("Enter sender account ID: ", sender);
    readID("Enter receiver account ID: ", receiver);

    if (strcmp(sender, receiver) == 0) {
        printf("Sender and receiver cannot be the same.\n");
        return;
    }

    newNode = (Transaction *)malloc(sizeof(Transaction));

    if (newNode == NULL) {
        printf("Memory allocation failed.\n");
        return;
    }

    newNode->id = nextID++;
    strcpy(newNode->sender, sender);
    strcpy(newNode->receiver, receiver);

    newNode->amount = readAmount("Enter transaction amount: ");

    newNode->international =
        readInt("International transaction? (1=Yes, 0=No): ", 0, 1);

    newNode->failedAttempts =
        readInt("Enter failed login/payment attempts: ", 0, 100);

    newNode->risk = calculateRisk(newNode);
    newNode->next = NULL;

    if (head == NULL) {
        head = tail = newNode;
    } else {
        tail->next = newNode;
        tail = newNode;
    }

    totalTransactions++;

    pushRecent(newNode->id);

    printf("\nTransaction added successfully!\n");
    printf("Transaction ID: %d\n", newNode->id);
    printf("Risk Score: %d/100\n", newNode->risk);

    if (newNode->risk >= 40) {
        enqueueAlert(newNode->id, newNode->risk);
        printf("Warning: Suspicious transaction detected!\n");
    } else {
        printf("Status: Low Risk\n");
    }
}

/* Display Transactions */

void displayTransactions(void) {
    Transaction *temp = head;

    if (head == NULL) {
        printf("\nNo transactions available.\n");
        return;
    }

    printf("\n========== ALL TRANSACTIONS ==========\n");

    while (temp != NULL) {
        printf("\nTransaction ID: %d\n", temp->id);
        printf("Sender: %s\n", temp->sender);
        printf("Receiver: %s\n", temp->receiver);
        printf("Amount: %.2f\n", temp->amount);
        printf("International: %s\n",
               temp->international ? "Yes" : "No");
        printf("Failed Attempts: %d\n", temp->failedAttempts);
        printf("Risk Score: %d/100\n", temp->risk);

        temp = temp->next;
    }
}

/* Search Transaction */

void searchTransaction(void) {
    int id;
    Transaction *temp;

    id = readInt("Enter transaction ID: ", 1, 2147483647);

    temp = findTransaction(id);

    if (temp == NULL) {
        printf("Transaction not found.\n");
        return;
    }

    printf("\nTransaction ID: %d\n", temp->id);
    printf("Sender: %s\n", temp->sender);
    printf("Receiver: %s\n", temp->receiver);
    printf("Amount: %.2f\n", temp->amount);
    printf("Risk Score: %d/100\n", temp->risk);
}

/* Update Transaction */

void updateTransaction(void) {
    int id;
    Transaction *temp;

    id = readInt("Enter transaction ID to update: ",
                 1, 2147483647);

    temp = findTransaction(id);

    if (temp == NULL) {
        printf("Transaction not found.\n");
        return;
    }

    temp->amount = readAmount("Enter new amount: ");

    temp->international =
        readInt("International? (1=Yes, 0=No): ", 0, 1);

    temp->failedAttempts =
        readInt("Enter failed attempts: ", 0, 100);

    temp->risk = calculateRisk(temp);

    printf("Transaction updated successfully.\n");
    printf("New Risk Score: %d/100\n", temp->risk);

    if (temp->risk >= 40)
        enqueueAlert(temp->id, temp->risk);
}

/* Delete Transaction */

void deleteTransaction(void) {
    int id;
    Transaction *temp;
    Transaction *previous = NULL;

    id = readInt("Enter transaction ID to delete: ",
                 1, 2147483647);

    temp = head;

    while (temp != NULL && temp->id != id) {
        previous = temp;
        temp = temp->next;
    }

    if (temp == NULL) {
        printf("Transaction not found.\n");
        return;
    }

    if (previous == NULL)
        head = temp->next;
    else
        previous->next = temp->next;

    if (tail == temp)
        tail = previous;

    free(temp);
    totalTransactions--;

    printf("Transaction deleted successfully.\n");
}

/* Blacklist Management */

void blacklistManagement(void) {
    int choice;
    int i;
    char id[MAX_ID];

    printf("\n========== BLACKLIST MANAGEMENT ==========\n");
    printf("1. Add account to blacklist\n");
    printf("2. View blacklisted accounts\n");
    printf("0. Back to main menu\n");

    choice = readInt("Enter choice: ", 0, 2);

    if (choice == 1) {
        if (blacklistCount >= MAX_BLACKLIST) {
            printf("Blacklist is full.\n");
            return;
        }

        readID("Enter account ID: ", id);

        if (isBlacklisted(id)) {
            printf("Account is already blacklisted.\n");
            return;
        }

        strcpy(blacklist[blacklistCount], id);
        blacklistCount++;

        printf("Account added to blacklist.\n");
    } else if (choice == 2) {
        if (blacklistCount == 0) {
            printf("Blacklist is empty.\n");
            return;
        }

        printf("\nBlacklisted Accounts:\n");

        for (i = 0; i < blacklistCount; i++)
            printf("%d. %s\n", i + 1, blacklist[i]);
    }
}

/* Message Fraud Detection */

void messageDetection(void) {
    char message[MAX_MESSAGE];
    char lower[MAX_MESSAGE];
    int i;
    int risk = 0;

    readLine("Enter suspicious message: ",
             message, sizeof(message));

    for (i = 0; message[i] != '\0'; i++) {
        lower[i] = (char)tolower((unsigned char)message[i]);
    }
    lower[i] = '\0';

    if (strstr(lower, "otp") != NULL)
        risk += 30;

    if (strstr(lower, "password") != NULL)
        risk += 25;

    if (strstr(lower, "bank") != NULL)
        risk += 15;

    if (strstr(lower, "urgent") != NULL)
        risk += 15;

    if (strstr(lower, "click here") != NULL)
        risk += 25;

    if (strstr(lower, "prize") != NULL)
        risk += 20;

    if (strstr(lower, "verify account") != NULL)
        risk += 25;

    if (risk > 100)
        risk = 100;

    printf("\nMessage Risk Score: %d/100\n", risk);

    if (risk >= 60)
        printf("Result: HIGH RISK - Possible Fraud Message!\n");
    else if (risk >= 30)
        printf("Result: MEDIUM RISK - Be Careful!\n");
    else
        printf("Result: LOW RISK - No suspicious keywords detected.\n");
}

/* Account Summary */

void accountSummary(void) {
    Transaction *temp = head;
    double totalAmount = 0;
    int highRisk = 0;
    int lowRisk = 0;

    while (temp != NULL) {
        totalAmount += temp->amount;

        if (temp->risk >= 40)
            highRisk++;
        else
            lowRisk++;

        temp = temp->next;
    }

    printf("\n========== CYBERSHIELD DASHBOARD ==========\n");
    printf("Total Transactions: %d\n", totalTransactions);
    printf("Total Transaction Amount: %.2f\n", totalAmount);
    printf("High Risk Transactions: %d\n", highRisk);
    printf("Low Risk Transactions: %d\n", lowRisk);
    printf("Blacklisted Accounts: %d\n", blacklistCount);
}

/* Free Memory */

void freeMemory(void) {
    Transaction *tempTransaction;
    Alert *tempAlert;

    while (head != NULL) {
        tempTransaction = head;
        head = head->next;
        free(tempTransaction);
    }

    tail = NULL;

    while (front != NULL) {
        tempAlert = front;
        front = front->next;
        free(tempAlert);
    }

    rear = NULL;
}

/* Main Function */

int main(void) {
    int choice;

    printf("\n========================================\n");
    printf("       CYBERSHIELD - FRAUD DETECTION\n");
    printf("========================================\n");

    do {
        printf("\n============== MAIN MENU ==============\n");
        printf("1. Add Transaction\n");
        printf("2. Display All Transactions\n");
        printf("3. Search Transaction\n");
        printf("4. Update Transaction\n");
        printf("5. Delete Transaction\n");
        printf("6. Blacklist Management\n");
        printf("7. View Fraud Alerts (Queue)\n");
        printf("8. View Recent Transactions (Stack)\n");
        printf("9. Message Fraud Detection\n");
        printf("10. Account Summary Dashboard\n");
        printf("0. Exit\n");
        printf("=======================================\n");

        choice = readInt("Enter your choice: ", 0, 10);

        switch (choice) {
            case 1:
                addTransaction();
                break;

            case 2:
                displayTransactions();
                break;

            case 3:
                searchTransaction();
                break;

            case 4:
                updateTransaction();
                break;

            case 5:
                deleteTransaction();
                break;

            case 6:
                blacklistManagement();
                break;

            case 7:
                viewAlerts();
                break;

            case 8:
                viewRecent();
                break;

            case 9:
                messageDetection();
                break;

            case 10:
                accountSummary();
                break;

            case 0:
                printf("\nThank you for using CyberShield!\n");
                break;
        }

    } while (choice != 0);

    freeMemory();

    return 0;
}
