/*
 * main.c
 * ------
 * Entry point and CLI for Formative 2.
 */

#include "blockchain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Blockchain chain;
static Student students[MAX_STUDENTS];
static int student_count = 0;
static EC_KEY *ec_key = NULL;

static void flush_stdin(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

static void print_menu(void)
{
    printf("\n+========================================+\n");
    printf("| BLOCKCHAIN ATTENDANCE SYSTEM  v2.0     |\n");
    printf("| Model: %-7s | Difficulty: %d         |\n", current_model == UTXO_MODEL ? "UTXO" : "ACCOUNT", mining_difficulty);
    printf("+========================================+\n");
    printf("|  1. Mark Attendance (To Mempool)       |\n");
    printf("|  2. View Pending Pool                  |\n");
    printf("|  3. Mine Solo                          |\n");
    printf("|  4. Mine Pool                          |\n");
    printf("|  5. Mine Cloud                         |\n");
    printf("|  6. View Balances & Ledgers            |\n");
    printf("|  7. Manual Token Transfer              |\n");
    printf("|  8. Print Transaction History (Account)|\n");
    printf("|  9. Set Mining Difficulty (1-4)        |\n");
    printf("| 10. Switch Ledger Model                |\n");
    printf("| 11. View Blockchain & Validate         |\n");
    printf("| 12. Save & Exit                        |\n");
    printf("+========================================+\n");
    printf("  Choose [1-12]: ");
}

int main(void)
{
    srand(time(NULL));
    ec_key = load_or_generate_keys();
    load_registry(REGISTRY_FILE, students, &student_count);

    memset(&chain, 0, sizeof(chain));
    if (!load_chain(&chain, CHAIN_FILE))
    {
        init_genesis_block(&chain.blocks[0]);
        chain.length = 1;
    }

    int choice;
    while (1)
    {
        print_menu();
        if (scanf("%d", &choice) != 1)
        {
            flush_stdin();
            continue;
        }
        flush_stdin();

        switch (choice)
        {
        case 1:
        {
            char id[20], stat[20];
            printf("Student ID: ");
            scanf("%19s", id);
            printf("Status (PRESENT/LATE/ABSENT): ");
            scanf("%19s", stat);
            add_to_pending_pool(students, student_count, id, stat);
            break;
        }
        case 2:
            print_pending_pool();
            break;
        case 3:
            mine_solo(&chain, ec_key);
            break;
        case 4:
            mine_pool(&chain, ec_key);
            break;
        case 5:
            mine_cloud();
            break;
        case 6:
            display_balances(&chain);
            break;
        case 7:
        {
            char s[20], r[20];
            int amt;
            printf("Sender ID: ");
            scanf("%19s", s);
            printf("Recipient ID: ");
            scanf("%19s", r);
            printf("Amount: ");
            scanf("%d", &amt);

            if (current_model == ACCOUNT_MODEL)
            {
                int nonce;
                printf("Sender Nonce: ");
                scanf("%d", &nonce);
                manual_transfer_account(s, r, amt, nonce);
            }
            else
            {
                manual_transfer_utxo(s, r, amt);
            }
            break;
        }
        case 8:
        {
            if (current_model != ACCOUNT_MODEL)
            {
                printf("Switch to Account Model.\n");
                break;
            }
            char id[20];
            printf("Enter Student ID: ");
            scanf("%19s", id);
            print_tx_history(id);
            break;
        }
        case 9:
        {
            int diff;
            printf("Enter new difficulty (1-4): ");
            scanf("%d", &diff);
            if (diff >= 1 && diff <= 4)
            {
                mining_difficulty = diff;
                printf("[+] Difficulty updated to %d\n", mining_difficulty);
            }
            else
            {
                printf("[!] Invalid difficulty level.\n");
            }
            break;
        }
        case 10:
            switch_ledger_model();
            break;
        case 11:
            print_chain(&chain, ec_key);
            validate_chain(&chain, ec_key);
            break;
        case 12:
            save_chain(&chain, CHAIN_FILE);
            EC_KEY_free(ec_key);
            return EXIT_SUCCESS;
        default:
            printf("Invalid choice.\n");
        }
    }
}