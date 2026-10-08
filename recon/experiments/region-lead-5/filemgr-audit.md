# Client FileMgr source-body recovery

This is a private source-fragment handoff for the existing client_filemgr.cpp TU. It covers six
real body holes at Client.exe 0x4060, 0x4140, 0x41e0, 0x4200, 0x4290, and 0x4690. Their native
sizes are 217, 160, 29, 143, 277, and 493 bytes respectively (1,319 total). The candidate fragment
does not modify any of the ten already-strict neighboring bodies. No shared header/canonical source,
manifest, provenance, or accepted state was changed; no build/gate was run.

## Ownership and ancestry

The current TU context packet identifies recon/engine/units/client_filemgr/client_filemgr.cpp as
the sole owner, with accepted strict bodies at 0x4020, 0x43b0, 0x4420, 0x4490, 0x4530, 0x45e0,
0x4620, 0x4880, 0x48b0, and 0x4940. The native gaps are interleaved in one contiguous Client
FileMgr function group: FormatFilename, Init, Term, ProcessPacket, OnConnect, OnNewFile,
FindInFileTrees, FindServerFile, short file-transfer callbacks, OnDisconnect, AddResourceTrees,
GetFilename, GetFileList, GetFileIdentifier, then OpenFileIdent/OpenFile/CopyFile. This supports
adding these bodies to the existing TU rather than creating a new source owner.

The current TU provenance points to AVP2-Reconstructed src/client/client_filemgr.cpp. That file has
all six ordinary bodies. Its exact ClientFileMgr field order/callback organization and the Shogo
Mac symbols (cf_Init, cf_Term, cf_OnConnect, cf_OnNewFile, cf_GetFileIdentifier) support the source
family. Atlas TU attribution is mixed: OnConnect has high-confidence client_filemgr.cpp evidence;
several others are low-confidence or source-link-order interpolations. The current TU owner plus
binary adjacency and the seed implementation provide independent support. Jupiter's
runtime/client/client_filemgr.cpp supplies the later class-method ancestry, not a direct body.

## Native facts and seed corrections

- cf_Init 0x4060/217 allocates 0xe78 bytes, initializes the StringHolder, initializes banks for
  0x20-byte FileIdentifier and 0x28-byte ServerFile records, sets cache size 0x1000, and preallocates
  0x400 entries from each bank (caches 64 and 128). It ties off 100 server-file list heads, the
  file-tree head, and 200 identifier buckets. It stores CClientMgr* at ClientFileMgr_t +0xe74.
- cf_Term 0x4140/160 calls cf_OnDisconnect, closes/frees resource-tree nodes, returns identifier
  records to the bank, invokes sb_Term2 on server-file then identifier banks with check=1, and frees
  the manager (which invokes CStringHolder destruction).
- cf_ProcessPacket 0x41e0/29 is null-guarded and forwards the CPacket* and m_hFTClient to
  ftc_ProcessPacket.
- cf_OnConnect 0x4200/143 ties server-file heads, opens c:\\de_cache, builds a 0x1c-byte
  FTCInitStruct_t with callback slots +0..+0x10, NetMgr at +0x14 and connection at +0x18, initializes
  FTClient and stores the file manager as user data. Native callbacks use cf_OnNewFile at 0x4290,
  cf_OnFileDone at 0x4470, and three no-op stubs aliased at 0x4480. The four tiny callback bytes
  are support bodies, outside the 1,319-byte six-hole subtotal.
- cf_OnNewFile 0x4290/277 asks the file-transfer client for user data, finds the announced file in
  local trees, logs ?Unable to find server file: %s? and returns 0 when absent, formats the filename,
  ignores duplicate IDs, creates/zeros a ServerFile, stores the tree/id/name aliases, and inserts it
  into file-ID bucket fileID % 100. Unlike the later AVP2 body, Client.exe does not call
  SetDisconnectCode on missing-file.
- cf_GetFileIdentifier 0x4690/493 handles FILE_SERVERFILE through cf_FindServerFile; reuses the
  cached server-file identifier only when type bytes match exactly; otherwise it selects the cached
  client filename or requested filename, uppercases/formats, hashes signed filename bytes by
  sum(char[i] * i) modulo 200, searches by length/name/type, requires the file to exist in a resource
  tree, then allocates and inserts an identifier with FileID 0xffff. Unlike the later AVP2 body,
  native Client.exe compares type bytes exactly; no TYPECODE_UNKNOWN wildcard branch is present.

## ABI normalization parent must do

The existing client_filemgr_lt1.h currently allocates through hFTClient at +0xe70 and ends the
manager at +0xe74. Native cf_Init allocates 0xe78 and writes CClientMgr* at +0xe74. The candidate
uses pMgr->m_pClientMgr, so parent integration must add that measured pointer field at +0xe74.
Likewise, the current custom StructBank_t labels/padding do not describe the body passed to native
sb_Init/sb_Init2/sb_Term2: the standard bank body is based at each slot and has size +0, aligned-size
+4, cache-count +8, page count +0xc, total +0x10, pages +0x14, free-list +0x18. The currently named
m_pFreeList at +0x18 is correct, but current m_StructSize at +8 represents native cache count. The
fragment uses existing StructBank_t storage and documents this field-label mismatch; parent should
normalize the existing ABI without creating a guessed new record.

The 0x1c-byte FTCInitStruct_t layout is supported by target stack writes, the ftc_Init atlas
signature, and the AVP2 header. The source fragment declares callback forms and field order to make
that measured layout explicit. Parent should reconcile it with any separately recovered FTClient
interface declarations when integrating. The existing weak ftc_Term(void*) declaration in the TU
also needs typed reconciliation if the FTClient handle field is changed from void* to FTClient_t*;
the existing strict cf_OnDisconnect algorithm body itself need not change.

## Candidate and validation

Candidate bodies/support declarations: client_filemgr-fragments.inc. Native disassembly:
native.asm. Exact string payloads: native-strings.txt. This is source-level recovery only, not proof
of strict matching. There is no private whole-TU build candidate because parent owns header/ABI
normalization and registration.
