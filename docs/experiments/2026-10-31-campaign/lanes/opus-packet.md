# opus-packet report (round 1; saved by the coordinator from the lane's final message)

STATUS: partial. No strict-safe winner yet; frontier gains +5 / loses 1 (1 byte).

## Findings

- Census call-set evidence is mostly real: native calls the out-of-line WriteType/ReadType at EARLY sites and inlines
  the late ones (VC5-INL-01); Mac call lists show LT1 typed wrappers everywhere; our extra dsi_*/Insert calls are the
  callees of bodies we inline. Real wrapper sites: sm_OnNewConnection first site calls 0x23f70 (WriteType<DWORD>);
  SendUpdateUnGuaranteed's 3 byte writes call 0x1820 (WriteType<BYTE>); sm_TellClientAboutFogLights 2 sites call
  0x491d0 (WriteType<float>); ic_ReadCompressRotation first of six ReadByte sites calls 0x2c300 (ReadType<BYTE>).
- Atlas artifacts: 0x46800 "cpacket::writetype" is sm_SendCompressionTables; 0x23860 is fts_AddFile; 0x46c90 is
  sm_DetachClient; SendUpdateUnGuaranteed's real body is 0x370 B (the cm_Update*/new/delete calls belong to the next
  function); fts_GetUserData1/sf_* attributed to sm_OnNewConnection belong to later functions.
- 0x491d0 = `?WriteType@CPacket@@QAEXM@Z` (fld/fstp), s_client.obj's own copy (right after its last COMDAT
  ??1SmartPointer at 0x491c0); callers 0x45c49/0x45c57 (FogLights) and 0x49dd9/0x49de7 (S_Net). Our typed s_client copy
  differs by 1 byte (`[eax+ebp-1]` vs `[ebp+eax-1]`, the Insert SIB). Needs a manifest anchor.
- Every target with a Server row is strict there; the Client residue is /O2 inlining plus symbol-id context.
- Object-alone try/scan losses of `_$E2`/`_$E3` are artifacts (folded binding at 0x42cb0).

## Frontier F = scl/tm_keephelper_canonnag.cpp (whole-image imgcheck, diagnostic)

Client 2244 -> 2248: +5 rows / +4,368 B, -1 row (WriteEndUpdateInfo, 1 byte Insert SIB). Server neutral.

| Row | Before | After F |
|---|---|---|
| sm_TellClientToPreloadStuff | UNPROVEN | EXACT 1056 |
| sm_OnNewConnection | UNPROVEN | EXACT 1376 (Shogo debug store order) |
| sm_SendCompressionTables | UNPROVEN | EXACT 720 |
| sm_TellClientAboutFogLights | UNPROVEN | EXACT 544 |
| WriteObjectRemoves | UNPROVEN | EXACT 672 |
| sm_UpdatePuttingInWorld | UNPROVEN | 9 B off (store schedule) |
| WriteUnguaranteedInfo | UNPROVEN | 1 B off (Insert SIB) |
| sm_FlushUpdate | UNPROVEN | off; strict in helper-free tn_nohelper/typed-nag variants |
| WriteEndUpdateInfo | strict | LOST, 1 B (Insert SIB) |
| sm_ProcessNagledPackets | strict | kept |

F changes: existing guards `__PACKET_ACCESSORS__` / `__NETMGR_PACKET_ACCESSORS__` (as ftserv.cpp), every packet site
typed per the Mac lists, debug field order in sm_OnNewConnection, TU-local ToModel / trk_GetCurAnimIndex (OURS
placement), keeps the canonical invented `sclient_WriteType` helper at its 3 existing sites.

## Falsified / tested (whole-image)

