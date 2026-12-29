// Headless live check: same gRPC-web code path as the web page.
import { getHeight, getAccount, decodeGm, buildGmInstructionHex, utcDayNumber } from "../web/thru.js";

const INDEX = "takN3NuhRhEHKxmlNNXay-0iTcKIY2qK9CLoqP-tLl3kAC";
const HUSKY = "tagxZM0C0t4Ta4wr3H7bUM11FU7VUi2CBlltWm2uRxJ17U";

console.log("height:", await getHeight());
const acct = await getAccount(INDEX);
console.log("index slot:", acct.slot, "data bytes:", acct.data.length);
const gm = decodeGm(acct.data);
console.log("gm:", JSON.stringify(gm, null, 2));
if (!gm) throw new Error("gm decode failed");
if (gm.creator !== HUSKY) throw new Error("creator mismatch");
const husky = gm.entries.find((e) => e.address === HUSKY);
if (!husky) throw new Error("husky entry missing");
if (husky.streak < 1 || husky.totalGms < 1) throw new Error("husky streak/total wrong");
const today = utcDayNumber();
console.log("today UTC day:", today, "husky lastDay:", husky.lastDay);
if (husky.lastDay > today) throw new Error("lastDay in future — block time wrong");
const sum = gm.entries.reduce((s, e) => s + e.totalGms, 0);
if (sum !== gm.totalGms) throw new Error(`entries total ${sum} != total_gms ${gm.totalGms}`);
// Husky's on-chain GM used exactly this instruction.
const hex = buildGmInstructionHex();
console.log("gm instr:", hex);
if (hex !== "010000000200") throw new Error("gm instruction hex mismatch");
console.log("verify-live OK");
