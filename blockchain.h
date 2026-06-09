/**
 * blockchain.h
 * -----------
 * Central header for the Blockchain-Based Attendance Tracking System.
 * Defines all shared data structures and function prototypes.
 *
 * Cryptography: OpenSSL (SHA-256 + ECDSA on P-256 / prime256v1)
 */

#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <time.h>
#include <stdbool.h>
#include <openssl/ec.h>
#include <openssl/ecdsa.h>
#include <openssl/sha.h>

/* ─── Limits ─────────────────────────────────────────────────────────────── */
#define MAX_STUDENTS 200
#define MAX_BLOCKS 1000
#define HASH_HEX_LEN 65 /* 64 hex chars + '\0' */
#define SIG_MAX_LEN 72  /* max DER-encoded ECDSA sig on P-256          */

/* Formative 2 Configs */
#define TX_FEE 1
#define BLOCK_REWARD 50
#define POOL_FEE_PERCENT 0.02
extern int mining_difficulty;

/* ─── File names ─────────────────────────────────────────────────────────── */
#define REGISTRY_FILE "students.txt"
#define CHAIN_FILE "attendance_chain.dat"
#define PRIVKEY_FILE "private_key.pem"
#define PUBKEY_FILE "public_key.pem"

/* ─── Enums & Structs ────────────────────────────────────────────────────── */

typedef enum
{
    UTXO_MODEL = 1,
    ACCOUNT_MODEL = 2
} LedgerModel;
extern LedgerModel current_model;

/**
 * Student – loaded from students.txt at startup.
 */
typedef struct
{
    char student_id[20];
    char full_name[50];
    char course_code[10];
} Student;

/**
 * Block – one attendance record in the chain.
 * Modified for Formative 2 to include token_reward, transaction_id, and nonce.
 */
typedef struct Block
{
    int index;
    time_t timestamp;
    char student_id[20];
    char full_name[50];
    char course_code[10];
    char status[10];
    int token_reward;                  /* NEW: 10, 5, or 0 */
    char transaction_id[HASH_HEX_LEN]; /* NEW: SHA-256 hash of reward tx */
    int nonce;                         /* NEW: PoW Nonce */
    char previous_hash[HASH_HEX_LEN];
    unsigned char signature[SIG_MAX_LEN];
    unsigned int sig_len;
    char hash[HASH_HEX_LEN];
    struct Block *next; /* NEW: For mempool linked list */
} Block;

/**
 * Blockchain – the full chain held in memory.
 */
typedef struct
{
    Block blocks[MAX_BLOCKS];
    int length;
} Blockchain;

/* Formative 2: UTXO Structures */
typedef struct UTXO
{
    char tx_id[HASH_HEX_LEN];
    char student_id[20];
    int amount;
    bool is_spent;
    struct UTXO *next;
} UTXO;

/* Formative 2: Account Structures */
typedef struct Account
{
    char student_id[20];
    int balance;
    int nonce;
    struct Account *next;
} Account;

typedef struct TxHistory
{
    char sender[20];
    char recipient[20];
    int amount;
    int fee;
    int nonce;
    struct TxHistory *next;
} TxHistory;

/* Global Pointers for Linked Lists (Ledgers & Mempool) */
extern Block *pending_pool_head;
extern UTXO *utxo_head;
extern Account *account_head;
extern TxHistory *tx_history_head;

/* ─── registry.c ─────────────────────────────────────────────────────────── */
int load_registry(const char *filename, Student *students, int *count);
Student *find_student(Student *students, int count, const char *student_id);
void list_students(Student *students, int count);

/* ─── crypto.c ───────────────────────────────────────────────────────────── */
void sha256_to_hex(const char *input, size_t len, char output[HASH_HEX_LEN]);
int sign_block(Block *block, EC_KEY *key);
int verify_block_signature(const Block *block, EC_KEY *pub_key);
EC_KEY *load_or_generate_keys(void);

/* ─── ledger.c (NEW) ─────────────────────────────────────────────────────── */
void switch_ledger_model(void);
void display_balances(Blockchain *chain);
bool manual_transfer_account(const char *sender, const char *recipient, int amount, int nonce);
bool manual_transfer_utxo(const char *sender, const char *recipient, int amount);
void print_tx_history(const char *student_id);
void process_utxo_reward(Block *b);
void process_account_reward(Block *b);

/* ─── mining.c (NEW) ─────────────────────────────────────────────────────── */
void mine_solo(Blockchain *chain, EC_KEY *key);
void mine_pool(Blockchain *chain, EC_KEY *key);
void mine_cloud(void);

/* ─── blockchain.c ───────────────────────────────────────────────────────── */
void compute_block_hash(Block *block, char output[HASH_HEX_LEN]);
void init_genesis_block(Block *block);
void add_to_pending_pool(Student *students, int student_count, const char *student_id, const char *status);
int validate_chain(const Blockchain *chain, EC_KEY *pub_key);
void print_block(const Block *block, EC_KEY *pub_key);
void print_chain(const Blockchain *chain, EC_KEY *pub_key);
void print_pending_pool(void);

/* ─── persistence.c ──────────────────────────────────────────────────────── */
int save_chain(const Blockchain *chain, const char *filename);
int load_chain(Blockchain *chain, const char *filename);

#endif /* BLOCKCHAIN_H */