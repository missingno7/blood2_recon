# Proposed coordinator-reviewed corrections (unapplied)

[EVIDENCE] These are diagnostic findings in `REPORT.md`, `measurements.json`,
locked `predictions/`, `outcomes.json`, and the retained captures. Nothing in
recon/, scripts/, docs/, or the sibling project was edited.

1. **VC5-CTX-06 / docs/object_residue.md section 2 / docs/toolchain.md:** keep
   the faithful serial DSP-order /YX /FD procedure and its measured strict
   gains. Replace the causal assertion "automatic PCH shifts the [TU] count"
   with the narrower observation "automatic PCH can change code generation
   and c2 symbol history, including when the c1 gl continuation seed and all
   emitted local-static $S suffixes are unchanged." In these real Object
   contexts the /YX create delta is **0** for prophet and Gideon in both
   Release and Release AddOn. The zero-delta model misses seven changed
   function instances. Count-equivalent windows are empirical code-output
   correspondences, not direct measurements of a PCH-created symbol delta.

   **Positive replacement evidence:** c2's persistent cursor at AttackClose
   entry shifts -13 for Prophet and -12 for Gideon (both configs). Applying
   that one measured delta to backend IDs alone predicts the exact changed
   set; 349/349 prefix key pairs match the actual /YX trace. A fresh fixed-IL
   compiler-child intervention using those key recipes reproduces every
   target TU function payload in the three active tests (108/20/99 overrides),
   with NM Gideon as a neutral control. This is a secondary causal test,
   separate from the failed preregistered front-end-seed prediction. The
   upstream explanation is changed function/inline visit order; do not state
   that a c1 watchpoint or complete front-end emission model was established.

2. **VC5-FLG-02 / docs/object_residue.md section 2:** bound the claim "RTM
   c1xx + SP3 c2 equals SP3 plus N declarations" to the original tested
   output comparisons. It does not establish a globally uniform ID offset.
   Fresh real-header Object compiles measure gl **+316** but all six emitted
   $S suffixes **+298** in each TU/config. The single +316 key predictor
   misses NM Prophet Escape_RunAway and predicts four unchanged functions.
   Record the falsified scalar interpretation and retain uncertainty about
   the complete front-end/inline history. This does not establish that an
   alternative c2 is required or weaken the existing SP3 toolchain choice.

3. **Cross-project transfer note:** Blupi's 19 /YX recreations being neutral
   and Blood II's being non-neutral are compatible. Equal $S/continuation
   readouts do not imply equal payloads in the Object context. The relevant
   new discriminator is the c2 function/inline processing sequence and
   persistent backend symbol IDs, rather than another declaration-count
   sweep. Keep c2's per-function LR/register resets separate from its
   persistent symbol allocator.

   Blood II's /YX create is therefore **front-end readout neutral and payload
   non-neutral**, whereas Blupi's specified creates are neutral in both.

4. **Evidence standards:** distinguish front-end seed, emitted local-static
   IDs, actual expression-input IDs, and a byte-equivalent count window.
   Neither a fitted N nor a key-comparison flip alone proves strict function
   equivalence. Keep the unmodified comparator's target checks and strict
   classes; report unsuccessful predictions and incomplete snapshots.
