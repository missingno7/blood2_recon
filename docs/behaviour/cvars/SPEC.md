# Blood II console, configuration and driver settings

The engine starts with **Prediction = 0**, **AutoDeactivate = 0** and **FarZ = 10000.0**. A new console can still return no handle for these names. Assignment creates the entry, updates linked engine storage and may notify the server. Renderer storage follows a different clock. It samples handles at initialization, rebind and scene refresh. This distinction affects which defaults the player sees and when a setting takes effect.

[Execution rules](#execution-rules) · [Commands](#commands) · [Settings](#settings) · [Regression cases](#regression-cases) · [OpenBlood2 divergences](#openblood2-divergences) · [Function index](#function-index)

**320 rules** cover 39 execution rules, 44 command entries and 237 settings. [cvars.tsv](cvars.tsv) contains the settings with full citations. [divergences.tsv](divergences.tsv) joins every rule to the corresponding OpenBlood2 code, classification, impact and fix. Both tables use UTF-8 with literal tabs and a header. Join on `rule`. The `comparison` field and the links below group related fixes.

## Scope and evidence

This is a static reading of the retail reconstruction and the local `D:/Prog/OpenBlood2` source. No game, build or verification run was performed. An initial value here comes from linked storage, a descriptor, or an API initializer as identified below. Installed configuration, caller choices and game scripts can replace it. The table covers the complete fixed engine and renderer registries plus named lookups and adjacent startup, command and sound settings found in the surveyed code. Arbitrary assignments, action accumulators, programs registered by a shell, game-defined world properties and user-selected bindings form an open namespace.

The 70 engine rows and 95 renderer rows represent **163 distinct case-insensitive keys**. Two pairs overlap. `MasterPaletteMode` starts at 2 in engine storage and an absent key becomes 0 at renderer creation. `LODScale` and `LodScale` share text and default to 1. Twelve more named console values bring the union to **175**. The other 60 settings include command state, fixed globals, launch options and audio fields. They are not additional console names.

**Reading the evidence.** Each F link resolves to a reconstruction path, function and hexadecimal RVA in the [function index](#function-index). Unmarked image/RVA pairs are `EXACT_MATCH` in `recon/state/<image>.tsv`. The image letters mean C Client.exe, S Server.dll, D d3d.ren, W soft.ren, A softsnd.dll and M ima.dll. Only listed images support that citation. S and A in a setting ID instead identify a table section. A question mark means unverified source, even when an address is available. The word “mixed” in the TSV distinguishes a chain with both kinds of evidence. Exact functions establish the operations they contain. Data declarations, inferred field names, interpretations of callbacks and negative search findings do not inherit byte verification.

**Evidence limits.** `RunClientApp` and the software versions of `d3d_Init`, `r_InitFrame` and `r_CalcRamps` have source-only citations. The initial console filter uses constructor source without a standalone verified RVA. `str_GetString` and `ReloadBufferFromWav` are excluded as retail witnesses because they are `NOT_LINKED`. For the shared renderer table a D-only consumer establishes only the D3D effect. Unresolved software effects remain open. The 94-record SDK variant omits `DrawGuns` and is outside the retail counts. Names beginning `ours_` and provisional global labels identify reconstructed storage. Follow the actual pointer, especially for `LightMap` and `LightModels`.

Consult [lifecycle](../lifecycle/SPEC.md) for object scheduling and deactivation, [movement](../movement/SPEC.md) for physics, [servernet](../servernet/SPEC.md) for timing, delivery and pose prediction, and the [semantic audit](../semantic/AUDIT.md) for unverified floating-point groupings in collision and transforms. The console rules stop at the input to those algorithms. Retain native operation order where an effect invokes them. The [prior survey](../openblood2-survey/SURVEY.md) provides broader port context.

**Coverage check.** Of 237 settings, 208 have only exact function witnesses for the cited operations, 9 combine exact and unverified evidence, 5 have source-only reader evidence and 15 have only a binding established.

## Execution rules

### State, syntax and API boundaries

#### P01 Registry

Client and server each zero a ConsoleState, install the same 70 descriptor links and their own static commands (30 and 10), then initialize two 500-entry HASH_STRING_NOCASE tables plus a command list. No sweep creates variables from initial globals. Thus initial Prediction storage is zero and a bare lookup may still miss. A local server compiled into Client.exe shares the backing globals with the client, not the hash entries. Server.dll has its own image data.

Evidence [F158](#f158) [F279](#f279) [F090](#f090) [F091](#f091) [F225](#f225) [F231](#f231) [F040](#f040) · OpenBlood2 [registry](#ob-registry)

#### P02 Keys

For ordinary ASCII names fold a..z to A..Z only. The variable and interned-string keys include NUL in their lengths. Preserve the first inserted spelling. Hash by unsigned 32-bit sum of i times folded byte at zero-based i, modulo 499. Enumerate ascending buckets, newest first within each via insert after head. This governs Set, config emission and initial synchronization.

Evidence [F220](#f220) [F217](#f217) [F218](#f218) [F284](#f284) [F286](#f286) [F283](#f283) [F288](#f288) [F282](#f282) [F285](#f285) [F287](#f287) [F289](#f289) [F290](#f290) · OpenBlood2 [hash](#ob-hash)

#### P03 Server lookup

For already populated ordinary names the server game API returns a stable entry handle on case-insensitive lookup, null on miss. A null handle reads as null string or 0.0. Text retrieval here concerns existing entries. Conversion and mutation are separate rules.

Evidence [F058](#f058) [F059](#f059) [F060](#f060) [F220](#f220) [F283](#f283) · OpenBlood2 [lookup](#ob-lookup)

Use `name` to query, `name value` to assign, `+name value` to save, `-name value` to clear persistence and `name !` to toggle. Use `command arg ...` to invoke a handler. Separate commands with a semicolon. Quote a whole token to include spaces. The launch syntax `+name value` follows P16. The parser limits are defined in `recon/libs/appheaders/basetypes_de.h` and flags in `recon/engine/include/engine_jupiter/concommand.h`.

#### P04 Line prefixes

Inspect byte zero before parsing, once per submitted string or file chunk. # consumes one byte and forces normal console execution even in LASM mode. $ toggles LASM, reports entry or exit and discards the rest. Otherwise while in LASM mode lazily create its manager, install print/debug/user hooks and pass the entire string through. Creation failure prints and returns. There is no line-comment syntax. The characters // are ordinary input.

Evidence [F224](#f224) · OpenBlood2 [parse](#ob-parse)

#### P05 Tokenizer

Skip only ASCII space. Outside quotes space ends a token, semicolon or a control byte (including tab and newline) ends a command. A delimiter after text is consumed on the next scan. A double quote opens quoting only as the first non-space byte of a token. Inside, spaces, controls and semicolons are data until quote or NUL. Consume the closing quote and finish that token even if adjacent text follows. No escape syntax. An embedded quote in an unquoted token is ordinary. Empty quoted token returns NoToken and ends this parse including remaining text. An unmatched opening quote consumes to NUL.

Evidence [F153](#f153) [F154](#f154) [F151](#f151) · OpenBlood2 [parse](#ob-parse)

#### P06 Limits and cursor

Keep the first 80 bytes of each token and consume excess. Stop at 30 tokens including the name, discarding the remainder of this submission even if another command follows. Only a command delimiter sets a continuation. ConParse::Parse returns true once for the last segment, then false on null cursor. Skip zero-token segments. ParseFind raises zero minimum to one and searches first tokens using strcmp or stricmp according to case flag.

Evidence [F153](#f153) [F154](#f154) [F151](#f151) [F152](#f152) [F224](#f224) · OpenBlood2 [parse](#ob-parse)

#### P07 Dispatch

For each nonempty segment search commands first unless CC_NOCOMMANDS (2). First ASCII-insensitive match receives argc minus one and argv starting at token two, even with no arguments, then skip assignment. Otherwise exactly two tokens assign unless CC_NOVARS (1), exactly one queries without stripping prefixes even under CC_NOVARS. Print name = text only when found with a string. Other counts and missing queries are silent. No equals operator.

Evidence [F222](#f222) [F223](#f223) [F224](#f224) [F226](#f226) [F233](#f233) · OpenBlood2 [parse](#ob-parse)

#### P08 Save flags

Only in assignment, remove one leading + or - from the name after command lookup. OR incoming varFlags into existing flags, with + adding SAVE bit 1. Then - clears SAVE even in a config file. Plain interactive assignment preserves flags. Flag mutation precedes change detection, so assigning identical text can change persistence.

Evidence [F224](#f224) [F223](#f223) · OpenBlood2 [save](#ob-save)

#### P09 Toggle

An entire second token ! becomes 1 for an entry without a string. If the previous string starts with a digit or minus, use logical negation of its float truncated to int and format decimal 0 or 1. Otherwise store literal !. Thus 0.5 toggles to 1, .5 toggles to literal !, -abc toggles to 1. This operates on console text, not the linked default.

Evidence [F224](#f224) [F217](#f217) · OpenBlood2 [parse](#ob-parse)

#### P10 Text and number

New entries are zeroed. On case-sensitive strcmp difference copy lengths 0..15 into the inline 16-byte buffer, otherwise use the case-insensitive string pool, which can retain an earlier case variant. Cache (float)atof(input) on change, including numeric prefixes, leading whitespace or plus and zero for nonnumbers. Always apply descriptor links, even on equal text, in handle, float, long-truncation, string-pointer order. No blanket range checks. Only then call NewVar for first assignment or VarChange on changed text, never on an unchanged value.

Evidence [F224](#f224) [F218](#f218) [F217](#f217) [F221](#f221) [F231](#f231) · OpenBlood2 [number](#ob-number)

#### P11 Direct game setter

si_SetGameConVar calls cc_SetConsoleVariable directly. It exits LASM mode, creates if needed, interns even short values, refreshes text and float when the interned pointer differs and always refreshes engine links. Existing changes do not set bChanged in this path. Only creation calls NewVar. No prefix, toggle, save-bit or command handling. si_RunGameConString instead takes the full command path.

Evidence [F063](#f063) [F061](#f061) [F230](#f230) [F222](#f222) [F231](#f231) · OpenBlood2 [direct](#ob-direct)

#### P12 Client API and extensions

ci_RunConsoleString delegates to normal command handling. ci_GetConsoleVar looks only in client console, null reads 0 or null. RegisterConsoleProgram rejects duplicate command names with DE_ALREADYEXISTS, otherwise adds flag 1. Unregister removes all matches without a user-only filter and returns DE_NOTFOUND if none. TermClientShellDE removes flagged commands before deleting shell. Full termination nulls descriptor string links and frees commands, interned strings and variable tables. Do not retain handles or assume numeric globals restored.

Evidence [F116](#f116) [F111](#f111) [F112](#f112) [F113](#f113) [F115](#f115) [F117](#f117) [F157](#f157) [F159](#f159) [F250](#f250) [F216](#f216) [F227](#f227) [F219](#f219) [F232](#f232) · OpenBlood2 [registry](#ob-registry)

#### P13 Dedicated server API

RunConsoleString needs an initialized manager. sm_HandleCommand resets status to LT_OK and returns status after dispatch. GetConsoleVar validates output handle and manager, sets output null, returns LT_OK on hit. Missing with default formats name and quoted value in 256 bytes with commands suppressed, relooks up, returns DE_FINISHED on creation else LT_ERROR. Without default returns DE_NOTFOUND. Typed getters require a handle and destination, string also needs positive capacity and terminates after at most capacity-1 bytes.

Evidence [F103](#f103) [F099](#f099) [F101](#f101) [F100](#f100) [F278](#f278) [F223](#f223) · OpenBlood2 [serv](#ob-serv)

### Arguments, startup and configuration files

#### P14 Startup arguments

SetupArgs takes runtime argv or a launch.dll argument list. Without launcher, 150 slots of 200 bytes each are provisioned and each copied argument is terminated at 199. cl_FindArg accepts bare or dashed name case-insensitively and returns the following token at first match, empty string for final option and null for absent. The -rez scan is separate. StartClient takes config or autoexec.cfg after workingdir and calls the manager with the selected path. WinMain calls RunClientApp whose body is unverified, see B rows.

Evidence [F213](#f213) [F211](#f211) [F214](#f214) [F215](#f215) [F212](#f212) [F210?](#f210) · OpenBlood2 [cfg](#ob-cfg)

#### P15 Two startup passes

After resource trees and client shell initialization install console, bare UI, Version 26.8 and optional input. Run chosen file then plus arguments with CC_NOCOMMANDS. Initialize error log, music window and instance, video and NullRender warning. Repeat file then plus arguments with CC_NOVARS. Set can-save true and construct default mode for OnEngineInitialized. An EnableDevice Mouse line thus creates a saved variable first and executes the command second. Single-token queries can still run on both passes.

Evidence [F245](#f245) [F262](#f262) [F263](#f263) [F255](#f255) [F158](#f158) [F224](#f224) [F190](#f190) · OpenBlood2 [boot](#ob-boot)

#### P16 Plus arguments

Each pass scans raw __argv from index 0 through argc-2, independent of the launch list. Every token beginning + produces a quoted name without its first + and a quoted next token as value, using a 256-byte local. Advance by one, so adjacent plus arguments overlap. No implicit SAVE, though an existing flag persists. Last lone +name ignored. A plus option can also run a one-argument command on pass two.

Evidence [F263](#f263) [F223](#f223) [F224](#f224) · OpenBlood2 [boot](#ob-boot)

#### P17 File execution

Open in rt and feed each fgets(buffer,500) result, up to 499 bytes, directly to the line handler. Long lines become independent submissions. No trim, blank filtering, escaping or comment skipping at file layer. Opening determines success. Explicit client ReadConfigFile and dedicated LoadConfigFile use one pass with flags 0 and SAVE for assignments. Dedicated API requires manager. Missing startup file does not prevent plus processing.

Evidence [F228](#f228) [F224](#f224) [F262](#f262) [F245](#f245) [F114](#f114) [F102](#f102) · OpenBlood2 [cfg](#ob-cfg)

#### P18 Config output

Open wt and emit only SAVE entries as double-quoted name, space, double-quoted value, newline, with no escaping, in hash order. Then invoke save hooks in order, close and return success on open. Client hooks write bindings then ModelAdd and ModelDirAdd even when zero. Server has no hooks. Client destructor ends shell, removes programs, writes autoexec.cfg if allowed even after custom input file, then terminates input. Explicit WriteConfigFile and SaveConfigFile use requested path.

Evidence [F229](#f229) [F253](#f253) [F264](#f264) [F158](#f158) [F155](#f155) [F239](#f239) [F118](#f118) [F104](#f104) [F279](#f279) · OpenBlood2 [save](#ob-save)

### Interactive input and bindings

#### P19 Keyboard and history

On keydown 0xC0, Shift+Ctrl sets line count zero, Shift increments, Ctrl decrements, otherwise toggle and flush input buffers on close if available. Clamp count to 0..90 on this path. While open Up and Down pre-decrement or pre-increment the same circular history cursor used for insertion. WM_CHAR except 0x60 enqueues low 7 bits up to 100. During client update with console up feed queued downs then clear both queues. Code 8 deletes one byte, ordinary bytes append up to 255. Nonempty CR echoes, stores in 20-entry ring, dispatches when handler exists and clears text. Empty CR ignored. Input gathering forces clear while console is up.

Evidence [F209](#f209) [F251](#f251) [F248](#f248) [F249](#f249) [F029](#f029) [F021](#f021) [F023](#f023) [F024](#f024) [F031](#f031) [F019](#f019) · OpenBlood2 [ui](#ob-ui)

#### P20 Input execution

Bind and RangeBind clear old actions then prepend each accepted binding. Leading \* with length >1 stores remaining command, fired on just-went-down with console state. Other names require action definitions. Setup failure removes newly added head and retries format setup. Codes &lt;=-10000 allocate a named console accumulator. Reset each to 0 via direct setter at input read start, look up its handle, then accumulate relative, absolute or POV contributions using %f through direct setter. Codes -1,-2,-3 route axis offsets instead for relative and absolute axes. Action ranges are inclusive.

Evidence [F234](#f234) [F235](#f235) [F237](#f237) [F238](#f238) [F230](#f230) [F222](#f222) · OpenBlood2 [bind](#ob-bind)

#### P21 Input scaling and persistence

Clamp scale to [-500,500]. For nonzero min or max set slope (min-max)/(dataMin-dataMax), intercept min-slope\*dataMin. Zero denominator uses slope 1. Nonzero pre-center offset splits this into two endpoint fits mapping shifted data midpoint to ordinary output midpoint, same denominator guard. Both endpoints zero leave prior range mapping intact. Save action definitions first, then each enabled device with triggers, rangebind low high and quoted action triples in list order, retaining \* prefix, then rangescale if any range field nonzero else scale if !=1.

Evidence [F240](#f240) [F239](#f239) [F236](#f236) · OpenBlood2 [bind](#ob-bind)

### Server, client mirror and savegames

#### P22 Local server commands

serv requotes every argument with trailing space, writes command string in guaranteed packet 40. Receiver dispatches through sm_HandleCommand only for CFLAG_LOCAL and otherwise returns DE_OK without execution. ForceRemote can therefore change acceptance. World and TimeDemo client handlers have separate forwarding rules.

Evidence [F182](#f182) [F125](#f125) [F126](#f126) [F036](#f036) [F038](#f038) [F278](#f278) [F053](#f053) · OpenBlood2 [serv](#ob-serv)

#### P23 Server notifications

Client console has no NewVar or VarChange callback. On server both lead to sm_NewVar, which returns if manager slot empty. For AutoDeactivate first reset object timers, clear auto-inactivity and conditionally insert unlinked BSP nodes. Then write name and text to guaranteed SMSG_CONSOLEVAR (16). During running-world connect send unload, every variable as a separate guaranteed pair in hash order regardless of SAVE, then load. Existing direct writes do not trigger immediate broadcast. See direct setter rule.

Evidence [F158](#f158) [F279](#f279) [F280](#f280) [F281](#f281) [F044](#f044) [F051](#f051) [F230](#f230) [F224](#f224) · OpenBlood2 [mirror](#ob-mirror)

#### P24 Client mirror

On entering a server initialize a separate empty console with allocator and free hooks only. Packet 16 reads two strings in order and direct-sets this mirror, without engine descriptors. Exit of current shell tears it down. GetServerConVarValueFloat/String return 0/null on miss. GetSConValueFloat/String reject null name and string length zero, initialize output to zero or empty, return DE_NOTFOUND on miss and copy at most len-1 plus NUL for strings. Receiving a server FogEnable is not by itself a renderer assignment.

Evidence [F258](#f258) [F259](#f259) [F203](#f203) [F204](#f204) [F107](#f107) [F106](#f106) [F109](#f109) [F108](#f108) [F230](#f230) · OpenBlood2 [mirror](#ob-mirror)

#### P25 Savegame console

SAVEOBJECTS_SAVEGAMECONSOLE writes every server pair with a leading 1 byte each, then 0 even if flag absent. Copies use strncpy count 200 into a 201-byte scratch. No guaranteed termination at limit from these calls. Restore reads pairs into 201-byte buffers, rejects stream errors and dispatches unquoted name-space-value with CC_NOCOMMANDS before object records. A multiword value can turn into too many arguments and fail to restore. This is separate from autoexec persistence.

Evidence [F193](#f193) [F192](#f192) [F223](#f223) [F224](#f224) · OpenBlood2 [restore](#ob-restore)

### Renderer

#### P26 Renderer creation

At initialization call Create then Read. For each of 95 records in table order look up client variable. Only if absent, submit name space %f (six fractional digits) via renderer callback, then look up again. Store handle either way. Existing overrides and flags survive. Because descriptor defaults do not populate the hash, absent MasterPaletteMode creates 0.000000 and rewrites engine initial 2. LodScale shares LODScale case-insensitively. Renderer recreation normally reuses existing handles by name. The software create and read loops are strict, their initialization caller is unverified.

Evidence [F295](#f295) [F299](#f299) [F096](#f096) [F097](#f097) [F111](#f111) [F231](#f231) [F224](#f224) [F296?](#f296) · OpenBlood2 [render](#ob-render)

#### P27 Refresh and rounding

Read all cached handles in order at renderer init, before rebinding shared textures if initialized and at r_InitFrame after d3d_SetFPState. Missing float reads zero. Prefer integer link using x87 FISTP with current rounding control, normally nearest ties to even. FP setup clears precision bits 0x0300 and leaves rounding control unchanged. Else write float link. Call extra reader, then when g_bFogDisabled is set zero g_FogEnableVar, actually linked to LightMap. Soft extra reader is empty. Soft init setting this override after first read and soft r_InitFrame internals are unverified.

Evidence [F300](#f300) [F295](#f295) [F296?](#f296) [F293](#f293) [F294?](#f294) [F356](#f356) [F361](#f361) [F244](#f244) [F260](#f260) [F094](#f094) · OpenBlood2 [render](#ob-render)

#### P28 Scene ordering

D3D checks LightSaturate and computes environment offsets and scales before r_InitFrame refresh. A change since previous refresh can affect those one scene later. After refresh draw states and gates use new links. At scene end rebuild warble table if needed, advance phase. Device, palette and texture choices are consumed on creation even though storage is refreshed more often. RebindTextures unbinds then binds, rereading settings first. MasterPalette clears by unbinding, resetting renderer palette when possible and rebinding. A changed valid palette with active renderer rebinds even on SetMasterPalette failure.

Evidence [F307](#f307) [F293](#f293) [F331](#f331) [F260](#f260) [F244](#f244) [F265](#f265) · OpenBlood2 [render](#ob-render)

#### P29 Fog cache

D3D extra read returns without a device. Process gamma first, then force FogEnable off when table fog unsupported or near equals far. Recompute on invalid cache, changed effective enable or RGB integers, or absolute near/far delta >.001 versus cached distances. CoolFog alone is not a cache key. Normalize channels by 1/255, set table mode NONE for CoolFog else LINEAR, color, start, end and enable in that order. Derived RGB = (normalized-.5)\*2\*255 and range = far-near. Cache inputs. Then update changed bias, dither and filters in order. Sky pass temporarily replaces start and end and restores world values. Link overrides leave console text intact.

Evidence [F314](#f314) [F346](#f346) [F300](#f300) · OpenBlood2 [fog](#ob-fog)

#### P30 Render subcommands

RenderCommand and RCom forward tokens. D3D uppercases first token in place with toupper and compares to four exact names below. Extra arguments unused, no argument or unknown command ignored. Software renderer callback is empty.

Evidence [F176](#f176) [F301](#f301) [F319](#f319) [F362](#f362) · OpenBlood2 [rcmd](#ob-rcmd)

### Audio and separate sound driver

#### P31 Audio ordering

In client update after optional global light reset and active-frame timing call ClientSleepMS, then check music and sound in order. Valid managers change enabled field before pause or resume. This is separate from master volume. AppInitMusic refuses disabled music. Sound init copies caller structure before clearing results, handles reload, terms prior driver, starts AIL, sets preferences and channel count, opens stereo PCM, then selects provider and budgets samples. Wave open failure returns DE_UNABLETOINITSOUND. Provider enumeration before init can also start AIL and set preferences. Pause and Resume visit each non-null instance, and UpdateAllSounds returns early while invalid or disabled.

Evidence [F251](#f251) [F243](#f243) [F141](#f141) [F144](#f144) [F138](#f138) [F142](#f142) [F143](#f143) [F252](#f252) · OpenBlood2 [audio](#ob-audio)

#### P32 Reverb

Reject invalid manager or no software and no 3D reverb. Apply only requested parameters in order acoustics, volume, reflection time, decay and damping. See A rows for bounds. Changed acoustics, volume, decay or damping set change flag. Reflection time alone only updates storage. When 3D reverb and changed, under lock send environment, effect volume and decay to provider, in that order. Both APIs return DE_ERROR for unsupported or invalid managers. The setter also writes clamped values into the caller structure except for reflection time. Getter uses the decay mask 8 twice, copying both decay and damping. Damping bit 16 alone copies neither.

Evidence [F141](#f141) [F145](#f145) [F139](#f139) · OpenBlood2 [reverb](#ob-reverb)

#### P33 SoftSound driver

Separate DLL contract. Require window, terminate previous state, initialize stream threading, voice manager, exclusive DirectSound, force-8 setting and primary PCM format, play primary then mark initialized. For nonzero Doppler let s=dot(dir,source velocity), l=-dot(dir,listener velocity). When both absolute values &lt;.001 restore original frequency. Otherwise c=343\*factor/distanceFactor, target=clamp(trunc((c+l)/(c-s)\*original),101,99999). Relative ratio=(target-current)/current. If min(abs(ratio),2) >.001 and times 100 > tolerance, set frequency and clamp remaining time plus remaining time times ratio to [0,instance time].

Evidence [F002](#f002) [F008](#f008) [F005](#f005) · OpenBlood2 [soft](#ob-soft)

### Presentation and update details

#### P34 Console presentation

Bare initialization allocates 90 text lines once. Client InitConsole uses full width and half render height, ends previous UI without removing text, and installs handler. Visible lines = integer height/font height minus two. Font failure tears down including history. Output above filter threshold is discarded before error log and trace. Accepted output calls log, then trace, then rotates oldest line to tail with 255-byte copy. Small console draws newest requested lines limited to actual size. Command box uses 0xffb4b4 text and an underscore at text width +2, low color byte ramps 0 to 255 to 0 over 1000 ms, other bits 0x646400. Filter threshold initial 1 is unverified constructor data.

Evidence [F246](#f246) [F249](#f249) [F028](#f028) [F022](#f022) [F027](#f027) [F033](#f033) [F032](#f032) [F025](#f025) [F026](#f026) [F017](#f017) [F018](#f018) [F020?](#f020) · OpenBlood2 [ui](#ob-ui)

#### P35 One client update

After the update counter starts, FullLightScale can overwrite the global vector. Update frame timing if active, call ClientSleepMS then reconcile music before sound. Later update valid enabled sounds, process console input, show FPS and memory if enabled, end counter, report ticks and watches, optionally draw and swap ForceConsole, finally pace MaxFPS using the earlier counter sample. A key-submitted change therefore misses earlier checks in that update but can affect the final diagnostics and cap.

Evidence [F251](#f251) [F252](#f252) [F254](#f254) [F256](#f256) [F031](#f031) [F119](#f119) [F197](#f197) [F092](#f092) · OpenBlood2 [frame](#ob-frame)

#### P36 IMA pause and resume

Require initialized IMA and music manager. Pause sets paused true before stopping at converted boundary. Resume additionally requires enabled and a current section. It clears paused then plays the section with null name, false and immediate boundary. Do not equate this with setting volume to zero.

Evidence [F010](#f010) [F011](#f011) [F012](#f012) [F251](#f251) · OpenBlood2 [music](#ob-music)

#### P37 Window and device

After the first read, windowed uses atoi==1, then choose device and invalidate gamma, fog, bias, dither, filter and warble caches and zero frame sequence. Windowed or null-render uses an adjusted overlapped window. Both left and top come from the unsigned desktop-width minus mode-width difference shifted right one. Otherwise request topmost without moving or resizing. Null-render lookup here tests the console float separately. Check surface format, set up frame resources, divide reported size by pixel scales. D3D order is strict. Software initialization is unverified.

Evidence [F295](#f295) [F297](#f297) [F296?](#f296) [F317](#f317) · OpenBlood2 [mode](#ob-mode)

#### P38 Software ramp generation

Strict first palette conversion calls r_CalcRamps. Strict update helper walks converted palettes with colors only when absolute SoftBrightScale change exceeds .01 and then caches scale. No caller cadence established. UNVERIFIED ramp body uses 32 levels times 256 colors. BrightRamps repeats full color at every level using blue for both green and blue components. Otherwise f=max(1,(765-R-G-B)\*(scale/765))\*256, truncate channel\*f, signed delta=(-channelFixed) arithmetic-shifted right 5. Emit from level 31 down to 0 by shifting 8, narrowing to WORD and capping 255, packing 555 when screen flag equals 1 else 565, then adding delta.

Evidence [F365](#f365) [F363](#f363) [F364?](#f364) · OpenBlood2 [ramps](#ob-ramps)

#### P39 Model light vectors

Both commands clamp each component before storing. cm_Render copies both to the scene. In the reconstructed D3D view the +0x1c vector is added to base RGB before dynamic addition, global scaling, 0..255 clamp and hook. Object flag 0x200 skips dynamic addition and takes the early inverse-color branch. Otherwise add +0x28 to sampled world light or zero, multiply by global scale, cap at 255 minus corresponding post-hook channel then apply cloud factor. Mapping the numeric fields to names follows the reconstructed scene layout.

Evidence [F170](#f170) [F171](#f171) [F261](#f261) [F330](#f330) [F329](#f329) · OpenBlood2 [modeladd](#ob-modeladd)

## Commands

The client and server tables follow registration order from P01. D3D subcommands go through `RenderCommand` or `RCom` under P30. Names shown are table spellings. Brackets mean optional arguments and dots allow repetition. Counts below exclude the command itself. Fixed positional forms take at least the indicated arguments and ignore surplus arguments unless stated. A short argument list normally skips the action. See RangeBind, RangeScale and SpawnObject for exceptions. The first F link is the dispatch target. Further links cover downstream behavior. Malformed input without a defined result should be rejected safely in a port.

### Client commands

| Rule | Syntax | Action and edge cases | Evidence | OpenBlood2 |
| --- | --- | --- | --- | --- |
| `Client.BlastServer` | `BlastServer` | Empty retail handler. | [F162](#f162) | [noop](#ob-noop) |
| `Client.ListInputDevices` | `ListInputDevices` | Call ListDevices on input manager. | [F168](#f168) | [cmd](#ob-cmd) |
| `Client.quit` | `quit` | Request client shutdown with null message. | [F172](#f172) | [cmd](#ob-cmd) |
| `Client.serv` | `serv command [args...]` | Require current shell. Requote each token with a trailing space and forward the concatenation. See local-only rule. 300-byte temporary, 500-byte accumulated buffer. No escaping. | [F182](#f182) | [serv](#ob-serv) |
| `Client.ModelAdd` | `ModelAdd r g b` | atof each, independently clamp 0..250. See K.ModelAdd. | [F170](#f170) | [modeladd](#ob-modeladd) |
| `Client.ModelDirAdd` | `ModelDirAdd x y z` | Same clamp, directional vector. See K.ModelDirAdd. | [F171](#f171) | [modeladd](#ob-modeladd) |
| `Client.World` | `World name` | Probe name.dat, then worlds\name.dat if missing. Use worlds\name on second success. With null recording name start normal shell even if a shell exists. | [F189](#f189) [F163](#f163) | [world](#ob-world) |
| `Client.TimeDemo` | `TimeDemo base` | Start normal shell if absent. Abort with diagnostic if still absent, else send timedemo plus unquoted base. | [F187](#f187) [F125](#f125) | [world](#ob-world) |
| `Client.EnableDevice` | `EnableDevice name` | Enable named device. Print on failure. | [F164](#f164) | [bind](#ob-bind) |
| `Client.RangeBind` | `RangeBind device trigger low high action ...` | At least four arguments after command clears first. Add floor((argc-2)/3) complete triples with atof bounds. Exactly four clears without adding. | [F173](#f173) [F237](#f237) [F235](#f235) | [bind](#ob-bind) |
| `Client.Bind` | `Bind device trigger [actions...]` | Clear first even with no actions. Add each with low=high=0. Failed addition reports an error. | [F161](#f161) [F237](#f237) [F235](#f235) | [bind](#ob-bind) |
| `Client.Scale` | `Scale device trigger scale` | Requires three. Pass atof scale and three zeros to ScaleTrigger. See K.Scale. | [F181](#f181) [F240](#f240) | [bind](#ob-bind) |
| `Client.RangeScale` | `RangeScale device trigger scale min max center` | Reads six although guard accepts five. Missing sixth has no defined default. Pass all four floats to ScaleTrigger. | [F174](#f174) [F240](#f240) | [bind](#ob-bind) |
| `Client.AddAction` | `AddAction name code` | atoi code. Ignore >=100. Replace existing code or append definition with 30-byte name copy. | [F160](#f160) [F234](#f234) | [bind](#ob-bind) |
| `Client.SSFile` | `SSFile prefix` | Replace screenshot prefix, see K.SSFile. | [F180](#f180) | [cmd](#ob-cmd) |
| `Client.UpdateServer` | `UpdateServer n` | atoi sets local server update gate, see K.UpdateServer. | [F188](#f188) | [step](#ob-step) |
| `Client.RenderCommand` | `RenderCommand [tokens...]` | Pass argc and argv through RenderCommand when render struct exists. See renderer subcommands. | [F176](#f176) | [rcmd](#ob-rcmd) |
| `Client.RCom` | `RCom [tokens...]` | Alias with identical argument forwarding. | [F176](#f176) | [rcmd](#ob-rcmd) |
| `Client.Set` | `Set` | List every current variable via hash iteration, including unsaved ones. Does not assign. | [F183](#f183) [F226](#f226) | [cmd](#ob-cmd) |
| `Client.ListCommands` | `ListCommands` | Print static client table in order, including both renderer aliases. Excludes later program registrations. | [F167](#f167) | [cmd](#ob-cmd) |
| `Client.RestartConsole` | `RestartConsole` | Run client InitConsole again. Keep text/history on normal reinitialization, see P34. | [F178](#f178) [F246](#f246) | [cmd](#ob-cmd) |
| `Client.RestartRender` | `RestartRender [dll]` | If supplied execute unquoted renderDLL plus first argument. Terminate mode 1, start from globals and process failure with shutdown. | [F179](#f179) [F266](#f266) | [rcmd](#ob-rcmd) |
| `Client.ResizeScreen` | `ResizeScreen width height` | Save old globals, atoi new pair, terminate mode 1 and restart. On failure restore old pair and retry once, second failure requests shutdown. No console string rewrite. | [F177](#f177) [F266](#f266) | [rcmd](#ob-rcmd) |
| `Client.EnvMap` | `EnvMap texture` | Assign shared client texture to renderer environment slot, clearing it on lookup failure. Print result. | [F165](#f165) | [rcmd](#ob-rcmd) |
| `Client.RebindTextures` | `RebindTextures` | Unbind then rebind shared textures if manager exists. See scene ordering. | [F175](#f175) [F260](#f260) | [rcmd](#ob-rcmd) |
| `Client.MasterPalette` | `MasterPalette [texture]` | With manager pass first argument or null to cm_SetMasterPalette. See P28 for rebind order. | [F169](#f169) [F265](#f265) | [rcmd](#ob-rcmd) |
| `Client.SoftSky` | `SoftSky [base]` | Zero six slots, optionally load base plus _lf, _rt, _dn, _up, _bk, _fr with .dtx in order. Report missing faces. Apply slots if initialized. | [F186](#f186) [F156](#f156) | [rcmd](#ob-rcmd) |
| `Client.HeapCompact` | `HeapCompact` | Invoke dm_HeapCompact. | [F166](#f166) | [cmd](#ob-cmd) |
| `Client.ShowDeviceObjects` | `ShowDeviceObjects device` | Invoke ShowDeviceObjects on first argument. Print error on failure. | [F184](#f184) | [cmd](#ob-cmd) |
| `Client.ShowInputDevices` | `ShowInputDevices` | Invoke ShowInputDevices on extended interface. Print error on failure. | [F185](#f185) | [cmd](#ob-cmd) |

### Server commands

| Rule | Syntax | Action and edge cases | Evidence | OpenBlood2 |
| --- | --- | --- | --- | --- |
| `Server.Portal` | `Portal name flags` | Require world and named portal. Mask atoi flags with 1. On change send message 19 with index and byte flag to clients in world then store. | [F272](#f272) [F048](#f048) | [serv](#ob-serv) |
| `Server.ShowGameVars` | `ShowGameVars` | Print server hash values, skipping null iterator results. | [F274](#f274) [F226](#f226) | [serv](#ob-serv) |
| `Server.ShowUsedFiles` | `ShowUsedFiles` | BPrint file hash keys. | [F275](#f275) | [serv](#ob-serv) |
| `Server.world` | `world name [objects]` | DoStartWorld at time_GetTime with run and load objects. Clear load bit when second argument parses to zero. Set command status to result. | [F273](#f273) | [world](#ob-world) |
| `Server.PlayDemo` | `PlayDemo base` | Append .rec and call sm_PlayDemo with timing false. | [F271](#f271) [F056](#f056) | [world](#ob-world) |
| `Server.timedemo` | `timedemo base` | Append .rec and call sm_PlayDemo with timing true. | [F277](#f277) [F056](#f056) | [world](#ob-world) |
| `Server.objectinfo` | `objectinfo` | Count instances, active and bytes by class. Track at most 500 class names with 49-byte copy. Total object line uses list size. | [F270](#f270) | [serv](#ob-serv) |
| `Server.DisableWMPhysics` | `DisableWMPhysics` | OR FLAG_BOXPHYSICS into every object in server list. | [F268](#f268) | [serv](#ob-serv) |
| `Server.ExhaustMemory` | `ExhaustMemory` | Empty retail handler. | [F269](#f269) | [noop](#ob-noop) |
| `Server.SpawnObject` | `SpawnObject class [props]` | Require manager, interface, client and class. Use first client view position plus 200 Z. Pass only second argument or empty to CreateObjectProps, report result. Missing prerequisites print usage. | [F276](#f276) | [serv](#ob-serv) |

### Renderer subcommands

| Rule | Syntax | Action and edge cases | Evidence | OpenBlood2 |
| --- | --- | --- | --- | --- |
| `D3D.LISTDEVICES` | `LISTDEVICES` | List D3D devices. | [F319](#f319) | [rcmd](#ob-rcmd) |
| `D3D.LISTTEXTUREFORMATS` | `LISTTEXTUREFORMATS` | List D3D texture formats. | [F319](#f319) | [rcmd](#ob-rcmd) |
| `D3D.LISTDEVICECAPS` | `LISTDEVICECAPS` | List D3D device capabilities. | [F319](#f319) | [rcmd](#ob-rcmd) |
| `D3D.FREETEXTURES` | `FREETEXTURES` | Free all D3D textures. | [F319](#f319) | [rcmd](#ob-rcmd) |

## Settings

Read a row as **initial or fallback value → storage update → consumer**. A switch tests nonzero unless a specific comparison is given. Numeric links have no general range enforcement. A listed bound applies at its stated consumer or setter. “No clamp seen” is limited to the inspected path. Init, load, creation and restart latch state until repeated. Update, scene, packet, input and draw readers sample live at those events. “Link only” means the binding is established and a downstream use was not located. A related function may explain why a proposed effect remains unproven.

For each E or R row the binding citations immediately above the table apply in addition to the reader links. In [cvars.tsv](cvars.tsv) these are repeated under `binding_evidence`, with per-row declaration lines in `source`. Renderer defaults refer to creation of an absent key. A parenthesis in that column shows differing linked storage before the first read. The shorter timing column describes consumption, separately from the TSV `update_path`.

### E · Engine descriptors (70)

The assignments at `recon/engine/DE/Shared/engine_vars.cpp` lines 9–78 initialize storage. The descriptor list follows at lines 96–166. Both client and server use it. Every assignment writes through under P10 or P11. Literal `null` denotes a null pointer. Integer links truncate toward zero.

Common binding evidence [F090](#f090) [F091](#f091) [F231](#f231)

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `E.BindIP` | `g_CV_BindIP` | `null` | `char*`<br>IPv4 text or null | connect | Pass non-null text to inet_addr for local socket binding. | [F088](#f088) | [address](#ob-address) |
| `E.IP` | `g_CV_IP` | `null` | `char*`<br>nonempty text | address query | Override reported local address via bounded copy. Empty falls through to detection. | [F080](#f080) | [net](#ob-net) |
| `E.CacheFiles` | `g_CV_CacheFiles` | `1` | `int`<br>switch | cache request | Off returns DE_OK before filename checks or file caching. | [F043](#f043) | [cache](#ob-cache) |
| `E.MeasurePackets` | `g_CV_MeasurePackets` | `0` | `int`<br>switch | packet measurement | Start idle measurement, update packet if measuring. On first off packet update once more then save and stop. Tables Net_G.tbl and Net_UG.tbl. | [F050](#f050) [F055](#f055) [F052](#f052) | [diag](#ob-diag) |
| `E.ShowCompression` | `g_CV_ShowCompressionRatio` | `0` | `int`<br>switch | server update | Report packet compression ratio. | [F042](#f042) | [diag](#ob-diag) |
| `E.SCompressPackets` | `g_CV_SCompressPackets` | `1` | `int`<br>switch | update flush | For SMSG_UPDATE only, try compressor 0 if present and not CFLAG_LOCAL. Change ID only on success, then measure, trace and send. | [F052](#f052) | [net](#ob-net) |
| `E.STracePackets` | `g_CV_STracePackets` | `0` | `int`<br>switch | packet trace | Lazy-open packet.trc in wb mode and write packet data bytes after measurement, before sending. | [F054](#f054) [F052](#f052) | [diag](#ob-diag) |
| `E.DelimitPackets` | `g_CV_DelimitPackets` | `1` | `int`<br>switch | packet trace | Append \*END\* after each traced packet when STracePackets is active. | [F054](#f054) | [diag](#ob-diag) |
| `E.SendBandwidth` | `g_CV_SendBandwidth` | `0` | `int`<br>0 off, bytes/s | send and queue test | Rate over limit counts as trouble. Unless packet byte 0 has bit 0x40, drop unguaranteed over limit and guaranteed when rand/RAND_MAX is below clamp((rate-limit)/limit,0,0.7). | [F049](#f049) [F076](#f076) [F241](#f241) | [net](#ob-net) |
| `E.ForceConsole` | `g_CV_ForceConsole` | `0` | `int`<br>switch | conditional redraw | At update end with initialized renderer draw full console and swap buffers before frame pacing. | [F254](#f254) [F251](#f251) | [ui](#ob-ui) |
| `E.IPDevice` | `g_CV_IPDevice` | `0` | `int`<br>no clamp seen | assignment only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `E.IPDebug` | `g_CV_IPDebug` | `0` | `long`<br>nonzero, >1 for receive detail | TCP operations | Print socket, session, address and connection diagnostics. | [F087](#f087) [F082](#f082) [F079](#f079) [F081](#f081) [F084](#f084) [F080](#f080) [F083](#f083) | [diag](#ob-diag) |
| `E.InputDebug` | `g_CV_InputDebug` | `0` | `long`<br>switch | event and binding processing | Log device events and bound variable values. | [F238](#f238) | [diag](#ob-diag) |
| `E.UpdateRate` | `g_CV_UpdateRate` | `10` | `int`<br>Hz | update send and end packet | Cast to byte then clamp 2..60 on wire. A changed byte triggers send. Server starts at 10 Hz. On change reset timer and carry. After trouble and world checks, local or forced updates bypass timer. Otherwise require elapsed plus carry > 1/rate, keep fmod remainder. Client period uses 1/raw with no zero guard. See servernet. | [F207](#f207) [F241](#f241) [F053](#f053) [F055](#f055) [F037](#f037) [F195](#f195) [F194](#f194) [F196](#f196) | [rate](#ob-rate) |
| `E.InputRate` | `g_CV_InputRate` | `0` | `long`<br>unsigned ms | axis event | While accumulated time &lt; twice frame delta, floor event timestamp delta at this value before accumulating and dividing fixed sample delta by time. | [F238](#f238) | [input](#ob-input) |
| `E.ForceRemote` | `g_CV_ForceRemote` | `0` | `int`<br>switch | connection creation | Suppress local flag on local driver and force server new connection to be treated as remote. | [F053](#f053) [F068](#f068) | [net](#ob-net) |
| `E.DebugLevel` | `g_DebugLevel` | `0` | `int`<br>threshold by site | operation or error | Enable error and resource diagnostics according to each site. Examples include timeout >0, world load >1 and sound cleanup >=3. Error macros have many call sites. | [F035](#f035) [F045](#f045) [F039](#f039) [F047](#f047) [F078](#f078) [F095](#f095) [F128](#f128) [F129](#f129) [F150](#f150) [F149](#f149) [F202](#f202) [F201](#f201) [F131](#f131) [F132](#f132) [F133](#f133) [F134](#f134) [F147](#f147) [F237](#f237) [F235](#f235) [F247](#f247) [F242](#f242) | [diag](#ob-diag) |
| `E.ShowRunningTime` | `g_bShowRunningTime` | `0` | `int`<br>switch | successful app loop | Print (timeGetTime minus start) times .001 in seconds to one decimal. Unverified startup body. | [F210?](#f210) | [diag](#ob-diag) |
| `E.NullRender` | `g_bNullRender` | `0` | `int`<br>switch | init, focus, termination and renderer query | Warn at init, skip normal activation and cursor handling. Renderer queries console float as boolean separately. App-loop centering unverified. Float query can disagree with truncated engine int at window positioning. | [F098](#f098) [F210?](#f210) [F209](#f209) [F245](#f245) [F297](#f297) [F295](#f295) | [display](#ob-display) |
| `E.LocalDebug` | `g_bLocalDebug` | `0` | `int`<br>switch | transport log | Off filters local connections from NetDebugOut2 after level test. | [F074](#f074) | [diag](#ob-diag) |
| `E.TransportDebug` | `g_TransportDebug` | `0` | `int`<br>level | transport log | Suppress messages when requested level exceeds value. Positive also reports connection teardown. | [F070](#f070) [F073](#f073) [F074](#f074) | [diag](#ob-diag) |
| `E.ClientSleepMS` | `g_ClientSleepMS` | `0` | `int`<br>ms | client update | Pass the value as unsigned milliseconds to Win32 Sleep, including zero, before checking audio enables. Independent of MaxFPS. | [F251](#f251) [F092](#f092) | [pace](#ob-pace) |
| `E.ShowTickCounts` | `g_ShowTickCounts` | `0` | `int`<br>>0, >2, >3, >4 | frame end | Show render, network, shell, server, sound and object ticks. Above 2 add model/sprite/particles/world models, above 3 lighting, above 4 movement details. | [F119](#f119) | [diag](#ob-diag) |
| `E.ShowMemStats` | `g_CV_ShowMemStats` | `0` | `int`<br>nonzero, >0, >1 | frame end | Show allocated bytes/1000 and allocation count. Positive enables memory watches, >1 adds detail. | [F197](#f197) [F251](#f251) | [diag](#ob-diag) |
| `E.Prediction` | `g_bPrediction` | `0` | `int`<br>switch | move, rotation and update | Zero applies received poses immediately. Nonzero queues interpolation for existing nonteleport moves or nonsnap rotations with nonzero server period. See servernet, separate from player prediction. | [F198](#f198) [F199](#f199) [F200](#f200) | [predict](#ob-predict) |
| `E.DebugStrings` | `g_bDebugStrings` | `0` | `long`<br>switch | string resource calls | Log format resource and FormatMessage errors. str_GetString is NOT_LINKED in both images. | [F105](#f105) | [diag](#ob-diag) |
| `E.DebugPackets` | `g_bDebugPackets` | `0` | `int`<br>1, 2, >3 | receive | 1 prints new objects and removals, 2 prints per-object change flags, >3 logs update game time. | [F206](#f206) [F208](#f208) [F205](#f205) | [diag](#ob-diag) |
| `E.DoExtraObjectStuff` | `g_bDoExtraObjectStuff` | `0` | `int`<br>no clamp seen | assignment only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `E.DebugNumSounds` | `g_bSoundShowCounts` | `0` | `int`<br>switch | sound update | After valid enabled sound update print playing instance count and number heard. | [F252](#f252) | [diag](#ob-diag) |
| `E.DebugSound` | `g_nSoundDebugLevel` | `0` | `int`<br>no clamp seen | assignment only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `E.ErrorLog` | `g_bErrorLog` | `0` | `int`<br>switch | startup and each print | Open once in wtc mode if enabled. Log only with value and handle, prefix dash and space, append newline. Later enabling alone cannot open a file. | [F191](#f191) [F190](#f190) | [log](#ob-log) |
| `E.AlwaysFlushLog` | `g_bAlwaysFlushLog` | `0` | `int`<br>switch | logged line | Flush after each line when logging and open. | [F191](#f191) | [log](#ob-log) |
| `E.ShowFrameRate` | `g_CV_ShowFrameRate` | `0` | `int`<br>switch | frame end | Display tracker rate as FPS with two decimals. | [F251](#f251) | [diag](#ob-diag) |
| `E.NumConsoleLines` | `g_CV_NumConsoleLines` | `6` | `int`<br>key path 0..90 | present and key event | When full console is down draw small overlay only for positive count. Assignment itself has no clamp. Hotkeys edit global directly. | [F209](#f209) [F249](#f249) | [ui](#ob-ui) |
| `E.ScreenWidth` | `g_ScreenWidth` | `640` | `int`<br>pixels | mode build | Use as mode width, also directly written by ResizeScreen with retry. Does not itself restart. | [F177](#f177) [F255](#f255) | [mode](#ob-mode) |
| `E.ScreenHeight` | `g_ScreenHeight` | `480` | `int`<br>pixels | mode build | Use as mode height, same retry rules as width. | [F177](#f177) [F255](#f255) | [mode](#ob-mode) |
| `E.Software` | `g_bSoftware` | `0` | `int`<br>no clamp seen | assignment only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `E.BitDepth` | `g_CV_BitDepth` | `16` | `int`<br>ignored here | mode build | Default mode writes literal 16 regardless of this storage. | [F255](#f255) | [mode](#ob-mode) |
| `E.MusicEnable` | `g_bMusicEnable` | `1` | `int`<br>switch | music init and client update | Zero refuses AppInitMusic. On enabled-state mismatch with valid manager set enabled then Pause(IMMEDIATE) or Resume. | [F243](#f243) [F251](#f251) [F011](#f011) [F012](#f012) | [audio](#ob-audio) |
| `E.SoundEnable` | `g_bSoundEnable` | `1` | `int`<br>switch | client update | On mismatch with valid manager set enabled then pause or resume instances, after music check. | [F251](#f251) [F142](#f142) [F143](#f143) [F252](#f252) | [audio](#ob-audio) |
| `E.AllowTimeout` | `g_CV_AllowTimeout` | `1` | `int`<br>switch | network update | Accumulate clamped network delta. Disconnect on receive wait > driver threshold (TCP and DPlay 120 s, local 1000000 s) only with caller permission and this switch. Either gate off resets wait. See servernet. | [F078](#f078) [F085](#f085) [F067](#f067) [F065](#f065) [F066](#f066) [F075](#f075) [F071](#f071) | [timeout](#ob-timeout) |
| `E.ShowSphereFindTicks` | `g_CV_ShowSphereFindTicks` | `0` | `int`<br>switch | server update | Print sphere query tick totals. | [F042](#f042) | [diag](#ob-diag) |
| `E.ShowClassTicks` | `g_CV_ShowClassTicks` | `0` | `int`<br>switch | server preupdate | Enable per-class object timing and reporting. | [F041](#f041) | [diag](#ob-diag) |
| `E.ShowGameTime` | `g_CV_ShowGameTime` | `0` | `int`<br>switch | server update | Print game time. | [F042](#f042) | [diag](#ob-diag) |
| `E.AutoDeactivate` | `g_bAutoDeactivate` | `0` | `int`<br>switch | server assignment, state and preupdate | Gate timer and BSP leaf based deactivation and wake logic. Server command callback also invokes sm_ClearAutoDeactivate on this name. See lifecycle. Only count down with leaf data and positive timer, expire at &lt;=0. Reset timers, clear auto-inactivity and reinsert unlinked nodes when enabled. | [F062](#f062) [F064](#f064) [F041](#f041) [F044](#f044) [F046](#f046) [F280](#f280) [F281](#f281) | [auto](#ob-auto) |
| `E.JoystickDisable` | `g_CV_JoystickDisable` | `0` | `long`<br>switch | input poll | Skip joystick devices in input read. | [F238](#f238) | [input](#ob-input) |
| `E.ConnTroubleCount` | `g_CV_ConnTroubleCount` | `50` | `int`<br>unsigned packets | server client check | Either sent or send queue strictly above threshold counts as trouble alongside rate and connection checks. Skip in-world update on trouble. | [F049](#f049) [F055](#f055) | [net](#ob-net) |
| `E.ConnTroubleCount2` | `g_CV_ConnTroubleCount2` | `70` | `int`<br>unsigned packets | send | If either queue exceeds threshold, skip remote unguaranteed send but return success. | [F077](#f077) | [net](#ob-net) |
| `E.ConnTroubleCount3` | `g_CV_ConnTroubleCount3` | `50` | `int`<br>unsigned packets | client update send | Either queue above threshold marks client connection troubled alongside rate and connection checks. Suppresses the >.2 s resend of unchanged input. | [F241](#f241) | [net](#ob-net) |
| `E.TraceConsole` | `g_CV_TraceConsole` | `0` | `int`<br>switch | print | Mirror console text then newline to OutputDebugStringA. | [F032](#f032) | [log](#ob-log) |
| `E.ShowFileAccess` | `g_CV_ShowFileAccess` | `0` | `long`<br>>=1, >=2, >=4 | file operations | Trace opens, then close statistics, then DOS and REZ reads. Close witness in Server.dll. | [F120](#f120) [F121](#f121) [F122](#f122) [F123](#f123) | [diag](#ob-diag) |
| `E.FullLightScale` | `g_CV_FullLightScale` | `0` | `int`<br>switch | client update | Overwrite global light scale with (1,1,1) each enabled update. | [F251](#f251) | [light](#ob-light) |
| `E.ForceClear` | `g_CV_ForceClear` | `0` | `int`<br>switch | clear request | OR CLEARSCREEN_SCREEN into requested flags before renderer clear. | [F110](#f110) | [draw](#ob-draw) |
| `E.ModelTransitionMS` | `g_CV_ModelTransitionMS` | `200` | `int`<br>unsigned ms | animation scan | Accumulate interpolation time. Strictly greater resets tracker and carries excess, otherwise fraction = elapsed/setting and return. Zero has no division guard on equality. | [F089](#f089) | [anim](#ob-anim) |
| `E.HighPriority` | `g_CV_HighPriority` | `0` | `int`<br>switch | successful app loop | Request HIGH_PRIORITY_CLASS each enabled iteration without restoring on zero. Unverified startup body. | [F210?](#f210) | [pace](#ob-pace) |
| `E.ShowConnStats` | `g_CV_ShowConnStats` | `0` | `int`<br>switch | network update | Print connection statistics during network update. | [F078](#f078) | [diag](#ob-diag) |
| `E.ShowPing` | `g_CV_ShowPing` | `0` | `int`<br>no clamp seen | assignment only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `E.ShowThruput` | `g_CV_ShowThruput` | `0` | `int`<br>>0 | ack trouble | Print ack timeout value for troubled nonlocal connection. | [F069](#f069) | [diag](#ob-diag) |
| `E.MasterPaletteMode` | `g_CV_MasterPaletteMode` | `2` | `int`<br>2 special | world load | 2 clears master palette, otherwise try world palette. Renderer creation can change initial 2 to 0 via shared key. | [F124](#f124) [F130](#f130) [F299](#f299) | [tex](#ob-tex) |
| `E.Name` | `g_pNameVar` | `null` | `DECommandVar*`<br>handle | assignment | Bind the command variable object itself. No further direct reader identified. | Link only | [name](#ob-name) |
| `E.MaxFPS` | `g_CV_MaxFPS` | `0.0` | `float`<br>0 off, else 10..200 Hz | end of client update | Clamp global in place. If measured ticks/ticksPerSecond below 1/fps, sleep 1 ms up to 500 iterations until elapsed > remaining time. | [F256](#f256) [F092](#f092) | [fps](#ob-fps) |
| `E.LightTableRes` | `g_CV_LightTableRes` | `350.0` | `float`<br>world units | light table creation | Set all three block sizes and calculate reciprocals without zero guard. Pad each world bound by 300 and use trunc(span\*reciprocal)+1 per dimension, changing zero to one. | [F034](#f034) | [light](#ob-light) |
| `E.LatencySim` | `g_CV_LatencySim` | `0.0` | `float`<br>seconds | send and network update | Queue when >.001 and release when accumulated counter >= current setting. Accumulate network delta clamped to 0.001..0.3 s. | [F078](#f078) [F072](#f072) | [net](#ob-net) |
| `E.DropRate` | `g_CV_DropRate` | `0.0` | `float`<br>percent | eligible receipt | Only if >.0001 and bMaybeDrop. Drop if 100\*(rand/RAND_MAX) &lt; value, warn for local. No 100 clamp. | [F071](#f071) | [net](#ob-net) |
| `E.FarZ` | `g_CV_FarZ` | `10000.0` | `float`<br>world units | scene submission | Copy float to scene far plane. No truncation or positivity check at assignment. | [F261](#f261) | [far](#ob-far) |
| `E.LODScale` | `g_fLodScale` | `1.0` | `float`<br>float | assignment and renderer refresh | Client console key also feeds renderer LodScale. No separate direct engine reader identified. | [F328](#f328) | [model](#ob-model) |
| `E.DebugMaxDims` | `g_CV_DebugMaxDims` | `3000.0` | `float`<br>world units | server dimensions change | Print warning if any new component exceeds value. No absolute value or size clamp here. | [F057](#f057) | [diag](#ob-diag) |
| `E.DebugMaxPos` | `g_DebugMaxPos` | `0.0` | `float`<br>positive world units | server move check | Warn when squared magnitude exceeds squared positive threshold. | [F267](#f267) | [diag](#ob-diag) |
| `E.TimeScale` | `g_CV_TimeScale` | `1.0` | `float`<br>multiplier | server update | Compute (1/ServerFPS)\*TimeScale but overwrite with true delta clamped to 0.01..0.2 seconds before game time advances. No sustained gameplay multiplier. See servernet. | [F042](#f042) | [timescale](#ob-timescale) |
| `E.AckTimeout` | `g_CV_AckTimeout` | `1.5` | `float`<br>seconds | connection check | Nonlocal ack wait strictly above threshold counts as trouble. | [F069](#f069) | [net](#ob-net) |

### R · Renderer descriptors (95)

The retail layout is 95 records of 20 bytes at D0x4e194 and W0x37184 per `recon/renderer/common/common_stuff.cpp` lines 29–44. The initial storage and table are in `recon/renderer/d3d/d3d_renderer_tables.cpp` lines 88–177 and 184–284. Read P26–P29 before porting. Integer links use the x87 conversion in `recon/renderer/include/r_common.h`, float links retain the float bits. Sampling does not automatically rebuild resources.

Common binding evidence [F299](#f299) [F300](#f300)

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `R.DrawGuns` | `ours_ModelAlternatePlaneMode` | `1 (initial 0)` | `int`<br>switch | model draw | Off skips models with flags & 0x40, including near-view models. Retail only. | [F328](#f328) | [draw](#ob-draw) |
| `R.ColorScale` | `g_CV_ColorScale` | `1.0 (initial 0)` | `float`<br>float | palette build | Scale each channel after any format rounding add (1 shifted left by channel bits minus 1). Round with FISTP, narrow to WORD, saturate above 255 then pack. Rebuild to affect existing palettes. | [F350](#f350) | [tex](#ob-tex) |
| `R.TintModels` | `ours_ModelTextureFeature` | `1` | `int`<br>switch | model draw | Set opaque path only if on, flags & 4 and byte +0x33 equals 255. Otherwise clear it. Opaque branch starts base RGB at zero instead of object RGB. | [F328](#f328) [F330](#f330) | [model](#ob-model) |
| `R.SoftBrightScale` | `ours_CVarStorage_52c90 / soft g_CV_SoftBrightScale` | `1.5 (initial 0)` | `float`<br>absolute change >.01 | palette conversion and update | Recompute cached palettes when update helper runs and threshold passes. Ramp formula unverified, see P38. | [F365](#f365) [F363](#f363) [F364?](#f364) | [ramps](#ob-ramps) |
| `R.Saturate` | `g_UnknownRenderState52c6c` | `0` | `int`<br>switch | world texture batch | Switch source blend state 0x13 from 1 to 9, destination 0x14 stays 3. | [F352](#f352) | [light](#ob-light) |
| `R.Bilinear` | `g_CV_Bilinear` | `1 (initial 0)` | `int`<br>switch | state refresh and optimized 2D | Stage 0 MIN and MAG linear if set else point, MIP remains point. FilterOptimized controls temporary override. | [F314](#f314) [F343](#f343) [F341](#f341) | [sampling](#ob-sampling) |
| `R.EnvMapEnable` | `g_CV_EnvMapEnable` | `0` | `int`<br>switch | model draw | Select environment hooks if enabled, texture exists and either EnvMapAll or object bit 0x20. | [F328](#f328) | [model](#ob-model) |
| `R.Texture4444` | `ours_CVarStorage_52ba8` | `0` | `int`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `R.FixTJunc` | `g_CV_FixTJunc` | `0` | `int`<br>switch | polygon vertices | Select extra vertex run at base + ordinary count and use extra count instead of ordinary vertices. | [F306](#f306) | [draw](#ob-draw) |
| `R.ModelDist1` | `g_ModelDists[0]` | `150.0` | `float`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. Model drawing uses per-model thresholds instead. | Link only [F328](#f328) | [idle](#ob-idle) |
| `R.ModelDist2` | `g_ModelDists[1]` | `250.0` | `float`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. Model drawing uses per-model thresholds instead. | Link only [F328](#f328) | [idle](#ob-idle) |
| `R.ModelDist3` | `g_ModelDists[2]` | `350.0` | `float`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. Model drawing uses per-model thresholds instead. | Link only [F328](#f328) | [idle](#ob-idle) |
| `R.LightSaturate` | `g_CV_LightSaturate` | `1.0 (initial 0)` | `float`<br>float | before scene refresh | Rebuild 64-entry ramp on first use or change. Entry i = int(min(1,value\*(i\*(1/63)))\*65536). No lower clamp. Used by non-fast lightmaps. | [F307](#f307) [F313](#f313) [F312](#f312) | [light](#ob-light) |
| `R.FilterOptimized` | `g_bNoBilinear` | `0` | `int`<br>switch | optimized 2D enter and exit | If zero and Bilinear on, force point MIN/MAG at entry and restore linear on exit. MIP point. | [F343](#f343) [F341](#f341) | [sampling](#ob-sampling) |
| `R.ShowPVS` | `g_UnknownWorldDrawSwitch52c40` | `0` | `int`<br>switch | world tag | After DrawWorld check, diagnostic draw of root with Z test and writes disabled. | [F305](#f305) | [draw](#ob-draw) |
| `R.OptimizeSurfaces` | `g_CV_OptimizeSurfaces` | `0` | `int`<br>switch | surface optimization | Zero refuses optimization. Also fails with null surface, square-only device or missing format. | [F342](#f342) | [filter](#ob-filter) |
| `R.BrightRamps` | `ours_CVarStorage_52c44 / soft g_CV_BrightRamps` | `0` | `int`<br>switch | palette conversion | UNVERIFIED full-bright ramp path. Toggling alone does not invalidate scale cache. See P38. | [F365](#f365) [F363](#f363) [F364?](#f364) | [ramps](#ob-ramps) |
| `R.MasterPaletteMode` | `g_CV_MasterPaletteMode` | `0` | `int`<br>1 special | texture create | With palettized support and master palette, identical palettes use it directly. Mode 1 also remaps others by least squared RGB distance, first tie wins. | [F349](#f349) | [tex](#ob-tex) |
| `R.ShowSkySplits` | `g_CV_ShowSkySplits` | `0` | `int`<br>switch | sky polygon | Disable sky texture even when present. | [F347](#f347) | [draw](#ob-draw) |
| `R.WarbleSpeed` | `g_CV_WarbleSpeed` | `25.0 (initial 0)` | `float`<br>cycles/s | scene end | Add speed times scene frame time to phase then subtract floor for fractional phase. | [F307](#f307) | [model](#ob-model) |
| `R.WarbleScale` | `g_CV_WarbleScale` | `0.92 (initial 0)` | `float`<br>float | model init and scene end | Rebuild on change. A=(1-clamp(scale,0,1))/2. Table i=0..31 uses A\*sin(i\*.03125\*6.2831855)+(raw scale+A). Delta table uses next minus current, wrapping index 31 to 0. | [F307](#f307) [F331](#f331) [F327](#f327) | [model](#ob-model) |
| `R.EnvMapAll` | `g_CV_EnvMapAll` | `0` | `int`<br>switch | model draw | Treat all as env candidates when texture exists. See EnvMapEnable for hook selection. | [F324](#f324) [F328](#f328) | [model](#ob-model) |
| `R.EnvPanSpeed` | `g_CV_EnvPanSpeed` | `0.0005` | `float`<br>UV/unit | before scene refresh | Add speed times camera X,Z plus 0.5 to U,V respectively. | [F307](#f307) | [model](#ob-model) |
| `R.EnvScale` | `g_CV_EnvScale` | `1.0 (initial 0)` | `float`<br>divisor | before scene refresh | Both environment UV scales = (1/254)/value, no zero guard. | [F307](#f307) | [model](#ob-model) |
| `R.DrawWorld` | `g_UnknownWorldDrawSwitch4e104` | `1` | `int`<br>switch | world tag | Off returns after sky draw, before root polygon pass. | [F305](#f305) | [draw](#ob-draw) |
| `R.ShadowZRange` | `ours_ShadowZRange4e108` | `17.0` | `float`<br>depth bias | shadow geometry | Begin at negative range and advance by range / ((faceCount\*3) shifted right 2). | [F335](#f335) [F336](#f336) | [shadow](#ob-shadow) |
| `R.CloudMapLight` | `g_CV_CloudMapLight` | `1` | `int`<br>switch | model lighting | Require map and world. Trace 200 down Y. For hit with surface bit 0x8000 multiply inverse light RGB by clamp(heightAboveHit\*.0025+wrappedCloudSample/255,.2,1). | [F329](#f329) | [light](#ob-light) |
| `R.SkyScale` | `g_CV_SkyScale` | `1.0` | `float`<br>float | sky draw | Uniform XYZ scale for sky frustum around sky view position. | [F345](#f345) [F360](#f360) | [draw](#ob-draw) |
| `R.Gamma` | `ours_CV_Gamma4e114` | `100.0` | `float`<br>1 becomes 100, clamp output 40..100 | D3D state refresh | Cache normalized value even if control absent or call fails. Send LONG of clamped value to DirectDraw gamma on cache miss. | [F314](#f314) | [gamma](#ob-gamma) |
| `R.GroupOffset0` | `g_CV_GroupOffsets[0]` | `0` | `int`<br>integer mip levels | texture create | For group 0 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset1` | `g_CV_GroupOffsets[1]` | `0` | `int`<br>integer mip levels | texture create | For group 1 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset2` | `g_CV_GroupOffsets[2]` | `0` | `int`<br>integer mip levels | texture create | For group 2 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset3` | `g_CV_GroupOffsets[3]` | `0` | `int`<br>integer mip levels | texture create | For group 3 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset4` | `g_CV_GroupOffsets[4]` | `0` | `int`<br>integer mip levels | texture create | For group 4 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset5` | `g_CV_GroupOffsets[5]` | `0` | `int`<br>integer mip levels | texture create | For group 5 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset6` | `g_CV_GroupOffsets[6]` | `0` | `int`<br>integer mip levels | texture create | For group 6 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset7` | `g_CV_GroupOffsets[7]` | `0` | `int`<br>integer mip levels | texture create | For group 7 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset8` | `g_CV_GroupOffsets[8]` | `0` | `int`<br>integer mip levels | texture create | For group 8 add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.GroupOffset9` | `g_CV_GroupOffsets[9]` | `0` | `int`<br>integer mip levels | texture create | For group 9 or higher add to MipmapOffset, clamp sum first to 0..3 then 0..mipCount-1. | [F349](#f349) | [tex](#ob-tex) |
| `R.TripleBuffer` | `g_CV_TripleBuffer` | `0` | `int`<br>switch | device init | Fullscreen flipping chain only when neither windowed nor override. Request two back buffers when enabled and one otherwise. Retry failed two-buffer creation with one. | [F317](#f317) | [triple](#ob-triple) |
| `R.MipmapDist` | `ours_CVarStorage_4e118` | `375.0 (initial 390)` | `float`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `R.UseDX6Commands` | `g_CV_UseDX6Commands` | `1` | `int`<br>switch | 2D setup | Select texture stage modulation of texture and diffuse versus legacy texture blend setup. | [F311](#f311) | [filter](#ob-filter) |
| `R.ClearScreen` | `ours_CVarStorage_4e14c` | `1` | `int`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `R.InvertHack` | `g_CV_InvertHack` | `0` | `int`<br>switch | additive pass boundaries | Set stage 0 MODULATEALPHA_ADDCOLOR, restore SELECTARG1 afterwards. | [F321](#f321) [F322](#f322) | [light](#ob-light) |
| `R.Force1Pass` | `g_CV_Force1Pass` | `0` | `int`<br>switch | device init | Request lightmap on stage 1. Require ValidateDevice success and >1 simultaneous textures, else fall back. | [F317](#f317) | [light](#ob-light) |
| `R.LightAddPoly` | `g_CV_LightAddPoly` | `1` | `int`<br>switch | additive polygon | Also requires additive blend support. Skip if all three add components &lt;.001. | [F308](#f308) | [light](#ob-light) |
| `R.ModelWarble` | `ours_ModelForceHookMode` | `0` | `int`<br>switch | model draw | Select warble transform hooks with or without environment path. | [F328](#f328) | [model](#ob-model) |
| `R.CoolFog` | `g_CV_CoolFog` | `0` | `int`<br>switch | state refresh and draw | Use NONE vs LINEAR table mode on fog cache miss, select sampled fog and model vertex paths. Alone does not invalidate fog cache. D3D camera bias = (255-fogSample)/4 truncated. Model alpha samples fog, else 255. | [F292](#f292) [F293](#f293) [F314](#f314) [F324](#f324) [F328](#f328) | [cool](#ob-cool) |
| `R.MMXRast` | `g_CV_MMXRast` | `0` | `int`<br>switch | device init | MMX device plus system memory if neither RefRast nor RGBRast. Any raster switch selects HEL caps. | [F316](#f316) [F317](#f317) | [force](#ob-force) |
| `R.RGBRast` | `g_CV_RGBRast` | `0` | `int`<br>switch | device init | RGB device plus system memory after RefRast, before MMXRast. Any raster switch selects HEL caps. | [F316](#f316) [F317](#f317) | [force](#ob-force) |
| `R.RefRast` | `g_CV_RefRast` | `0` | `int`<br>switch | device init | Reference device plus system memory first. If all three off select HAL. Any raster switch selects HEL caps. | [F316](#f316) [F317](#f317) | [force](#ob-force) |
| `R.Force2Pass` | `ours_CVarStorage_52bdc` | `0` | `int`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `R.FogEnable` | `g_CV_FogEnable` | `0` | `int`<br>switch | state refresh and draw | Force linked value off without table-fog caps or when near == far. Reversed interval alone passes. Controls fog state and draw paths. | [F308](#f308) [F314](#f314) [F323](#f323) [F325](#f325) [F332](#f332) [F334](#f334) [F354](#f354) [F333](#f333) | [fog](#ob-fog) |
| `R.FogR` | `ours_CV_FogR4e124` | `255` | `int`<br>RGB intent 0..255 | state refresh | Red times 1/255, no explicit clamp before color packing. See fog cache rule. | [F314](#f314) | [fog](#ob-fog) |
| `R.FogG` | `ours_CV_FogG4e128` | `255` | `int`<br>RGB intent 0..255 | state refresh | Green times 1/255, no explicit clamp before color packing. | [F314](#f314) | [fog](#ob-fog) |
| `R.FogB` | `ours_CV_FogB4e12c` | `255` | `int`<br>RGB intent 0..255 | state refresh | Blue times 1/255, no explicit clamp before color packing. | [F314](#f314) | [fog](#ob-fog) |
| `R.FogNearZ` | `g_CV_FogNearZ` | `0.0` | `float`<br>world units | state refresh and sky exit | Table start, restored after sky. Cache miss on absolute delta >.001. | [F314](#f314) [F346](#f346) | [fog](#ob-fog) |
| `R.FogFarZ` | `g_CV_FogFarZ` | `2000.0` | `float`<br>world units | state refresh and sky exit | Table end, restored after sky. Cache miss on absolute delta >.001. | [F314](#f314) [F346](#f346) | [fog](#ob-fog) |
| `R.SkyFogNearZ` | `g_CV_SkyFogNearZ` | `0.0` | `float`<br>world units | sky pass | Temporary fog start, raw float bits, restore world start afterwards. | [F346](#f346) | [fog](#ob-fog) |
| `R.SkyFogFarZ` | `g_CV_SkyFogFarZ` | `2000.0 (initial 0)` | `float`<br>world units | sky pass | Temporary fog end, raw float bits, restore world end afterwards. | [F346](#f346) | [fog](#ob-fog) |
| `R.MipmapOffset` | `g_CV_MipmapOffset` | `0` | `int`<br>integer mip levels | texture create | Add GroupOffset[min(group,9)] then clamp sum to 0..3 then 0..mipCount-1. Rebind for resident textures. | [F349](#f349) | [tex](#ob-tex) |
| `R.LockPVS` | `g_CV_LockPVS` | `0` | `int`<br>switch | frame setup | Skip updating world bounds from current view, retaining visibility selection. | [F293](#f293) | [draw](#ob-draw) |
| `R.DrawEnable` | `g_CV_DrawEnable` | `1` | `int`<br>switch | scene | Gate object-list or world draw block. Setup and end bookkeeping still run. | [F307](#f307) | [draw](#ob-draw) |
| `R.ShowFullbriteModels` | `ours_ModelStateGate52ba4` | `0` | `int`<br>switch | model setup | When eligible for fullbrite pass, turn that pass off and disable texture to highlight affected models. | [F324](#f324) | [model](#ob-model) |
| `R.ShowTextureUpload` | `g_CV_ShowTextureUpload` | `0` | `int`<br>switch | upload statistics | Enable resetting and printing upload counters. | [F348](#f348) [F351](#f351) | [diag](#ob-diag) |
| `R.BumpMap` | `ours_CVarStorage_52b98` | `0` | `int`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `R.DrawSky` | `g_CV_DrawSky` | `1` | `int`<br>switch | sky pass | Gate sky draw. | [F345](#f345) [F360](#f360) | [draw](#ob-draw) |
| `R.TextureModels` | `ours_ModelTextureGate4e158` | `1` | `int`<br>switch | model setup | Require shared texture, this gate and texture flags bit 0, otherwise disable texture. Binding failure also disables. | [F324](#f324) | [model](#ob-model) |
| `R.ShowFillInfo` | `g_CV_ShowFillInfo` | `0` | `int`<br>switch | poly dispatch and scene end | Override normal handlers with area accounting before DrawFlat. Report triangle area and overdraw = area/viewport area. | [F310](#f310) [F307](#f307) | [diag](#ob-diag) |
| `R.DrawAll` | `g_CV_DrawWorld` | `0` | `int`<br>switch | visibility pass | Force all-leaf path. Otherwise use PVS only when bounds and leaf list data exist. | [F304](#f304) | [draw](#ob-draw) |
| `R.DrawSprites` | `g_CV_DrawSprites` | `1` | `int`<br>switch | object processing | Allow sprite processing. | [F340](#f340) [F359](#f359) | [draw](#ob-draw) |
| `R.DrawPolyGrids` | `g_CV_DrawPolyGrids` | `1` | `int`<br>switch | object processing | Allow polygrid processing. | [F339](#f339) [F358](#f358) | [draw](#ob-draw) |
| `R.DrawParticles` | `g_CV_DrawParticles` | `1` | `int`<br>switch | object processing | Require enabled and correct particle index array size before processing. | [F344](#f344) | [draw](#ob-draw) |
| `R.DrawModels` | `g_CV_DrawModels` | `1` | `int`<br>switch | process and draw | Gate model queuing with model data and visible model draw. | [F326](#f326) [F338](#f338) [F357](#f357) | [draw](#ob-draw) |
| `R.DrawLineSystems` | `g_CV_DrawLineSystems` | `1` | `int`<br>switch | object processing | Off rejects line systems. | [F337](#f337) | [draw](#ob-draw) |
| `R.ShowSplits` | `g_CV_ShowSplits` | `0` | `int`<br>switch | flat polygon | Use polygon address as diagnostic color instead of stored color. | [F309](#f309) | [draw](#ob-draw) |
| `R.ShadowLight` | `ours_CVarStorage_52b88` | `0` | `int`<br>no clamp seen | refresh only | Linked storage updated. No direct downstream read identified in surveyed source. | Link only | [idle](#ob-idle) |
| `R.DynamicLight` | `g_CV_DynamicLightWorld` | `1` | `int`<br>switch | light insertion | Off or light flags & 0x80 rejects world light. Object light list also requires bit 0x20 clear and count &lt;40. | [F355](#f355) | [light](#ob-light) |
| `R.FastLight` | `g_CV_FastLight` | `0` | `int`<br>switch | dynamic lightmap | On or light bit 0x10 writes hard color inside radius squared, else use saturation curve. Outside copies source. | [F312](#f312) | [light](#ob-light) |
| `R.LightModels` | `g_CV_DynamicLight` | `1` | `int`<br>switch | object lighting | Off skips dynamic contribution from object light list. | [F291](#f291) | [light](#ob-light) |
| `R.ModelFullbrite` | `ours_ModelStateGate4e16c` | `1` | `int`<br>switch | model setup | Fullbrite pass also requires Z HSR, bound texture data byte +0x30 nonzero and alpha blending off. See ShowFullbriteModels. | [F324](#f324) | [model](#ob-model) |
| `R.ShowTextureCounts` | `g_CV_ShowTextureCounts` | `0` | `int`<br>switch | scene end | Report texture changes and uploads via level 0 debug. | [F307](#f307) | [diag](#ob-diag) |
| `R.ShadowLodOffset` | `g_CV_ShadowLodOffset` | `100` | `int`<br>integer | shadow pass | Add to model frame then clamp to 0..field at +0xb0 inclusive, unlike regular model upper bound. | [F325](#f325) | [shadow](#ob-shadow) |
| `R.MaxModelShadows` | `g_CV_MaxModelShadows` | `1` | `int`<br>cap 3 | shadow pass | Nonpositive or disabled shadows skips. Probe up to min(value,3), subject to fade and accepted geometry. Fade capped at 110 using (1000-min(distance,1000))\*.001\*255, then a >=254.4 exit check. | [F325](#f325) | [shadowcount](#ob-shadowcount) |
| `R.LodScale` | `ours_ModelLODScale` | `1.0` | `float`<br>multiplier | model draw | Scale near, step and far by value. Below near frame 0, above far cull, else truncate (distance-near)/step. No zero guard. Then LodOffset. | [F328](#f328) | [model](#ob-model) |
| `R.LodOffset` | `ours_ModelBaseFrame` | `0` | `int`<br>integer | model draw | Add to chosen frame, bound above at limitB0-1 then below at 0. Skip if twice frame >= limitA0. | [F328](#f328) | [model](#ob-model) |
| `R.Wireframe` | `g_CV_Wireframe` | `0` | `int`<br>switch | scene draw | Select wireframe versus solid fill. | [F307](#f307) | [draw](#ob-draw) |
| `R.ModelBoxes` | `ours_ModelDebugBoxes52b74` | `0` | `int`<br>switch | model meshes | Draw debug bounds. | [F324](#f324) | [diag](#ob-diag) |
| `R.MipmapBias` | `g_MipMapBias` | `0.0` | `float`<br>float bits | state refresh | Set stage 0 MIPMAPLODBIAS using raw DWORD on float change and in default state setup. | [F314](#f314) [F320](#f320) | [sampling](#ob-sampling) |
| `R.RenderDebug` | `g_DebugLevel` | `0` | `int`<br>threshold | renderer print | Print AddDebugMessage when level &lt;= value, including level 0 by default. | [F298](#f298) | [diag](#ob-diag) |
| `R.ShowPolyCounts` | `g_CV_ShowPolyCounts` | `0` | `int`<br>switch | scene end | Print polygon and light counters. | [F307](#f307) | [diag](#ob-diag) |
| `R.LightMap` | `g_FogEnableVar` | `1` | `int`<br>switch | post-refresh and polygon dispatch | Linked g_FogEnableVar is the lightmap gate. Off, unavailable lightmapping or absent data routes lightmap and panning sky to Gouraud after debug overrides. Soft init of override is unverified. | [F300](#f300) [F310](#f310) [F296?](#f296) | [lightmap](#ob-lightmap) |
| `R.DrawFlat` | `g_CV_DrawFlat` | `0` | `int`<br>switch | tag and dispatch | Suppress normal sky tagging for flag 0x10 and queue flat polygons unless ShowFillInfo wins. Backside override follows. | [F303](#f303) [F302](#f302) [F310](#f310) | [draw](#ob-draw) |
| `R.LightmapsOnly` | `g_CV_LightmapsOnly` | `0` | `int`<br>switch | world pass | Skip cached base texture batches or select stage 1 texture alone on multi-stage path. | [F352](#f352) [F353](#f353) | [light](#ob-light) |
| `R.Dither` | `ours_CV_Dither4e18c` | `1` | `int`<br>integer state | D3D state refresh | On change send directly to DITHERENABLE. | [F314](#f314) | [filter](#ob-filter) |

### L · Additional named console values (12)

These names are created or queried outside the two descriptor lists. An absent handle uses the indicated fallback. A separate `nullrender` lookup is already counted under E.NullRender.

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `L.Version` | `DECommandVar` | `26.8` | `text`<br>ordinary assignment | startup | Created before input setup. Later commands can replace it. | [F245](#f245) [F224](#f224) | [version](#ob-version) |
| `L.ConsoleFont` | `DECommandVar to font resource` | `absent -> 140` | `text`<br>atoi to WORD | console init | Load resource type #12345, retry 140, fail if unavailable. | [F030](#f030) | [ui](#ob-ui) |
| `L.errorlogfile` | `DECommandVar to g_ErrorLogFP` | `absent -> error.log` | `path`<br>text | log init | Select log path before opening if ErrorLog. Later assignment does not reopen. | [F190](#f190) | [log](#ob-log) |
| `L.alwaysfocused` | `DECommandVar` | `absent -> off` | `float`<br>exactly 1 | local server update | When inactive, suppress UPDATEFLAG_NONACTIVE only at 1. Requires local server and UpdateServer. | [F127](#f127) | [life](#ob-life) |
| `L.renderdll` | `RMode.m_RenderDLL` | `absent -> d3d.ren` | `text`<br>copy capacity-1 | mode build | Select renderer DLL at startup or restart. RestartRender can assign this. | [F255](#f255) [F266](#f266) [F179](#f179) | [force](#ob-force) |
| `L.carddesc` | `RMode.m_InternalName` | `absent -> empty` | `text`<br>copy capacity-1 | mode build | Try named device first. D3D falls back to enumeration on empty or unknown name. Found but failed init goes straight to failure check. | [F255](#f255) [F295](#f295) | [force](#ob-force) |
| `L.windowed` | `g_bRunWindowed` | `absent -> 0` | `text`<br>atoi == 1 | renderer init | Request windowed mode only for integer 1. D3D uses normal cooperation or exclusive fullscreen with mode set. | [F295](#f295) [F317](#f317) | [mode](#ob-mode) |
| `L.SysMem` | `g_SysMem` | `absent -> 0` | `float to int`<br>truncate | renderer init | Store system-memory request. No further direct reader identified. | [F295](#f295) | [idle](#ob-idle) |
| `L.pixeldouble` | `g_ScreenScaleX/Y` | `absent -> off` | `float`<br>nonzero | soft init | UNVERIFIED soft init sets both scales to 2 then divides dimensions by scales. | [F296?](#f296) | [force](#ob-force) |
| `L.d3dmmx` | `g_bUseMMX` | `absent -> no request` | `float`<br>exactly 1 | soft init | UNVERIFIED soft init sets MMX flag first, skips d3drgb test. Downstream effect unresolved. | [F296?](#f296) | [force](#ob-force) |
| `L.d3drgb` | `g_bUseRGB` | `absent -> no request` | `float`<br>exactly 1 | soft init | UNVERIFIED soft init sets RGB flag and page size 16 only if d3dmmx not 1. Downstream effect unresolved. | [F296?](#f296) | [force](#ob-force) |
| `L.ForceMode` | `g_bShadows / g_bNoFullbrites / g_bLightmapping` | `absent -> detect` | `text`<br>case insensitive | special card check | After successful device identification PowerVR disables shadows and fullbrites, Permedia2 disables lightmapping and shadows. Else vendor 104C hex selects Permedia2, 1033 hex with device 46 or 2A hex selects PowerVR. | [F315](#f315) [F318](#f318) | [force](#ob-force) |

### K · Settings written by commands (6)

These settings are written by handlers rather than the two descriptor lists. P18 covers export, P20–P21 cover bindings and P39 covers the light vectors.

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `K.ModelAdd` | `g_ConsoleModelAdd` | `(0,0,0)` | `3 floats`<br>0..250 each | command then each scene | Set global additive model light vector, save as three %f values. | [F170](#f170) [F155](#f155) [F261](#f261) [F330](#f330) | [modeladd](#ob-modeladd) |
| `K.ModelDirAdd` | `g_ConsoleModelDirAdd` | `(0,0,0)` | `3 floats`<br>0..250 each | command then each scene | Set global model directional add vector, save as three %f values. | [F171](#f171) [F155](#f155) [F261](#f261) [F330](#f330) | [modeladd](#ob-modeladd) |
| `K.SSFile` | `g_SSFile[100]` | `Screenshot` | `text`<br>prefix | command then F8 release | First unreadable prefix plus decimal 0..2999 plus .bmp becomes screenshot target. | [F180](#f180) [F209](#f209) | [ui](#ob-ui) |
| `K.UpdateServer` | `g_bUpdateServer` | `1` | `int`<br>atoi switch | command then shell update | Gate local server Update. No dedicated save hook. | [F188](#f188) [F127](#f127) | [step](#ob-step) |
| `K.Scale` | `TriggerObject.m_Scale` | `1` | `float`<br>[-500,500] | binding then input | Multiply trigger contribution. Requires device and trigger. Passing zero endpoints retains earlier range transform. | [F236](#f236) [F240](#f240) [F238](#f238) | [input](#ob-input) |
| `K.RangeScale` | `TriggerObject.m_fRangeScaleMin/Max/PreCenterOffset` | `0,0,0` | `3 floats`<br>endpoints and offset | binding then input | Configure linear or split mapping when either endpoint is nonzero. See input rule. | [F236](#f236) [F240](#f240) [F238](#f238) | [input](#ob-input) |

### F · Fixed globals with no descriptor (2)

The adjacent declarations at `recon/engine/DE/Shared/engine_vars.cpp` lines 79–83 do not have descriptor links. Assigning a console entry with the same spelling does not write these globals.

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `F.IPQueryTimeout` | `g_CV_IPQueryTimeout` | `30` | `float`<br>seconds | query update | Clear named query after strict greater-than elapsed since response. No console descriptor. | [F086](#f086) | [net](#ob-net) |
| `F.ServerFPS` | `g_ServerFPS` | `30` | `float`<br>Hz | server update | Sets target-step denominator, not the final gameplay delta. No console descriptor. See servernet. | [F042](#f042) | [serverfps](#ob-serverfps) |

### B · Startup options (10)

Use P14–P17 for option matching, argument origin and processing time. A question mark marks an unverified caller or store.

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `B.config` | `pConfig` | `autoexec.cfg` | `path`<br>first match | startup | Select file to read twice. Shutdown still targets autoexec.cfg. | [F212](#f212) [F253](#f253) [F214](#f214) | [cfg](#ob-cfg) |
| `B.rez` | `resTrees` | `none` | `paths`<br>dash required, max 20 | startup | Collect following token for each -rez in order. Missing resources fail client initialization. | [F212](#f212) [F245](#f245) | [rez](#ob-rez) |
| `B.host` | `ClientGlob.m_bHost` | `false` | `presence`<br>present | startup | Set host flag. No additional consequence inferred from this store. | [F212](#f212) [F214](#f214) | [hostarg](#ob-hostarg) |
| `B.world` | `ClientGlob.m_pWorldName` | `null` | `text`<br>first value | startup | Store requested world pointer. Separate from World command. | [F212](#f212) [F214](#f214) | [worldarg](#ob-worldarg) |
| `B.noinput` | `ClientGlob.m_bInputEnabled` | `enabled` | `presence`<br>present | startup | Disable input initialization. Initial true assignment is in unverified app body. | [F212](#f212) [F210?](#f210) [F245](#f245) [F214](#f214) | [arg](#ob-arg) |
| `B.workingdir` | `process current directory` | `inherited` | `path`<br>first value | startup | Set current directory before config. Earlier attempt before dsi_Init is unverified. | [F212](#f212) [F210?](#f210) [F214](#f214) | [arg](#ob-arg) |
| `B.launch` | `CmdLineArgs` | `off` | `presence`<br>150 slots of 200 bytes | argument setup | Request argument list from launch.dll GetLithTechCommandLine. On failure report and fail SetupArgs. | [F211](#f211) [F215](#f215) | [arg](#ob-arg) |
| `B.DebugStructBanks` | `g_bDebugStructBanks` | `no request` | `presence`<br>present | app start | Unverified store of TRUE for bank debugging. | [F210?](#f210) [F214](#f214) | [arg](#ob-arg) |
| `B.windowtitle` | `ClientGlob.m_WndCaption` | `LithTech` | `text`<br>first value | app start | Unverified window caption selection. | [F210?](#f210) [F214](#f214) | [arg](#ob-arg) |
| `B.breakonerror` | `ClientGlob.m_bBreakOnError` | `false` | `presence`<br>present | app start | Unverified error-break flag store. Client error hook calls DebugBreak if set. | [F210?](#f210) [F214](#f214) [F093](#f093) | [arg](#ob-arg) |

### A · Client audio and music settings (25)

The client uses `CSoundMgr` and Miles preferences. No separate console registry was found in the sound drivers. See E.SoundEnable, E.MusicEnable, E.DebugSound and E.DebugNumSounds. The `InitSoundInfo` defaults come from `recon/libs/appheaders/basedefs_de.h` lines 632–682. A game can pass other values. P31–P32 and P36 describe API ordering and IMA behavior. Preference names identify reconstructed constants.

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `A.m_sz3DProvider` | `InitSoundInfo to m_3DProvider` | `empty` | `char array`<br>nonempty selects | Miles init | Failure selecting requested provider or opening listener returns LT_NO3DSOUNDPROVIDER. | [F141](#f141) | [miles](#ob-miles) |
| `A.m_nNumSWVoices` | `InitSoundInfo to m_nMaxSWSamples` | `32` | `u8`<br>cap 128 | Miles init | Set mixer channels after cap. Then min(request,actual channels,128-max3D). | [F141](#f141) | [miles](#ob-miles) |
| `A.m_nNum3DVoices` | `InitSoundInfo to m_nMax3DSamples` | `0` | `u8`<br>cap 128 | Miles init | If provider, minimum of Maximum supported samples, 255, 128 and request. Allocate 3D before software. | [F141](#f141) | [miles](#ob-miles) |
| `A.m_nSampleRate` | `InitSoundInfo to PCM` | `22050` | `u16 Hz`<br>driver accepted | Miles init | Stereo PCM. Bytes/s = Hz times block align. SDK lists 8000,11025,22050,44100. No local whitelist. | [F141](#f141) | [miles](#ob-miles) |
| `A.m_nBitsPerSample` | `InitSoundInfo to PCM` | `16` | `u16 bits`<br>SDK 8 or 16 | Miles init | Block align = (2\*bits) shifted right 3. No local whitelist. | [F141](#f141) | [miles](#ob-miles) |
| `A.m_dwFlags` | `InitSoundInfo to m_bConvert16to8 and reload decision` | `0` | `u32`<br>bits 1 and 2 as masks | Miles reinit | 0x1 requests 16 to 8 conversion. 0x2 preserves existing instances by unload and reload when any exist. Failed unload removes individual entries. | [F141](#f141) | [miles](#ob-miles) |
| `A.m_dwResults` | `InitSoundInfo output` | `reset to 0` | `u32`<br>0x1 reverb | Miles init | Set reverb bit and m_b3DReverb if EAX environment selection != -1. | [F141](#f141) | [miles](#ob-miles) |
| `A.m_nVolume` | `InitSoundInfo to Miles master` | `100` | `u16 then u8`<br>0..100 | init and API | Require valid digital driver. Set byte trunc(volume\*1.27f) under AIL lock. Read master under lock, truncate master\*(100.0f/127.0f) to byte. Invalid getter returns 0. | [F141](#f141) [F146](#f146) [F140](#f140) | [audio](#ob-audio) |
| `A.m_fDistanceFactor` | `CSoundMgr.m_fDistanceFactor` | `1` | `float m/unit`<br>positive only | init then velocity update | Keep existing if &lt;=0. Scale listener velocity by factor/frame time and source velocity by factor. Zero frame delta clears listener velocity. | [F137](#f137) [F141](#f141) [F148](#f148) [F135](#f135) | [miles](#ob-miles) |
| `A.m_fMinStreamTime` | `CSoundMgr.m_fMinStreamTime` | `0.5` | `float seconds`<br>no direct clamp | init then stream setup | For computed half buffer take max(AIL minimum,10240,trunc(bytes/s\*time\*.5)), round down to block alignment. No enforced .2 second minimum here. | [F137](#f137) [F141](#f141) [F136](#f136) | [miles](#ob-miles) |
| `A.m_dwParams` | `ReverbProperties.m_dwParams` | `0x1f init, caller thereafter` | `u32 mask`<br>1 volume, 2 acoustics, 4 reflection, 8 decay, 16 damping | init and API | Setter tests each bit. Getter tests 8 twice for decay and damping. Mask 16 alone leaves caller damping untouched. | [F141](#f141) [F145](#f145) [F139](#f139) | [reverb](#ob-reverb) |
| `A.m_dwAcoustics` | `CSoundMgr.m_dwReverbAcoustics` | `generic` | `enum`<br>>=26 becomes generic (0) | init and API | Apply selected environment if reverb supported and flag present. | [F137](#f137) [F141](#f141) [F145](#f145) [F139](#f139) | [reverb](#ob-reverb) |
| `A.m_fVolume` | `CSoundMgr.m_fReverbVolume` | `0` | `float`<br>0..1 | init and API | Wet level when reverb supported and selected. | [F137](#f137) [F141](#f141) [F145](#f145) [F139](#f139) | [reverb](#ob-reverb) |
| `A.m_fReflectTime` | `CSoundMgr.m_fReverbReflectTime` | `0` | `float seconds`<br>0..5 | init and API | Store clamped reflection delay when selected. This field alone does not set change flag. | [F137](#f137) [F141](#f141) [F145](#f145) [F139](#f139) | [reverb](#ob-reverb) |
| `A.m_fDecayTime` | `CSoundMgr.m_fReverbDecayTime` | `0.1` | `float seconds`<br>0.001..20 | init and API | Store selected decay time with reverb support. | [F137](#f137) [F141](#f141) [F145](#f145) [F139](#f139) | [reverb](#ob-reverb) |
| `A.m_fDamping` | `CSoundMgr.m_fReverbDamping` | `1 ctor, .99 init` | `float`<br>0..2 | init and API | Set damping on supported reverb path. Read back only under decay bit 8. | [F137](#f137) [F141](#f141) [F145](#f145) [F139](#f139) | [reverb](#ob-reverb) |
| `A.AIL_ENABLE_MMX_SUPPORT` | `AIL preference` | `true` | `bool`<br>fixed | SetPreferences | Enable MMX support. | [F144](#f144) | [miles](#ob-miles) |
| `A.DIG_USE_WAVEOUT` | `AIL preference` | `false` | `bool`<br>fixed | SetPreferences | Disable WaveOut preference before opening driver. | [F144](#f144) | [miles](#ob-miles) |
| `A.DIG_PREFERENCE_33` | `AIL preference 33` | `true` | `bool`<br>fixed | SetPreferences | Set preference slot, semantic effect unresolved. | [F144](#f144) | [miles](#ob-miles) |
| `A.DIG_REVERB_BUFFER_SIZE` | `AIL preference` | `0x40000` | `integer`<br>fixed | SetPreferences | Request reverb buffer size. | [F144](#f144) | [miles](#ob-miles) |
| `A.AIL_LOCK_PROTECTION` | `AIL preference` | `false` | `bool`<br>fixed | SetPreferences | Disable AIL lock protection preference. Preference batch itself remains locked. | [F144](#f144) | [miles](#ob-miles) |
| `A.StreamingThread` | `CSoundMgr thread fields` | `50,0x2800,60000` | `ms, bytes, ms`<br>fixed | Miles init | Sleep interval, stack request and exit timeout. Set highest thread priority. | [F141](#f141) | [miles](#ob-miles) |
| `A.MusicDLL` | `CClientMgr.m_MusicDLLName` | `cdaudio.dll` | `text`<br>null uses default | AppInitMusic | Copy explicit DLL with capacity-1 and terminate. Initialization requires MusicEnable. | [F257](#f257) [F243](#f243) | [music](#ob-music) |
| `A.IMA enabled` | `SMusicMgr.m_bEnabled / g_bMusicPaused` | `true / false` | `bool`<br>valid window | IMA init and pause events | Successful init advertises volume, instrument sets and motifs. Enabled and paused are separate. | [F010](#f010) [F011](#f011) [F012](#f012) | [music](#ob-music) |
| `A.IMA volume` | `CImaMgr master` | `driver supplied` | `u16`<br>no local clamp | volume API | If initialized and manager present forward to master volume. Getter otherwise returns zero. | [F013](#f013) [F009](#f009) [F016](#f016) [F015](#f015) | [music](#ob-music) |

### S · SoftSound settings (17)

This is the separate softsnd.dll interface, with inputs from `recon/drivers/DE/Build/SoftSound/softsound.h` lines 125–145. “Caller” means the interface supplies the value and this driver establishes no universal startup default. The limits here apply only when this driver is selected. See P33.

| Rule and name | Storage | Default | Type and limits | Read when | Effect | Readers | OpenBlood2 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `S.m_nNumStaticVoices` | `CVoiceMgr.m_nStaticSlots` | `caller` | `u16`<br>0..64 | SoftSound init | Allocate static first. Optional per-slot type, otherwise type 0. | [F002](#f002) [F008](#f008) | [soft](#ob-soft) |
| `S.m_nNumDynamicVoices` | `CVoiceMgr.m_nDynamicSlots` | `caller` | `u16`<br>0..64-static | SoftSound init | Reserve remaining capacity after static slots, default type 0. | [F002](#f002) [F008](#f008) | [soft](#ob-soft) |
| `S.m_pStaticVoiceTypes` | `CVoiceSlot type array` | `absent -> 0` | `u8 array`<br>one per static | SoftSound init | Copy per-slot type for static voice selection. | [F002](#f002) [F008](#f008) | [soft](#ob-soft) |
| `S.m_nNumVoiceTypes` | `CVoiceMgr.m_nNumTypes` | `fallback 1` | `u8`<br>count | SoftSound init | Nonzero and priorities supplied selects table. Otherwise one zero-priority type. | [F002](#f002) [F008](#f008) | [soft](#ob-soft) |
| `S.m_pVoiceTypePriorities` | `CVoiceMgr.m_pTypePriorities` | `fallback [0]` | `u8 array`<br>per type | SoftSound init | Copy count entries to prioritize voice allocation. | [F002](#f002) [F008](#f008) | [soft](#ob-soft) |
| `S.m_bEnabled` | `SSoundMgr` | `caller` | `short`<br>switch | voice update | Off or paused takes early path on local, ambient and 3D updates. This field is provided by the caller. | [F007](#f007) [F006](#f006) [F005](#f005) | [soft](#ob-soft) |
| `S.m_nTolerance` | `SSoundMgr` | `caller` | `u16 percent`<br>strict > | voice update | Suppress small control changes. Compare absolute volume difference, pan difference shifted right one and relative frequency percent. Positive master scales 3D volume tolerance with truncation. | [F007](#f007) [F006](#f006) [F005](#f005) | [soft](#ob-soft) |
| `S.m_fDistanceFactor` | `SSoundMgr` | `caller` | `float m/unit`<br>no zero guard | 3D update | Divide 343\*doppler by this factor for velocity conversion when Doppler enabled. | [F005](#f005) | [soft](#ob-soft) |
| `S.m_fRolloffFactor` | `SSoundMgr` | `caller` | `float`<br>interior distances | ambient and 3D update | Scale = 1 inside inner radius, 0 at or beyond outer, otherwise (1-(d-inner)/(outer-inner))\*rolloff. Test inner first. | [F006](#f006) [F005](#f005) | [soft](#ob-soft) |
| `S.m_fDopplerFactor` | `SSoundMgr` | `caller` | `float`<br>zero disables | 3D update | Shift effective frequency with projected source and listener velocities. See driver rule. | [F005](#f005) | [soft](#ob-soft) |
| `S.m_nChannels` | `SSoundMgr to PCM` | `caller` | `u16`<br>driver accepted | SoftSound init | Set primary channel count in exclusive mode. | [F002](#f002) | [soft](#ob-soft) |
| `S.m_nSampleRate` | `SSoundMgr to PCM` | `caller` | `u16 Hz`<br>driver accepted | SoftSound init | Set primary rate and average bytes/s = rate times block align. | [F002](#f002) | [soft](#ob-soft) |
| `S.m_nBitsPerSample` | `SSoundMgr to PCM` | `caller` | `u16 bits`<br>driver accepted | SoftSound init | Align = channels\*bits shifted right 3. | [F002](#f002) | [soft](#ob-soft) |
| `S.m_b8BitOnly` | `SSoundMgr to m_bForce8Bit` | `caller` | `u8`<br>switch | init then buffer load | Force 8-bit path on creation, also requested by option mask 1. ReloadBufferFromWav is NOT_LINKED. | [F002](#f002) [F014](#f014) | [soft](#ob-soft) |
| `S.m_fMinStreamTime` | `SSoundMgr` | `caller` | `float seconds`<br>floor 10240 bytes last | buffer setup | trunc(bytes/s\*time+.5), min with data size then max with 0x2800. Can exceed short data size. | [F004](#f004) | [soft](#ob-soft) |
| `S.SoftSound volume` | `CVoiceMgr.m_fVolume` | `1` | `u16 percent to float`<br>0..100 | API and voice update | >=100 sets 1 else divide by 100. Read back trunc(scale\*100+.5), zero when uninitialized. | [F008](#f008) [F001](#f001) [F003](#f003) | [soft](#ob-soft) |
| `S.StreamingThread` | `CDirectSoundMgrStreamThread` | `50,0x2800,60000,2` | `arguments`<br>fixed | SoftSound init | Initialize threading before voice manager and exclusive DirectSound. Failure aborts. | [F002](#f002) | [soft](#ob-soft) |

## Regression cases

These are predicted observations from the cited rules, with a fresh state unless stated. They were not executed. Compare console text, linked values and consumer output separately.

| Input or event | Expected observation | Rules |
| --- | --- | --- |
| `Query Prediction before any assignment` | No entry to print. The engine already takes the immediate-update path. | P01, P07, E.Prediction |
| `x 0.5; x !; y .5; y !` | x contains 1 and y contains a literal exclamation mark. | P05, P09 |
| `x "a;b"; y 3` | x contains a;b and y contains 3. | P05–P07 |
| `x ""; y 3` | Only the x query survives. Neither variable is assigned. | P05–P07 |
| `x 12abc` | Text stays 12abc and the numeric cache is 12. | P10 |
| `+x 7; -x 7` | The second assignment clears SAVE without a change notification. | P08, P10 |
| `EnableDevice Mouse in autoexec.cfg` | First pass stores a saved entry, second pass runs the handler. | P07, P15 |
| `+x 7 on the process command line` | With no file entry, x is assigned without SAVE. | P16 |
| `Prediction 0.6; Bilinear 0.6` | Prediction truncates to 0 immediately. Under nearest rounding Bilinear becomes 1 on refresh. | P10, P27 |
| `Start renderer without MasterPaletteMode` | The engine global changes from 2 to 0 and console text becomes 0.000000. | P26 |
| `FogEnable 1; FogNearZ 900; FogFarZ 800` | With table fog available reversed endpoints alone do not disable fog. Equal endpoints force the link off and keep the text. | P29 |
| `Change only CoolFog with a valid fog cache` | No forced rewrite of table mode from this change alone. | P29, R.CoolFog |
| `Direct server setter changes an existing value` | Server links refresh. No immediate variable broadcast. A later full world snapshot carries current text. | P11, P23, P24 |
| `Restore a saved variable containing two words` | Unquoted restoration can parse as three tokens and skip the assignment. | P25 |
| `Request reverb mask 8, then mask 16 on a supported manager` | The first read copies decay and damping. The second leaves both fields untouched. | P32, A.m_dwParams |
| `Submit SoundEnable 0 and MaxFPS 5 via the open console` | Audio reconciliation has passed. The cap can already clamp its global to 10 this update while text remains 5. | P35, E.MaxFPS |

## OpenBlood2 divergences

Of 320 rules, **265 missing**, **54 divergent** and **1 equivalent** describe the observed interfaces. The 68 groups below share implementation sites. These counts measure rules, not independent bugs. A missing control can coexist with a working feature. A divergent path implements a related operation with different semantics. Equivalence is restricted to the named operation. The impact ranking is an engineering assessment of likely player exposure, with diagnostics and unproven effects ranked low. No runtime differences were measured.

### Recommended implementation order

1. **Restore startup configuration and command execution.** Combine registry, parse, number, boot, cfg and save. This makes authored settings and overrides take effect in the correct order.
2. **Restore input actions and range bindings.** Include edge-triggered commands and named axis accumulators so existing control files retain their behavior.
3. **Separate client state, server state and the client mirror.** Restore notifications and direct-setter exceptions together so level effects change at the right event.
4. **Sample renderer settings at the original boundaries.** Start with FarZ, fog and filtering. Preserve the client float values, cache invalidation and texture creation timing.
5. **Honor Prediction = 0 for remote objects.** Bypass the fixed interpolation delay on the default path. Keep local player prediction independent.

Paths in this section are relative to `D:/Prog/OpenBlood2`. Each listed ID refers to the native rule above. In each group apply the fix to those exact rows, including their cited handlers or readers. [divergences.tsv](divergences.tsv) expands groups into individual rows with the original witnesses. For missing interfaces the implementation site is the closest relevant entry point inspected. Treat suggestions involving a question mark as provisional. Do not copy unsafe buffer handling or infer behavior for a binding with no identified reader.

### High impact

<a id="ob-registry"></a>

#### registry · missing

**Rules** `P01`, `P12`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter and src/app/frontend.cpp::run_game`

Only game-side name/value services and frontend settings found. No generic client console, shared descriptor links or program registration interface.

**Porting guidance** Port cc_InitState, cc_SetEngineVar, c_InitConsoleCommands and ci_RegisterConsoleProgram. Give each state its own dictionary and expose handles with explicit lifetimes.

<a id="ob-boot"></a>

#### boot · missing

**Rules** `P15`, `P16`

**OpenBlood2** `src/engine/config.cpp::parse_options and read_config`

Long options and data_dir configuration have no two-pass console execution or +name processing.

**Porting guidance** Port CClientMgr::Init sequencing, cm_RunAutoConfig and cm_RunCommandLine after resource mount. Feed the original argument list to both plus passes.

<a id="ob-parse"></a>

#### parse · missing

**Rules** `P04`, `P05`, `P06`, `P07`, `P09`

**OpenBlood2** `src/engine/config.cpp::read_config and src/app/frontend.cpp::run_game`

No console grammar or command dispatcher at either entry. A config assignment uses data_dir=..., so semicolon streams, quoted arguments and ! cannot be exercised.

**Porting guidance** Port cp_GetNextToken, cp_Parse, ConParse::Parse and cc_HandleCommand3 including raw prefix processing and command precedence. Keep LASM routing distinct.

<a id="ob-bind"></a>

#### bind · divergent

**Rules** `P20`, `P21`, `Client.EnableDevice`, `Client.RangeBind`, `Client.Bind`, `Client.Scale`, `Client.RangeScale`, `Client.AddAction`

**OpenBlood2** `src/app/control_bindings.h::load_controls and save_controls, src/app/frontend.cpp::run_game`

controls.cfg is limited to 16 KiB, expects version 1/2 and bind=action source number records. No dynamic AddAction, arbitrary command triggers, range triples or named accumulators. Mouse sensitivity scales by .0025\*(setting/150).

**Porting guidance** Port input_AddAction, input_AddBinding, input_ScaleTrigger, input_ReadInput and input_SaveBindings onto SDL control IDs. Keep existing menu bindings available.

<a id="ob-mirror"></a>

#### mirror · missing

**Rules** `P23`, `P24`

**OpenBlood2** `src/game/local_effects.cpp::LocalEffects::publish, src/server/network.cpp::ServerNetwork::pump and src/client/network_world.cpp::NetworkWorldReceiver::receive`

Local effects read server.variables() directly. The network path has no generic mirrored console snapshot and ordered variable change service. Local direct writes can appear on the next publish even without an original change notification.

**Porting guidance** Port sm_NewVar, sm_VarChange, sm_ConnectClientToWorld console loop and OnConsoleVar. Use a separate client mirror, then let game code choose what to apply locally.

<a id="ob-render"></a>

#### render · missing

**Rules** `P26`, `P27`, `P28`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/app/scene_presenter.cpp::ScenePresenter::record_view`

Typed detail, lighting and view fields are passed directly. No 95-entry create-if-absent table, cached handles, per-scene resampling or binding refresh callback.

**Porting guidance** Port d3d_CreateConsoleVariables, d3d_ReadConsoleVariables and r_InitFrame ordering. Preserve integer rounding and do not write renderer clamps back to console text.

<a id="ob-fog"></a>

#### fog · divergent

**Rules** `P29`, `R.FogEnable`, `R.FogR`, `R.FogG`, `R.FogB`, `R.FogNearZ`, `R.FogFarZ`, `R.SkyFogNearZ`, `R.SkyFogFarZ`

**OpenBlood2** `src/game/local_effects.cpp::LocalEffects::publish, src/client/effect_scene.cpp::gather_scene_effects and src/engine/world_renderer.cpp::WorldRenderer::encode`

Server text drives effects. Enable, color and distances truncate, channels clamp to 0..255, far&lt;=near invalidates fog. Sky requires SkyFog, active color and increasing range. No native state cache or independent renderer override.

**Porting guidance** Port d3d_ReadExtraConsoleVariables and ours_DrawSkyObjects at presentation boundaries. Keep world-property inputs separate and test fractional, equal and reversed ranges plus CoolFog-only changes.

<a id="ob-far"></a>

#### far · divergent

**Rules** `E.FarZ`

**OpenBlood2** `src/game/local_effects.cpp::LocalEffects::publish and src/app/scene_presenter.cpp::ScenePresenter::record_view`

Reads server FarZ, truncates and accepts positive only. Fallback world_default_far is 65536 in src/engine/world_view.h. A supplied world property can hide this fallback.

**Porting guidance** Use cm_Render client float with initial 10000 and separately apply world or game overrides. Test missing and fractional values.

<a id="ob-predict"></a>

#### predict · divergent

**Rules** `E.Prediction`

**OpenBlood2** `src/client/network_client.cpp::NetworkClient::update, src/client/network_clock.h::NetworkClock::interpolation_delay and src/client/network_state.cpp::NetworkWorldReceiver::sample`

Presentation samples at mapped time minus 0.1 s and mixes eligible remote poses, excluding the predicted player. Original engine Prediction=0 applies updates immediately.

**Porting guidance** Default remote objects to direct updates from pd_OnObjectMove and pd_OnObjectRotate. Gate interpolation with Prediction, independent of local player prediction. See servernet.

<a id="ob-audio"></a>

#### audio · divergent

**Rules** `P31`, `E.MusicEnable`, `E.SoundEnable`, `A.m_nVolume`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/engine/audio.cpp::AudioMixer::set_gains`

Menu toggles set gains to zero or volume/50 for sound and volume/100 for music. Changed gain discards queued PCM. This does not implement independent enable transition callbacks or Miles master conversion.

**Porting guidance** Port CClientMgr::Update and AppInitMusic gating. Use ima_Pause and ima_Resume section semantics for IMA, separate output gain from enable and implement CSoundMgr::SetVolume quantization at the legacy API boundary.

<a id="ob-auto"></a>

#### auto · divergent

**Rules** `E.AutoDeactivate`

**OpenBlood2** `src/game/server_activation.cpp::ServerAdapter::SetDeactivationTime and src/engine/objects.cpp::Objects::advance`

Positive deactivation periods set auto_deactivate and expire by object time. No shared AutoDeactivate=0 gate or server change reset.

**Porting guidance** Apply the CServerMgr::PreUpdateObjects gate and sm_ClearAutoDeactivate on command notification. Coordinate with lifecycle.

<a id="ob-sampling"></a>

#### sampling · divergent

**Rules** `R.Bilinear`, `R.FilterOptimized`, `R.MipmapBias`

**OpenBlood2** `src/engine/gpu_registry.cpp::GpuRegistry::sampler`

Clamped requests use point filters, wrap uses linear MIN/MAG and linear mip filtering with anisotropy 8. Retail Bilinear defaults on but uses point mip selection and separate optimized 2D overrides.

**Porting guidance** Mirror d3d_ReadExtraConsoleVariables and d3d_StartOptimized2D/EndOptimized2D with distinct cached samplers and bias. Test text, distant walls and floor detail.

<a id="ob-lightmap"></a>

#### lightmap · divergent

**Rules** `R.LightMap`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/engine/world_renderer.cpp::WorldRenderer::encode`

lightmaps comes from detail >=1. High detail defaults to enabled but no independent LightMap override, legacy fallback sequence or refresh.

**Porting guidance** Use detail as a preset, then apply r_SetPolyFunctions eligibility and overrides per scene.

<a id="ob-number"></a>

#### number · divergent

**Rules** `P10`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter (GetVarValueFloat) and src/game/local_effects.cpp::LocalEffects::publish`

Both use from_chars, require complete finite input, and otherwise return zero. No cached float, inline buffer threshold or engine write-through. For example +2.5 and 12abc should yield 2.5 and 12.

**Porting guidance** Port cc_HandleCommand3 numeric conversion once at mutation and reuse the cached float. Test numeric prefixes, toggles, case changes and repeated assignments.

<a id="ob-direct"></a>

#### direct · divergent

**Rules** `P11`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter (SetGameConVar) and src/game/legacy/server_de.h::SetGameConVar`

Sets map text directly, rejects empty names, names >100 bytes, values >4096 and new keys after 1024. No string interning, descriptor updates, creation notification or RunGameConString counterpart found.

**Porting guidance** Implement cc_SetConsoleVariable separately from cc_HandleCommand3. Preserve the creation-only notification quirk for direct updates, keep safe allocation controls.

<a id="ob-cfg"></a>

#### cfg · divergent

**Rules** `P14`, `P17`, `B.config`

**OpenBlood2** `src/engine/config.cpp::parse_options and read_config, src/engine/resources.cpp::Resources::mount_game`

Config is limited to 64 KiB, trims lines, ignores leading # and accepts data_dir once. --rez requires absolute paths and allows 24. --world and --config are typed options. No legacy file execution.

**Porting guidance** Keep install options separate. Implement cl_FindArg and cc_RunConfigFile for legacy options and autoexec, with the original pass flags and 20 resource slots.

<a id="ob-save"></a>

#### save · missing

**Rules** `P08`, `P18`

**OpenBlood2** `src/game/menu_preferences.cpp::load_menu_preferences and save_menu_preferences, src/app/control_bindings.h::save_controls`

Preferences and controls serialize known settings separately. There is no per-entry SAVE flag, +/- override, console export or ordered input and model hooks.

**Porting guidance** Port cc_SaveConfigFile, input_SaveBindings and SaveModelAdd into a separate compatibility file. Preserve save-bit changes even for identical text.

### Medium impact

<a id="ob-restore"></a>

#### restore · divergent

**Rules** `P25`

**OpenBlood2** `src/game/server_saves.cpp::ServerAdapter::save_objects, restore_image_state and restore_objects, src/engine/save_file.h::save_format`

Same save flag and all-pairs intent. CONS allows 256 pairs of 64/1024 bytes. Restoration assigns map text directly before clock application, preserving multiword values and bypassing dispatch and link changes.

**Porting guidance** Add legacy import semantics from sm_RestoreObjects and restore links before objects. Keep the modern format intact and bound all copies.

<a id="ob-ui"></a>

#### ui · missing

**Rules** `P19`, `P34`, `E.ForceConsole`, `E.NumConsoleLines`, `L.ConsoleFont`, `K.SSFile`

**OpenBlood2** `src/app/frontend.cpp::run_game`

SDL events drive menus, ImGui and gameplay. No matching 0xC0 console, command history, compact overlay or SSFile-controlled F8 path found.

**Porting guidance** Adapt MainWndProc key logic, con_OnKeyPress, con_CycleCommandsBack/Forward and ShowDrawSurface to SDL events and an overlay.

<a id="ob-frame"></a>

#### frame · divergent

**Rules** `P35`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/app/display_options.cpp::DisplayOptions::pace`

Frontend synchronizes typed gains and presentation settings and paces from SDL ticks. No console key dispatch between audio and frame-cap checks.

**Porting guidance** Preserve CClientMgr::Update ordering when introducing the overlay. Test commands changing sound and FPS in the same submission.

<a id="ob-mode"></a>

#### mode · divergent

**Rules** `P37`, `E.ScreenWidth`, `E.ScreenHeight`, `E.BitDepth`, `L.windowed`

**OpenBlood2** `src/game/menu.h::MenuSettings and src/app/display_options.cpp::DisplayOptions::set_window`

Windowed desktop preferences default to fullscreen false and resolution 0/0. Legacy startup requests 640x480x16 and windowed needs atoi==1. Platform preferences are independent of console strings.

**Porting guidance** Build a compatibility mode request from _GetRModeFromConsoleVariables and d3d_Init. Apply at startup or restart with con_ResizeScreen rollback.

<a id="ob-tex"></a>

#### tex · missing

**Rules** `E.MasterPaletteMode`, `R.ColorScale`, `R.MasterPaletteMode`, `R.GroupOffset0`, `R.GroupOffset1`, `R.GroupOffset2`, `R.GroupOffset3`, `R.GroupOffset4`, `R.GroupOffset5`, `R.GroupOffset6`, `R.GroupOffset7`, `R.GroupOffset8`, `R.GroupOffset9`, `R.MipmapOffset`

**OpenBlood2** `src/engine/texture.cpp::read_texture and src/engine/gpu_registry.cpp::GpuRegistry::sampler`

Decodes authored DTX palette and mip chain to RGBA and keeps all levels. No corresponding offset, scale or master-palette control at upload.

**Porting guidance** Apply d3d_CreateAndLoadTexture start-mip rules and d3d_GetPaletteData conversion at upload. Rebuild on rebind and respect the shared MasterPaletteMode entry.

<a id="ob-shadowcount"></a>

#### shadowcount · divergent

**Rules** `R.MaxModelShadows`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/app/scene_presenter.cpp::ScenePresenter::select_shadow_casters`

Combines options.model_shadows with detail >=2 as a boolean. No per-model console budget of one by default, capped at three.

**Porting guidance** Use ours_ModelAuxiliary_28444 as the per-model budget rule after capability checks.

<a id="ob-miles"></a>

#### miles · missing

**Rules** `A.m_sz3DProvider`, `A.m_nNumSWVoices`, `A.m_nNum3DVoices`, `A.m_nSampleRate`, `A.m_nBitsPerSample`, `A.m_dwFlags`, `A.m_dwResults`, `A.m_fDistanceFactor`, `A.m_fMinStreamTime`, `A.AIL_ENABLE_MMX_SUPPORT`, `A.DIG_USE_WAVEOUT`, `A.DIG_PREFERENCE_33`, `A.DIG_REVERB_BUFFER_SIZE`, `A.AIL_LOCK_PROTECTION`, `A.StreamingThread`

**OpenBlood2** `src/engine/audio.cpp::AudioTimeline::play and process_voices, src/engine/audio.h::AudioTimeline`

Fixed 48000 Hz timeline and 128-voice admission with clip-rate conversion. No Miles preference or InitSoundInfo field controlling this behavior identified.

**Porting guidance** Translate observable CSoundMgr::Init budgets, format conversion and SetReverbProperties decisions to software mixing. Keep backend-specific options as metadata unless audible.

<a id="ob-address"></a>

#### address · divergent

**Rules** `E.BindIP`

**OpenBlood2** `src/server/network.cpp::ServerNetwork::listen`

The listener accepts an address argument and passes it to transport and discovery. It does not resolve a mutable BindIP key per native socket setup.

**Porting guidance** Use tcp_SetupLocalSockaddr selection semantics when obtaining the local address at setup.

<a id="ob-anim"></a>

#### anim · missing

**Rules** `E.ModelTransitionMS`

**OpenBlood2** `src/engine/model.cpp::advance_animation`

Advances the animation clock in milliseconds without a live ModelTransitionMS setting.

**Porting guidance** Use trk_ScanToKeyFrame interpolation threshold, strict comparison and carry at animation switches.

<a id="ob-cache"></a>

#### cache · missing

**Rules** `E.CacheFiles`

**OpenBlood2** `src/engine/resources.cpp::Resources::mount_game and Resources::read`

Resource mounting and reads lack the server CacheFiles early-success gate.

**Porting guidance** Port sm_CacheFile dispatch guard separately from ordinary reads.

<a id="ob-cmd"></a>

#### cmd · missing

**Rules** `Client.ListInputDevices`, `Client.quit`, `Client.SSFile`, `Client.Set`, `Client.ListCommands`, `Client.RestartConsole`, `Client.HeapCompact`, `Client.ShowDeviceObjects`, `Client.ShowInputDevices`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/engine/config.cpp::parse_options`

Individual frontend actions exist but the named built-in is not callable through a client command registry.

**Porting guidance** Register the cited con_ handler in client table order, mapping its platform operation to the existing SDL service.

<a id="ob-cool"></a>

#### cool · missing

**Rules** `R.CoolFog`

**OpenBlood2** `src/client/effect_scene.cpp::gather_scene_effects`

World and volume fog feed uniforms but there is no CoolFog setting or corresponding model alpha switch.

**Porting guidance** Implement r_InitFrame and ours_SampleModelFogAlpha alongside the fog cache. Off writes alpha 255.

<a id="ob-display"></a>

#### display · missing

**Rules** `E.NullRender`

**OpenBlood2** `src/engine/config.cpp::parse_options and src/app/frontend.cpp::run_game`

Separate headless benchmark and inspection modes exist. No NullRender key controls the normal client window, focus or renderer callbacks.

**Porting guidance** Carry NullRender through CClientMgr::Init and the verified window and renderer checks. Keep console float and integer tests separate.

<a id="ob-draw"></a>

#### draw · missing

**Rules** `E.ForceClear`, `R.DrawGuns`, `R.FixTJunc`, `R.ShowPVS`, `R.ShowSkySplits`, `R.DrawWorld`, `R.SkyScale`, `R.LockPVS`, `R.DrawEnable`, `R.DrawSky`, `R.DrawAll`, `R.DrawSprites`, `R.DrawPolyGrids`, `R.DrawParticles`, `R.DrawModels`, `R.DrawLineSystems`, `R.ShowSplits`, `R.Wireframe`, `R.DrawFlat`

**OpenBlood2** `src/app/scene_presenter.cpp::ScenePresenter::record_view and src/engine/world_renderer.cpp::WorldRenderer::encode`

No named console gate for this draw or visibility operation. Ordinary scene drawing alone does not provide the toggle.

**Porting guidance** Bind the cited reader at its original stage, preserving queue creation, world and sky order and debug override precedence.

<a id="ob-filter"></a>

#### filter · missing

**Rules** `R.OptimizeSurfaces`, `R.UseDX6Commands`, `R.Dither`

**OpenBlood2** `src/engine/gpu_registry.cpp::GpuRegistry::sampler and src/app/frontend.cpp::run_game`

No corresponding console state. Samplers depend on clamp mode, post-processing uses typed settings. Neither exposes this original toggle or numeric control.

**Porting guidance** Translate the cited state transition at refresh or pass boundaries. Cache by effective state and keep gamma output separate from scene tone mapping.

<a id="ob-fps"></a>

#### fps · divergent

**Rules** `E.MaxFPS`

**OpenBlood2** `src/app/display_options.cpp::DisplayOptions::pace and src/game/menu_preferences.cpp::load_menu_preferences`

Zero also disables pacing. Otherwise accepts 30..1000 in preferences and uses one remaining-nanoseconds SDL_DelayPrecise call. --frames is a run length.

**Porting guidance** Port cm_HandleMaxFPS including clamp, elapsed measurement and 500-iteration cap in compatibility mode.

<a id="ob-gamma"></a>

#### gamma · missing

**Rules** `R.Gamma`

**OpenBlood2** `src/app/frontend.cpp::run_game`

Post-processing includes tonemapping and bloom. No legacy Gamma remap, clamp or color-control cache found.

**Porting guidance** Adapt d3d_ReadExtraConsoleVariables gamma conversion as an optional presentation adjustment.

<a id="ob-hostarg"></a>

#### hostarg · divergent

**Rules** `B.host`

**OpenBlood2** `src/engine/config.cpp::parse_options`

--host requires a world argument and assigns host_world, with validation against --connect and solo options. In StartClient the presence test and world lookup are independent.

**Porting guidance** Map host and world separately in the legacy option reader. Retain the current session validation when composing a typed request.

<a id="ob-input"></a>

#### input · missing

**Rules** `E.InputRate`, `E.JoystickDisable`, `K.Scale`, `K.RangeScale`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/app/control_bindings.h::load_controls`

Uses typed bindings, sensitivity and inversion. No corresponding live DirectInput setting or legacy command hook found.

**Porting guidance** Apply input_ReadInput conditions and scaling around SDL events. Preserve the separate startup input gate.

<a id="ob-life"></a>

#### life · missing

**Rules** `L.alwaysfocused`

**OpenBlood2** `src/game/session.cpp::GameSession::step_impl and src/app/frontend.cpp::run_game`

No alwaysfocused override for the local server inactive flag in these paths.

**Porting guidance** Map the original CClientShell::Update focus condition at the local simulation boundary.

<a id="ob-light"></a>

#### light · missing

**Rules** `E.FullLightScale`, `E.LightTableRes`, `R.Saturate`, `R.LightSaturate`, `R.CloudMapLight`, `R.InvertHack`, `R.Force1Pass`, `R.LightAddPoly`, `R.DynamicLight`, `R.FastLight`, `R.LightModels`, `R.LightmapsOnly`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/engine/world_renderer.cpp::WorldRenderer::encode`

Detail, per-pixel lighting and shading settings are independent. No matching runtime control for this specific light state or pass selection.

**Porting guidance** Port the cited reader condition into the light or draw pass at its listed time. Preserve precedence of debug, flat and lightmap modes.

<a id="ob-model"></a>

#### model · missing

**Rules** `E.LODScale`, `R.TintModels`, `R.EnvMapEnable`, `R.WarbleSpeed`, `R.WarbleScale`, `R.EnvMapAll`, `R.EnvPanSpeed`, `R.EnvScale`, `R.ModelWarble`, `R.ShowFullbriteModels`, `R.TextureModels`, `R.ModelFullbrite`, `R.LodScale`, `R.LodOffset`

**OpenBlood2** `src/app/scene_presenter.cpp::ScenePresenter::record_view and src/app/frontend.cpp::run_game`

No named model control bound to presentation. Detail and per-pixel lighting are distinct settings.

**Porting guidance** Use the cited model reader and preserve its scene, object or pass timing. Keep command vector fields distinct from world property strings.

<a id="ob-modeladd"></a>

#### modeladd · missing

**Rules** `P39`, `Client.ModelAdd`, `Client.ModelDirAdd`, `K.ModelAdd`, `K.ModelDirAdd`

**OpenBlood2** `src/game/original/WorldProperties.cpp::WorldProperties::EngineMessageFn and src/game/local_effects.cpp::LocalEffects::publish`

Game code publishes per-channel server strings from world vectors. The local effects path lacks the matching console command clamp, client storage and scene copy.

**Porting guidance** Port con_ModelAdd and con_ModelDirAdd into client scene parameters via cm_Render, keeping server properties distinct.

<a id="ob-music"></a>

#### music · missing

**Rules** `P36`, `A.MusicDLL`, `A.IMA enabled`, `A.IMA volume`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/engine/audio.cpp::AudioMixer::set_gains`

Music gain exists but no equivalent music DLL selection, SMusicMgr flag set or IMA master-volume interface was found.

**Porting guidance** Adapt AppInitMusic and ima_Init, ima_Pause, ima_Resume and ima_SetVolume to the existing music transport without loading original binaries.

<a id="ob-net"></a>

#### net · missing

**Rules** `E.IP`, `E.SCompressPackets`, `E.SendBandwidth`, `E.ForceRemote`, `E.ConnTroubleCount`, `E.ConnTroubleCount2`, `E.ConnTroubleCount3`, `E.LatencySim`, `E.DropRate`, `E.AckTimeout`, `F.IPQueryTimeout`

**OpenBlood2** `src/server/network.cpp::ServerNetwork::listen, pump and src/client/network_client.cpp::NetworkClient::update`

Network state and transport use explicit arguments and timers. No named engine variable controlling this specific threshold or policy found.

**Porting guidance** Expose the setting at the cited transport or update boundary. Reuse servernet fixtures before changing protocol behavior.

<a id="ob-rate"></a>

#### rate · divergent

**Rules** `E.UpdateRate`

**OpenBlood2** `src/server/network.cpp::ServerNetwork::receive and ServerNetwork::pump, src/server/clock.h::ServerClock::advance, src/client/network_client.cpp::NetworkClient::update`

The server schedules the next snapshot check at current tick plus three, nominally 20 Hz at 60 ticks/s. No client byte controls this interval. Input reports follow their own path.

**Porting guidance** Port the UpdateRate handling in SendUpdateUnGuaranteed and OnClientUpdatePacket. Keep receiver period estimation and server publication separate and honor the in-world timer bypasses.

<a id="ob-rcmd"></a>

#### rcmd · missing

**Rules** `P30`, `Client.RenderCommand`, `Client.RCom`, `Client.RestartRender`, `Client.ResizeScreen`, `Client.EnvMap`, `Client.RebindTextures`, `Client.MasterPalette`, `Client.SoftSky`, `D3D.LISTDEVICES`, `D3D.LISTTEXTUREFORMATS`, `D3D.LISTDEVICECAPS`, `D3D.FREETEXTURES`

**OpenBlood2** `src/app/display_options.cpp::DisplayOptions::set_window and src/app/scene_presenter.cpp::ScenePresenter::record_view`

Frontend can change presentation through typed fields but has no RenderCommand, RCom or legacy restart and resource command path.

**Porting guidance** Expose the cited handler through the client registry and implement d3d_RenderCommand dispatch over SDL GPU resources, including ResizeScreen rollback.

<a id="ob-reverb"></a>

#### reverb · missing

**Rules** `P32`, `A.m_dwParams`, `A.m_dwAcoustics`, `A.m_fVolume`, `A.m_fReflectTime`, `A.m_fDecayTime`, `A.m_fDamping`

**OpenBlood2** `src/engine/audio.cpp::AudioTimeline::play and process_voices, src/engine/audio.h::AudioTimeline`

No listener reverb parameter mask, environment selection or matching readback service was found in the mixer. Gain and pan do not provide the room response or property API.

**Porting guidance** Adapt CSoundMgr::SetReverbProperties and CSoundMgr::GetReverbProperties together. Test separate decay and damping masks before implementing the provider effect.

<a id="ob-rez"></a>

#### rez · divergent

**Rules** `B.rez`

**OpenBlood2** `src/engine/config.cpp::parse_options and src/engine/resources.cpp::Resources::mount_game`

--rez requires an absolute path and allows 24 archives. Legacy -rez collects up to 20 tokens and passes them as resource trees.

**Porting guidance** Provide a legacy argument adapter with StartClient order and bound resolution to the selected game directory.

<a id="ob-serv"></a>

#### serv · missing

**Rules** `P13`, `P22`, `Client.serv`, `Server.Portal`, `Server.ShowGameVars`, `Server.ShowUsedFiles`, `Server.objectinfo`, `Server.DisableWMPhysics`, `Server.SpawnObject`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter and src/server/network.cpp::ServerNetwork::receive`

Server services exist, but no matching local-only string command route, command-status return or server command table found.

**Porting guidance** Port sm_InitConsoleCommands, sm_HandleCommand and the cited handler or wrapper. Keep OnCommandStringPacket local-only.

<a id="ob-serverfps"></a>

#### serverfps · divergent

**Rules** `F.ServerFPS`

**OpenBlood2** `src/server/clock.h::ServerClock::advance and src/game/session.cpp::GameSession::step_impl`

Dedicated 60 Hz fixed step and six-tick catch-up differ from the 30 Hz native target bookkeeping and true-delta update. Neither exposes a ServerFPS descriptor.

**Porting guidance** Follow servernet for CServerMgr::Update. Avoid creating a writable ServerFPS console link.

<a id="ob-shadow"></a>

#### shadow · missing

**Rules** `R.ShadowZRange`, `R.ShadowLodOffset`

**OpenBlood2** `src/app/scene_presenter.cpp::ScenePresenter::select_shadow_casters and src/app/frontend.cpp::run_game`

Shadow selection uses presenter and camera data. No independent legacy depth-bias range or LOD offset setting found.

**Porting guidance** Apply the cited model shadow frame, count or depth rule before generating shadow geometry.

<a id="ob-step"></a>

#### step · missing

**Rules** `Client.UpdateServer`, `K.UpdateServer`

**OpenBlood2** `src/game/session.cpp::GameSession::step_impl`

No separate UpdateServer command gate before calling the local server.

**Porting guidance** Gate local server advancement only, following CClientShell::Update.

<a id="ob-timeout"></a>

#### timeout · divergent

**Rules** `E.AllowTimeout`

**OpenBlood2** `src/server/network.cpp::ServerNetwork::receive and ServerNetwork::pump, src/client/network_client.cpp::NetworkClient::update`

The server uses deadlines by connection phase including 5 and 30 seconds before play, then 15 seconds for joined clients and one-second heartbeats. Expiry uses >=. No live AllowTimeout gate was found.

**Porting guidance** Adapt the CNetMgr::Update receive timer separately from connection establishment and reset it while the gate is disabled.

<a id="ob-triple"></a>

#### triple · missing

**Rules** `R.TripleBuffer`

**OpenBlood2** `src/app/display_options.cpp::DisplayOptions::set_window`

Vsync selects SDL presentation mode. No explicit TripleBuffer back-buffer count or retry setting identified.

**Porting guidance** Retain the request as a preference and use the d3d_InitDevice fallback policy where the backend exposes it.

<a id="ob-world"></a>

#### world · missing

**Rules** `Client.World`, `Client.TimeDemo`, `Server.world`, `Server.PlayDemo`, `Server.timedemo`

**OpenBlood2** `src/game/session.cpp::GameSession::load_request and src/engine/config.cpp::parse_options`

Structured requests prepare and load a world and --world selects a path. No matching World or .rec console dispatcher found.

**Porting guidance** Expose the cited command through the appropriate table. Use con_DoWorldCommand path probes and distinguish sm_PlayDemo timing from ordinary world loading.

<a id="ob-worldarg"></a>

#### worldarg · divergent

**Rules** `B.world`

**OpenBlood2** `src/engine/config.cpp::parse_options and src/game/session.cpp::GameSession::load_request`

--world becomes a typed path. No matching bare or single-dash argument lookup.

**Porting guidance** Map cl_FindArg world to startup selection and keep command-based loading distinct.

### Low impact

<a id="ob-arg"></a>

#### arg · missing

**Rules** `B.noinput`, `B.workingdir`, `B.launch`, `B.DebugStructBanks`, `B.windowtitle`, `B.breakonerror`

**OpenBlood2** `src/engine/config.cpp::parse_options`

No matching legacy startup switch found for this name.

**Porting guidance** Implement cl_FindArg compatibility where needed. Keep unverified application effects separate.

<a id="ob-diag"></a>

#### diag · missing

**Rules** `E.MeasurePackets`, `E.ShowCompression`, `E.STracePackets`, `E.DelimitPackets`, `E.IPDebug`, `E.InputDebug`, `E.DebugLevel`, `E.ShowRunningTime`, `E.LocalDebug`, `E.TransportDebug`, `E.ShowTickCounts`, `E.ShowMemStats`, `E.DebugStrings`, `E.DebugPackets`, `E.DebugNumSounds`, `E.ShowFrameRate`, `E.ShowSphereFindTicks`, `E.ShowClassTicks`, `E.ShowGameTime`, `E.ShowFileAccess`, `E.ShowConnStats`, `E.ShowThruput`, `E.DebugMaxDims`, `E.DebugMaxPos`, `R.ShowTextureUpload`, `R.ShowFillInfo`, `R.ShowTextureCounts`, `R.ModelBoxes`, `R.RenderDebug`, `R.ShowPolyCounts`

**OpenBlood2** `src/engine/logging.cpp::LogSession::start and src/app/frontend.cpp::run_game`

Logging levels and inspector displays do not register this exact diagnostic name or threshold.

**Porting guidance** Expose the named setting and connect the cited diagnostics to the console or existing inspector when relevant.

<a id="ob-force"></a>

#### force · missing

**Rules** `R.MMXRast`, `R.RGBRast`, `R.RefRast`, `L.renderdll`, `L.carddesc`, `L.pixeldouble`, `L.d3dmmx`, `L.d3drgb`, `L.ForceMode`

**OpenBlood2** `src/app/display_options.cpp::DisplayOptions::set_window and src/app/frontend.cpp::run_game`

No console selection by renderdll or carddesc, ForceMode or legacy software rasterizer flag found. Rendering uses SDL GPU presentation.

**Porting guidance** Map _GetRModeFromConsoleVariables and d3d_Init to device selection. For explicit card emulation apply d3d_CheckSpecialCards restrictions instead of inferring them from modern vendors.

<a id="ob-hash"></a>

#### hash · divergent

**Rules** `P02`

**OpenBlood2** `src/game/server_adapter.h::ServerAdapter::variables_ and src/engine/properties.cpp::CaseLess::operator()`

Ordered map with ASCII folding gives matching key equality but sorted traversal and no shared pool of value strings.

**Porting guidance** Use the hs_GetCode_StringNoCase iteration convention for deterministic output and cc_AddString for value identity.

<a id="ob-idle"></a>

#### idle · missing

**Rules** `E.IPDevice`, `E.DoExtraObjectStuff`, `E.DebugSound`, `E.Software`, `E.ShowPing`, `R.Texture4444`, `R.ModelDist1`, `R.ModelDist2`, `R.ModelDist3`, `R.MipmapDist`, `R.ClearScreen`, `R.Force2Pass`, `R.BumpMap`, `R.ShadowLight`, `L.SysMem`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter and src/engine/config.cpp::parse_options`

No corresponding descriptor link identified. A generic game map key alone does not provide the original storage or lookup semantics. No downstream visual difference established.

**Porting guidance** Preserve registration, default and queryability only. Avoid adding effects from the name.

<a id="ob-log"></a>

#### log · divergent

**Rules** `E.ErrorLog`, `E.AlwaysFlushLog`, `E.TraceConsole`, `L.errorlogfile`

**OpenBlood2** `src/engine/logging.cpp::LogSession::start and src/engine/config.cpp::parse_options`

Uses logger level, directory and platform sinks. No matching ErrorLog startup handle, line prefix, per-write enable and flush contract.

**Porting guidance** Port InitErrorLog and PrintToErrorLog as optional sinks with their original open and live checks.

<a id="ob-name"></a>

#### name · missing

**Rules** `E.Name`

**OpenBlood2** `src/engine/config.cpp::parse_options and src/game/server_adapter.cpp::ServerAdapter::ServerAdapter`

--name stores network_name. This typed profile input does not establish a console handle link. No downstream retail use of the linked handle was identified.

**Porting guidance** Bind the entry itself via cc_SetEngineVar. Avoid assuming it renames a network player.

<a id="ob-noop"></a>

#### noop · missing

**Rules** `Client.BlastServer`, `Server.ExhaustMemory`

**OpenBlood2** `src/app/frontend.cpp::run_game and src/game/server_adapter.cpp::ServerAdapter::ServerAdapter`

No reserved command entry. Original handler does nothing but still consumes matching commands.

**Porting guidance** Reserve the name with an empty callback to preserve dispatch precedence.

<a id="ob-pace"></a>

#### pace · missing

**Rules** `E.ClientSleepMS`, `E.HighPriority`

**OpenBlood2** `src/app/display_options.cpp::DisplayOptions::pace and src/app/frontend.cpp::run_game`

No matching client sleep or priority control. FPS pacing acts at the end of the loop.

**Porting guidance** Add the verified CClientMgr::Update delay separately. Keep unverified priority behavior documented only.

<a id="ob-ramps"></a>

#### ramps · missing

**Rules** `P38`, `R.SoftBrightScale`, `R.BrightRamps`

**OpenBlood2** `src/engine/texture.cpp::read_texture`

Embedded palettes expand directly to RGBA. No SoftBrightScale threshold or indexed 32-ramp table found.

**Porting guidance** For a software appearance mode port r_GetPaletteTable and d3d_UpdatePaletteRamps. Validate r_CalcRamps before treating the blue-channel substitution as authoritative.

<a id="ob-soft"></a>

#### soft · missing

**Rules** `P33`, `S.m_nNumStaticVoices`, `S.m_nNumDynamicVoices`, `S.m_pStaticVoiceTypes`, `S.m_nNumVoiceTypes`, `S.m_pVoiceTypePriorities`, `S.m_bEnabled`, `S.m_nTolerance`, `S.m_fDistanceFactor`, `S.m_fRolloffFactor`, `S.m_fDopplerFactor`, `S.m_nChannels`, `S.m_nSampleRate`, `S.m_nBitsPerSample`, `S.m_b8BitOnly`, `S.m_fMinStreamTime`, `S.SoftSound volume`, `S.StreamingThread`

**OpenBlood2** `src/engine/audio.cpp::AudioTimeline::play and process_voices`

Unified software voices use linear distance attenuation, spatial pan and clip-rate increments. No SSoundMgr service or matching separate 64-slot driver interface.

**Porting guidance** Only for SoftSound compatibility, adapt SoundInit, CVoiceMgr::Init and the cited si_ functions. Do not impose this DLL budget on Miles.

<a id="ob-timescale"></a>

#### timescale · missing

**Rules** `E.TimeScale`

**OpenBlood2** `src/game/session.cpp::GameSession::step_impl`

No TimeScale key. Absence of persistent speed scaling agrees with the overwritten native intermediate.

**Porting guidance** Register the variable without multiplying final gameplay time. Preserve the ordering in CServerMgr::Update.

<a id="ob-version"></a>

#### version · missing

**Rules** `L.Version`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter and src/engine/config.cpp::parse_options`

No initial client Version 26.8 variable identified.

**Porting guidance** Submit the same Version assignment at client console creation.

### Equivalent subset

<a id="ob-lookup"></a>

#### lookup · equivalent

**Rules** `P03`

**OpenBlood2** `src/game/server_adapter.cpp::ServerAdapter::ServerAdapter (GetGameConVar, GetVarValueString, GetVarValueFloat) and src/engine/properties.cpp::CaseLess::operator()`

For ordinary populated ASCII keys lookup returns a pointer to the map value, preserves key case and returns null or zero on miss. Numeric conversion is assessed separately.

**Porting guidance** Keep this subset and regression-test mixed case and null handles.

## Function index

Each row identifies a function and its image-relative address. A question mark marks a source-only claim. The matching status applies to each listed image independently. The 32-bit linked addresses in source comments have been expressed as RVAs where appropriate.

| ID | Reconstruction path and function | Image and RVA | Verification |
| --- | --- | --- | --- |
| <a id="f001"></a>F001 | `recon/drivers/DE/Build/SoftSound/softsound.cpp::SoundGetVolume` | `A0x1340` | EXACT_MATCH |
| <a id="f002"></a>F002 | `recon/drivers/DE/Build/SoftSound/softsound.cpp::SoundInit` | `A0x1200` | EXACT_MATCH |
| <a id="f003"></a>F003 | `recon/drivers/DE/Build/SoftSound/softsound.cpp::SoundSetVolume` | `A0x1370` | EXACT_MATCH |
| <a id="f004"></a>F004 | `recon/drivers/DE/Build/SoftSound/sound.cpp::si_CalcStreamBufSize` | `A0x2fa0` | EXACT_MATCH |
| <a id="f005"></a>F005 | `recon/drivers/DE/Build/SoftSound/sound.cpp::si_Update3D` | `A0x27b0` | EXACT_MATCH |
| <a id="f006"></a>F006 | `recon/drivers/DE/Build/SoftSound/sound.cpp::si_UpdateAmbient` | `A0x2410` | EXACT_MATCH |
| <a id="f007"></a>F007 | `recon/drivers/DE/Build/SoftSound/sound.cpp::si_UpdateLocal` | `A0x20d0` | EXACT_MATCH |
| <a id="f008"></a>F008 | `recon/drivers/DE/Build/SoftSound/voicemgr.cpp::CVoiceMgr::Init` | `A0x30f0` | EXACT_MATCH |
| <a id="f009"></a>F009 | `recon/drivers/DE/Build/ima/ima.cpp::ima_GetVolume` | `M0x1960` | EXACT_MATCH |
| <a id="f010"></a>F010 | `recon/drivers/DE/Build/ima/ima.cpp::ima_Init` | `M0x1200` | EXACT_MATCH |
| <a id="f011"></a>F011 | `recon/drivers/DE/Build/ima/ima.cpp::ima_Pause` | `M0x1780` | EXACT_MATCH |
| <a id="f012"></a>F012 | `recon/drivers/DE/Build/ima/ima.cpp::ima_Resume` | `M0x17c0` | EXACT_MATCH |
| <a id="f013"></a>F013 | `recon/drivers/DE/Build/ima/ima.cpp::ima_SetVolume` | `M0x1990` | EXACT_MATCH |
| <a id="f014"></a>F014 | `recon/drivers/DSndMgr/DSNDMGR.CPP::CDirectSoundMgr::CreateBufferFromWav` | `A0xfd90` | EXACT_MATCH |
| <a id="f015"></a>F015 | `recon/drivers/ImaMgr/ImaMgr.cpp::CImaMgr::GetVolume` | `M0x2750` | EXACT_MATCH |
| <a id="f016"></a>F016 | `recon/drivers/ImaMgr/ImaMgr.cpp::CImaMgr::SetVolume` | `M0x2760` | EXACT_MATCH |
| <a id="f017"></a>F017 | `recon/engine/DE/Client/console.cpp::CConCommandBox::CConCommandBox` | `C0x15d80` | EXACT_MATCH |
| <a id="f018"></a>F018 | `recon/engine/DE/Client/console.cpp::CConCommandBox::Draw` | `C0x15dd0` | EXACT_MATCH |
| <a id="f019"></a>F019 | `recon/engine/DE/Client/console.cpp::CConCommandBox::OnKeyPress` | `C0x160e0` | EXACT_MATCH |
| <a id="f020"></a>F020 | `recon/engine/DE/Client/console.cpp::CConsole::CConsole` | `C? (L95-112 only)` | Unverified |
| <a id="f021"></a>F021 | `recon/engine/DE/Client/console.cpp::con_AddCommand` | `C0x16da0` | EXACT_MATCH |
| <a id="f022"></a>F022 | `recon/engine/DE/Client/console.cpp::con_AllocateTextLines` | `C0x16230` | EXACT_MATCH |
| <a id="f023"></a>F023 | `recon/engine/DE/Client/console.cpp::con_CycleCommandsBack` | `C0x16740` | EXACT_MATCH |
| <a id="f024"></a>F024 | `recon/engine/DE/Client/console.cpp::con_CycleCommandsForward` | `C0x16780` | EXACT_MATCH |
| <a id="f025"></a>F025 | `recon/engine/DE/Client/console.cpp::con_DrawSmall` | `C0x16b90` | EXACT_MATCH |
| <a id="f026"></a>F026 | `recon/engine/DE/Client/console.cpp::con_DrawTextLines` | `C0x16a80` | EXACT_MATCH |
| <a id="f027"></a>F027 | `recon/engine/DE/Client/console.cpp::con_Init` | `C0x16350` | EXACT_MATCH |
| <a id="f028"></a>F028 | `recon/engine/DE/Client/console.cpp::con_InitBare` | `C0x16210` | EXACT_MATCH |
| <a id="f029"></a>F029 | `recon/engine/DE/Client/console.cpp::con_InitCommandList` | `C0x166d0` | EXACT_MATCH |
| <a id="f030"></a>F030 | `recon/engine/DE/Client/console.cpp::con_InitFont` | `C0x16460` | EXACT_MATCH |
| <a id="f031"></a>F031 | `recon/engine/DE/Client/console.cpp::con_OnKeyPress` | `C0x16d40` | EXACT_MATCH |
| <a id="f032"></a>F032 | `recon/engine/DE/Client/console.cpp::con_PrintString` | `C0x16bb0` | EXACT_MATCH |
| <a id="f033"></a>F033 | `recon/engine/DE/Client/console.cpp::con_Term` | `C0x16120` | EXACT_MATCH |
| <a id="f034"></a>F034 | `recon/engine/DE/Common/World/de_mainworld.cpp::w_CreateLightTable` | `C0x1b1a0,S0x723c` | EXACT_MATCH |
| <a id="f035"></a>F035 | `recon/engine/DE/Common/World/de_mainworld.cpp::w_LoadWorld` | `C0x195c0,S0x5bab` | EXACT_MATCH |
| <a id="f036"></a>F036 | `recon/engine/DE/MiniServ/S_Net.cpp::InitServerNetHandlers` | `C0x4bac0,S0x1e932` | EXACT_MATCH |
| <a id="f037"></a>F037 | `recon/engine/DE/MiniServ/S_Net.cpp::OnClientUpdatePacket` | `C0x4bc40,S0x1ea01` | EXACT_MATCH |
| <a id="f038"></a>F038 | `recon/engine/DE/MiniServ/S_Net.cpp::OnCommandStringPacket` | `C0x4bf10,S0x1eb56` | EXACT_MATCH |
| <a id="f039"></a>F039 | `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::AddSound` | `C0x57810,S0x27cff` | EXACT_MATCH |
| <a id="f040"></a>F040 | `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Init` | `C0x55330,S0x25ee3` | EXACT_MATCH |
| <a id="f041"></a>F041 | `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::PreUpdateObjects` | `C0x55e40,S0x26845` | EXACT_MATCH |
| <a id="f042"></a>F042 | `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update` | `C0x562c0,S0x26c3b` | EXACT_MATCH |
| <a id="f043"></a>F043 | `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CacheFile` | `C0x586a0,S0x2864e` | EXACT_MATCH |
| <a id="f044"></a>F044 | `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ClearAutoDeactivate` | `C0x580d0,S0x2828c` | EXACT_MATCH |
| <a id="f045"></a>F045 | `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_EndCachingFiles` | `C0x570b0,S0x276ee` | EXACT_MATCH |
| <a id="f046"></a>F046 | `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_PingObjectsFromObject` | `C0x58150,S0x2830a` | EXACT_MATCH |
| <a id="f047"></a>F047 | `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_RemoveAllUnusedSoundTracks` | `C0x57fd0,S0x281da` | EXACT_MATCH |
| <a id="f048"></a>F048 | `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SetPortalFlags` | `S0x283b6` | EXACT_MATCH |
| <a id="f049"></a>F049 | `recon/engine/DE/MiniServ/s_client.cpp::IsClientInTrouble` | `S0x1d31d` | EXACT_MATCH |
| <a id="f050"></a>F050 | `recon/engine/DE/MiniServ/s_client.cpp::UpdateMeasure` | `S0x1c850` | EXACT_MATCH |
| <a id="f051"></a>F051 | `recon/engine/DE/MiniServ/s_client.cpp::sm_ConnectClientToWorld` | `C0x47120,S0x1c481` | EXACT_MATCH |
| <a id="f052"></a>F052 | `recon/engine/DE/MiniServ/s_client.cpp::sm_FlushUpdate` | `S0x1c788` | EXACT_MATCH |
| <a id="f053"></a>F053 | `recon/engine/DE/MiniServ/s_client.cpp::sm_OnNewConnection` | `C0x46230,S0x1babc` | EXACT_MATCH |
| <a id="f054"></a>F054 | `recon/engine/DE/MiniServ/s_client.cpp::sm_TracePacket` | `C0x474e0,S0x1c6b5` | EXACT_MATCH |
| <a id="f055"></a>F055 | `recon/engine/DE/MiniServ/s_client.cpp::sm_UpdateClientInWorld` | `C0x48400,S0x1ccea` | EXACT_MATCH |
| <a id="f056"></a>F056 | `recon/engine/DE/MiniServ/s_record.cpp::sm_PlayDemo` | `C0x4d370,S0x1fb7e` | EXACT_MATCH |
| <a id="f057"></a>F057 | `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetObjectDims` | `C0x4e720,S0x217b4` | EXACT_MATCH |
| <a id="f058"></a>F058 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetGameConVar` | `C0x52150,S0x2448d` | EXACT_MATCH |
| <a id="f059"></a>F059 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetVarValueFloat` | `C0x52170,S0x244a4` | EXACT_MATCH |
| <a id="f060"></a>F060 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetVarValueString` | `C0x52190,S0x244b7` | EXACT_MATCH |
| <a id="f061"></a>F061 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RunGameConString` | `C0x52110,S0x2445a` | EXACT_MATCH |
| <a id="f062"></a>F062 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetDeactivationTime` | `C0x53800,S0x24ea3` | EXACT_MATCH |
| <a id="f063"></a>F063 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetGameConVar` | `C0x52130,S0x24471` | EXACT_MATCH |
| <a id="f064"></a>F064 | `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectState` | `C0x53a40,S0x2500c` | EXACT_MATCH |
| <a id="f065"></a>F065 | `recon/engine/DE/NewNet/DPlayDriver2.cpp::CDPlayDriver2::CDPlayDriver2` | `S0x8e76` | EXACT_MATCH |
| <a id="f066"></a>F066 | `recon/engine/DE/NewNet/DPlayDriver2.cpp::dp2_CreateDriver` | `C0x1ea80,S0x8e5c` | EXACT_MATCH |
| <a id="f067"></a>F067 | `recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::CLocalDriver` | `C0x35620,S0x130c3` | EXACT_MATCH |
| <a id="f068"></a>F068 | `recon/engine/DE/NewNet/LocalDriver.cpp::CLocalDriver::Update` | `C0x35920,S0x13354` | EXACT_MATCH |
| <a id="f069"></a>F069 | `recon/engine/DE/NewNet/NetMgr.cpp::CBaseConn::IsInTrouble` | `C0x3eae0,S0x18691` | EXACT_MATCH |
| <a id="f070"></a>F070 | `recon/engine/DE/NewNet/NetMgr.cpp::CBaseConn::~CBaseConn` | `C0x3e9f0,S0x185e2` | EXACT_MATCH |
| <a id="f071"></a>F071 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::HandleReceivedPacket` | `C0x40710,S0x196c6` | EXACT_MATCH |
| <a id="f072"></a>F072 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::LagOrSend` | `C0x3fc40,S0x190f5` | EXACT_MATCH |
| <a id="f073"></a>F073 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::NetDebugOut` | `C0x41630,S0x1a017` | EXACT_MATCH |
| <a id="f074"></a>F074 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::NetDebugOut2` | `C0x416a0,S0x1a06b` | EXACT_MATCH |
| <a id="f075"></a>F075 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::NewConnectionNotify` | `C0x3ff60,S0x1921e` | EXACT_MATCH |
| <a id="f076"></a>F076 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::ReallySendPacket` | `C0x40290,S0x1933f` | EXACT_MATCH |
| <a id="f077"></a>F077 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SendPacket` | `C0x3f910,S0x18ed1` | EXACT_MATCH |
| <a id="f078"></a>F078 | `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::Update` | `C0x3ef00,S0x18941` | EXACT_MATCH |
| <a id="f079"></a>F079 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::Disconnect` | `C0x659b0,S0x2a700` | EXACT_MATCH |
| <a id="f080"></a>F080 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::GetLocalIpAddress` | `C0x662b0,S0x2ad69` | EXACT_MATCH |
| <a id="f081"></a>F081 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::HostSession` | `C0x65aa0,S0x2a7b8` | EXACT_MATCH |
| <a id="f082"></a>F082 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::Init` | `C0x649d0,S0x29b9b` | EXACT_MATCH |
| <a id="f083"></a>F083 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::JoinSession` | `C0x664d0,S0x2af15` | EXACT_MATCH |
| <a id="f084"></a>F084 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::ReadInternalPacket` | `C0x65bf0,S0x2a8bd` | EXACT_MATCH |
| <a id="f085"></a>F085 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::TCPDriver` | `C0x648b0,S0x29ad0` | EXACT_MATCH |
| <a id="f086"></a>F086 | `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::UpdateQuery` | `C0x651a0,S0x2a0b6` | EXACT_MATCH |
| <a id="f087"></a>F087 | `recon/engine/DE/NewNet/tcpdriver.cpp::tcp_RecvFromSocket` | `C0x64800,S0x29a4b` | EXACT_MATCH |
| <a id="f088"></a>F088 | `recon/engine/DE/NewNet/tcpdriver.cpp::tcp_SetupLocalSockaddr` | `C0x65050,S0x29f9f` | EXACT_MATCH |
| <a id="f089"></a>F089 | `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame` | `C0x11e0,S0x118b` | EXACT_MATCH |
| <a id="f090"></a>F090 | `recon/engine/DE/Shared/engine_vars.cpp::GetEngineVars` | `C0x231e0,S0xaeda` | EXACT_MATCH |
| <a id="f091"></a>F091 | `recon/engine/DE/Shared/engine_vars.cpp::GetNumEngineVars` | `C0x231f0,S0xaee0` | EXACT_MATCH |
| <a id="f092"></a>F092 | `recon/engine/DE/win/dsys_interface.cpp::dsi_ClientSleep` | `C0x222e0` | EXACT_MATCH |
| <a id="f093"></a>F093 | `recon/engine/DE/win/dsys_interface.cpp::dsi_OnReturnError` | `C0x21490` | EXACT_MATCH |
| <a id="f094"></a>F094 | `recon/engine/DE/win/render.cpp::r_GetParameterValueFloat` | `C0x45210` | EXACT_MATCH |
| <a id="f095"></a>F095 | `recon/engine/DE/win/render.cpp::r_InitRender` | `C0x45230` | EXACT_MATCH |
| <a id="f096"></a>F096 | `recon/engine/DE/win/render.cpp::r_InitRenderStruct` | `C0x44e50` | EXACT_MATCH |
| <a id="f097"></a>F097 | `recon/engine/DE/win/render.cpp::r_RunConsoleString` | `C0x45190` | EXACT_MATCH |
| <a id="f098"></a>F098 | `recon/engine/DE/win/render.cpp::r_TermRender` | `C0x45650` | EXACT_MATCH |
| <a id="f099"></a>F099 | `recon/engine/DE/win/server_interface.cpp::MyServerInterface::GetConsoleVar` | `S0x20923` | EXACT_MATCH |
| <a id="f100"></a>F100 | `recon/engine/DE/win/server_interface.cpp::MyServerInterface::GetVarValueFloat` | `S0x20a27` | EXACT_MATCH |
| <a id="f101"></a>F101 | `recon/engine/DE/win/server_interface.cpp::MyServerInterface::GetVarValueString` | `S0x20a74` | EXACT_MATCH |
| <a id="f102"></a>F102 | `recon/engine/DE/win/server_interface.cpp::MyServerInterface::LoadConfigFile` | `S0x20add` | EXACT_MATCH |
| <a id="f103"></a>F103 | `recon/engine/DE/win/server_interface.cpp::MyServerInterface::RunConsoleString` | `S0x208d5` | EXACT_MATCH |
| <a id="f104"></a>F104 | `recon/engine/DE/win/server_interface.cpp::MyServerInterface::SaveConfigFile` | `S0x20b35` | EXACT_MATCH |
| <a id="f105"></a>F105 | `recon/engine/DE/win/stringmgr.cpp::str_FormatString` | `C0x643d0,S0x296f0` | EXACT_MATCH |
| <a id="f106"></a>F106 | `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetSConValueFloat` | `C0x5f00` | EXACT_MATCH |
| <a id="f107"></a>F107 | `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetSConValueString` | `C0x5fb0` | EXACT_MATCH |
| <a id="f108"></a>F108 | `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetServerConVarValueFloat` | `C0x6080` | EXACT_MATCH |
| <a id="f109"></a>F109 | `recon/engine/units/clientde_impl/clientde_impl.cpp::LTClientDE::GetServerConVarValueString` | `C0x60b0` | EXACT_MATCH |
| <a id="f110"></a>F110 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ClearScreen` | `C0x76f0` | EXACT_MATCH |
| <a id="f111"></a>F111 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetConsoleVar` | `C0x451f0` | EXACT_MATCH |
| <a id="f112"></a>F112 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetVarValueFloat` | `C0x8ea0` | EXACT_MATCH |
| <a id="f113"></a>F113 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_GetVarValueString` | `C0x8ec0` | EXACT_MATCH |
| <a id="f114"></a>F114 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_ReadConfigFile` | `C0x7d50` | EXACT_MATCH |
| <a id="f115"></a>F115 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RegisterConsoleProgram` | `C0x8db0` | EXACT_MATCH |
| <a id="f116"></a>F116 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_RunConsoleString` | `C0x9330` | EXACT_MATCH |
| <a id="f117"></a>F117 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_UnregisterConsoleProgram` | `C0x8e20` | EXACT_MATCH |
| <a id="f118"></a>F118 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ci_WriteConfigFile` | `C0x7d70` | EXACT_MATCH |
| <a id="f119"></a>F119 | `recon/engine/units/clientde_impl/clientde_impl.cpp::ctik_ShowTickStatus` | `C0x4a40` | EXACT_MATCH |
| <a id="f120"></a>F120 | `recon/engine/units/defile/de_file.cpp::BaseFileStream::~BaseFileStream` | `S0x5940` | EXACT_MATCH |
| <a id="f121"></a>F121 | `recon/engine/units/defile/de_file.cpp::DosFileStream::Read` | `C0x18e90,S0x59e2` | EXACT_MATCH |
| <a id="f122"></a>F122 | `recon/engine/units/defile/de_file.cpp::RezFileStream::Read` | `C0x18f80,S0x5aad` | EXACT_MATCH |
| <a id="f123"></a>F123 | `recon/engine/units/defile/de_file.cpp::df_Open` | `C0x18c00,S0x543a` | EXACT_MATCH |
| <a id="f124"></a>F124 | `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::DoLoadWorld` | `C0x10db0` | EXACT_MATCH |
| <a id="f125"></a>F125 | `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::SendCommandToServer` | `C0x10c90` | EXACT_MATCH |
| <a id="f126"></a>F126 | `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::SendPacketToServer` | `C0x10cf0` | EXACT_MATCH |
| <a id="f127"></a>F127 | `recon/engine/units/engine_avp2/ClientShell.cpp::CClientShell::Update` | `C0x109b0` | EXACT_MATCH |
| <a id="f128"></a>F128 | `recon/engine/units/engine_avp2/ClientShell.cpp::SetWorldBspTexturePointers` | `C0x11290` | EXACT_MATCH |
| <a id="f129"></a>F129 | `recon/engine/units/engine_avp2/ClientShell.cpp::clienthack_InheritModel` | `C0x116e0` | EXACT_MATCH |
| <a id="f130"></a>F130 | `recon/engine/units/engine_avp2/ClientShell.cpp::cs_MaybeSetMasterPalette` | `C0x10d50` | EXACT_MATCH |
| <a id="f131"></a>F131 | `recon/engine/units/engine_avp2/SoundBuffer.cpp::CSoundBuffer::Init` | `C0x5d930` | EXACT_MATCH |
| <a id="f132"></a>F132 | `recon/engine/units/engine_avp2/SoundBuffer.cpp::CSoundBuffer::Reload` | `C0x5dcb0` | EXACT_MATCH |
| <a id="f133"></a>F133 | `recon/engine/units/engine_avp2/SoundBuffer.cpp::CStreamingSoundBuffer::Init` | `C0x5e170` | EXACT_MATCH |
| <a id="f134"></a>F134 | `recon/engine/units/engine_avp2/SoundBuffer.cpp::CStreamingSoundBuffer::Reload` | `C0x5e4c0` | EXACT_MATCH |
| <a id="f135"></a>F135 | `recon/engine/units/engine_avp2/SoundInstance.cpp::C3DSoundInstance::UpdateOutput` | `C0x60200` | EXACT_MATCH |
| <a id="f136"></a>F136 | `recon/engine/units/engine_avp2/SoundInstance.cpp::CSoundStream::Init` | `C0x5ea70` | EXACT_MATCH |
| <a id="f137"></a>F137 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::CSoundMgr` | `C0x60760` | EXACT_MATCH |
| <a id="f138"></a>F138 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Get3DProviderLists` | `C0x61610` | EXACT_MATCH |
| <a id="f139"></a>F139 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::GetReverbProperties` | `C0x63610` | EXACT_MATCH |
| <a id="f140"></a>F140 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::GetVolume` | `C0x62b60` | EXACT_MATCH |
| <a id="f141"></a>F141 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Init` | `C0x60b30` | EXACT_MATCH |
| <a id="f142"></a>F142 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Pause` | `C0x63360` | EXACT_MATCH |
| <a id="f143"></a>F143 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Resume` | `C0x633b0` | EXACT_MATCH |
| <a id="f144"></a>F144 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::SetPreferences` | `C0x60af0` | EXACT_MATCH |
| <a id="f145"></a>F145 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::SetReverbProperties` | `C0x63400` | EXACT_MATCH |
| <a id="f146"></a>F146 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::SetVolume` | `C0x62a00` | EXACT_MATCH |
| <a id="f147"></a>F147 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Term` | `C0x61350` | EXACT_MATCH |
| <a id="f148"></a>F148 | `recon/engine/units/engine_avp2/SoundMgr.cpp::CSoundMgr::Update` | `C0x621a0` | EXACT_MATCH |
| <a id="f149"></a>F149 | `recon/engine/units/engine_avp2/collision.cpp::CollideWithWorld` | `C0x132d0,S0x294f` | EXACT_MATCH |
| <a id="f150"></a>F150 | `recon/engine/units/engine_avp2/collision.cpp::DoPointCollision` | `C0x130c0` | EXACT_MATCH |
| <a id="f151"></a>F151 | `recon/engine/units/engine_avp2/conparse.cpp::ConParse::Parse` | `C0x15a50,S0x4608` | EXACT_MATCH |
| <a id="f152"></a>F152 | `recon/engine/units/engine_avp2/conparse.cpp::ConParse::ParseFind` | `C0x15a90,S0x4640` | EXACT_MATCH |
| <a id="f153"></a>F153 | `recon/engine/units/engine_avp2/conparse.cpp::cp_GetNextToken` | `C0x15bc0,S0x46ed` | EXACT_MATCH |
| <a id="f154"></a>F154 | `recon/engine/units/engine_avp2/conparse.cpp::cp_Parse` | `C0x15b40,S0x4691` | EXACT_MATCH |
| <a id="f155"></a>F155 | `recon/engine/units/engine_avp2/consolecommands.cpp::SaveModelAdd` | `C0x17b00` | EXACT_MATCH |
| <a id="f156"></a>F156 | `recon/engine/units/engine_avp2/consolecommands.cpp::_AddSoftSkyTexture` | `C0x17a70` | EXACT_MATCH |
| <a id="f157"></a>F157 | `recon/engine/units/engine_avp2/consolecommands.cpp::c_CommandHandler` | `C0x17c90` | EXACT_MATCH |
| <a id="f158"></a>F158 | `recon/engine/units/engine_avp2/consolecommands.cpp::c_InitConsoleCommands` | `C0x17c00` | EXACT_MATCH |
| <a id="f159"></a>F159 | `recon/engine/units/engine_avp2/consolecommands.cpp::c_TermConsoleCommands` | `C0x17c80` | EXACT_MATCH |
| <a id="f160"></a>F160 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_AddAction` | `C0x17600` | EXACT_MATCH |
| <a id="f161"></a>F161 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_Bind` | `C0x17350` | EXACT_MATCH |
| <a id="f162"></a>F162 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_BlastServer` | `C0x4480` | EXACT_MATCH |
| <a id="f163"></a>F163 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_DoWorldCommand` | `C0x17030` | EXACT_MATCH |
| <a id="f164"></a>F164 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_EnableDevice` | `C0x17310` | EXACT_MATCH |
| <a id="f165"></a>F165 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_EnvMap` | `C0x178f0` | EXACT_MATCH |
| <a id="f166"></a>F166 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_HeapCompact` | `C0x17af0` | EXACT_MATCH |
| <a id="f167"></a>F167 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ListCommands` | `C0x17b70` | EXACT_MATCH |
| <a id="f168"></a>F168 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ListInputDevices` | `C0x178d0` | EXACT_MATCH |
| <a id="f169"></a>F169 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_MasterPalette` | `C0x17980` | EXACT_MATCH |
| <a id="f170"></a>F170 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ModelAdd` | `C0x16e00` | EXACT_MATCH |
| <a id="f171"></a>F171 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ModelDirAdd` | `C0x16f00` | EXACT_MATCH |
| <a id="f172"></a>F172 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_Quit` | `C0x178c0` | EXACT_MATCH |
| <a id="f173"></a>F173 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_RangeBind` | `C0x173d0` | EXACT_MATCH |
| <a id="f174"></a>F174 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_RangeScale` | `C0x17500` | EXACT_MATCH |
| <a id="f175"></a>F175 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_RebindTextures` | `C0x17960` | EXACT_MATCH |
| <a id="f176"></a>F176 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_RenderCommand` | `C0x176a0` | EXACT_MATCH |
| <a id="f177"></a>F177 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ResizeScreen` | `C0x17750` | EXACT_MATCH |
| <a id="f178"></a>F178 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_RestartConsole` | `C0x176c0` | EXACT_MATCH |
| <a id="f179"></a>F179 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_RestartRender` | `C0x176d0` | EXACT_MATCH |
| <a id="f180"></a>F180 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_SSFile` | `C0x17640` | EXACT_MATCH |
| <a id="f181"></a>F181 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_Scale` | `C0x17490` | EXACT_MATCH |
| <a id="f182"></a>F182 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ServerCommand` | `C0x17810` | EXACT_MATCH |
| <a id="f183"></a>F183 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_Set` | `C0x17ba0` | EXACT_MATCH |
| <a id="f184"></a>F184 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ShowDeviceObjects` | `C0x17590` | EXACT_MATCH |
| <a id="f185"></a>F185 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_ShowInputDevices` | `C0x175d0` | EXACT_MATCH |
| <a id="f186"></a>F186 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_SoftSky` | `C0x179b0` | EXACT_MATCH |
| <a id="f187"></a>F187 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_TimeDemo` | `C0x171f0` | EXACT_MATCH |
| <a id="f188"></a>F188 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_UpdateServer` | `C0x17680` | EXACT_MATCH |
| <a id="f189"></a>F189 | `recon/engine/units/engine_avp2/consolecommands.cpp::con_World` | `C0x17000` | EXACT_MATCH |
| <a id="f190"></a>F190 | `recon/engine/units/engine_avp2/errorlog.cpp::InitErrorLog` | `C0x23240` | EXACT_MATCH |
| <a id="f191"></a>F191 | `recon/engine/units/engine_avp2/errorlog.cpp::PrintToErrorLog` | `C0x23200` | EXACT_MATCH |
| <a id="f192"></a>F192 | `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreObjects` | `C0x26080,S0xd4b2` | EXACT_MATCH |
| <a id="f193"></a>F193 | `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveObjects` | `C0x25710,S0xcc07` | EXACT_MATCH |
| <a id="f194"></a>F194 | `recon/engine/units/engine_avp2/lttimer.cpp::LTTimer::GetUpdateRate` | `C0x35e20,S0x1378e` | EXACT_MATCH |
| <a id="f195"></a>F195 | `recon/engine/units/engine_avp2/lttimer.cpp::LTTimer::SetUpdateRate` | `C0x35e00,S0x1377a` | EXACT_MATCH |
| <a id="f196"></a>F196 | `recon/engine/units/engine_avp2/lttimer.cpp::LTTimer::Update` | `C0x35e30,S0x13792` | EXACT_MATCH |
| <a id="f197"></a>F197 | `recon/engine/units/engine_avp2/memorywatch.cpp::mw_ShowMemoryWatches` | `C0x35ed0` | EXACT_MATCH |
| <a id="f198"></a>F198 | `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectMove` | `C0x43d50` | EXACT_MATCH |
| <a id="f199"></a>F199 | `recon/engine/units/engine_avp2/predict.cpp::pd_OnObjectRotate` | `C0x43ed0` | EXACT_MATCH |
| <a id="f200"></a>F200 | `recon/engine/units/engine_avp2/predict.cpp::pd_Update` | `C0x44040` | EXACT_MATCH |
| <a id="f201"></a>F201 | `recon/engine/units/engine_avp2/setupobject.cpp::LoadModel` | `C0x58b10` | EXACT_MATCH |
| <a id="f202"></a>F202 | `recon/engine/units/engine_avp2/setupobject.cpp::LoadSprite` | `C0x58970` | EXACT_MATCH |
| <a id="f203"></a>F203 | `recon/engine/units/engine_avp2/shellnet.cpp::CClientShell::InitHandlers` | `C0x59110` | EXACT_MATCH |
| <a id="f204"></a>F204 | `recon/engine/units/engine_avp2/shellnet.cpp::OnConsoleVar` | `C0x5b9f0` | EXACT_MATCH |
| <a id="f205"></a>F205 | `recon/engine/units/engine_avp2/shellnet.cpp::OnUpdatePacket` | `C0x59620` | EXACT_MATCH |
| <a id="f206"></a>F206 | `recon/engine/units/engine_avp2/shellnet.cpp::PrintPacketDebugInfo` | `C0x5a440` | EXACT_MATCH |
| <a id="f207"></a>F207 | `recon/engine/units/engine_avp2/shellnet.cpp::ReadEndPacket` | `C0x5b640` | EXACT_MATCH |
| <a id="f208"></a>F208 | `recon/engine/units/engine_avp2/shellnet.cpp::ReadObjectRemoves` | `C0x5b260` | EXACT_MATCH |
| <a id="f209"></a>F209 | `recon/engine/units/engine_jupiter/client.cpp::MainWndProc` | `C0x3700` | EXACT_MATCH |
| <a id="f210"></a>F210 | `recon/engine/units/engine_jupiter/client.cpp::RunClientApp` | `C?0x3200 (source only)` | Unverified |
| <a id="f211"></a>F211 | `recon/engine/units/engine_jupiter/client.cpp::SetupArgs` | `C0x3d50` | EXACT_MATCH |
| <a id="f212"></a>F212 | `recon/engine/units/engine_jupiter/client.cpp::StartClient` | `C0x3590` | EXACT_MATCH |
| <a id="f213"></a>F213 | `recon/engine/units/engine_jupiter/client.cpp::WinMain` | `C0x3f30` | EXACT_MATCH |
| <a id="f214"></a>F214 | `recon/engine/units/engine_jupiter/client.cpp::cl_FindArg` | `C0x3130` | EXACT_MATCH |
| <a id="f215"></a>F215 | `recon/engine/units/engine_jupiter/client.cpp::cl_FindCommandLineArg` | `C0x31e0` | EXACT_MATCH |
| <a id="f216"></a>F216 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_AddCommand` | `C0x157b0,S0x446d` | EXACT_MATCH |
| <a id="f217"></a>F217 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_AddConsoleVar` | `C0x15410,S0x41ae` | EXACT_MATCH |
| <a id="f218"></a>F218 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_AddString` | `C0x153b0,S0x4166` | EXACT_MATCH |
| <a id="f219"></a>F219 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindCommand` | `C0x15830` | EXACT_MATCH |
| <a id="f220"></a>F220 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindConsoleVar` | `C0x158a0,S0x44cb` | EXACT_MATCH |
| <a id="f221"></a>F221 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindEngineVar` | `C0x15520,S0x4287` | EXACT_MATCH |
| <a id="f222"></a>F222 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_HandleCommand` | `C0x14f90,S0x3e34` | EXACT_MATCH |
| <a id="f223"></a>F223 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_HandleCommand2` | `C0x14fb0,S0x3e47` | EXACT_MATCH |
| <a id="f224"></a>F224 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_HandleCommand3` | `C0x14fd0,S0x3e5e` | EXACT_MATCH |
| <a id="f225"></a>F225 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_InitState` | `C0x15640,S0x4345` | EXACT_MATCH |
| <a id="f226"></a>F226 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_PrintVarDescription` | `C0x15a30,S0x45e9` | EXACT_MATCH |
| <a id="f227"></a>F227 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_RemoveCommand` | `C0x15800,S0x44ac` | EXACT_MATCH |
| <a id="f228"></a>F228 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_RunConfigFile` | `C0x158e0,S0x44f9` | EXACT_MATCH |
| <a id="f229"></a>F229 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_SaveConfigFile` | `C0x15980,S0x4560` | EXACT_MATCH |
| <a id="f230"></a>F230 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_SetConsoleVariable` | `C0x155a0,S0x42c6` | EXACT_MATCH |
| <a id="f231"></a>F231 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_SetEngineVar` | `C0x154c0,S0x4236` | EXACT_MATCH |
| <a id="f232"></a>F232 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_TermState` | `C0x156b0,S0x439f` | EXACT_MATCH |
| <a id="f233"></a>F233 | `recon/engine/units/engine_jupiter/concommand.cpp::cc_UpperStrcmp` | `S0x4125` | EXACT_MATCH |
| <a id="f234"></a>F234 | `recon/engine/units/input_win/input.cpp::input_AddAction` | `C0x2dd20` | EXACT_MATCH |
| <a id="f235"></a>F235 | `recon/engine/units/input_win/input.cpp::input_AddBinding` | `C0x2df80` | EXACT_MATCH |
| <a id="f236"></a>F236 | `recon/engine/units/input_win/input.cpp::input_AddTrigger` | `C0x2e260` | EXACT_MATCH |
| <a id="f237"></a>F237 | `recon/engine/units/input_win/input.cpp::input_ClearBindings` | `C0x2ddd0` | EXACT_MATCH |
| <a id="f238"></a>F238 | `recon/engine/units/input_win/input.cpp::input_ReadInput` | `C0x2cf10` | EXACT_MATCH |
| <a id="f239"></a>F239 | `recon/engine/units/input_win/input.cpp::input_SaveBindings` | `C0x2eba0` | EXACT_MATCH |
| <a id="f240"></a>F240 | `recon/engine/units/input_win/input.cpp::input_ScaleTrigger` | `C0x2e9b0` | EXACT_MATCH |
| <a id="f241"></a>F241 | `recon/engine/units/managers/C_Util.cpp::CClientMgr::SendUpdateUnGuaranteed` | `C0x1600` | EXACT_MATCH |
| <a id="f242"></a>F242 | `recon/engine/units/managers/C_Util.cpp::ShowBadRadius` | `C0x2570` | EXACT_MATCH |
| <a id="f243"></a>F243 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::AppInitMusic` | `C0xea90` | EXACT_MATCH |
| <a id="f244"></a>F244 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::BindSharedTextures` | `C0xec40` | EXACT_MATCH |
| <a id="f245"></a>F245 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Init` | `C0xe0b0` | EXACT_MATCH |
| <a id="f246"></a>F246 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::InitConsole` | `C0xecc0` | EXACT_MATCH |
| <a id="f247"></a>F247 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::PlaySound` | `C0xf1e0` | EXACT_MATCH |
| <a id="f248"></a>F248 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ProcessAllInput` | `C0xf0c0` | EXACT_MATCH |
| <a id="f249"></a>F249 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::ShowDrawSurface` | `C0xf190` | EXACT_MATCH |
| <a id="f250"></a>F250 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::TermClientShellDE` | `C0xe3c0` | EXACT_MATCH |
| <a id="f251"></a>F251 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::Update` | `C0xee20` | EXACT_MATCH |
| <a id="f252"></a>F252 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::UpdateAllSounds` | `C0xf2a0` | EXACT_MATCH |
| <a id="f253"></a>F253 | `recon/engine/units/managers/ClientMgr.cpp::CClientMgr::~CClientMgr` | `C0xf6d0` | EXACT_MATCH |
| <a id="f254"></a>F254 | `recon/engine/units/managers/ClientMgr.cpp::MaybeDrawConsole` | `C0xe090` | EXACT_MATCH |
| <a id="f255"></a>F255 | `recon/engine/units/managers/ClientMgr.cpp::_GetRModeFromConsoleVariables` | `C0xdfd0` | EXACT_MATCH |
| <a id="f256"></a>F256 | `recon/engine/units/managers/ClientMgr.cpp::cm_HandleMaxFPS` | `C0xed30` | EXACT_MATCH |
| <a id="f257"></a>F257 | `recon/engine/units/managers/ClientMgr.cpp::cm_Init` | `C0xf300` | EXACT_MATCH |
| <a id="f258"></a>F258 | `recon/engine/units/managers/ClientMgr.cpp::cm_OnEnterServer` | `C0xf990` | EXACT_MATCH |
| <a id="f259"></a>F259 | `recon/engine/units/managers/ClientMgr.cpp::cm_OnExitServer` | `C0xf9f0` | EXACT_MATCH |
| <a id="f260"></a>F260 | `recon/engine/units/managers/ClientMgr.cpp::cm_RebindTextures` | `C0xfe90` | EXACT_MATCH |
| <a id="f261"></a>F261 | `recon/engine/units/managers/ClientMgr.cpp::cm_Render` | `C0xfb40` | EXACT_MATCH |
| <a id="f262"></a>F262 | `recon/engine/units/managers/ClientMgr.cpp::cm_RunAutoConfig` | `C0xfab0` | EXACT_MATCH |
| <a id="f263"></a>F263 | `recon/engine/units/managers/ClientMgr.cpp::cm_RunCommandLine` | `C0xfa40` | EXACT_MATCH |
| <a id="f264"></a>F264 | `recon/engine/units/managers/ClientMgr.cpp::cm_SaveAutoConfig` | `C0xfae0` | EXACT_MATCH |
| <a id="f265"></a>F265 | `recon/engine/units/managers/ClientMgr.cpp::cm_SetMasterPalette` | `C0x101c0` | EXACT_MATCH |
| <a id="f266"></a>F266 | `recon/engine/units/managers/ClientMgr.cpp::cm_StartRenderFromGlobals` | `C0xfb10` | EXACT_MATCH |
| <a id="f267"></a>F267 | `recon/engine/units/managers/SMoveAbstract.cpp::SMoveAbstract::CheckMaxPos` | `C0x5d760,S0x28d70` | EXACT_MATCH |
| <a id="f268"></a>F268 | `recon/engine/units/managers/s_concommand.cpp::con_DisableWMPhysics` | `C0x49710,S0x1d931` | EXACT_MATCH |
| <a id="f269"></a>F269 | `recon/engine/units/managers/s_concommand.cpp::con_ExhaustMemory` | `C0x20b40,S0x25cdb` | EXACT_MATCH |
| <a id="f270"></a>F270 | `recon/engine/units/managers/s_concommand.cpp::con_ObjectInfo` | `C0x49510,S0x1d788` | EXACT_MATCH |
| <a id="f271"></a>F271 | `recon/engine/units/managers/s_concommand.cpp::con_PlayDemo` | `C0x49470,S0x1d706` | EXACT_MATCH |
| <a id="f272"></a>F272 | `recon/engine/units/managers/s_concommand.cpp::con_Portal` | `C0x49320,S0x1d5f9` | EXACT_MATCH |
| <a id="f273"></a>F273 | `recon/engine/units/managers/s_concommand.cpp::con_ServerWorld` | `C0x49420,S0x1d6c0` | EXACT_MATCH |
| <a id="f274"></a>F274 | `recon/engine/units/managers/s_concommand.cpp::con_ShowGameVars` | `C0x493b0,S0x1d66a` | EXACT_MATCH |
| <a id="f275"></a>F275 | `recon/engine/units/managers/s_concommand.cpp::con_ShowUsedFiles` | `C0x49350,S0x1d621` | EXACT_MATCH |
| <a id="f276"></a>F276 | `recon/engine/units/managers/s_concommand.cpp::con_SpawnObject` | `C0x49750,S0x1d953` | EXACT_MATCH |
| <a id="f277"></a>F277 | `recon/engine/units/managers/s_concommand.cpp::con_TimeDemo` | `C0x494c0,S0x1d747` | EXACT_MATCH |
| <a id="f278"></a>F278 | `recon/engine/units/managers/s_concommand.cpp::sm_HandleCommand` | `C0x499e0,S0x1db8d` | EXACT_MATCH |
| <a id="f279"></a>F279 | `recon/engine/units/managers/s_concommand.cpp::sm_InitConsoleCommands` | `C0x49960,S0x1db18` | EXACT_MATCH |
| <a id="f280"></a>F280 | `recon/engine/units/managers/s_concommand.cpp::sm_NewVar` | `C0x49890,S0x1da66` | EXACT_MATCH |
| <a id="f281"></a>F281 | `recon/engine/units/managers/s_concommand.cpp::sm_VarChange` | `C0x49940,S0x1db08` | EXACT_MATCH |
| <a id="f282"></a>F282 | `recon/libs/dhashtable/dhashtable.cpp::hs_AddElement` | `C0x1e780,S0x8c05` | EXACT_MATCH |
| <a id="f283"></a>F283 | `recon/libs/dhashtable/dhashtable.cpp::hs_CompareKey_StringNoCase` | `C0x1e610,S0x8ae6` | EXACT_MATCH |
| <a id="f284"></a>F284 | `recon/libs/dhashtable/dhashtable.cpp::hs_CreateHashTable` | `C0x1e460,S0x8976` | EXACT_MATCH |
| <a id="f285"></a>F285 | `recon/libs/dhashtable/dhashtable.cpp::hs_FindElement` | `C0x1e8c0,S0x8cf7` | EXACT_MATCH |
| <a id="f286"></a>F286 | `recon/libs/dhashtable/dhashtable.cpp::hs_GetCode_StringNoCase` | `C0x1e540,S0x8a41` | EXACT_MATCH |
| <a id="f287"></a>F287 | `recon/libs/dhashtable/dhashtable.cpp::hs_GetFirstElement` | `C0x1ea00,S0x8df2` | EXACT_MATCH |
| <a id="f288"></a>F288 | `recon/libs/dhashtable/dhashtable.cpp::hs_GetMapEntryIndex` | `C0x1e840,S0x8c90` | EXACT_MATCH |
| <a id="f289"></a>F289 | `recon/libs/dhashtable/dhashtable.cpp::hs_GetNextElement` | `C0x1ea50,S0x8e35` | EXACT_MATCH |
| <a id="f290"></a>F290 | `recon/libs/dhashtable/dhashtable.cpp::hs_SeekToNext` | `C0x1ea20,S0x8e0b` | EXACT_MATCH |
| <a id="f291"></a>F291 | `recon/renderer/common/3d_ops.cpp::d3d_CalcLightAdd` | `D0x12d40,W0x1000` | EXACT_MATCH |
| <a id="f292"></a>F292 | `recon/renderer/common/3d_ops.cpp::ours_SampleModelFogAlpha` | `D0x12e60` | EXACT_MATCH |
| <a id="f293"></a>F293 | `recon/renderer/common/common_draw.cpp::r_InitFrame` | `D0x135c0` | EXACT_MATCH |
| <a id="f294"></a>F294 | `recon/renderer/common/common_draw.cpp::r_InitFrame` | `W?0x1a40 (source only)` | Unverified |
| <a id="f295"></a>F295 | `recon/renderer/common/common_init.cpp::d3d_Init` | `D0x16010` | EXACT_MATCH |
| <a id="f296"></a>F296 | `recon/renderer/common/common_init.cpp::d3d_Init` | `W?0x4580 (source only)` | Unverified |
| <a id="f297"></a>F297 | `recon/renderer/common/common_init.cpp::d3d_IsNullRenderOn` | `D0x15a20,W0x3f30` | EXACT_MATCH |
| <a id="f298"></a>F298 | `recon/renderer/common/common_stuff.cpp::AddDebugMessage` | `D0x164c0,W0x4be0` | EXACT_MATCH |
| <a id="f299"></a>F299 | `recon/renderer/common/common_stuff.cpp::d3d_CreateConsoleVariables` | `D0x16500,W0x4c50` | EXACT_MATCH |
| <a id="f300"></a>F300 | `recon/renderer/common/common_stuff.cpp::d3d_ReadConsoleVariables` | `D0x16590,W0x4ce0` | EXACT_MATCH |
| <a id="f301"></a>F301 | `recon/renderer/common/common_stuff.cpp::d3d_StrUpper` | `D0x16620` | EXACT_MATCH |
| <a id="f302"></a>F302 | `recon/renderer/common/world_visibility.cpp::r_DrawBspPrepass` | `D0x3f820` | EXACT_MATCH |
| <a id="f303"></a>F303 | `recon/renderer/common/world_visibility.cpp::r_TagLeafObjects` | `D0x3f490,W0x24840` | EXACT_MATCH |
| <a id="f304"></a>F304 | `recon/renderer/common/world_visibility.cpp::r_TagVisibleLeaves` | `D0x40720,W0x24c00` | EXACT_MATCH |
| <a id="f305"></a>F305 | `recon/renderer/common/world_visibility.cpp::r_VLTagPolies` | `D0x40340` | EXACT_MATCH |
| <a id="f306"></a>F306 | `recon/renderer/d3d/d3d_clippoly.cpp::d3d_GetPolyVertices` | `D0x8f20` | EXACT_MATCH |
| <a id="f307"></a>F307 | `recon/renderer/d3d/d3d_draw.cpp::d3d_RenderScene` | `D0x19970` | EXACT_MATCH |
| <a id="f308"></a>F308 | `recon/renderer/d3d/d3d_draw.cpp::r_DrawLightAddPoly` | `D0x192b0` | EXACT_MATCH |
| <a id="f309"></a>F309 | `recon/renderer/d3d/d3d_draw.cpp::r_ReallyDrawFlatPoly` | `D0x17dc0` | EXACT_MATCH |
| <a id="f310"></a>F310 | `recon/renderer/d3d/d3d_draw.cpp::r_SetPolyFunctions` | `D0x19110` | EXACT_MATCH |
| <a id="f311"></a>F311 | `recon/renderer/d3d/d3d_drawstate.cpp::d3d_SetTextureStates2D` | `D0x16750` | EXACT_MATCH |
| <a id="f312"></a>F312 | `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::d3d_BuildLightmap` | `D0x361f0` | EXACT_MATCH |
| <a id="f313"></a>F313 | `recon/renderer/d3d/d3d_dynamic_lightmap.cpp::r_InitSaturateTable` | `D0x369d0` | EXACT_MATCH |
| <a id="f314"></a>F314 | `recon/renderer/d3d/d3d_extra_consolevars.cpp::d3d_ReadExtraConsoleVariables` | `D0x1bcf0` | EXACT_MATCH |
| <a id="f315"></a>F315 | `recon/renderer/d3d/d3d_init.cpp::d3d_CheckSpecialCards` | `D0x1cd60` | EXACT_MATCH |
| <a id="f316"></a>F316 | `recon/renderer/d3d/d3d_init.cpp::d3d_GetDeviceCaps` | `D0x1c6e0` | EXACT_MATCH |
| <a id="f317"></a>F317 | `recon/renderer/d3d/d3d_init.cpp::d3d_InitDevice` | `D0x1d210` | EXACT_MATCH |
| <a id="f318"></a>F318 | `recon/renderer/d3d/d3d_init.cpp::d3d_IsConsoleVarString` | `D0x1cd10` | EXACT_MATCH |
| <a id="f319"></a>F319 | `recon/renderer/d3d/d3d_init.cpp::d3d_RenderCommand` | `D0x1cfb0` | EXACT_MATCH |
| <a id="f320"></a>F320 | `recon/renderer/d3d/d3d_init.cpp::d3d_SetDefaultRenderStates` | `D0x1c9e0` | EXACT_MATCH |
| <a id="f321"></a>F321 | `recon/renderer/d3d/d3d_lightadd.cpp::d3d_SetLightAddStates` | `D0x240e0` | EXACT_MATCH |
| <a id="f322"></a>F322 | `recon/renderer/d3d/d3d_lightadd.cpp::d3d_UnsetLightAddStates` | `D0x24130` | EXACT_MATCH |
| <a id="f323"></a>F323 | `recon/renderer/d3d/d3d_line_systems.cpp::d3d_DrawLineSystems` | `D0x24830` | EXACT_MATCH |
| <a id="f324"></a>F324 | `recon/renderer/d3d/d3d_model_backend.cpp::ours_DrawModelMeshes` | `D0x29190` | EXACT_MATCH |
| <a id="f325"></a>F325 | `recon/renderer/d3d/d3d_model_backend.cpp::ours_ModelAuxiliary_28444` | `D0x28440` | EXACT_MATCH |
| <a id="f326"></a>F326 | `recon/renderer/d3d/d3d_model_core.cpp::d3d_DrawModel` | `D0x12670` | EXACT_MATCH |
| <a id="f327"></a>F327 | `recon/renderer/d3d/d3d_model_core.cpp::d3d_ModelInit` | `D0x12c10` | EXACT_MATCH |
| <a id="f328"></a>F328 | `recon/renderer/d3d/d3d_model_core.cpp::ours_DrawModelBody` | `D0x11230` | EXACT_MATCH |
| <a id="f329"></a>F329 | `recon/renderer/d3d/d3d_model_core.cpp::ours_ModulateModelLightFromCloud_010680` | `D0x10680` | EXACT_MATCH |
| <a id="f330"></a>F330 | `recon/renderer/d3d/d3d_model_core.cpp::ours_SetupModelFrameState` | `D0x10840` | EXACT_MATCH |
| <a id="f331"></a>F331 | `recon/renderer/d3d/d3d_model_core.cpp::r_SetupWarbleTable` | `D0x12a60` | EXACT_MATCH |
| <a id="f332"></a>F332 | `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelFallback_01000` | `D0x1000` | EXACT_MATCH |
| <a id="f333"></a>F333 | `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelFallback_026d0` | `D0x26d0` | EXACT_MATCH |
| <a id="f334"></a>F334 | `recon/renderer/d3d/d3d_model_draw.cpp::ours_ModelMeshSubmit_05250` | `D0x5250` | EXACT_MATCH |
| <a id="f335"></a>F335 | `recon/renderer/d3d/d3d_model_shadow_geometry.cpp::ours_ModelShadowGeometry_06d10` | `D0x6d10` | EXACT_MATCH |
| <a id="f336"></a>F336 | `recon/renderer/d3d/d3d_model_shadow_no_clip.cpp::ours_ModelShadowNoClip_08990` | `D0x8990` | EXACT_MATCH |
| <a id="f337"></a>F337 | `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessLineSystem` | `D0x247c0` | EXACT_MATCH |
| <a id="f338"></a>F338 | `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessModel` | `D0x29b80` | EXACT_MATCH |
| <a id="f339"></a>F339 | `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessPolyGrid` | `D0x2a270` | EXACT_MATCH |
| <a id="f340"></a>F340 | `recon/renderer/d3d/d3d_objectqueues.cpp::d3d_ProcessSprite` | `D0x305b0` | EXACT_MATCH |
| <a id="f341"></a>F341 | `recon/renderer/d3d/d3d_optimizedsurface.cpp::d3d_EndOptimized2D` | `D0x1e8c0` | EXACT_MATCH |
| <a id="f342"></a>F342 | `recon/renderer/d3d/d3d_optimizedsurface.cpp::d3d_OptimizeSurface` | `D0x1e3a0` | EXACT_MATCH |
| <a id="f343"></a>F343 | `recon/renderer/d3d/d3d_optimizedsurface.cpp::d3d_StartOptimized2D` | `D0x1e7f0` | EXACT_MATCH |
| <a id="f344"></a>F344 | `recon/renderer/d3d/d3d_particles.cpp::d3d_ProcessParticleSystem` | `D0x29f70` | EXACT_MATCH |
| <a id="f345"></a>F345 | `recon/renderer/d3d/d3d_sky.cpp::r_DrawSky` | `D0x2e280` | EXACT_MATCH |
| <a id="f346"></a>F346 | `recon/renderer/d3d/d3d_sky_objects.cpp::ours_DrawSkyObjects` | `D0x1b9c0` | EXACT_MATCH |
| <a id="f347"></a>F347 | `recon/renderer/d3d/d3d_sky_objects.cpp::ours_DrawSkyWorldPoly` | `D0x1a440` | EXACT_MATCH |
| <a id="f348"></a>F348 | `recon/renderer/d3d/d3d_texture.cpp::d3d_ClearTextureUploadStats` | `D0x21e60` | EXACT_MATCH |
| <a id="f349"></a>F349 | `recon/renderer/d3d/d3d_texture.cpp::d3d_CreateAndLoadTexture` | `D0x20fb0` | EXACT_MATCH |
| <a id="f350"></a>F350 | `recon/renderer/d3d/d3d_texture.cpp::d3d_GetPaletteData` | `D0x1ff40` | EXACT_MATCH |
| <a id="f351"></a>F351 | `recon/renderer/d3d/d3d_texture.cpp::d3d_ShowTextureUploadStats` | `D0x21e80` | EXACT_MATCH |
| <a id="f352"></a>F352 | `recon/renderer/d3d/d3d_world_cached.cpp::r_DrawCachedWorldTextureBatches` | `D0xe2b0` | EXACT_MATCH |
| <a id="f353"></a>F353 | `recon/renderer/d3d/d3d_world_dispatch.cpp::d3d_SetLightmapStageStates` | `D0x3e0a0` | EXACT_MATCH |
| <a id="f354"></a>F354 | `recon/renderer/d3d/d3d_world_gouraud.cpp::r_DrawTexturedGouraudWorldPoly` | `D0x22ae0` | EXACT_MATCH |
| <a id="f355"></a>F355 | `recon/renderer/d3d/d3d_world_light_add.cpp::ours_AddDynamicLightToWorldBsp` | `D0x241d0` | EXACT_MATCH |
| <a id="f356"></a>F356 | `recon/renderer/soft/soft_draw.cpp::d3d_RenderScene` | `W0x23ec0` | EXACT_MATCH |
| <a id="f357"></a>F357 | `recon/renderer/soft/soft_objectqueues.cpp::d3d_ProcessModel` | `W0x15e90` | EXACT_MATCH |
| <a id="f358"></a>F358 | `recon/renderer/soft/soft_objectqueues.cpp::d3d_ProcessPolyGrid` | `W0x1b150` | EXACT_MATCH |
| <a id="f359"></a>F359 | `recon/renderer/soft/soft_objectqueues.cpp::d3d_ProcessSprite` | `W0x21880` | EXACT_MATCH |
| <a id="f360"></a>F360 | `recon/renderer/soft/soft_sky.cpp::r_DrawSky` | `W0x72c0` | EXACT_MATCH |
| <a id="f361"></a>F361 | `recon/renderer/soft/soft_stubs.cpp::d3d_ReadExtraConsoleVariables` | `W0x27c00` | EXACT_MATCH |
| <a id="f362"></a>F362 | `recon/renderer/soft/soft_stubs.cpp::d3d_RenderCommand` | `W0x27c00` | EXACT_MATCH |
| <a id="f363"></a>F363 | `recon/renderer/soft/soft_texture.cpp::d3d_UpdatePaletteRamps` | `W0x25880` | EXACT_MATCH |
| <a id="f364"></a>F364 | `recon/renderer/soft/soft_texture.cpp::r_CalcRamps` | `W?0x25900 (source only)` | Unverified |
| <a id="f365"></a>F365 | `recon/renderer/soft/soft_texture.cpp::r_GetPaletteTable` | `W0x24f20` | EXACT_MATCH |
