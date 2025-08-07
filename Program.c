#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LENGTH 100

typedef struct Transaction {
    char type[10];
    float amount;
    struct Transaction* next;
} Transaction;

typedef struct Account {
    int accountNumber;
    char name[NAME_LENGTH];
    char password[20]; // New field
    float balance;
    Transaction* transactions;
} Account;

const char* FILE_NAME = "accounts.dat";

// Password verification function
int verifyPassword(Account* acc) {
    char input[20];
    printf("Enter password for account %d: ", acc->accountNumber);
    scanf("%s", input);
    if (strcmp(input, acc->password) == 0) {
        return 1;
    } else {
        printf("Incorrect password.\n");
        return 0;
    }
}

void saveAccount(Account* acc) {
    FILE* file = fopen(FILE_NAME, "ab");
    if (!file) {
        printf("Error saving account.\n");
        return;
    }
    fwrite(acc, sizeof(Account), 1, file);
    Transaction* t = acc->transactions;
    while (t) {
        fwrite(t, sizeof(Transaction), 1, file);
        t = t->next;
    }
    Transaction delimiter = {"", 0, NULL};
    fwrite(&delimiter, sizeof(Transaction), 1, file);
    fclose(file);
}

void deleteAccountByNumber(int accNum) {
    FILE* file = fopen(FILE_NAME, "rb");
    if (!file) return;

    Account* accounts = (Account*)malloc(sizeof(Account) * 100);
    int count = 0;
    Account acc;
    Transaction temp;

    while (fread(&acc, sizeof(Account), 1, file)) {
        Transaction* head = NULL, *tail = NULL;
        while (fread(&temp, sizeof(Transaction), 1, file) == 1 && strcmp(temp.type, "") != 0) {
            Transaction* newT = (Transaction*)malloc(sizeof(Transaction));
            *newT = temp;
            newT->next = NULL;
            if (!head) head = tail = newT;
            else {
                tail->next = newT;
                tail = newT;
            }
        }
        acc.transactions = head;
        if (acc.accountNumber != accNum) {
            accounts[count++] = acc;
        }
    }
    fclose(file);

    FILE* wfile = fopen(FILE_NAME, "wb");
    if (!wfile) return;
    for (int i = 0; i < count; i++) {
        fwrite(&accounts[i], sizeof(Account), 1, wfile);
        Transaction* t = accounts[i].transactions;
        while (t) {
            fwrite(t, sizeof(Transaction), 1, wfile);
            t = t->next;
        }
        Transaction empty = {"", 0, NULL};
        fwrite(&empty, sizeof(Transaction), 1, wfile);
    }
    fclose(wfile);

    for (int i = 0; i < count; i++) {
        Transaction* t = accounts[i].transactions;
        while (t) {
            Transaction* next = t->next;
            free(t);
            t = next;
        }
    }
    free(accounts);
}

void createAccount() {
    FILE* file = fopen(FILE_NAME, "ab+");
    if (!file) {
        printf("Error opening file.\n");
        return;
    }

    Account acc;
    acc.transactions = NULL;
    printf("Enter account number: ");
    scanf("%d", &acc.accountNumber);

    rewind(file);
    Account temp;
    Transaction tempT;
    while (fread(&temp, sizeof(Account), 1, file)) {
        if (temp.accountNumber == acc.accountNumber) {
            fclose(file);
            printf("Account already exists.\n");
            return;
        }
        while (fread(&tempT, sizeof(Transaction), 1, file) == 1 && strcmp(tempT.type, "") != 0);
    }
    fclose(file);

    printf("Enter account holder name: ");
    scanf(" %[^\n]", acc.name);
    printf("Set a password for this account: ");
    scanf("%s", acc.password);
    acc.balance = 0;

    saveAccount(&acc);
    printf("Account created successfully.\n");
}

int loadAccount(int accNum, Account* accOut) {
    FILE* file = fopen(FILE_NAME, "rb");
    if (!file) return 0;

    Account acc;
    Transaction temp;
    while (fread(&acc, sizeof(Account), 1, file)) {
        Transaction* head = NULL, *tail = NULL;
        while (fread(&temp, sizeof(Transaction), 1, file) == 1 && strcmp(temp.type, "") != 0) {
            Transaction* newT = (Transaction*)malloc(sizeof(Transaction));
            *newT = temp;
            newT->next = NULL;
            if (!head) head = tail = newT;
            else {
                tail->next = newT;
                tail = newT;
            }
        }
        if (acc.accountNumber == accNum) {
            *accOut = acc;
            accOut->transactions = head;
            fclose(file);
            return 1;
        } else {
            while (head) {
                Transaction* next = head->next;
                free(head);
                head = next;
            }
        }
    }
    fclose(file);
    return 0;
}

void deposit() {
    int accNum;
    float amount;
    printf("Enter account number: ");
    scanf("%d", &accNum);

    Account acc;
    if (!loadAccount(accNum, &acc)) {
        printf("Account not found.\n");
        return;
    }

    if (!verifyPassword(&acc)) return;

    printf("Enter amount to deposit: ");
    scanf("%f", &amount);
    acc.balance += amount;

    Transaction* t = (Transaction*)malloc(sizeof(Transaction));
    strcpy(t->type, "Deposit");
    t->amount = amount;
    t->next = acc.transactions;
    acc.transactions = t;

    deleteAccountByNumber(acc.accountNumber);
    saveAccount(&acc);
    printf("Deposited %.2f successfully.\n", amount);
}

