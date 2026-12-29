/* husky-gm - daily GM check-in streaks for Thru Betanet. Anyone can say
 * GM once per UTC day per wallet (fee-payer pubkey); the program reads
 * the day from the block timestamp itself, keeps each wallet's current
 * streak / best streak / lifetime total in one index account, and the
 * leaderboard is read straight from account data. Based on the official
 * Thru C SDK counter quickstart pattern, like husky-poll. */
#include <stddef.h>
#include <thru-sdk/c/tn_sdk.h>
#include <thru-sdk/c/tn_sdk_syscall.h>
#include "husky_gm.h"

static void handle_create_index(uchar const *instruction_data) {
    husky_gm_create_args_t const *args =
        (husky_gm_create_args_t const *)instruction_data;
    ushort account_idx = args->account_index;
    uchar const *proof_data = args->proof_size > 0
        ? instruction_data + sizeof(husky_gm_create_args_t) : NULL;
    if (tsys_account_create(account_idx, args->index_program_seed,
                            proof_data, args->proof_size) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_GM_ERR_ACCOUNT_CREATE_FAILED);
    if (tsys_set_account_data_writable(account_idx) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_GM_ERR_ACCOUNT_SET_WRITABLE_FAILED);
    if (tsys_account_resize(account_idx, sizeof(husky_gm_index_t)) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_GM_ERR_ACCOUNT_RESIZE_FAILED);
    void *data = tsdk_get_account_data_ptr(account_idx);
    if (data == NULL) tsdk_revert(HUSKY_GM_ERR_ACCOUNT_DATA_ACCESS_FAILED);
    husky_gm_index_t *index = (husky_gm_index_t *)data;
    memset(index, 0, sizeof(husky_gm_index_t));
    index->account_type = HUSKY_GM_ACCOUNT_TYPE_INDEX_V1;
    memcpy(&index->creator_pubkey,
           tsdk_txn_get_acct_addrs(tsdk_get_txn()), sizeof(tn_pubkey_t));
    tsdk_return(TSDK_SUCCESS);
}

static void handle_gm(uchar const *instruction_data) {
    husky_gm_gm_args_t const *args =
        (husky_gm_gm_args_t const *)instruction_data;
    ushort account_idx = args->account_index;
    void *data = tsdk_get_account_data_ptr(account_idx);
    if (data == NULL) tsdk_revert(HUSKY_GM_ERR_ACCOUNT_DATA_ACCESS_FAILED);
    tsdk_account_meta_t const *meta = tsdk_get_account_meta(account_idx);
    if (!tsdk_is_account_owned_by_current_program(account_idx) ||
        meta->data_sz != sizeof(husky_gm_index_t) ||
        ((uchar const *)data)[0] != HUSKY_GM_ACCOUNT_TYPE_INDEX_V1)
        tsdk_revert(HUSKY_GM_ERR_INVALID_INDEX_ACCOUNT);
    /* The day comes from the chain, never from the caller. */
    tsdk_block_ctx_t const *ctx = tsdk_get_current_block_ctx();
    if (ctx == NULL || ctx->block_time == 0)
        tsdk_revert(HUSKY_GM_ERR_NO_BLOCK_TIME);
    ulong today = ctx->block_time / HUSKY_GM_NS_PER_DAY;

    husky_gm_index_t *index = (husky_gm_index_t *)data;
    tn_pubkey_t const *wallet = tsdk_txn_get_acct_addrs(tsdk_get_txn());
    husky_gm_entry_t *entry = NULL;
    for (ulong i = 0; i < index->wallet_count; i++) {
        if (memcmp(&index->entries[i].wallet_pubkey, wallet,
                   sizeof(tn_pubkey_t)) == 0) {
            entry = &index->entries[i];
            break;
        }
    }
    if (entry != NULL && entry->last_day == today)
        tsdk_revert(HUSKY_GM_ERR_ALREADY_GM_TODAY);
    if (entry == NULL && index->wallet_count >= HUSKY_GM_MAX_WALLETS)
        tsdk_revert(HUSKY_GM_ERR_INDEX_FULL);
    if (tsys_set_account_data_writable(account_idx) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_GM_ERR_ACCOUNT_SET_WRITABLE_FAILED);
    if (entry == NULL) {
        entry = &index->entries[index->wallet_count];
        memset(entry, 0, sizeof(husky_gm_entry_t));
        memcpy(&entry->wallet_pubkey, wallet, sizeof(tn_pubkey_t));
        index->wallet_count++;
        entry->streak = 1;
    } else if (entry->last_day + 1 == today) {
        entry->streak++;
    } else {
        entry->streak = 1; /* missed a day: streak restarts */
    }
    if (entry->streak > entry->best_streak)
        entry->best_streak = entry->streak;
    entry->total_gms++;
    entry->last_day = today;
    index->total_gms++;
    /* Emit streak + lifetime total so indexers can follow check-ins. */
    ulong event[2] = { entry->streak, index->total_gms };
    tsys_emit_event((uchar const *)event, sizeof(event));
    tsdk_return(TSDK_SUCCESS);
}

TSDK_ENTRYPOINT_FN void start(void) {
    tsdk_txn_t const *txn = tsdk_get_txn();
    uchar const *instruction_data = tsdk_txn_get_instr_data(txn);
    ulong sz = tsdk_txn_get_instr_data_sz(txn);
    if (sz < sizeof(uint)) tsdk_revert(HUSKY_GM_ERR_INVALID_INSTRUCTION_DATA_SIZE);
    switch (*(uint const *)instruction_data) {
        case HUSKY_GM_INSTRUCTION_CREATE_INDEX: {
            if (sz < sizeof(husky_gm_create_args_t))
                tsdk_revert(HUSKY_GM_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            husky_gm_create_args_t const *a =
                (husky_gm_create_args_t const *)instruction_data;
            if (sz != sizeof(husky_gm_create_args_t) + a->proof_size)
                tsdk_revert(HUSKY_GM_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            handle_create_index(instruction_data);
            break;
        }
        case HUSKY_GM_INSTRUCTION_GM: {
            if (sz != sizeof(husky_gm_gm_args_t))
                tsdk_revert(HUSKY_GM_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            handle_gm(instruction_data);
            break;
        }
        default:
            tsdk_revert(HUSKY_GM_ERR_INVALID_INSTRUCTION_TYPE);
    }
    tsdk_revert(HUSKY_GM_ERR_INVALID_INSTRUCTION_TYPE);
}
