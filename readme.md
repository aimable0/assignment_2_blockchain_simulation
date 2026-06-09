# Formative 2: Blockchain Transaction Models & Mining Simulation

This repository contains the extended C implementation for the Formative 2 assessment. It builds upon the foundational attendance ledger by introducing automated tokenomics, a mempool (pending block pool), distinct ledger state models (UTXO and Account-Based), and Proof-of-Work (PoW) consensus mining simulations.

## Updated Compilation Instructions

This project uses a standard `Makefile` for streamlined compilation.

1. **Clean previous builds and reset data files** (Important: Formative 1 data files are incompatible with Formative 2 block structures):
   ```bash
   make reset
   ```
2. **Compile the program:**
   ```bash
   make
   ```
3. **Execute the compiled program:**
   ```bash
   ./attendance_chain
   ```

*Alternative Manual Compilation:*
If you prefer not to use `make`, you can compile the files manually using GCC:
```bash
gcc -Wall -Wextra -std=c11 -o attendance_chain main.c blockchain.c crypto.c registry.c persistence.c ledger.c mining.c -lssl -lcrypto
```

## Additional Dependencies

This program relies on the **OpenSSL** library to handle true SHA-256 cryptographic hashing and ECDSA digital signatures.

* **For Linux/Ubuntu:**
    Ensure you have the OpenSSL development headers installed:
    ```bash
    sudo apt-get update
    sudo apt-get install libssl-dev
    ```
* **For macOS (Apple Silicon M1/Intel):**
    Install OpenSSL via Homebrew:
    ```bash
    brew install openssl
    ```
    *(Note: Depending on your environment path, you may need to specify the brew include/lib flags in the Makefile if GCC throws a linking error).*

## How to Switch Between Transaction Models

The system supports two distinct ways to manage token balances:
1. **Account-Based Model (Default):** Tracks global state balances and utilizes a strictly incrementing `nonce` to prevent replay attacks during manual transfers.
2. **UTXO Model:** Tracks discrete Unspent Transaction Outputs, dynamically summing balances and generating "change" outputs for transactions.

**To switch models at runtime:**
1. Launch the program (`./attendance_chain`).
2. Select **Option 10 (Switch Ledger Model)** from the main menu.
3. The menu header will update dynamically to display the active model (e.g., `Model: UTXO` or `Model: ACCOUNT`).

*Best Practice: Stick to one model per session to accurately track state changes and avoid logical conflicts between the global ledger and the UTXO pool.*

## How to Set Mining Difficulty Level

The mining difficulty defines the required number of leading zeros (`0`) a block's hash must contain to be considered mathematically valid during Proof-of-Work (Solo/Pool mining).

**To adjust difficulty:**
1. From the main menu, select **Option 9 (Set Mining Difficulty)**.
2. Enter a value between `1` and `4`.
   * `1`: Very fast confirmation.
   * `2`: Default baseline.
   * `3`: Noticeably slower (requires thousands of hash attempts).
   * `4`: Highly computationally expensive.
3. The new difficulty is immediately applied to the next `mine_solo` or `mine_pool` execution, and the current level is displayed in the main menu header.

## How to Test Mining Simulations

Follow this workflow in the CLI menu to verify the consensus and ledger logic:

### Step 1: Generate Pending Transactions
1. Select **Option 1 (Mark Attendance)**. Enter a valid Student ID (e.g., `ALU001`) and Status (`PRESENT` or `LATE`). Repeat this a few times.
2. Select **Option 2 (View Pending Pool)** to verify that the unconfirmed blocks are queued with their respective mock transaction IDs and token rewards (10 for Present, 5 for Late).

### Step 2: Test Mining & Ledger Updates
1. Select **Option 3 (Mine Solo)**. The system will process the pending pool, incrementing nonces and hashing data until the difficulty target is met.
2. Select **Option 6 (View Balances & Ledgers)**. You will see that the network fee (1 coin) has been deducted, and the net reward (9 or 4 coins) has been successfully credited to the students' Account balances or UTXO lists.

### Step 3: Test Account Mechanics & Replay Protection
1. Ensure the system is in the **ACCOUNT** model.
2. Select **Option 7 (Manual Token Transfer)**. Attempt to send tokens from `ALU001` to `ALU002`. Provide the current nonce (starts at `0`).
3. Select **Option 8 (Print Transaction History)** for `ALU001` to view the comprehensive audit log of the reward and the manual transfer. Try the transfer again with nonce `0` to watch the system reject it via replay protection.

### Step 4: Test Alternative Mining Methods
1. Add new students to the pending pool using Option 1.
2. Select **Option 4 (Mine Pool)** to see the mathematical distribution of the block reward among simulated miners based on random hash contributions (minus the 2% pool fee).
3. Select **Option 5 (Mine Cloud)** and enter a duration (e.g., `5` rounds) to observe the financial simulation of static rental fees versus volatile reward yields.