void withdraw() {
    int accNum;
    float amount;
    printf("Enter account number: ");
    scanf("%d", &accNum);

    Account acc;
    if (!loadAccount(accNum, &acc)) {
        printf("Account not found.\n");
        return;
    }

    if (!verifyPassword(&acc)) return;

    printf("Enter amount to withdraw: ");
    scanf("%f", &amount);
    if (acc.balance < amount) {
        printf("Insufficient balance.\n");
        return;
    }
    acc.balance -= amount;

    Transaction* t = (Transaction*)malloc(sizeof(Transaction));
    strcpy(t->type, "Withdraw");
    t->amount = amount;
    t->next = acc.transactions;
    acc.transactions = t;

    deleteAccountByNumber(acc.accountNumber);
    saveAccount(&acc);
    printf("Withdrawn %.2f successfully.\n", amount);
}

void showBalance() {
    int accNum;
    printf("Enter account number: ");
    scanf("%d", &accNum);

    Account acc;
    if (!loadAccount(accNum, &acc)) {
        printf("Account not found.\n");
        return;
    }

    if (!verifyPassword(&acc)) return;

    printf("Account Number: %d\n", acc.accountNumber);
    printf("Name: %s\n", acc.name);
    printf("Balance: %.2f\n", acc.balance);
}

void showTransactionHistory() {
    int accNum;
    printf("Enter account number: ");
    scanf("%d", &accNum);

    Account acc;
    if (!loadAccount(accNum, &acc)) {
        printf("Account not found.\n");
        return;
    }

    if (!verifyPassword(&acc)) return;

    printf("Transaction History for Account %d:\n", acc.accountNumber);
    Transaction* t = acc.transactions;
    if (!t) {
        printf("No transactions found.\n");
        return;
    }

    while (t) {
        printf("%s: %.2f\n", t->type, t->amount);
        t = t->next;
    }
}

void deleteAccount() {
    int accNum;
    printf("Enter account number to delete: ");
    scanf("%d", &accNum);

    Account acc;
    if (!loadAccount(accNum, &acc)) {
        printf("Account not found.\n");
        return;
    }

    if (!verifyPassword(&acc)) return;

    deleteAccountByNumber(acc.accountNumber);
    printf("Account deleted successfully (if it existed).\n");
}

void searchByName() {
    char searchName[NAME_LENGTH];
    printf("Enter name to search: ");
    scanf(" %[^\n]", searchName);

    FILE* file = fopen(FILE_NAME, "rb");
    if (!file) return;

    Account acc;
    Transaction temp;
    int found = 0;
    while (fread(&acc, sizeof(Account), 1, file)) {
        while (fread(&temp, sizeof(Transaction), 1, file) == 1 && strcmp(temp.type, "") != 0);
        if (strstr(acc.name, searchName)) {
            printf("Account Number: %d | Name: %s | Balance: %.2f\n", acc.accountNumber, acc.name, acc.balance);
            found = 1;
        }
    }
    if (!found) printf("No matching accounts found.\n");
    fclose(file);
}

void exportAllSummariesToText() {
    FILE* file = fopen(FILE_NAME, "rb");
    FILE* out = fopen("accounts_summary.txt", "w");
    if (!file || !out) {
        printf("Error opening files.\n");
        return;
    }

    Account acc;
    Transaction temp;
    while (fread(&acc, sizeof(Account), 1, file)) {
        fprintf(out, "Account Number: %d\nName: %s\nBalance: %.2f\nTransactions:\n", acc.accountNumber, acc.name, acc.balance);
        while (fread(&temp, sizeof(Transaction), 1, file) == 1 && strcmp(temp.type, "") != 0) {
            fprintf(out, "%s: %.2f\n", temp.type, temp.amount);
        }
        fprintf(out, "-----------------------------\n");
    }
    fclose(file);
    fclose(out);
    printf("All summaries exported to 'accounts_summary.txt'.\n");
}

void exportSingleSummary() {
    int accNum;
    printf("Enter account number to export: ");
    scanf("%d", &accNum);

    Account acc;
    if (!loadAccount(accNum, &acc)) {
        printf("Account not found.\n");
        return;
    }

    if (!verifyPassword(&acc)) return;

    FILE* out = fopen("single_account_summary.txt", "w");
    if (!out) {
        printf("Error writing file.\n");
        return;
    }

    fprintf(out, "Account Number: %d\nName: %s\nBalance: %.2f\nTransactions:\n", acc.accountNumber, acc.name, acc.balance);
    Transaction* t = acc.transactions;
    while (t) {
        fprintf(out, "%s: %.2f\n", t->type, t->amount);
        t = t->next;
    }
    fclose(out);
    printf("Account summary exported to 'single_account_summary.txt'.\n");
}

void menu() {
    int choice;

    while (1) {
        printf("\n----- Bank Menu -----\n");
        printf("1. Create Account\n");
        printf("2. Deposit\n");
        printf("3. Withdraw\n");
        printf("4. Show Balance\n");
        printf("5. Show Transaction History\n");
        printf("6. Delete Account\n");
        printf("7. Search Account by Name\n");
        printf("8. Export All Account Summaries\n");
        printf("9. Export Single Account Summary\n");
        printf("10. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1: createAccount(); break;
            case 2: deposit(); break;
            case 3: withdraw(); break;
            case 4: showBalance(); break;
            case 5: showTransactionHistory(); break;
            case 6: deleteAccount(); break;
            case 7: searchByName(); break;
            case 8: exportAllSummariesToText(); break;
            case 9: exportSingleSummary(); break;
            case 10: printf("Exiting...\n"); return;
            default: printf("Invalid choice. Try again.\n");
        }
    }
}

int main() {
    menu();
    return 0;
}
