/*
 * mining.c
 * --------
 * Formative 2: Solo, Pool, and Cloud Mining simulations.
 */

#include "blockchain.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int mining_difficulty = 2; // Default leading zeros

void mine_solo(Blockchain *chain, EC_KEY *key) {
    if (pending_pool_head == NULL) {
        printf("[!] Pending pool is empty.\n"); return;
    }
    if (chain->length >= MAX_BLOCKS) {
        printf("[!] Chain is full.\n"); return;
    }

    char target[10];
    memset(target, '0', mining_difficulty);
    target[mining_difficulty] = '\0';

    Block* curr = pending_pool_head;
    while (curr && chain->length < MAX_BLOCKS) {
        printf("\nMining block for %s...\n", curr->student_id);

        curr->index = chain->length;
        strcpy(curr->previous_hash, chain->blocks[chain->length - 1].hash);

        int attempts = 0;
        do {
            curr->nonce++;
            attempts++;
            compute_block_hash(curr, curr->hash);
        } while (strncmp(curr->hash, target, mining_difficulty) != 0);

        printf("[+] Block Mined! Hash: %.15s... (Attempts: %d)\n", curr->hash, attempts);

        sign_block(curr, key);

        if (current_model == UTXO_MODEL) process_utxo_reward(curr);
        else process_account_reward(curr);

        chain->blocks[chain->length] = *curr;
        chain->length++;

        Block* temp = curr;
        curr = curr->next;
        free(temp);
    }
    pending_pool_head = NULL;
    printf("\n[+] Solo mining complete.\n");
}

void mine_pool(Blockchain *chain, EC_KEY *key) {
    if (pending_pool_head == NULL) {
        printf("[!] Pending pool empty.\n"); return;
    }

    // Mine blocks first to clear pool
    mine_solo(chain, key);

    printf("\n--- POOL MINING REWARD DISTRIBUTION ---\n");
    int miners = 4;
    int total_attempts = 0;
    int attempts[4];

    for(int i=0; i<miners; i++) {
        attempts[i] = (rand() % 1000) + 100;
        total_attempts += attempts[i];
    }

    double pool_fee = BLOCK_REWARD * POOL_FEE_PERCENT;
    double net_reward = BLOCK_REWARD - pool_fee;

    printf("Total Block Reward: %d | Pool Fee: %.2f | Distributable: %.2f\n", BLOCK_REWARD, pool_fee, net_reward);
    printf("----------------------------------------------------------\n");
    printf("| %-10s | %-10s | %-10s | %-10s |\n", "Miner ID", "Attempts", "Share %", "Reward");
    for(int i=0; i<miners; i++) {
        double share = ((double)attempts[i] / total_attempts);
        printf("| Miner %-4d | %-10d | %-9.2f%% | %-10.2f |\n", i+1, attempts[i], share * 100, share * net_reward);
    }
    printf("----------------------------------------------------------\n");
}

void mine_cloud(void) {
    int rounds;
    printf("Enter rental duration (1-5 rounds): ");
    scanf("%d", &rounds);

    double rental_fee_per_round = 15.0;
    double total_fees = 0, total_rewards = 0;

    printf("\n--- CLOUD MINING SIMULATION ---\n");
    for(int i=1; i<=rounds; i++) {
        double round_reward = (rand() % 20) + 5;
        total_fees += rental_fee_per_round;
        total_rewards += round_reward;
        printf("Round %d: Fee Paid: %.2f | Reward Earned: %.2f\n", i, rental_fee_per_round, round_reward);
    }

    double net_profit = total_rewards - total_fees;
    printf("Gross Earnings: %.2f | Net Profit: %.2f\n", total_rewards, net_profit);
    if (net_profit < 0) printf("[WARNING] Cloud mining contract was UNPROFITABLE!\n");
}