full LT1 member set + conversion: Client +5/-4 (loses linked NumBytesToWrite 0x46210 and the WriteType<E> copy),
Server -1; + Mac nag form: ProcessNagled still lost; 9-member no helper: +4/-2; + debug order: +5/-2; + ToModel: +5/-2;
helper in one function: +5/-2; CSoundData accessor headers sd2 Client +6/-3 Server -1, sd4 +5/-3 Server -1; guard
defines alone lose WriteEndUpdateInfo, ProcessNagled and the Insert copy; codex-wrap S_Net variants close
FillSoundTrackPacketFromInfo and FillInPlaysoundMessage but lose S_Net copy rows / sm_AddOrQueueClientMessage (Client)
and OnSoundUpdatePacket / FillPacketFromInfo (Server); uniform BE shift +68..84 fixes WriteEndUpdateInfo only.
Count windows: after ToModel, top shifts 14..19 and 30..35 satisfy TellClientToPreload, ProcessNagled and
NumBytesToWrite together; WriteEndUpdateInfo needs BE +68..84 (conflicts with the copy rows).

## Next

c2trace the per-copy Insert renumbering on F; genuine declarations before the packet bodies' first use (LT1
CSoundData interface, ftserv.h/s_net.h, LT1 object header with ToModel/ToWorldModel) audited with
`tools/imgcheck.py --inc DIR --all-tus` in both images; owner-level question: protected non-linked duplicate COMDAT
rows (NumBytesToWrite, WriteType<E>, Insert in s_client/S_Net) block a complete CPacket interface; impl_common:
micro whether ReadType<BYTE> body cost lets 5 of 6 nested sites inline.

Files: scl/ (frontier + variants), tools/ (imgcheck.py whole-image engverify on canonical baseline objects, peers.py,
ncalls.py, eolmerge.py), hdr_sd2/, hdr_sd4/, insight.json.

## Round 2-3 notes (lane NOTES.txt)

Lane opus-packet -- follow-up: promotable subsets of the s_client frontier (2026-10-31)

Method
  Measurement: candidates/opus-packet/tools/subsearch.py (OURS, diagnostic only). It builds each subset from
  the CANONICAL s_client.cpp bytes with tools/mksubset.py, keeping per-line EOLs and provenance comments. It
  compiles for Client.exe and Server.dll (sequentially) and runs the unchanged engverify.verify over the whole
  module. Every other object comes from the newest canonical scratch baseline (build/agent/baseline, read-only).
  Each candidate is compared against one verification of the unchanged baseline objects.
  Extra diagnostic anchor: Client s_client.obj ?WriteType@CPacket@@QAEXM@Z -> 0x491d0. It never became strict
  in any subset.
  Single candidates are checked with tools/imgcheck.py (same method).

Groups (tools/mksubset.py)
  defs     __PACKET_ACCESSORS__ + __NETMGR_PACKET_ACCESSORS__ (existing packet.h guards, as ftserv.cpp)
  defsPA   __PACKET_ACCESSORS__ alone
  defsNPA  __NETMGR_PACKET_ACCESSORS__ alone
  order    sm_OnNewConnection stores in the Shogo debug order (debug server.dll 0x43de7..0x43e19)
  tomodel  ToModel / trk_GetCurAnimIndex used by WriteUnguaranteedInfo
           (Mac 0x8ea8/0x8eb4; Shogo Linux weak symbols; placement OURS)
  nag      Mac NumBytesWritten / GetData / NumBytesToWrite form in sm_ProcessNagledPackets
  typed sites per function (Mac / debug WriteByte, WriteWord, WriteDWord, WriteFloat):
    U   sm_UpdatePuttingInWorld        F   FogLights                  T   TellClientToPreloadStuff
    O   OnNewConnection                S   SendCompressionTables      A   AttachClient
    D   DetachClient                   C   ConnectClientToWorld       W   WriteUnguaranteedInfo
    N2  ProcessNagled WriteByte        R   WriteObjectRemoves         K   TellClientAboutSky
    FL  sm_FlushUpdate helper site     E   WriteEndUpdateInfo helper sites

