#ifndef HUSKY_GM_H
#define HUSKY_GM_H
#include <thru-sdk/c/tn_sdk.h>

#define HUSKY_GM_ERR_INVALID_INSTRUCTION_DATA_SIZE (0x2300UL)
#define HUSKY_GM_ERR_INVALID_INSTRUCTION_TYPE      (0x2301UL)
#define HUSKY_GM_ERR_ACCOUNT_CREATE_FAILED         (0x2302UL)
#define HUSKY_GM_ERR_ACCOUNT_SET_WRITABLE_FAILED   (0x2303UL)
#define HUSKY_GM_ERR_ACCOUNT_RESIZE_FAILED         (0x2304UL)
#define HUSKY_GM_ERR_ACCOUNT_DATA_ACCESS_FAILED    (0x2305UL)
#define HUSKY_GM_ERR_INVALID_INDEX_ACCOUNT         (0x2306UL)
#define HUSKY_GM_ERR_ALREADY_GM_TODAY              (0x2307UL)
#define HUSKY_GM_ERR_INDEX_FULL                    (0x2308UL)
#define HUSKY_GM_ERR_NO_BLOCK_TIME                 (0x2309UL)

#define HUSKY_GM_INSTRUCTION_CREATE_INDEX (0U)
#define HUSKY_GM_INSTRUCTION_GM           (1U)

#define HUSKY_GM_MAX_WALLETS (64U)
/* Nanoseconds in one UTC day; day number = block_time / this. */
#define HUSKY_GM_NS_PER_DAY (86400000000000UL)

typedef struct __attribute__((packed)) {
    uint instruction_type;
    ushort account_index;
    uchar index_program_seed[TN_SEED_SIZE];
    uint proof_size;
} husky_gm_create_args_t;

/* GM args: the fee-payer pubkey is the wallet saying GM. */
typedef struct __attribute__((packed)) {
    uint instruction_type;
    ushort account_index;
} husky_gm_gm_args_t;

#define HUSKY_GM_ACCOUNT_TYPE_INDEX_V1 ((uchar)1)

/* One wallet's record (64 bytes). last_day is a UTC day number
 * (days since Unix epoch) taken from the block timestamp on-chain,
 * so "once per day" cannot be faked by the caller. */
typedef struct __attribute__((packed)) {
    tn_pubkey_t wallet_pubkey;
    ulong streak;      /* current consecutive-day streak */
    ulong best_streak; /* longest streak ever */
    ulong total_gms;   /* lifetime GM count */
    ulong last_day;    /* UTC day number of last GM */
} husky_gm_entry_t;

/* Index account (4145 bytes): type, wallet_count, total_gms, creator,
 * entries[64]. Leaderboard = sort entries by streak / total client-side. */
typedef struct __attribute__((packed)) {
    uchar account_type;
    ulong wallet_count;
    ulong total_gms;
    tn_pubkey_t creator_pubkey;
    husky_gm_entry_t entries[HUSKY_GM_MAX_WALLETS];
} husky_gm_index_t;
#endif
