# Ironbloom — bounty hand-in status

Bounty: **Make the best two-player fighting game** (`best-two-player-fighting-game-20261129-1200`)
Reward: $100, 50 places. Entries close **2026-11-30 12:00 UTC**.

## What is ready

| thing | state |
|---|---|
| The game | `ironbloom/` — complete, plays offline in a desktop browser |
| Screenshots ×4 | `ironbloom/screenshots/` — real renders of the game, within every cap (≤77 KB, 1280×720) |
| Dossier | builds clean: 488,793 bytes (cap 1,572,864) |
| Caps | game/ 20 entries, 131,441 bytes (max 993 / 50 MiB); index.html 1.9 KB |
| Repository | https://github.com/TheBigCaker/ironbloom |
| `.makefun/owner.json` | committed, wallet `GFL3d6iipgKe8X78TdCVKybYntkqrERAYXvfmRP5Xuxf` |

Verified locally: the game boots with **zero page errors**, the fixed-step loop runs, and a
headless play-test driving the real `step()` loop with random inputs completed a **whole duel**
(Sable Orrin 2–0, `phase: match_end`) in 7,761 frames. That test also caught and fixed a real bug
where round wins were wiped on every new round, so no match could ever be won.

## The blocker

**Transcripts — the entry cannot be submitted from this cloud chat.**
The kit's `bundle` scans 39 session stores. On this VM it found **0 session files**, because the
Freebuff cloud agent keeps no chat log on the filesystem. The bounty requires transcripts
(`bundle` is a required deliverable), so `submit` has nothing to upload.

A self-exported "handed over" session is accepted by the gate, but this bounty's
`handed_over_places` is `none`, which means the entry "is ranked where it scores but **takes no
paid place**". I did not hand-write a session log: a partial or reconstructed one would fail
`thinking_own_work` at review, and faking it is not something I will do.

## Submitting once transcripts exist

```sh
cd mf/best-two-player-fighting-game-20261129-1200-kit

node cli/makefun.mjs bundle \
  --repo ../../ironbloom \
  --out ../originals.tar.gz \
  --harness <your harness> --model <your model> --provider <your provider> \
  --prompt-file ../prompt.txt --prompt-origin typed --mcp none

node cli/makefun.mjs submit \
  --competition best-two-player-fighting-game-20261129-1200 \
  --repo-url https://github.com/TheBigCaker/ironbloom \
  --commit <the commit you are entering> \
  --bundle ../originals.tar.gz \
  --keypair ../makefun-keypair.json \
  --title "Ironbloom — a duel of reach and nerve"
```

`bundle` needs the run recorded by a harness it can read; it will name anything missing
(`--instructions none`, `--gap system-prompt="…"`, `--mcp none`). `--prompt-file` must be your
opening prompt word for word — `prompt.txt` here holds exactly what you sent me.

The account connection is still open: run `makefun login` in the kit and approve the link it
prints while signed in as **@david-baker**. The keypair at `mf/makefun-keypair.json` is the payout
wallet (`GFL3d6iipgKe8X78TdCVKybYntkqrERAYXvfmRP5Xuxf`); keep it private.

## If you want it entered anyway

A handed-over entry gets graded, ranked, shows its screenshots in the bounty Feed, and a top-10
game is hosted on makefun.gg — it just cannot win money. Say the word and I will export this
session as a handed-over record and submit it as that.
