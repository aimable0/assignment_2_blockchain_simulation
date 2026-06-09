/**
 * blockchain.c
 * ------------
 * Core blockchain operations. Modified for Formative 2 to support Pending Pool.
 */

#include "blockchain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SEP "|"

Block *pending_pool_head = NULL;

void compute_block_hash(Block *block, char output[HASH_HEX_LEN])
{
    char pre_image[1024];

    snprintf(pre_image, sizeof(pre_image),
             "%d" SEP "%ld" SEP "%s" SEP "%s" SEP "%s" SEP "%s" SEP "%d" SEP "%s" SEP "%d" SEP "%s",
             block->index,
             (long)block->timestamp,
             block->student_id,
             block->full_name,
             block->course_code,
             block->status,
             block->token_reward,
             block->transaction_id,
             block->nonce,
             block->previous_hash);

    sha256_to_hex(pre_image, strlen(pre_image), output);
}

void init_genesis_block(Block *block)
{
    memset(block, 0, sizeof(Block));
    block->index = 0;
    block->timestamp = time(NULL);
    block->sig_len = 0;
    block->token_reward = 0;
    block->nonce = 0;

    strncpy(block->student_id, "GENESIS", sizeof(block->student_id) - 1);
    strncpy(block->full_name, "Genesis Block", sizeof(block->full_name) - 1);
    strncpy(block->course_code, "N/A", sizeof(block->course_code) - 1);
    strncpy(block->status, "N/A", sizeof(block->status) - 1);

    memset(block->previous_hash, '0', 64);
    block->previous_hash[64] = '\0';
    memset(block->transaction_id, '0', 64);
    block->transaction_id[64] = '\0';

    compute_block_hash(block, block->hash);
}

void add_to_pending_pool(Student *students, int student_count, const char *student_id, const char *status)
{
    if (strcmp(status, "PRESENT") != 0 && strcmp(status, "ABSENT") != 0 && strcmp(status, "LATE") != 0)
    {
        fprintf(stderr, "ERROR: Invalid status.\n");
        return;
    }

    Student *student = find_student(students, student_count, student_id);
    if (!student)
    {
        fprintf(stderr, "ERROR: Student ID '%s' not found.\n", student_id);
        return;
    }

    Block *new_block = (Block *)malloc(sizeof(Block));
    memset(new_block, 0, sizeof(Block));

    new_block->timestamp = time(NULL);
    strncpy(new_block->student_id, student->student_id, sizeof(new_block->student_id) - 1);
    strncpy(new_block->full_name, student->full_name, sizeof(new_block->full_name) - 1);
    strncpy(new_block->course_code, student->course_code, sizeof(new_block->course_code) - 1);
    strncpy(new_block->status, status, sizeof(new_block->status) - 1);

    if (strcmp(status, "PRESENT") == 0)
        new_block->token_reward = 10;
    else if (strcmp(status, "LATE") == 0)
        new_block->token_reward = 5;
    else
        new_block->token_reward = 0;

    char tx_input[256];
    sprintf(tx_input, "TX:%s:%d:%ld", student_id, new_block->token_reward, new_block->timestamp);
    sha256_to_hex(tx_input, strlen(tx_input), new_block->transaction_id);

    new_block->nonce = 0;
    new_block->next = NULL;

    if (pending_pool_head == NULL)
    {
        pending_pool_head = new_block;
    }
    else
    {
        Block *curr = pending_pool_head;
        while (curr->next)
            curr = curr->next;
        curr->next = new_block;
    }
    printf("[+] Attendance for %s added to Pending Pool. Reward: %d coins.\n", student_id, new_block->token_reward);
}

void print_pending_pool(void)
{
    if (pending_pool_head == NULL)
    {
        printf("Pending pool is empty.\n");
        return;
    }
    printf("\n--- PENDING POOL ---\n");
    Block *curr = pending_pool_head;
    int i = 1;
    while (curr)
    {
        printf("%d. ID: %-10s | TX_ID: %.15s... | Reward: %d\n", i++, curr->student_id, curr->transaction_id, curr->token_reward);
        curr = curr->next;
    }
}

int validate_chain(const Blockchain *chain, EC_KEY *pub_key)
{
    printf("\n========== CHAIN VALIDATION ==========\n");
    int chain_ok = 1;

    for (int i = 0; i < chain->length; i++)
    {
        Block copy = chain->blocks[i];
        const Block *blk = &chain->blocks[i];
        int block_ok = 1;

        char recomputed[HASH_HEX_LEN];
        compute_block_hash(&copy, recomputed);
        if (strcmp(blk->hash, recomputed) != 0)
        {
            printf("  Block #%-3d  [HASH MISMATCH]\n", i);
            block_ok = 0;
        }

        if (i > 0)
        {
            const Block *prev = &chain->blocks[i - 1];
            if (strcmp(blk->previous_hash, prev->hash) != 0)
            {
                printf("  Block #%-3d  [BROKEN LINK]\n", i);
                block_ok = 0;
            }
            if (!verify_block_signature(blk, pub_key))
            {
                printf("  Block #%-3d  [INVALID SIGNATURE]\n", i);
                block_ok = 0;
            }
        }

        if (block_ok)
            printf("  Block #%-3d  [OK]\n", i);
        else
            chain_ok = 0;
    }
    printf("--------------------------------------\n");
    if (chain_ok)
        printf("  Result: CHAIN IS VALID\n");
    else
        printf("  Result: CHAIN IS INVALID\n");
    return chain_ok;
}

void print_block(const Block *block, EC_KEY *pub_key)
{
    char short_hash[20], short_prev[20];
    snprintf(short_hash, sizeof(short_hash), "%.16s...", block->hash);
    snprintf(short_prev, sizeof(short_prev), "%.16s...", block->previous_hash);

    const char *sig_status = (block->index == 0) ? "N/A (genesis)" : (verify_block_signature(block, pub_key) ? "VALID [OK]" : "INVALID [!!]");

    printf("+----------------------------------------------------------+\n");
    printf("| Block #%-3d                                               |\n", block->index);
    if (block->index != 0)
    {
        printf("|  Student ID  : %-41s|\n", block->student_id);
        printf("|  Reward      : %-41d|\n", block->token_reward);
        printf("|  Signature   : %-41s|\n", sig_status);
        printf("|  Nonce       : %-41d|\n", block->nonce);
    }
    printf("|  Hash        : %-41s|\n", short_hash);
    printf("|  Prev Hash   : %-41s|\n", short_prev);
    printf("+----------------------------------------------------------+\n");
}

void print_chain(const Blockchain *chain, EC_KEY *pub_key)
{
    printf("\n══════════════ ATTENDANCE BLOCKCHAIN ══════════════\n");
    for (int i = 0; i < chain->length; i++)
        print_block(&chain->blocks[i], pub_key);
}