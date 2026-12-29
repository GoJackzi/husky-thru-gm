# husky-gm 🐺☀️

A daily GM check-in streak app on the [Thru](https://thru.org) Betanet:
a C program that lets any wallet say GM **once per UTC day** (enforced
on-chain from the block timestamp — the caller can't fake the day),
tracks each wallet's current streak / best streak / lifetime total, and
a dependency-free static web page (bright cartoon sky, fluffy clouds,
chunky outlines, phone-first) with a live streak leaderboard read
straight from the index account.

**Live frontend: https://gojackzi.github.io/husky-thru-gm/**

## Deployed on Betanet

- Program: `ta_67YaBEGVAEGH0jEOBu_C-k3S_ra_legyiD6R84d83pe`
  ([explorer](https://scan.thru.org/address/ta_67YaBEGVAEGH0jEOBu_C-k3S_ra_legyiD6R84d83pe?network=betanet))
- ABI account: `taPZubSjjpNEvkG6XDteyg85IrkNUxmM7Dn-OUqIxY6BUT` (revision 0)
- Index account: `takN3NuhRhEHKxmlNNXay-0iTcKIY2qK9CLoqP-tLl3kAC`
  ([explorer](https://scan.thru.org/address/takN3NuhRhEHKxmlNNXay-0iTcKIY2qK9CLoqP-tLl3kAC?network=betanet))
  — up to 64 wallets
- Creator / first GM: `tagxZM0C0t4Ta4wr3H7bUM11FU7VUi2CBlltWm2uRxJ17U`

Deploy tx: `tsm-PADTFH3UoKwD95H-sD-VM0vzaYUbTftJg3eDrKbR9PGF-w_d-c0BQoD1j115ipLgFNhGUNeE_ISxah19z6Ax4W`
· Index create tx: `tsXFX8D2G6gdQzCPxzSP4AkIDnf-qenrYkhkzYBam_CMbpY9W6DRkJtrcIxwT2U16X5BVU4l3_AI_BNL4hiWeICB9t`
· First GM tx: `tszPQGHpBUfPQoJJKo_dxxsZK6PIzNKH4rOfalN_n_OO7ieUha_-rKB-vHLGP5LmZH6PSnOHGLkg-UvA29g522CiKy`
(second GM same day verified to revert `ALREADY_GM_TODAY`, 0x2307)

## Say GM

**In the browser:** open the live frontend, tap **Connect wallet** (a
popup opens right there), tap **Say GM**, and approve in Thru's wallet
window. Signing uses the official `@thru/wallet@0.5.6` BrowserSDK,
loaded as a single bundled file (`esm.sh/@thru/wallet@0.5.6?bundle`)
and preloaded on page open, with Thru's hosted wallet iframe
(`https://app.tid.sh/embedded`). The browser wallet creates its own
passkey account, separate from any CLI wallet. This page never sees
keys or passkeys, has no backend, and stores nothing.

**Via CLI:** you need the [Thru CLI](https://thru.org/docs) and a
Betanet key funded with test THRU from the
[Developers faucet](https://dev.thru.org/faucet):

```bash
# instruction = 01000000 0200
thru txn execute --fee 0 --compute-units 1000000 --state-units 1000 --memory-units 1000 \
  --fee-payer <your-key> \
  --readwrite-accounts takN3NuhRhEHKxmlNNXay-0iTcKIY2qK9CLoqP-tLl3kAC \
  ta_67YaBEGVAEGH0jEOBu_C-k3S_ra_legyiD6R84d83pe 010000000200
```

Note: `txn execute` needs explicit resource units — the 0 defaults fail
in the VM. Your fee-payer pubkey is your GM identity; saying GM twice
in one UTC day reverts (`ALREADY_GM_TODAY`, 0x2307), and missing a day
restarts your streak at 1.

## Program

| Type | Name | Args |
| --- | --- | --- |
| 0 | create_index | `account_index: u16`, `seed: [u8; 32]`, `proof_size: u32`, then proof bytes |
| 1 | gm | `account_index: u16` |

Day number = `block_time` (Unix ns) / 86,400,000,000,000, read on-chain
via `tsdk_get_current_block_ctx()`.

Index account (4145 bytes): `account_type` (1), `wallet_count` (u64),
`total_gms` (u64), `creator_pubkey` (32), then 64 entries of
`wallet_pubkey` (32) + `streak` / `best_streak` / `total_gms` /
`last_day` (u64 each). Each GM emits an event with the wallet's new
streak and the lifetime total (2 × u64 LE). Full layout in
`program/gm.abi.yaml` and `program/examples/husky_gm.h`.

### Build

Prerequisites: Thru CLI, C SDK at `~/.thru/sdk/c/`, toolchain at
`~/.thru/sdk/toolchain/`.

```bash
thru dev toolchain install
thru dev sdk install c
cd program
thru abi analyze --files gm.abi.yaml   # validate the ABI
make -j                                # -> build/thruvm/bin/husky_gm_c.bin
```

### Deploy your own

```bash
cd program
thru program create <your-seed> ./build/thruvm/bin/husky_gm_c.bin \
  --abi gm.abi.yaml --fee-payer <your-key>

thru program derive-address <program> <index-seed>
thru txn make-state-proof creating <index-account>
# create instruction = 00000000 0200 <seed-hex-32> <proof-size-le-u32> <proof-hex>
```

## Web app

`web/` is a static site — no build step, no dependencies, hosted on
GitHub Pages from `docs/` (a copy of `web/`; GitHub Actions is
unavailable on this account due to a billing lock, so the Pages
workflow in `.github/workflows/pages.yml` is kept for later — keep
`docs/` in sync with `web/` when editing). Serve it anywhere:

```bash
cd web && python3 -m http.server 8000   # then open http://localhost:8000
```

It reads Betanet directly from the browser over gRPC-web+proto (Connect
JSON returns 415 on the public RPC), hand-encoding the two
`thru.services.v1.QueryService` calls it needs — `GetHeight` and
`GetAccount` — in `web/thru.js`. Thru addresses are `ta` +
base64url(pubkey ‖ checksum), checksum = sum of pubkey bytes mod 256.

Verify the live reads headlessly (same code path as the page):

```bash
node tools/verify-live.mjs
```

## Layout

```
program/   C program (examples/husky_gm.c/.h), ABI yaml, makefiles
web/       index.html + styles.css + thru.js (gRPC-web read client) + wallet.js (@thru/wallet signing)
tools/     verify-live.mjs headless live-data check
```

Based on the official Thru C SDK counter quickstart. Betanet is a test
network — tokens have no value.

## License

MIT — see [LICENSE](LICENSE).