Requested subsets
  (a) order only (sub/a.cpp)
      Neutral in both images: Client 2245 -> 2245, Server 1659 -> 1659.
      sm_OnNewConnection moves Client 616 -> 596 differing bytes; Server stays exact.
      No strict gain, so search.py not run. Genuine debug-order evidence; could only go in as --allow-neutral
      maintenance (coordinator's call).
  (b) tomodel only (sub/b.cpp)
      Client 2245 -> 2242: loses WriteEndUpdateInfo (1 B), sm_ProcessNagledPackets (6 B),
      sm_UpdateClientInWorld (9 B). Server neutral. Not promotable.
      Evidence for the helpers: the Shogo Mac WriteUnguaranteedInfo call list calls ToModel(DObject*) at 0x8ea8
      and trk_GetCurAnimIndex(AnimTracker*) at 0x8eb4. The Shogo Linux server.dll has both as weak (inline)
      symbols: ToModel at 0xaa418 (12 B), trk_GetCurAnimIndex at 0xad75c (17 B; the Linux body reads a stored
      index at +0x2c, while Blood II computes m_pCurAnim - m_pModel->m_Anims, as serverde_impl.cpp's trk_GetCurAnim).
      The LT1 header that defines them is not reconstructed: serverde_impl.cpp and game_serialize.cpp already
      carry TU-local ToModel copies with the same label. The functions are genuinely called by
      WriteUnguaranteedInfo, not by sm_TellClientToPreloadStuff, which they close only through the
      front-end ID shift (+6).
  (c) order + tomodel (sub/c.cpp)
      Same as (b): Client -3, Server neutral. Not promotable.
  (d) subsets of the typed conversion: no promotable subset found.
      - defs alone (scl/p0_defs.cpp): Client loses WriteEndUpdateInfo 3 B, sm_ProcessNagledPackets 3 B, and the
        s_client Insert<BYTE> copy. Every typed subset needs some guard, so it starts from this loss.
      - Single closers (defs+R, defs+F, defs+S, defs+order+O): each gains its row (and the WriteType<G> copy),
        but loses 3-4 rows: WriteEndUpdateInfo, ProcessNagled, the Insert copy (and sm_UpdateClientInWorld for S).
      - All closers with every combination of compensators {U, W, A, D, C, K, N2, nag}: 128 measured
        (sub/specs1a.txt, sub/res1a.txt; the other 128 were skipped). All 128 lose WriteEndUpdateInfo; 78 also
        lose ProcessNagled.
        Best: c_C, c_A_D, c_A_C, ... = Client +6 rows / 4,960 B (FogLights, TellClientToPreloadStuff,
        OnNewConnection, SendCompressionTables, FlushUpdate, WriteObjectRemoves), -1 WriteEndUpdateInfo (1 B);
        Server neutral.
      - Smaller guard sets (defsPA, defsNPA, with S / F / C / N2): worse. They break the NumBytesToWrite copies in
        both images (the 9-member set keeps them).
      - Why WriteEndUpdateInfo cannot be held (end-probe scans, filler diagnostics deleted): its Insert-SIB
        decision needs a back-end shift of
          defs only:     +182 or more
          defs+F:        +202 or more
          defs+O:        +180 or more
          all closers:   +68..84
        No genuine small compensator reaches that. The copy rows (WriteType<E> end <= 57, Insert end <= 32)
        exclude a uniform shift anyway.

search.py: not run. No subset gains with zero losses in both images.

Recorded insight: recon/results/20261031T155738205045Z-worker-171e62e01390.json (context.py record).

Best non-promotable frontier
  scl/tm_keephelper_canonnag.cpp = all closers + U W A D C N2 K + order + tomodel, helper kept.
  Client +5 / 4,368 B, -1. sub/c_C.cpp is +6 / 4,960 B (adds sm_FlushUpdate), -1.

What would unblock it
  WriteEndUpdateInfo's inlined Insert<BYTE> SIB order is shared with WriteUnguaranteedInfo and the WriteType<float>
  copy at 0x491d0. It needs the original CPacket / template / TU context: the inline bucket-walk inputs
  (c2trace capture/colour), not count filler. Until then every typed s_client subset costs WriteEndUpdateInfo.

==== Follow-up 2: the CMoArray<BYTE>::Insert SIB decision (WriteEndUpdateInfo / WriteUnguaranteedInfo / 0x491d0) ====
Capture
  build/c2trace/cap/opk-cC-client: sub/c_C.cpp, Client.exe.
  The unperturbed replay reproduces every function (tools/origin.py reports changed_functions = []).
Deciding comparison
  c2trace colour, WriteEndUpdateInfo: SIB event 573/580 forms [tPtr + i - 1].
  Formation 513 inputs: _tPtr sort key 0x193e0 (id 37856), _i sort key 0x193cf (id 37839).
  Sorted by descending key, tPtr becomes the base (ebp) and i the index (eax); native has the reverse.
  Native therefore needs key(_i) > key(_tPtr). Both keys carry high part 0x0001, so this is id(_i) > id(_tPtr).
  The keys events (8119/8121/8123) compare exactly this pair.
  c2trace predict --choice 8121 --target a-first gives no flip for any shift 0..512: a uniform final-id shift
  cannot reverse it (VC5-RA-08).
Clone history (tools/origin.py; c2/origin_cC_all.json)
  Every Insert copy starts from the same front-end originals: _i 36087 (bucket 247), _tPtr 36110; seed 36112.
  WriteEndUpdateInfo walks:
    alloc->Insert         tPtr 36110 -> 37725
    Insert->Append        i 36087 (b247) -> 37735, tPtr 37725 (b861) -> 37752   [first mixed walk: i first]
    Append->WriteType<float>   37763 / 37780
    ->sclient_WriteType        37801 / 37818
    ->WEUI                     37839 / 37856
  WriteUnguaranteedInfo: tPtr generated 37567 (b703): i first, final 37643 / 37660.
  The generated tPtr bucket of the first mixed walk decides each copy:
    FlushUpdate 439 (i first, native) | WUI 703 | WEUI 861 | ProcessNagled 17 (tPtr first, native)
    WT<float> copy 737 | WT<BYTE> copy 829 (i first, native)
Exact walk-replay windows (tools/walkmodel.py; d = shift of all back-end ids, front-end originals fixed;
the replay reproduces every copy at d=0)
  sm_FlushUpdate       keep i<t   d in [0,491] u [509,529] u [547,557] u [575,584] u [832,1023]
  WriteUnguaranteed    need i>t   d in [266,282] u [294,310] u [321,567]
  WriteEndUpdateInfo   need i>t   d in [70,86] u [108,124] u [136,152] u [163,409]
                                  (the end-probe measurement was +68..84)
  ProcessNagled        keep i>t   d in [0,230] u [944,960] u [975,991] u [1007,1023]
  WriteType<float>     need i>t   d in [255,271] u [287,533]     (the 0x491d0 copy)
  WriteType<BYTE>      keep i<t   d in [0,162] u [180,194] u [442,1023]   (the protected 0x1820 copy)
  Joint search: no uniform d in 0..1023, and no pair (template-local front-end timing shift e in -512..512,
  uniform d), satisfies all six. In-class vs out-of-class bodies, definition order, specialization or
  instantiation timing act as e plus a uniform d, so they are falsified as a fix for this family (consistent
  with hc-ra08's 12 measured families).
  A consistent NON-uniform profile exists, for example:
    +266..409 back-end ids before FlushUpdate's copy (fixes WUI and WEUI together; Flush keeps for d <= 491);
    at ProcessNagled's copy d <= 230: the original consumed >= 36 fewer back-end ids between WEUI's and PNP's
      copies than ours;
    +442..533 at the end-of-TU WriteType<float>/<BYTE> copies.
Result
  No genuine source form was found that realises this profile, so there is no zero-loss gain and search.py
  was not run.
  Re-entry condition: the non-uniform back-end profile above (or equivalent straddle windows), realised by
  genuine inline topology/content in the update path (FlushUpdate .. VisibleObjectCallback / AddObjectChangeInfo
  .. WriteEndUpdateInfo .. ProcessNagled) and the end-of-TU template copies. Check each candidate on a fresh
  capture with tools/origin.py + tools/walkmodel.py before any whole-image build.
Insight receipt: see the context.py record output below in the final message.
