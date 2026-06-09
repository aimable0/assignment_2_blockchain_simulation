/*
 * ledger.c
 * --------
 * Formative 2: UTXO and Account-Based Model implementations.
 */

#include "blockchain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LedgerModel current_model = ACCOUNT_MODEL;
UTXO *utxo_head = NULL;
Account *account_head = NULL;
TxHistory *tx_history_head = NULL;

void switch_ledger_model()
{
    current_model = (current_model == UTXO_MODEL) ? ACCOUNT_MODEL : UTXO_MODEL;
    printf("[+] Switched ledger model to %s.\n", current_model == UTXO_MODEL ? "UTXO" : "Account-Based");
}

/* --- ACCOUNT MODEL --- */
Account *get_or_create_account(const char *student_id)
{
    Account *curr = account_head;
    while (curr)
    {
        if (strcmp(curr->student_id, student_id) == 0)
            return curr;
        curr = curr->next;
    }
    Account *new_acc = (Account *)malloc(sizeof(Account));
    strcpy(new_acc->student_id, student_id);
    new_acc->balance = 0;
    new_acc->nonce = 0;
    new_acc->next = account_head;
    account_head = new_acc;
    return new_acc;
}

void log_tx_history(const char *sender, const char *recipient, int amount, int fee, int nonce)
{
    TxHistory *new_tx = (TxHistory *)malloc(sizeof(TxHistory));
    strcpy(new_tx->sender, sender);
    strcpy(new_tx->recipient, recipient);
    new_tx->amount = amount;
    new_tx->fee = fee;
    new_tx->nonce = nonce;
    new_tx->next = tx_history_head;
    tx_history_head = new_tx;
}

void process_account_reward(Block *b)
{
    if (b->token_reward <= 0)
        return;
    Account *acc = get_or_create_account(b->student_id);
    int net_reward = b->token_reward - TX_FEE;
    acc->balance += net_reward;
    log_tx_history("SYSTEM", b->student_id, net_reward, TX_FEE, 0);
}

bool manual_transfer_account(const char *sender, const char *recipient, int amount, int nonce)
{
    Account *s_acc = get_or_create_account(sender);
    Account *r_acc = get_or_create_account(recipient);

    if (s_acc->nonce != nonce)
    {
        printf("[!] Transfer Failed: Invalid Nonce. Expected %d, got %d.\n", s_acc->nonce, nonce);
        return false;
    }
    if (s_acc->balance < (amount + TX_FEE))
    {
        printf("[!] Transfer Failed: Insufficient balance.\n");
        return false;
    }

    s_acc->balance -= (amount + TX_FEE);
    r_acc->balance += amount;
    s_acc->nonce++;

    log_tx_history(sender, recipient, amount, TX_FEE, nonce);
    printf("[+] Transfer of %d coins successful.\n", amount);
    return true;
}

void print_tx_history(const char *student_id)
{
    printf("\n--- Transaction History for %s ---\n", student_id);
    TxHistory *curr = tx_history_head;
    bool found = false;
    while (curr)
    {
        if (strcmp(curr->sender, student_id) == 0 || strcmp(curr->recipient, student_id) == 0)
        {
            printf("Sender: %-10s | Recipient: %-10s | Amount: %-4d | Fee: %-2d | Nonce: %d\n",
                   curr->sender, curr->recipient, curr->amount, curr->fee, curr->nonce);
            found = true;
        }
        curr = curr->next;
    }
    if (!found)
        printf("No transactions found for this account.\n");
}

/* --- UTXO MODEL --- */
void create_utxo(const char *tx_id, const char *student_id, int amount)
{
    UTXO *new_utxo = (UTXO *)malloc(sizeof(UTXO));
    strcpy(new_utxo->tx_id, tx_id);
    strcpy(new_utxo->student_id, student_id);
    new_utxo->amount = amount;
    new_utxo->is_spent = false;
    new_utxo->next = utxo_head;
    utxo_head = new_utxo;
}

void process_utxo_reward(Block *b)
{
    if (b->token_reward <= 0)
        return;
    int net_reward = b->token_reward - TX_FEE;
    create_utxo(b->transaction_id, b->student_id, net_reward);
}

int get_utxo_balance(const char *student_id)
{
    int balance = 0;
    UTXO *curr = utxo_head;
    while (curr)
    {
        if (strcmp(curr->student_id, student_id) == 0 && !curr->is_spent)
        {
            balance += curr->amount;
        }
        curr = curr->next;
    }
    return balance;
}

bool manual_transfer_utxo(const char *sender, const char *recipient, int amount)
{
    int total_gathered = 0;
    int required = amount + TX_FEE;
    UTXO *curr = utxo_head;

    while (curr && total_gathered < required)
    {
        if (strcmp(curr->student_id, sender) == 0 && !curr->is_spent)
        {
            total_gathered += curr->amount;
            curr->is_spent = true;
        }
        curr = curr->next;
    }

    if (total_gathered < required)
    {
        printf("[!] UTXO Transfer Failed: Insufficient funds. Gathered %d, Need %d\n", total_gathered, required);
        curr = utxo_head;
        int rollback = total_gathered;
        while (curr && rollback > 0)
        {
            if (strcmp(curr->student_id, sender) == 0 && curr->is_spent)
            {
                curr->is_spent = false;
                rollback -= curr->amount;
            }
            curr = curr->next;
        }
        return false;
    }

    char tx_id[65];
    char input_data[256];
    sprintf(input_data, "TRANSFER:%s:%s:%d:%ld", sender, recipient, amount, time(NULL));
    sha256_to_hex(input_data, strlen(input_data), tx_id);

    create_utxo(tx_id, recipient, amount);

    int change = total_gathered - required;
    if (change > 0)
    {
        char change_tx_id[65];
        sprintf(input_data, "CHANGE:%s:%d:%ld", sender, change, time(NULL));
        sha256_to_hex(input_data, strlen(input_data), change_tx_id);
        create_utxo(change_tx_id, sender, change);
    }

    printf("[+] UTXO Transfer successful. Sent %d, Fee %d, Change %d.\n", amount, TX_FEE, change);
    return true;
}

void print_all_utxos()
{
    printf("\n--- CURRENT UTXO SET ---\n");
    UTXO *curr = utxo_head;
    while (curr)
    {
        printf("Owner: %s | Amount: %d | Spent: %s | TX: %.10s...\n",
               curr->student_id, curr->amount, curr->is_spent ? "YES" : "NO", curr->tx_id);
        curr = curr->next;
    }
}

void display_balances(Blockchain *chain)
{
    printf("\n--- STUDENT BALANCES ---\n");
    if (current_model == ACCOUNT_MODEL)
    {
        Account *curr = account_head;
        while (curr)
        {
            printf("Student: %s | Balance: %d coins | Nonce: %d\n", curr->student_id, curr->balance, curr->nonce);
            curr = curr->next;
        }
    }
    else
    {
        Block *curr = chain->blocks;
        for (int i = 1; i < chain->length; i++)
        {
            printf("Student: %s | Calculated UTXO Balance: %d coins\n", curr[i].student_id, get_utxo_balance(curr[i].student_id));
        }
        print_all_utxos();
    }
}