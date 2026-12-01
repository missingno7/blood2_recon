# 2026-12-01 near-miss round (routing v10)

Three Codex lanes on census near-miss families (`build/census/census.json`, <= 16 differing bytes), one blocker each.
Briefs: `candidates/<lane>/BRIEF.md` (private); reports copied here. Insight receipts in `recon/results/20261201T1629*`
(their `refs` name the private lane paths; the copies here are the durable record).

| Lane | Model | Target | Minutes | Result |
|---|---|---|---:|---|
| sol62-lmsg | gpt-6.2-sol high | Client lmessage.obj Read*FL x7, 4 B each (1,216 B) | 22 | falsified: accessor forms match all seven Client readers only at symbol shift 8, which breaks Server's reset helper and Client ReadRawFL |
| sol62-clip | gpt-6.2-sol medium | soft.ren@sdk24.2a d3d_clip.obj Clip* x6, 8 B each (4,288 B) | 15 | falsified: rotated slots are inlined RoundFloatToInt argument homes; the same source and ICL 2.4 are EXACT in d3d.ren@sdk24.2a, so the cause is soft SDK compile context |
| sol61-coll | gpt-6.1-sol high | collision.obj Client/Server near misses | 17 | falsified: PushPlane placement fixes the sphere sort but moves g_Pos (ClipBoxIntoTree2 2 -> 4 B); pblock int[3] family was already accepted |

No strict change, no search.py run, no promotion. Next discriminators are in each report and insight receipt.
Tooling gap found: `context.py tried` still shows the accepted pblock family as "inconclusive" (history does not fold
later acceptance), which sent a lane after finished work.
