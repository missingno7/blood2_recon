# ServerDE as called by Object.lto

**189 call contracts** · 126 table entries, 29 ServerDE virtual methods, 27 inherited CSBase methods, three SDK inline methods, two direct CommonLT/PhysicsLT calls and two operations on the LMessage returned to SoccerObjects. [Ranked OpenBlood2 comparisons](#openblood2-divergences) · [TSV](divergences.tsv)

| First fixes | Player-visible reason |
|---|---|
| [1. CreateObjectProps](#api-createobjectprops) | A spawned actor can read a different type, property value or default before it enters the world. |
| [2. FindObjectsTouchingSphere](#api-findobjectstouchingsphere) | AI and area effects can miss eligible objects and process survivors in a different order. |
| [3. FindNamedObjects](#api-findnamedobjects) | Reversing two named recipients changes which script or trigger acts first. |
| [4. GetPropGeneric](#api-getpropgeneric) | Fractional booleans and partially numeric strings change door, trigger and effect setup. |
| [5. SetObjectFlags](#api-setobjectflags) | A flag write can leave a body asleep or spatially invisible to a subsequent query. |

## Guide

[Identity and lists](#runtime-interface-and-object-identity) · [Properties and console](#properties-parsing-and-console-state) · [Strings and random](#strings-random-numbers-and-diagnostics) · [Scheduling and links](#scheduling-flags-links-and-attachments) · [Spatial queries](#spatial-state-and-queries) · [Models and rendering](#rotations-color-lights-and-models) · [World and saves](#world-resources-and-persistence) · [Audio](#server-audio-handles) · [Clients](#clients-input-and-session) · [Routing](#routing-and-message-ownership) · [Fields](#csbase-field-operations)

## Evidence and scope

The original interface is in `assets/blood2src/AppHeaders/server_de.h` lines 138 onward. The constructor installs a 166-assignment table and creates server-specific CommonLT and PhysicsLT objects. Model operations are direct table entries or a CommonLT forwarding method. This SDK has no separate ModelLT accessor. The two accessor bodies and GetObjectType are inline game-side source evidence. Their citations below prove engine construction or the delegated method. They do not assert standalone SDK method RVAs.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::CreateLTServerDE 0x215b2` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetupServerDE 0x2276e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::~LTServerDE 0x223d1`

Caller paths are relative to `assets/blood2src/`. The census matches member calls in released ObjectDLL sources, Shared code and included engine objects against the SDK declarations, excluding comments and unrelated receivers. Each entry has a call witness from a project-listed file or included engine source. ObjectDLL/ObjectDLL.dsp:517 builds AppHeaders/cpp_engineobjects_de.cpp which includes engineobjects.c at line 15. Inline references to the common type getter are folded into GetObjectType. Slots without game call sites are excluded, including plausible SDK-only methods. This is a source inventory including conditional code. It does not establish that each call survives preprocessing or executes in any one retail configuration.

All cited engine entry bodies and helpers with path and RVA below have **EXACT_MATCH** in `recon/state/Server.dll.tsv`. Hex addresses are Server.dll RVAs. File paths identify the matched translation unit including inline definitions. Symbols and field descriptions follow reconstruction names, including inferred ones. Signatures use the released SDK spellings, showing function pointer slots as calls. No builds, runtime traces or fork execution. Impact and suggested changes are static assessments. See [prior survey](../openblood2-survey/SURVEY.md).

**Shared specifications.** L means [lifecycle](../lifecycle/SPEC.md), M means [movement](../movement/SPEC.md), N means [server and network](../servernet/SPEC.md). The IDs refer to their individual rules. These documents own the callback sequences, solver internals and frame or packet timing referenced below. The per-call rules here specify the entry boundary.

**Non-strict dependencies.** [Semantic audit, Server.dll](../semantic/AUDIT.md#serverdll) records the following exceptions. Bracketed labels identify potential downstream exposure, conditional on actually taking the relevant path. Do not treat computed collision or transformed coordinates as strict merely because their caller is strict.

* **[line]** IntersectLine 0x1134d uses (Z+X)+Y at the second endpoint before plane subtraction. Preserve the ±0.1 tests.
* **[collision]** DoPointCollision 0x279a uses (X+Z)+Y in the non-slide denominator. ClipBoxIntoTree2 0x2ee8 uses (Y+Z)+X for sphere and (Z+Y)+X for start distance. FitIntoPushawayPlanes 0x3503 uses (X+Z)+Y. StairStepCollide2 0x37b0 uses (Y+X)+Z for sphere and (X+Z)+Y for velocity plus offset. AddAndMoveBack 0x36bb and DoInterObjectCollisionResponse 0x3c19 remain non-strict even though the audit found equivalent finite-input sums.
* **[matrix]** When the transform chain reaches MatMul 0x8670 use ((Y+Z)+X)+W for element [0][0]. W=0 for the usual affine case. This caveat does not replace the strict inline matrix operations in impl_common.cpp. Letters denote component products. There is no separate assertion of double-precision or reassociation freedom.

### Coverage check

The other 40 installed slot names have no call witness in this source census. Their absence from the comparison is deliberate.

`GetStaticObject`, `GetNextPoly`, `StartCounter`, `EndCounter`, `RandomScale`, `GetSkyDef`, `RemoveObjectFromSky`, `CompareStrings`, `FindObjectsTouchingCone`, `GetPropFlags`, `GetPropRotation`, `DoesPropExist`, `AttachClient`, `DetachClient`, `SetClientInfoFlags`, `GetClientInfoFlags`, `KickClient`, `RunGameConString`, `GetRotationVectorsFromMatrix`, `UpperStrcmp`, `SetupTransformationMatrix`, `SetupTranslationMatrix`, `SetupTranslationFromMatrix`, `SetupRotationFromMatrix`, `SetupRotationAroundPoint`, `FindAttachment`, `GetBlockingPriority`, `ClipSprite`, `TiltToPlane`, `GetObjectState`, `GetLightColor`, `GetLightRadius`, `GetNextModelNode`, `GetModelNodeName`, `GetModelCommandString`, `GetAttachedModelNodeTransform`, `GetModelLooping`, `GetModelFrameBox`, `GetContainedObjects`, `GetTcpIpAddress`

The sub-interface chain called directly by game code is Common → CreateMessage, Physics → GetFrictionCoefficient and the SDK type wrapper → Common → GetObjectType. Server virtual methods that forward to either interface cite both methods in their entries. C++ inherited message operations use CSBase and LMessageImpl. Engine-internal destinations of EndMessage2 are described with that call.

## Reading a call

* Unless stated, effects occur synchronously, with no direct callback, message or delayed action. Query values are snapshots at the call. A change mark requests downstream replication per [N F08](../servernet/SPEC.md#f08-frame-finish-and-accumulated-changes) and O01–O10. It does not send immediately. Void setters have no return value. The effect described is the game-visible state at that boundary.
* A pointer or reference is required unless explicitly optional or checked. Unchecked NULL, stale, fabricated or wrong-kind handles can fault or access unrelated storage. No uniform error sentinel, bounds repair or liveness check is implied. Preserve diagnostics safely in the fork. Never reproduce unsafe memory access to match an invalid input. A failed checked call leaves outputs unchanged unless stated. No extra value clamp is implied. Units are world units, seconds and radians except where specified.
* From AppHeaders/de_codes.h:149–232, OK=0, ERR=DE_ERROR 1, NW=DE_NOTINWORLD 21, NODE=DE_NODENOTFOUND 59, INVALID=DE_INVALIDPARAMS 60, NF=DE_NOTFOUND 61, NC=LT_NOCHANGE 70, NI=LT_NOTINITIALIZED 73. DBOOL is char, distinct from DRESULT. A false boolean and OK both have numeric value zero. N in buffer expressions is the supplied capacity. strncpy(N−1) pads short input but may omit a terminator. Nonpositive signed capacities are unsafe. Treat overflow of unbounded formatting as outside safe input.
* **P lookup** scans the current server property list head first using case-sensitive strcmp. Missing or wrong type gives NF before output writes, matching type gives OK. No schema conversion except inside GetPropGeneric. In the fork `src/engine/objects.cpp::Objects::property` uses the top context with `src/engine/properties.h::Properties` (CaseLess). Restore exact keys for every P lookup. `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`
* **Dirty flags** require INWORLD or the helper returns 25. An invalid object-map record gives ERR. On first mark when tracking with a world, prepend to the change list. OR flags into the current mask and return OK. Callers here ignore helper failure unless specified. `recon/engine/DE/MiniServ/serverde_impl.cpp::SetObjectChangeFlags 0x1f0ad` (body in recon/engine/include/managers/servermgr_lt1.h:1092).
* **BSP membership** on SetObjectFlags requires a world and either an SFX message or at least one of VISIBLE, SOLID, TOUCH_NOTIFY, RAYHIT, FORCECLIENTUPDATE, GOTHRUWORLD with FORCEOPTIMIZEOBJECT clear. Insert if required and absent, remove otherwise when not required. `recon/engine/DE/MiniServ/S_Object.cpp::sm_UpdateInBspStatus 0x1ed47` · `recon/engine/DE/MiniServ/S_Object.cpp::CanOptimizeObject 0x1ed95`
* **Q conversion** uses x,y,z,spin, s=2/(x²+y²+z²+spin²). With ab denoting a·(b·s) and w=spin, the rows are (1−(yy+zz),xy−wz,xz+wy), (xy+wz,1−(xx+zz),yz−wx), (xz−wy,yz+wx,1−(xx+yy)). Inverse uses trace+1, switching below 0.00001 to the largest diagonal with ties favoring X then Y. Keep the matrix conversion for quaternion sign parity. `recon/engine/units/engine_avp2/de_objects.cpp::quat_ConvertToMatrix 0x8532` · `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix 0xf670` · recon/libs/lt1quat/quat_lt1.h:35–118.
* **F replacement details** apply to both filename methods. Missing model or sprite retries models/default.abc or sprites/default.spr. Both missing gives 22, bad model load can give 24. Nonempty missing skin tries skins/default.dtx without requiring success. Empty input skips skin registration. Reinitialize tracker index 0 with callbacks, or clear sprite clipper to INVALID_HPOLY. On success write object ID, file ID, skin ID or FFFF as words. Send SMSG_CHANGEOBJECTFILENAMES (15) guaranteed to each client with CF_SENTINFO now. Only then remap each valid old attachment socket by name in the new model, leaving unmatched indices unchanged. `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFilenames 0x2580f` · `recon/engine/units/managers/server_extradata.cpp::se_InitModel 0x20058` · `recon/engine/units/managers/server_extradata.cpp::se_InitSprite 0x20187` · `recon/engine/units/managers/server_extradata.cpp::se_LoadModel 0x1feec` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode 0xf39c`
* **B message boundary** applies to all CSBase rows. NULL writer gives INVALID. A successful wrapper usually reports OK even when individual field writes overflow. Packet cursor and length start at 1. Capacity is 1024 normally, 8192 for save/load payloads. Little-endian typed writes need cursor+size strictly below capacity, else set error mask 0x4 without advancing. Raw writes clip at capacity. Typed reads require end below allocation and ≤DataLen, else set mask 0x2 and do not advance. Returned scalar on overrun is indeterminate. After each full FL operation with remaining bytes ≤0, rewind immediately to 1 unless saving mask 0x1 is set. Plain string and NULL nested reads are exceptions. See [N M01](../servernet/SPEC.md#m01-game-message-envelope-and-routing)–M08. OpenBlood2 `src/game/server_messages.cpp::ServerAdapter::append` permits 65536 bytes, rejects oversized writes and mixed typed fields. `ServerAdapter::readable` rewinds on the next non-load read and rejects truncation. These differences count even where valid bytes agree.
* `recon/libs/packet/Packet.cpp::packet_Get 0x1afe6` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveObjectData 0xced6` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreNextObject 0xdedc` · `recon/engine/units/engine_avp2/lmessage.cpp::CheckAutoReset 0x12a8e` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::GetStatus 0x12fa5` · `recon/libs/packet/Packet.cpp::CPacket::WriteRaw 0x1b130`. CPacket templates in recon/libs/packet/packet.h:213–254, exact instantiations in recon/engine/units/engine_avp2/lmessage.cpp::CPacket::ReadType 0x10a79, 0xb548, 0x10ae1, 0x10b4b and WriteType 0x10bb5, 0xb5b5, 0xb649, 0x10c42 in byte, word, dword, float order.
* **R reference lookup** reads a word. FFFF gives NULL. Otherwise ordinary packets require an in-range object-map record of object type. Saving packets scan each type list for the serialization ID, breaking only the inner loop on a hit. Unmatched remains NULL. `recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::ReadObjectFL 0x28aa8` · `recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::WriteObject 0x28b38`

**Change masks.** In recon/engine/DE/MiniServ/serverde_impl.cpp:298–305, CF_ROTATION, CF_FLAGS, CF_SCALE, CF_MODELINFO, CF_RENDERINFO, CF_ATTACHMENTS, CF_SNAPROTATION and CF_SENTINFO are respectively 0x4, 0x8, 0x10, 0x20, 0x40, 0x100, 0x400 and 0x1000. Their producers are cited per call. CF_SENTINFO is a recipient condition for filename changes. A bit number here is zero-based, a mask is the value tested.

**Bit numbers.** The object bits below use AppHeaders/basetypes_de.h:269–377. VISIBLE, SOLID, TOUCH_NOTIFY, RAYHIT, FORCECLIENTUPDATE, GOTHRUWORLD and FORCEOPTIMIZEOBJECT are bits 0, 13, 16, 22, 24, 21 and 28 respectively. Sound masks from AppHeaders/basedefs_de.h:564–576 are LOCAL 0, AMBIENT 1, 3D 2, LOOP 4, ATTACHED 8, GETHANDLE 16, TIME 32, CTRL_VOL 64, REVERB 128, CLIENT 256, TIMESYNC 512, FILESTREAM 1024 and CLIENTLOCAL 2048. Only the listed branch conditions in PlaySound choose track allocation. The remaining flags travel with the request. See [N O11](../servernet/SPEC.md#o11-sound-subrecords-and-range) for transmission.

## Numerical test for the sphere query

The object fields start at radius 1 and +0x64 equal to 1. ChangeObjectDimensions stores length(dims)+0.5 and dot(dims,dims). SetupWorldModelDims instead stores length(dims)+0.1 and the square of that padded radius. These terms must stay separate. With ordinary resized half-extents (1,4,1), query radius 1 and center offset (3,0,0), a visited server object passes 9 < 2·(√18+0.5)+18+1. The fork rejects on X because 3 > 1+1. This is a calculated discriminator, not a recorded game trace.

`recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158` · `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10` · `recon/engine/DE/Shared/MoveObject.cpp::SetupWorldModelDims 0x15c6f` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RecurseAndFindObjectsInSphere 0x23133` · `src/game/server_physics.cpp::ServerAdapter::CollectObjectsTouchingSphere L29`

### Other first-pass regression cases

* Give Spawner a repeated string property. During PRECREATE the last occurrence wins. GetPropReal must return NF without touching the old value, while GetPropGeneric parses its numeric prefix. See [CreateObjectProps](#api-createobjectprops) and [GetPropGeneric](#api-getpropgeneric).
* Register two Key objects under the same name and use the first matching entry as in ObjectDLL/KeyFramer.cpp:164. [FindNamedObjects](#api-findnamedobjects) must place the older registration first. Request removal of that entry and repeat before teardown.
* Change only TOUCH_NOTIFY on a non-SFX object with no other optimization-mask bits. [SetObjectFlags](#api-setobjectflags) must wake it and update membership immediately, without a low-word flag delta. Then repeat the same write and check for no new work.
* Finish a one-byte object message with a byte read and read again. It rewinds. Repeat in saving mode and check for an overrun instead. A final plain string read takes the non-rewinding path. See [ReadFromMessageByte](#api-readfrommessagebyte) and [ReadFromMessageString](#api-readfrommessagestring).
* A timed 0.6-second track starts with 0.9 seconds remaining. [GetSoundDuration](#api-getsoundduration) reports 0.6, while [IsSoundDone](#api-issounddone) must still be false after 0.6 seconds of simulation. A GETHANDLE-only track without timed data must fail the duration query.


## Runtime interface and object identity

<a id="api-common"></a>

### Common

`CommonLT* Common()` · SDK inline · caller `ObjectDLL/SoccerObjects.cpp:339` · [comparison](#ob-common)

Inline server_de.h:150 returns the stored CommonLT pointer. Factory fills the table first, then allocates ServerCommonLT with this manager. No lazy initialization or per-call reference increment.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::CreateLTServerDE 0x215b2` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetupServerDE 0x2276e`

<a id="api-physics"></a>

### Physics

`PhysicsLT* Physics()` · SDK inline · caller `ObjectDLL/PlayerObj.cpp:6435` · [comparison](#ob-physics)

Inline server_de.h:151 returns the stored PhysicsLT pointer, constructed after Common. Both live until server interface destruction, physics deleted first.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::CreateLTServerDE 0x215b2`

<a id="api-getobjecttype"></a>

### GetObjectType

`short GetObjectType(HOBJECT hObj)` · SDK inline · caller `ObjectDLL/GameProjectiles.cpp:2564` · [comparison](#ob-getobjecttype)

Inline server_de.h:666 delegates to `DRESULT CommonLT::GetObjectType(HOBJECT, DDWORD*)`. NULL object gives INVALID and leaves temp unwritten, yet the inline returns short(temp) unconditionally. Otherwise OK and object type narrowed to short.

`recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::GetObjectType 0xea70`

<a id="api-getgameinfo"></a>

### GetGameInfo

`DRESULT GetGameInfo(void **ppData, DDWORD *pLen)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1436` · [comparison](#ob-getgameinfo)

Write borrowed game-info address, then length in bytes, OK even if absent. No copy or ownership change. Shell uses this to select game settings.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetGameInfo 0x22d8c`

<a id="api-getclass"></a>

### GetClass

`HCLASS GetClass(char *pName)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1039` · [comparison](#ob-getclass)

Look up strlen(name) bytes in the raw 50-bucket class hash, excluding NUL. Exact spelling required. Return internal class handle or NULL on miss without faulting the session.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClass 0x22db1` · `recon/engine/DE/MiniServ/ClassMgr.cpp::InitExtraClassData 0x1791`

<a id="api-getobjectclass"></a>

### GetObjectClass

`HCLASS GetObjectClass(HOBJECT hObject)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1041` · [comparison](#ob-getobjectclass)

NULL gives NULL. Otherwise use the class internal entry for the current manager class index. No parent walk.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectClass 0x22e61`

<a id="api-iskindof"></a>

### IsKindOf

`DBOOL IsKindOf(HCLASS hClass, HCLASS hTest)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1041` · [comparison](#ob-iskindof)

Either NULL gives false. Compare class definition identity before each parent step, including self. False at end.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_IsKindOf 0x22eb3`

<a id="api-objecttohandle"></a>

### ObjectToHandle

`HOBJECT ObjectToHandle(LPBASECLASS pObject)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2961` · [comparison](#ob-objecttohandle)

NULL gives NULL, else return the instance's stored m_hObject without a liveness test.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_ObjectToHandle 0x23b94`

<a id="api-handletoobject"></a>

### HandleToObject

`LPBASECLASS HandleToObject(HOBJECT hObject)` · slot · caller `ObjectDLL/AI_Mgr.cpp:912` · [comparison](#ob-handletoobject)

NULL gives NULL, else return sd->m_pObject, including pending objects while storage is live.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_HandleToObject 0x23ba1`

<a id="api-createobject"></a>

### CreateObject

`LPBASECLASS CreateObject(HCLASS hClass, struct ObjectCreateStruct_t *pStruct)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1840` · [comparison](#ob-createobject)

Allocate class, MID_PRECREATE with 0, ignore callback result. Add at ID request 0xffff, return instance on OK, otherwise delete and return NULL. See [L C03](../lifecycle/SPEC.md#c03--runtime-precreate-and-publication), C07–C11.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObject 0x23bb4` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a`

<a id="api-createobjectprops"></a>

### CreateObjectProps

`LPBASECLASS CreateObjectProps(HCLASS hClass, struct ObjectCreateStruct_t *pStruct, char *pszProps)` · slot · caller `ObjectDLL/Spawner.cpp:299` · [comparison](#ob-createobjectprops)

Clear current property head after allocation. NULL text means empty. Parse each nonempty command into PT_STRING, name limited to 79 bytes plus NUL. Join remaining tokens with spaces until cumulative token bytes would exceed 100, excluding separators. The 104-byte value buffer has no independent separator check. Prepend so last duplicate wins. MID_PRECREATE with PRECREATE_STRINGPROP=2.0f ignoring its return, free list and clear globally before add. Same return as CreateObject. See [L C04](../lifecycle/SPEC.md#c04--string-properties-and-scope).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObjectProps 0x23c4f` · `recon/engine/units/engine_avp2/conparse.cpp::cp_Parse 0x4691` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_AddObjectToWorld 0x2736a` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-removeobject"></a>

### RemoveObject

`void RemoveObject(HOBJECT hObject)` · slot · caller `AppHeaders/engineobjects.c:416` · [comparison](#ob-removeobject)

NULL ignored. Enqueue immediately, destruction deferred per [L R01](../lifecycle/SPEC.md#r01--removal-request-and-pending-lifetime)–R04. No synchronous destructor promised.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveObject 0x23e05` · `recon/engine/DE/MiniServ/S_Object.cpp::AddObjectToRemoveList 0x1f677`

<a id="api-getobjectname"></a>

### GetObjectName

`char* GetObjectName(HOBJECT hObject)` · slot · caller `ObjectDLL/AI_Shared.CPP:624` · [comparison](#ob-getobjectname)

Named object returns borrowed hash key. NULL or unnamed returns a shared empty string, never a NULL sentinel.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectName 0x24e67`

<a id="api-getnextobject"></a>

### GetNextObject

`HOBJECT GetNextObject(HOBJECT hObj)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1025` · [comparison](#ob-getnextobject)

NULL starts at head.next. Otherwise take exactly one next link. Head or any inactive bit ends with NULL. No separate pending filter. See [L F02](../lifecycle/SPEC.md#f02--live-active-list-and-insertion-order), M09.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetNextObject 0x24dd6`

<a id="api-getnextinactiveobject"></a>

### GetNextInactiveObject

`HOBJECT GetNextInactiveObject(HOBJECT hObj)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1039` · [comparison](#ob-getnextinactiveobject)

NULL starts at tail. Otherwise take one previous link. Return NULL at sentinel or first active. Includes automatically deactivated entries. See [L M09](../lifecycle/SPEC.md#m09--class-broadcast-and-enumeration).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetNextInactiveObject 0x24e1d`

<a id="api-createobjectlist"></a>

### CreateObjectList

`ObjectList* CreateObjectList()` · slot · caller `ObjectDLL/BloodServerShell.cpp:1022` · [comparison](#ob-createobjectlist)

Allocate list from bank, set first=NULL and count=0. Caller owns list until RelinquishList.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateObjectList 0x22455`

<a id="api-addobjecttolist"></a>

### AddObjectToList

`ObjectLink* AddObjectToList(ObjectList *pList, HOBJECT hObj)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1032` · [comparison](#ob-addobjecttolist)

Allocate and prepend, increment count, return link. Duplicates and NULL object values are stored without validation.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_AddObjectToList 0x2246e`

<a id="api-removeobjectfromlist"></a>

### RemoveObjectFromList

`void RemoveObjectFromList(ObjectList *pList, HOBJECT hObj)` · slot · caller `ObjectDLL/KeyFramer.cpp:420` · [comparison](#ob-removeobjectfromlist)

Traverse head first. Unlink and free only first equal handle, decrement once and return. Miss leaves list alone.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveObjectFromList 0x22494`

<a id="api-relinquishlist"></a>

### RelinquishList

`void RelinquishList(ObjectList *pList)` · slot · caller `AppHeaders/engineobjects.c:791` · [comparison](#ob-relinquishlist)

Free each link from head, then list, never the objects. List pointer required even for empty.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RelinquishList 0x2241b`

<a id="api-findnamedobjects"></a>

### FindNamedObjects

`ObjectList* FindNamedObjects(char *pName)` · slot · caller `ObjectDLL/KeyFramer.cpp:164` · [comparison](#ob-findnamedobjects)

Allocate even for no results. Match raw bytes including NUL, skip GOINGAWAY, include inactive. Prepending reverse hash matches restores oldest insertion first. Empty names are unregistered. See [L M08](../lifecycle/SPEC.md#m08--named-recipient-order).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_FindNamedObjects 0x22ffc` · `recon/libs/dhashtable/dhashtable.cpp::hs_FindElement 0x8cf7` · `recon/libs/dhashtable/dhashtable.cpp::hs_FindNextElement 0x8d61`

<a id="api-findobjectstouchingsphere"></a>

### FindObjectsTouchingSphere

`ObjectList* FindObjectsTouchingSphere(DVector *pPosition, float radius)` · slot · caller `ObjectDLL/GameWeapons.cpp:2206` · [comparison](#ob-findobjectstouchingsphere)

Allocate empty list, set shared center, r² and r+r. Walk fast BSP, skipping nodes with flags & 3. Scan each node until first object without sd. Prepend when distance² < object.radius*(r+r) + object[+0x64] + r². No box, visibility or pending test. Plane d < −r goes side 0, d > r side 1, otherwise 1 then stacked 0 (600 slots). No negative-radius guard. Accumulate profiling time and result count. Return owned list in reverse visit order. See the [numerical test](#numerical-test-for-the-sphere-query) for the two cached radius terms.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_FindObjectsTouchingSphere 0x2309a` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_RecurseAndFindObjectsInSphere 0x23133` · `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10` · `recon/engine/DE/Shared/MoveObject.cpp::SetupWorldModelDims 0x15c6f` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CreateServerData 0x27158`

## Properties, parsing and console state

<a id="api-getpropstring"></a>

### GetPropString

`DRESULT GetPropString(char *pPropName, char *pRet, int maxLen)` · slot · caller `AppHeaders/engineobjects.c:198` · [comparison](#ob-getpropstring)

P lookup, STRING only. Copy N−1 bytes with strncpy, return OK even when truncated. No extra NUL. N=1 writes nothing.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropString 0x237e8` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getpropvector"></a>

### GetPropVector

`DRESULT GetPropVector(char *pPropName, DVector *pRet)` · slot · caller `AppHeaders/engineobjects.c:646` · [comparison](#ob-getpropvector)

P lookup, VECTOR or COLOR. Copy three floats unchanged.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropVector 0x23848` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getpropcolor"></a>

### GetPropColor

`DRESULT GetPropColor(char *pPropName, DVector *pRet)` · slot · caller `ObjectDLL/ClientParticleStreamSFX.cpp:192` · [comparison](#ob-getpropcolor)

Exact alias of GetPropVector. No color normalization or clamping.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropVector 0x23848` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getpropreal"></a>

### GetPropReal

`DRESULT GetPropReal(char *pPropName, float *pRet)` · slot · caller `AppHeaders/engineobjects.c:648` · [comparison](#ob-getpropreal)

P lookup, REAL only. Read raw float, no string conversion.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropReal 0x2387e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getpropbool"></a>

### GetPropBool

`DRESULT GetPropBool(char *pPropName, DBOOL *pRet)` · slot · caller `ObjectDLL/CivilianAI.cpp:108` · [comparison](#ob-getpropbool)

P lookup, BOOL only. Copy stored DBOOL without normalizing.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropBool 0x238c9` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getproplongint"></a>

### GetPropLongInt

`DRESULT GetPropLongInt(char *pPropName, long *pRet)` · slot · caller `AppHeaders/engineobjects.c:233` · [comparison](#ob-getproplongint)

P lookup, LONGINT only. Convert stored float to signed Win32 long by truncation, no saturation.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropLongInt 0x238ec` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getproprotationeuler"></a>

### GetPropRotationEuler

`DRESULT GetPropRotationEuler(char *pPropName, DVector *pAngles)` · slot · caller `ObjectDLL/RotatingDoor.cpp:132` · [comparison](#ob-getproprotationeuler)

P lookup, ROTATION only. Return raw x,y,z Euler radians, without a quaternion round trip. Used by RotatingDoor.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropRotationEuler 0x2394f` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818`

<a id="api-getpropgeneric"></a>

### GetPropGeneric

`DRESULT GetPropGeneric(char *pPropName, GenericProp *pProp)` · slot · caller `ObjectDLL/Door.cpp:195` · [comparison](#ob-getpropgeneric)

P lookup without type restriction. On hit zero vector, first string byte, long, float and bool, set identity rotation. Color is separate and untouched except for VECTOR/COLOR. Numeric conversion writes %f, float, long cast and DBOOL cast, not a nonzero test. REAL/FLAGS/LONGINT use stored float, BOOL converts byte to float. STRING applies atof then sscanf("%f %f %f") to vector (partial success retained), true/false case-insensitively override numeric fields, finally strncpy original text for 200 bytes. VECTOR/COLOR set both triples and "%f %f %f". ROTATION copies Euler vector and builds quaternion, string stays empty. Unknown tag gives NF after defaults. For example a real 0.5 yields float 0.5, long 0 and DBOOL 0.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPropGeneric 0x2397e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_FindProp 0x23818` · `recon/engine/units/dutil/dutil.cpp::du_UpperStrcmp 0xae5d` · `recon/engine/DE/Shared/impl_common.cpp::ic_SetupEuler 0xfa37` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_SetNumProp 0x23b2f`

<a id="api-parse"></a>

### Parse

`int Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1013` · [comparison](#ob-parse)

Set count=0. Skip literal spaces. Opening double quote groups until closing quote or NUL, no escape syntax. Outside quotes semicolon or control ends command after any preceding token. Consume delimiter, set next and return 1 even for empty command. NUL, empty quoted token or 30 tokens returns 0 without writing next. Store at most 80 bytes per token plus NUL and consume excess. Caller supplies storage.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_Parse 0x25a68` · `recon/engine/units/engine_avp2/conparse.cpp::cp_Parse 0x4691` · `recon/engine/units/engine_avp2/conparse.cpp::cp_GetNextToken 0x46ed`

<a id="api-getgameconvar"></a>

### GetGameConVar

`HCONVAR GetGameConVar(char *pName)` · slot · caller `ObjectDLL/CameraObj.cpp:212` · [comparison](#ob-getgameconvar)

Case-insensitive server hash lookup including NUL, return borrowed variable or NULL. No implicit creation.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetGameConVar 0x2448d` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_FindConsoleVar 0x44cb` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_InitState 0x4345`

<a id="api-setgameconvar"></a>

### SetGameConVar

`void SetGameConVar(char *pName, char *pVal)` · slot · caller `ObjectDLL/BloodServerShell.cpp:122` · [comparison](#ob-setgameconvar)

Exit LASM mode, find or add name, intern value. If pointer changes update text and cached float with atof. Apply engine binding every time. NewVar callback on creation if installed, existing edits do not set bChanged. No message from wrapper.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetGameConVar 0x24471` · `recon/engine/units/engine_jupiter/concommand.cpp::cc_SetConsoleVariable 0x42c6`

<a id="api-getvarvaluefloat"></a>

### GetVarValueFloat

`float GetVarValueFloat(HCONVAR hVar)` · slot · caller `ObjectDLL/CameraObj.cpp:212` · [comparison](#ob-getvarvaluefloat)

NULL gives 0. Otherwise return cached atof result, including numeric prefixes.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetVarValueFloat 0x244a4`

<a id="api-getvarvaluestring"></a>

### GetVarValueString

`char* GetVarValueString(HCONVAR hVar)` · slot · caller `ObjectDLL/CameraObj.cpp:317` · [comparison](#ob-getvarvaluestring)

NULL gives NULL. Else return borrowed current text pointer.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetVarValueString 0x244b7`

## Strings, random numbers and diagnostics

<a id="api-createstring"></a>

### CreateString

`HSTRING CreateString(char *pString)` · slot · caller `ObjectDLL/AI_Mgr.cpp:855` · [comparison](#ob-createstring)

NULL gives NULL. Empty returns singleton. Otherwise allocate independent ANSI copy including NUL, refcount 1 and insert in global list.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateString 0x24188` · `recon/engine/DE/win/stringmgr.cpp::str_CreateStringAnsi 0x29811`

<a id="api-copystring"></a>

### CopyString

`HSTRING CopyString(HSTRING hString)` · slot · caller `ObjectDLL/BloodServerShell.cpp:815` · [comparison](#ob-copystring)

NULL gives NULL. Increment reference count and return same handle, including empty.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CopyString 0x2417d` · `recon/engine/DE/win/stringmgr.cpp::str_CopyString 0x29886`

<a id="api-freestring"></a>

### FreeString

`void FreeString(HSTRING hString)` · slot · caller `ObjectDLL/AI_Mgr.cpp:235` · [comparison](#ob-freestring)

Ignore NULL and empty singleton. Decrement others, unlink and free at zero.

`recon/engine/DE/Shared/impl_common.cpp::ic_FreeString 0x108c7` · `recon/engine/DE/win/stringmgr.cpp::str_FreeString 0x29893`

<a id="api-getstringdata"></a>

### GetStringData

`char* GetStringData(HSTRING hString)` · slot · caller `ObjectDLL/AI_Mgr.cpp:994` · [comparison](#ob-getstringdata)

NULL gives NULL. Return borrowed byte pointer until final release.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetStringData 0x241b3` · `recon/engine/DE/win/stringmgr.cpp::str_GetStringData 0x2990e`

<a id="api-comparestringsupper"></a>

### CompareStringsUpper

`DBOOL CompareStringsUpper(HSTRING hString1, HSTRING hString2)` · slot · caller `ObjectDLL/ClientExplosionSFX.cpp:396` · [comparison](#ob-comparestringsupper)

False if either NULL, otherwise CRT case-insensitive equality.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CompareStringsUpper 0x241a3` · `recon/engine/DE/win/stringmgr.cpp::str_CompareStringsUpper 0x298e6`

<a id="api-formatstring"></a>

### FormatString

`HSTRING FormatString(int messageCode, ...)` · slot · caller `ObjectDLL/GameInvItems.cpp:55` · [comparison](#ob-formatstring)

Without server resource module return NULL. LoadString into 5000 bytes, FormatMessage from template with varargs and allocated output. Return NULL on either failure. Copy result into HSTRING then free temporary.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_FormatString 0x24125` · `recon/engine/DE/win/stringmgr.cpp::str_FormatString 0x296f0` · `recon/engine/DE/win/stringmgr.cpp::str_CreateString 0x29791`

<a id="api-random"></a>

### Random

`DFLOAT Random(DFLOAT min, DFLOAT max)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2067` · [comparison](#ob-random)

Consume one CRT rand. Store float u=rand()/32767.0f then min+(max−min)*u, inclusive endpoints. Reversed or equal bounds still consume. World start seeds CRT with 543 then asks shell to seed.

`recon/engine/DE/Shared/impl_common.cpp::ic_Random 0x10a55` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`

<a id="api-intrandom"></a>

### IntRandom

`int IntRandom(int min, int max)` · slot · caller `ObjectDLL/AI_Mgr.cpp:927` · [comparison](#ob-intrandom)

One CRT rand modulo (max−min+1), plus min. Inclusive, modulo bias, no swaps. Zero divisor invalid and signed overflow unsafe. Same stream as Random.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_IntRandom 0x23f6e` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859`

<a id="api-bprint"></a>

### BPrint

`void BPrint(char *pMsg, ...)` · slot · caller `ObjectDLL/BloodServerShell.cpp:955` · [comparison](#ob-bprint)

Format variadic text into 500 bytes then BPrint formats again in 500, writes byte 0 then string and broadcasts server message 13 guaranteed to clients with a connection when manager exists.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_BPrint 0x23fa0` · `recon/engine/DE/MiniServ/ServerMgr.cpp::BPrint 0x27f6e` · `recon/engine/DE/MiniServ/S_Net.cpp::SendServerMessage 0x1e0a8`

<a id="api-cprint"></a>

### CPrint

`void CPrint(char *pMsg, ...)` · slot · caller `ObjectDLL/InventoryMgr.cpp:967` · [comparison](#ob-cprint)

Format into 500 bytes then pass result to dsi_PrintToConsole. That sink formats again in 500 bytes and requests yellow (255,255,0), channel 0.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CPrint 0x23fce` · `recon/engine/DE/win/dsys_interface.cpp::dsi_PrintToConsole 0xadd4`

<a id="api-debugout"></a>

### DebugOut

`void DebugOut(char *pMsg, ...)` · slot · caller `ObjectDLL/Destructable.cpp:786` · [comparison](#ob-debugout)

Format into 10000 bytes, OutputDebugString immediately, no gameplay message.

`recon/engine/units/engine_avp2/de_objects.cpp::DebugOut 0x890b`

## Scheduling, flags, links and attachments

<a id="api-gettime"></a>

### GetTime

`DFLOAT GetTime()` · slot · caller `ObjectDLL/AI_Mgr.cpp:1700` · [comparison](#ob-gettime)

Return current manager game time as float seconds. Reads do not advance it. Reset and pause rules [N F05](../servernet/SPEC.md#f05-one-active-step-and-the-server-clock)–F10.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetTime 0x23e1e`

<a id="api-getframetime"></a>

### GetFrameTime

`DFLOAT GetFrameTime()` · slot · caller `ObjectDLL/AI_Mgr.cpp:1468` · [comparison](#ob-getframetime)

Return current stored float frame interval in seconds, including the last value when no step recomputes it. [N F05](../servernet/SPEC.md#f05-one-active-step-and-the-server-clock)–F06.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetFrameTime 0x23e2a`

<a id="api-getserverflags"></a>

### GetServerFlags

`DDWORD GetServerFlags()` · slot · caller `ObjectDLL/AI_Mgr.cpp:6955` · [comparison](#ob-getserverflags)

Return stored flags OR 2 during demo playback and OR 4 while caching. Read only.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetServerFlags 0x23e36`

<a id="api-setserverflags"></a>

### SetServerFlags

`DDWORD SetServerFlags(DDWORD flags)` · slot · caller `ObjectDLL/BloodServerShell.cpp:469` · [comparison](#ob-setserverflags)

Store and return flags & 1 only (pause). Other bits cannot force playback or caching. Step consequences [N F06](../servernet/SPEC.md#f06-pause-and-nonactive-frames).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetServerFlags 0x23e58`

<a id="api-setnextupdate"></a>

### SetNextUpdate

`void SetNextUpdate(HOBJECT hObj, DFLOAT nextUpdate)` · slot · caller `AppHeaders/engineobjects.c:778` · [comparison](#ob-setnextupdate)

NULL ignored. Store float seconds unchanged even if negative. No immediate callback. [L F04](../lifecycle/SPEC.md#f04--one-shot-update-callback)–F05 controls same-frame ordering and disarming.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetNextUpdate 0x24e8d`

<a id="api-setobjectstate"></a>

### SetObjectState

`void SetObjectState(HOBJECT hObj, int state)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2189` · [comparison](#ob-setobjectstate)

NULL ignored. 1 inactive, 2 inactive with touch, 3 auto now only when enabled (ignored otherwise). Other values select active. On bit change relink inactive to tail or active to head. [L F07](../lifecycle/SPEC.md#f07--manual-and-automatic-state).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectState 0x2500c` · `recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectStateFlags 0x1f832`

<a id="api-setdeactivationtime"></a>

### SetDeactivationTime

`void SetDeactivationTime(HOBJECT hObj, DFLOAT fDeactivationTime)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2188` · [comparison](#ob-setdeactivationtime)

NULL ignored. Set both period and remaining seconds verbatim. Wake auto sleepers preserving manual bits. If global auto on and absent from BSP, insert now. [L F08](../lifecycle/SPEC.md#f08--deactivation-countdown-and-resets).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetDeactivationTime 0x24ea3`

<a id="api-pingobjects"></a>

### PingObjects

`void PingObjects(HOBJECT hObj)` · slot · caller `ObjectDLL/PlayerObj.cpp:1853` · [comparison](#ob-pingobjects)

NULL ignored. Requires auto mode, world and source leaf. Visit PVS now, reset positive periods to period + frame time, else raw period, wake auto sleepers. [L F09](../lifecycle/SPEC.md#f09--ping-and-visibility).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_PingObjects 0x24f1a` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_PingObjectsFromObject 0x2830a` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_ActivateObject 0x28367`

<a id="api-getobjectflags"></a>

### GetObjectFlags

`DDWORD GetObjectFlags(HOBJECT hObj)` · slot · caller `AppHeaders/engineobjects.c:684` · [comparison](#ob-getobjectflags)

Return current 32-bit flags or 0 for NULL. Includes engine-written bits.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectFlags 0x24f84`

<a id="api-setobjectflags"></a>

### SetObjectFlags

`void SetObjectFlags(HOBJECT hObj, DDWORD flags)` · slot · caller `ObjectDLL/PlayerObj.cpp:899` · [comparison](#ob-setobjectflags)

NULL or equal does nothing. Wake physics, mark CF_FLAGS if low 16 changed, then replace full word. World model leaving BOXPHYSICS (bit 14) retransforms now. Refresh BSP inclusion last. No direct MID. [M M01](../movement/SPEC.md#m01--server-placement-and-teleport)–M03, [N O03](../servernet/SPEC.md#o03-dirty-producers-and-motion-tolerances). See [BSP membership](#reading-a-call).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFlags 0x24f93` · `recon/engine/DE/MiniServ/S_Object.cpp::sm_UpdateInBspStatus 0x1ed47` · `recon/engine/DE/Shared/MoveObject.cpp::RetransformWorldModel 0x15c43`

<a id="api-getobjectuserflags"></a>

### GetObjectUserFlags

`DDWORD GetObjectUserFlags(HOBJECT hObj)` · slot · caller `ObjectDLL/BaseCharacter.cpp:87` · [comparison](#ob-getobjectuserflags)

Return game user word or 0 on NULL, independent of engine flags.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectUserFlags 0x24d6f`

<a id="api-setobjectuserflags"></a>

### SetObjectUserFlags

`DRESULT SetObjectUserFlags(HOBJECT hObj, DDWORD flags)` · slot · caller `ObjectDLL/BaseCharacter.cpp:85` · [comparison](#ob-setobjectuserflags)

NULL gives ERR. Changed word stored then CF_FLAGS. OK on change or equality.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectUserFlags 0x24d7c`

<a id="api-setnetflags"></a>

### SetNetFlags

`DRESULT SetNetFlags(HOBJECT hObj, DDWORD flags)` · virtual · caller `ObjectDLL/PlayerObj.cpp:606` · [comparison](#ob-setnetflags)

NULL gives INVALID. For nonmodels clear NETFLAG_ANIMUNGUARANTEED (1). Store low 16 bits, OK, no change mark. [N O04](../servernet/SPEC.md#o04-stream-selection-and-record-header)–O06.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetNetFlags 0x21b5a`

<a id="api-createinterobjectlink"></a>

### CreateInterObjectLink

`DRESULT CreateInterObjectLink(HOBJECT hOwner, HOBJECT hLinked)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1309` · [comparison](#ob-createinterobjectlink)

Either NULL gives INVALID. Directed duplicate OK before self test, self ERR. Insert both endpoints for ordinary link. See [L R05](../lifecycle/SPEC.md#r05--ordinary-interlink-identity)–R07 for later MID_LINKBROKEN.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateInterObjectLink 0x24704` · `recon/engine/units/managers/interlink.cpp::CreateInterLink 0x11269`

<a id="api-breakinterobjectlink"></a>

### BreakInterObjectLink

`void BreakInterObjectLink(HOBJECT hOwner, HOBJECT hLinked)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1302` · [comparison](#ob-breakinterobjectlink)

Either NULL ignored. Disconnect all matching owner→other ordinary or sound links, excluding container. Silent now. [L R06](../lifecycle/SPEC.md#r06--link-edge-cases-and-explicit-break).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_BreakInterObjectLink 0x2475c` · `recon/engine/units/managers/interlink.cpp::DisconnectLinks 0x110ed`

<a id="api-createattachment"></a>

### CreateAttachment

`DRESULT CreateAttachment(HOBJECT hParent, HOBJECT hChild, char *pNodeName, DVector *pOffset, DRotation *pRotationOffset, HATTACHMENT *pAttachment)` · slot · caller `ObjectDLL/Fanatic.cpp:152` · [comparison](#ob-createattachment)

NULL endpoint INVALID. Model and non-NULL name require node else NODE. Otherwise socket −1. Prepend, optional translation copied only if supplied, NULL rotation gives identity. Allocation ERR. On success parent CF_ATTACHMENTS, optional handle out, OK. [L A01](../lifecycle/SPEC.md#a01--attachment-creation)–A03.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CreateAttachment 0x24781` · `recon/engine/units/objectmgr/objectmgr.cpp::om_CreateAttachment 0x1addb` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode 0xf39c`

<a id="api-removeattachment"></a>

### RemoveAttachment

`DRESULT RemoveAttachment(HATTACHMENT hAttachment)` · slot · caller `ObjectDLL/Fanatic.cpp:157` · [comparison](#ob-removeattachment)

NULL INVALID, missing parent ERR, unlink failure NF. Success marks parent CF_ATTACHMENTS and returns OK. No manual removal message. [L A02](../lifecycle/SPEC.md#a02--find-and-manual-detach), A05.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RemoveAttachment 0x2487a` · `recon/engine/units/objectmgr/objectmgr.cpp::om_RemoveAttachment 0x1ae6e`

## Spatial state and queries

<a id="api-getworldobject"></a>

### GetWorldObject

`HOBJECT GetWorldObject()` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1818` · [comparison](#ob-getworldobject)

PhysicsLT writes manager world object, OK even if NULL. Wrapper returns handle or NULL. World collision identity for AI.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetWorldObject 0x21d6e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::GetWorldObject 0x218e2`

<a id="api-getworldbox"></a>

### GetWorldBox

`DRESULT GetWorldBox(DVector &min, DVector &max)` · virtual · caller `ObjectDLL/PlayerObj.cpp:1876` · [comparison](#ob-getworldbox)

No world or BSP gives NI, outputs untouched. Else copy BSP min then max world coordinates, OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetWorldBox 0x21bb4`

<a id="api-getglobalforce"></a>

### GetGlobalForce

`DRESULT GetGlobalForce(DVector *pVec)` · virtual · caller `ObjectDLL/GameProjectiles.cpp:1504` · [comparison](#ob-getglobalforce)

NULL output INVALID, else copy current force vector unchanged, OK. [M F02](../movement/SPEC.md#f02--global-gravity-vector).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetGlobalForce 0x21d8c` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::GetGlobalForce 0x218f6`

<a id="api-setglobalforce"></a>

### SetGlobalForce

`DRESULT SetGlobalForce(DVector *pVec)` · virtual · caller `ObjectDLL/WorldProperties.cpp:344` · [comparison](#ob-setglobalforce)

NULL INVALID. Store force, compute magnitude. Direction is force/magnitude only when magnitude >1e−5 else zero. OK. Acceleration units per second². [M F02](../movement/SPEC.md#f02--global-gravity-vector).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetGlobalForce 0x21dd8` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetGlobalForce 0x2190f` · `recon/engine/DE/win/server_interface.cpp::MotionInfo_t::SetForce 0x20fef`

<a id="api-getobjectpos"></a>

### GetObjectPos

`void GetObjectPos(HOBJECT hObj, DVector *pos)` · slot · caller `AppHeaders/engineobjects.c:397` · [comparison](#ob-getobjectpos)

NULL object writes zero vector. Otherwise copy stored world position. No refresh, void. [L A03](../lifecycle/SPEC.md#a03--attachment-motion-versus-display-pose).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectPos 0x24f33`

<a id="api-setobjectpos"></a>

### SetObjectPos

`void SetObjectPos(HOBJECT hObj, DVector *pos)` · slot · caller `ObjectDLL/AI_Mgr.cpp:3823` · [comparison](#ob-setobjectpos)

NULL ignored. Synchronous FullMoveObject with detach standing, change flag, move riders and teleport. [M M01](../movement/SPEC.md#m01--server-placement-and-teleport)–M03, B02. [collision]

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectPos 0x24f64` · `recon/engine/units/managers/SMoveAbstract.cpp::FullMoveObject 0x28e08`

<a id="api-teleportobject"></a>

### TeleportObject

`DRESULT TeleportObject(HOBJECT hObj, DVector *pNewPos)` · slot · caller `ObjectDLL/GameInvItems.cpp:210` · [comparison](#ob-teleportobject)

NULL object INVALID. Otherwise SetObjectPos then OK regardless of resulting displacement. [M M01](../movement/SPEC.md#m01--server-placement-and-teleport). [collision]

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_TeleportObject 0x25282` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectPos 0x24f64`

<a id="api-moveobject"></a>

### MoveObject

`DRESULT MoveObject(HOBJECT hObj, DVector *pNewPos)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1474` · [comparison](#ob-moveobject)

NULL object INVALID. Delegate with flags 0. FullMoveObject detaches standing, sets change flag and moves riders without teleport. Return OK even on blocked result. [M M01](../movement/SPEC.md#m01--server-placement-and-teleport)–M09, [L M01](../lifecycle/SPEC.md#m01--touch-dispatch-and-collision-context)–M05 for synchronous touches. [collision]

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::MoveObject 0x21cfa` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::MoveObject 0x21760` · `recon/engine/units/managers/SMoveAbstract.cpp::FullMoveObject 0x28e08`

<a id="api-getobjectdims"></a>

### GetObjectDims

`void GetObjectDims(HOBJECT hObj, DVector *pNewDims)` · virtual · caller `ObjectDLL/AI_Shared.CPP:74` · [comparison](#ob-getobjectdims)

Wrapper discards INVALID for NULL object or output. Else copy stored half-extents in world units. Void.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetObjectDims 0x21d28` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetObjectDims 0xef97`

<a id="api-setobjectdims"></a>

### SetObjectDims

`DRESULT SetObjectDims(HOBJECT hObj, DVector *pNewDims)` · virtual · caller `ObjectDLL/AI_Shared.CPP:1433` · [comparison](#ob-setobjectdims)

Copy input before NULL checks, so NULL vector unsafe. NULL object, container or world model INVALID. DebugMaxDims excess only logs. ChangeObjectDimensions with push off. OK or copy adjusted dimensions back and ERR. [M M10](../movement/SPEC.md#m10--changing-dimensions-under-obstruction). [collision]

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectDims 0x21d3e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetObjectDims 0x217b4` · `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10`

<a id="api-setobjectdims2"></a>

### SetObjectDims2

`DRESULT SetObjectDims2(HOBJECT hObj, DVector *pNewDims)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1969` · [comparison](#ob-setobjectdims2)

Same checks and in/out failure rule as SetObjectDims but SETDIMS_PUSHOBJECTS enabled. [M M10](../movement/SPEC.md#m10--changing-dimensions-under-obstruction), B06. [collision]

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectDims2 0x21d56` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetObjectDims 0x217b4` · `recon/engine/DE/Shared/MoveObject.cpp::ChangeObjectDimensions 0x17a10`

<a id="api-getvelocity"></a>

### GetVelocity

`DRESULT GetVelocity(HOBJECT hObj, DVector *pVel)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:2586` · [comparison](#ob-getvelocity)

Either NULL INVALID, else copy current velocity in units/s, OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetVelocity 0x21c6c` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetVelocity 0xed37`

<a id="api-setvelocity"></a>

### SetVelocity

`DRESULT SetVelocity(HOBJECT hObj, DVector *pVel)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:3153` · [comparison](#ob-setvelocity)

Either NULL INVALID. Squared delta <0.001 returns OK unchanged. Otherwise set APPLYPHYSICS then copy and return OK. [M F03](../movement/SPEC.md#f03--initial-physical-properties-and-wake-up).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetVelocity 0x21c82` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetVelocity 0x2162e`

<a id="api-getacceleration"></a>

### GetAcceleration

`DRESULT GetAcceleration(HOBJECT hObj, DVector *pAccel)` · virtual · caller `ObjectDLL/SoccerObjects.cpp:762` · [comparison](#ob-getacceleration)

Either NULL INVALID, else copy current acceleration in units/s², OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetAcceleration 0x21c98` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetAcceleration 0xed90`

<a id="api-setacceleration"></a>

### SetAcceleration

`DRESULT SetAcceleration(HOBJECT hObj, DVector *pAccel)` · virtual · caller `ObjectDLL/AI_Shared.CPP:970` · [comparison](#ob-setacceleration)

NULL object INVALID. Vector unchecked. Squared delta <0.001 returns OK unchanged. Otherwise set APPLYPHYSICS, copy, OK. [M F03](../movement/SPEC.md#f03--initial-physical-properties-and-wake-up)–F04.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetAcceleration 0x21cae` · `recon/engine/DE/MiniServ/serverde_impl.cpp::Eng_SPhysicsLT::SetAcceleration 0x216c0`

<a id="api-setobjectmass"></a>

### SetObjectMass

`void SetObjectMass(HOBJECT hObj, float mass)` · virtual · caller `ObjectDLL/Destructable.cpp:378` · [comparison](#ob-setobjectmass)

Store mass as supplied, no clamping or wake. NULL yields internal INVALID discarded by void wrapper. [M F03](../movement/SPEC.md#f03--initial-physical-properties-and-wake-up), K08.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectMass 0x21ce0` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetObjectMass 0xee3e`

<a id="api-setforceignorelimit"></a>

### SetForceIgnoreLimit

`void SetForceIgnoreLimit(HOBJECT hObj, float limit)` · virtual · caller `ObjectDLL/Destructable.cpp:374` · [comparison](#ob-setforceignorelimit)

Store limit² even for negative input. NULL internal INVALID discarded. No wake. [M K07](../movement/SPEC.md#k07--world-impulse-force-cutoff-and-timing) and [L M03](../lifecycle/SPEC.md#m03--bsp-touch-threshold-and-force).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetForceIgnoreLimit 0x21c52` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetForceIgnoreLimit 0xece9`

<a id="api-setfrictioncoefficient"></a>

### SetFrictionCoefficient

`DRESULT SetFrictionCoefficient(HOBJECT hObj, float coeff)` · virtual · caller `ObjectDLL/Destructable.cpp:382` · [comparison](#ob-setfrictioncoefficient)

NULL INVALID. Store raw inverse-seconds coefficient without range checks, OK. [M F08](../movement/SPEC.md#f08--analytic-ground-friction).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetFrictionCoefficient 0x21e24` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::SetFrictionCoefficient 0xec47`

<a id="api-p.getfrictioncoefficient"></a>

### PhysicsLT::GetFrictionCoefficient

`DRESULT GetFrictionCoefficient(HOBJECT hObj, float &coeff)` · virtual · caller `ObjectDLL/PlayerObj.cpp:6435` · [comparison](#ob-p.getfrictioncoefficient)

NULL object INVALID, else copy raw coefficient to reference, OK. Player movement reads this directly.

`recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetFrictionCoefficient 0xebfb`

<a id="api-setblockingpriority"></a>

### SetBlockingPriority

`void SetBlockingPriority(HOBJECT hObj, DBYTE pri)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2094` · [comparison](#ob-setblockingpriority)

NULL ignored, otherwise store supplied byte unchanged. [M M09](../movement/SPEC.md#m09--recursive-box-pushes-and-crushing).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetBlockingPriority 0x25312`

<a id="api-getstandingon"></a>

### GetStandingOn

`DRESULT GetStandingOn(HOBJECT hObj, CollisionInfo *pInfo)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1816` · [comparison](#ob-getstandingon)

Either NULL INVALID. Zero stop velocity. No support writes NULL object only and still OK. BSP support returns plane, world object and packed BSP/node. Box support returns +Y top plane, support and poly 0. [M B01](../movement/SPEC.md#b01--standing-state-and-ground-queries).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetStandingOn 0x21d12` · `recon/engine/DE/Shared/impl_common.cpp::PhysicsLT::GetStandingOn 0xee88`

<a id="api-getlastcollision"></a>

### GetLastCollision

`DRESULT GetLastCollision(CollisionInfo *pInfo)` · slot · caller `ObjectDLL/GameProjectiles.cpp:168` · [comparison](#ob-getlastcollision)

NULL out INVALID, no current collision ERR. Copy plane, object, poly, stop velocity then OK. Scoped to callback, see [L M01](../lifecycle/SPEC.md#m01--touch-dispatch-and-collision-context) and [M B06](../movement/SPEC.md#b06--delivery-of-crushing-and-collision-context).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetLastCollision 0x244f0`

<a id="api-intersectsegment"></a>

### IntersectSegment

`DBOOL IntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2656` · [comparison](#ob-intersectsegment)

False without manager/world. Else server-mode i_IntersectSegment. Query flags, callback order, hit ties and output fields [M Q02](../movement/SPEC.md#q02--segment-object-eligibility-and-filtering)–Q06. [line]

`recon/engine/units/managers/s_concommand.cpp::ServerIntersectSegment 0x1dba9` · `recon/engine/DE/Common/World/FullIntersectLine.cpp::i_IntersectSegment 0xb7bb`

<a id="api-castray"></a>

### CastRay

`DBOOL CastRay(IntersectQuery *pQuery, IntersectInfo *pInfo)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2725` · [comparison](#ob-castray)

Direction length <1e−5 returns false without changing end. Else overwrite query end with from + direction*(10000/length), then IntersectSegment even if no world. [M Q01](../movement/SPEC.md#q01--castray-reach-and-minimum-direction)–Q06. [line]

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CastRay 0x22f89` · `recon/engine/units/managers/s_concommand.cpp::ServerIntersectSegment 0x1dba9`

<a id="api-getpolytextureflags"></a>

### GetPolyTextureFlags

`DRESULT GetPolyTextureFlags(HPOLY hPoly, DDWORD *pFlags)` · virtual · caller `ObjectDLL/ObjectUtilities.cpp:234` · [comparison](#ob-getpolytextureflags)

No world NI. Zero output. High word 0xffff selects main BSP, otherwise bounds-check world model and use original BSP. Low word indexes nodes. Bad index or NULL poly ERR. Else copy surface texture flags and OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetPolyTextureFlags 0x21e3e` · `recon/engine/DE/MiniServ/serverde_impl.cpp::ServerCommonLT::GetPolyTextureFlags 0x21968`

<a id="api-getcontainercode"></a>

### GetContainerCode

`DBOOL GetContainerCode(HOBJECT hObj, D_WORD *pCode)` · slot · caller `ObjectDLL/PlayerObj.cpp:5785` · [comparison](#ob-getcontainercode)

NULL or non-container false. Else copy raw 16-bit code and return true.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetContainerCode 0x25a84`

<a id="api-getobjectcontainers"></a>

### GetObjectContainers

`DDWORD GetObjectContainers(HOBJECT hObj, HOBJECT *pContainerList, DDWORD *pFlagList, DDWORD maxListSize)` · slot · caller `ObjectDLL/PlayerObj.cpp:6316` · [comparison](#ob-getobjectcontainers)

NULL object 0. Scan link order for container links where queried object is not owner. Check capacity before each write. Store owner and flag 0 in parallel arrays. Return count. [M W01](../movement/SPEC.md#w01--membership-and-link-queries).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectContainers 0x25aa6`

<a id="api-getpointcontainers"></a>

### GetPointContainers

`DDWORD GetPointContainers(DVector *pPoint, HOBJECT *pList, DDWORD maxListSize)` · slot · caller `ObjectDLL/PlayerObj.cpp:5782` · [comparison](#ob-getpointcontainers)

Walk fast BSP until flags & 3, side 1 iff plane distance >0. Scan until nonserver entry. For container with world data require distance² strictly below original root radius², back-transform and require negated BSP inside test. Append, set FLAG_INTERNAL2 (bit 30) then test cap. Zero cap can write one. [M W03](../movement/SPEC.md#w03--point-in-container-queries).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPointContainers 0x25b5f` · `recon/engine/DE/MiniServ/serverde_impl.cpp::_RecurseAndFindContainers 0x25b85` · `recon/engine/DE/Shared/impl_common.cpp::ci_IsPointInsideBSP 0xf351`

## Rotations, color, lights and models

<a id="api-getrotationvectors"></a>

### GetRotationVectors

`DRESULT GetRotationVectors(DRotation *pRotation, DVector *pUp, DVector *pRight, DVector *pForward)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:2718` · [comparison](#ob-getrotationvectors)

Any NULL INVALID. Otherwise Q matrix, write columns 0,1,2 to right, up, forward in that order despite parameter order. OK. No zero-norm guard.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetRotationVectors 0x21e6e` · `recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::GetRotationVectors 0xeb65` · `recon/engine/DE/Shared/impl_common.cpp::quat_GetVectors 0xeb82` · `recon/engine/units/engine_avp2/de_objects.cpp::quat_ConvertToMatrix 0x8532`

<a id="api-setuprotationmatrix"></a>

### SetupRotationMatrix

`void SetupRotationMatrix(DMatrix *pMat, DRotation *pRot)` · slot · caller `ObjectDLL/DestructableModel.cpp:931` · [comparison](#ob-setuprotationmatrix)

Write affine Q matrix without translation or scaling. NULL quaternion selects identity, output required.

`recon/engine/DE/Shared/impl_common.cpp::ic_SetupRotationMatrix 0xf8c5` · `recon/engine/DE/Shared/geomroutines_includes.cpp::gr_SetupTransformation 0xe2c6` · `recon/engine/units/engine_avp2/de_objects.cpp::quat_ConvertToMatrix 0x8532`

<a id="api-setupeuler"></a>

### SetupEuler

`DRESULT SetupEuler(DRotation *pRotation, float pitch, float yaw, float roll)` · virtual · caller `ObjectDLL/Explosion.cpp:354` · [comparison](#ob-setupeuler)

NULL destination INVALID. Pitch X, yaw Y, roll Z radians. Build Y·X·Z matrix then Q inverse, OK. No wrapping or range rejection.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetupEuler 0x21ed5` · `recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::SetupEuler 0xebd4` · `recon/engine/DE/Shared/impl_common.cpp::ic_SetupEuler 0xfa37` · `recon/engine/DE/Shared/impl_common.cpp::_COrientationA<float>::GetRotation 0x10dc4` · `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix 0xf670`

<a id="api-rotatearoundaxis"></a>

### RotateAroundAxis

`void RotateAroundAxis(DRotation *pRotation, DVector *pAxis, float amount)` · slot · caller `ObjectDLL/AI_Mgr.cpp:5598` · [comparison](#ob-rotatearoundaxis)

Convert current quaternion via Q, pre-multiply by Rodrigues matrix for supplied axis and angle in radians, then Q inverse in place. Axis not normalized by SetupRot. No checks.

`recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis 0xfa74` · `recon/engine/DE/Shared/impl_common.cpp::_CMatrix<float>::SetupRot 0x10cd6` · `recon/engine/units/engine_avp2/de_objects.cpp::quat_ConvertToMatrix 0x8532` · `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix 0xf670`

<a id="api-eulerrotatex"></a>

### EulerRotateX

`void EulerRotateX(DRotation *pRotation, float amount)` · slot · caller `ObjectDLL/GameProjectiles.cpp:5462` · [comparison](#ob-eulerrotatex)

Extract current right column then RotateAroundAxis in place by radians. Basis recomputed per call.

`recon/engine/DE/Shared/impl_common.cpp::ic_EulerRotateX 0xfada` · `recon/engine/DE/Shared/impl_common.cpp::quat_GetVectors 0xeb82` · `recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis 0xfa74`

<a id="api-eulerrotatey"></a>

### EulerRotateY

`void EulerRotateY(DRotation *pRotation, float amount)` · slot · caller `ObjectDLL/AI_Shared.CPP:166` · [comparison](#ob-eulerrotatey)

Extract current up column then RotateAroundAxis in place by radians.

`recon/engine/DE/Shared/impl_common.cpp::ic_EulerRotateY 0xfb0f` · `recon/engine/DE/Shared/impl_common.cpp::quat_GetVectors 0xeb82` · `recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis 0xfa74`

<a id="api-eulerrotatez"></a>

### EulerRotateZ

`void EulerRotateZ(DRotation *pRotation, float amount)` · slot · caller `ObjectDLL/GameProjectiles.cpp:5464` · [comparison](#ob-eulerrotatez)

Extract current forward column then RotateAroundAxis in place by radians.

`recon/engine/DE/Shared/impl_common.cpp::ic_EulerRotateZ 0xfb44` · `recon/engine/DE/Shared/impl_common.cpp::quat_GetVectors 0xeb82` · `recon/engine/DE/Shared/impl_common.cpp::ic_RotateAroundAxis 0xfa74`

<a id="api-alignrotation"></a>

### AlignRotation

`void AlignRotation(DRotation *pRotation, DVector *pVector, DVector *pUp)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1768` · [comparison](#ob-alignrotation)

Normalize forward and supplied up, NULL up defaults +Y. If absolute dot >0.99 add (5,5,5) to up and normalize. If still >0.99 add (5,−2,−5) and normalize. Subtract projection onto forward and normalize. Right is conventional up × forward (reversed VEC_CROSS macro in recon/libs/appheaders/DVector.h:234–238). Convert columns right,up,forward by Q inverse. No zero-vector guard.

`recon/engine/DE/Shared/impl_common.cpp::ic_AlignRotation 0x10511` · `recon/engine/DE/Shared/impl_common.cpp::ic_BuildFrameOfReference 0xf1c7` · `recon/engine/DE/Shared/impl_common.cpp::ic_GetPerpendicularVector 0xefec` · `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix 0xf670`

<a id="api-interpolaterotation"></a>

### InterpolateRotation

`DRESULT InterpolateRotation(DRotation *pDest, DRotation *pRot1, DRotation *pRot2, float t)` · slot · caller `ObjectDLL/GameProjectiles.cpp:3437` · [comparison](#ob-interpolaterotation)

Dot four components. Negate second quaternion and dot when negative. If 1−dot >0.00001 use sine weights sin((1−t)ω), sin(tω) divided by sin(ω), ω=acos(dot). Else linear weights 1−t,t. No normalization, t clamp or rejection. OK.

`recon/engine/DE/Shared/impl_common.cpp::ic_InterpolateRotation 0xf91a` · `recon/engine/DE/Shared/impl_common.cpp::quat_Slerp 0xf939`

<a id="api-getobjectrotation"></a>

### GetObjectRotation

`DRESULT GetObjectRotation(HOBJECT hObj, DRotation *pRotation)` · slot · caller `ObjectDLL/AI_Mgr.cpp:3212` · [comparison](#ob-getobjectrotation)

NULL object writes identity and returns ERR. Else copy four stored components, OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectRotation 0x2506c`

<a id="api-setobjectrotation"></a>

### SetObjectRotation

`DRESULT SetObjectRotation(HOBJECT hObj, DRotation *pRotation)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1769` · [comparison](#ob-setobjectrotation)

NULL object ERR. Equal x,y,z,spin returns OK without flags. Otherwise rotate world geometry synchronously or copy raw quaternion. Mark CF_ROTATION plus CF_SNAPROTATION, OK. [M B04](../movement/SPEC.md#b04--rotating-doors-and-platforms), [N O08](../servernet/SPEC.md#o08-transform-and-attachment-tail). [collision] [matrix]

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectRotation 0x250db` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_DoObjectRotation 0x250ee` · `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel 0x17dfd`

<a id="api-rotateobject"></a>

### RotateObject

`DRESULT RotateObject(HOBJECT hObj, DRotation *pRotation)` · slot · caller `ObjectDLL/KeyFramer.cpp:694` · [comparison](#ob-rotateobject)

Same as SetObjectRotation but add only CF_ROTATION. No clearing of an earlier snap request. [M B04](../movement/SPEC.md#b04--rotating-doors-and-platforms). [collision] [matrix]

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RotateObject 0x251ee` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_DoObjectRotation 0x250ee` · `recon/engine/DE/Shared/MoveObject.cpp::RotateWorldModel 0x17dfd`

<a id="api-scaleobject"></a>

### ScaleObject

`void ScaleObject(HOBJECT hObj, DVector *pNewScale)` · slot · caller `ObjectDLL/AI_Mgr.cpp:2125` · [comparison](#ob-scaleobject)

Always copy the three scale components, including zero and negative, and mark CF_SCALE. No dimension change here. Both pointers required.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_ScaleObject 0x25201`

<a id="api-getobjectscale"></a>

### GetObjectScale

`DRESULT GetObjectScale(HOBJECT hObj, DVector *pScale)` · slot · caller `ObjectDLL/AncientOneTentacle.cpp:484` · [comparison](#ob-getobjectscale)

Either NULL gives ERR. Otherwise copy stored scale and return OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectScale 0x2522c`

<a id="api-getobjectcolor"></a>

### GetObjectColor

`DBOOL GetObjectColor(HOBJECT hObject, float *r, float *g, float *b, float *a)` · slot · caller `ObjectDLL/AncientOneTentacle.cpp:358` · [comparison](#ob-getobjectcolor)

NULL object false. Write each non-NULL channel independently as stored byte divided by 255.0f. True even with no requested channels.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetObjectColor 0x24c6b`

<a id="api-setobjectcolor"></a>

### SetObjectColor

`DBOOL SetObjectColor(HOBJECT hObject, float r, float g, float b, float a)` · slot · caller `AppHeaders/engineobjects.c:285` · [comparison](#ob-setobjectcolor)

NULL object false. Multiply each RGBA by 255.0f then cast to byte, no clamp. On any byte difference store all four and mark CF_RENDERINFO. True even unchanged.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectColor 0x24cd9`

<a id="api-setlightcolor"></a>

### SetLightColor

`void SetLightColor(HOBJECT hObj, float r, float g, float b)` · slot · caller `ObjectDLL/Explosion.cpp:425` · [comparison](#ob-setlightcolor)

NULL ignored. Pass r,g,b and current alpha byte times (1.0f/255.0f) through SetObjectColor. No type check.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetLightColor 0x254c6` · `recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectColor 0x24cd9`

<a id="api-setlightradius"></a>

### SetLightRadius

`void SetLightRadius(HOBJECT hObj, float radius)` · slot · caller `AppHeaders/engineobjects.c:845` · [comparison](#ob-setlightradius)

Only OT_LIGHT stores raw radius in world units and marks CF_RENDERINFO even on equality. Others ignored, NULL unsafe.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetLightRadius 0x2551c`

<a id="api-getmodelnodehidestatus"></a>

### GetModelNodeHideStatus

`DRESULT GetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL *bHidden)` · slot · caller `ObjectDLL/AI_Mgr.cpp:3826` · [comparison](#ob-getmodelnodehidestatus)

NULL or nonmodel INVALID. First case-insensitive flat node match or NODE. Return hidden membership through output and OK.

`recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeHideStatus 0x1067b` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode 0xf39c`

<a id="api-setmodelnodehidestatus"></a>

### SetModelNodeHideStatus

`DRESULT SetModelNodeHideStatus(HOBJECT hObj, char *pNodeName, DBOOL bHidden)` · slot · caller `ObjectDLL/AI_Shared.CPP:1756` · [comparison](#ob-setmodelnodehidestatus)

Same node checks. Boolean equality returns NC. Hide appends byte index to newly allocated list with FF terminator, allocation failure ERR. Unhide shifts remainder including terminator. Only OK marks CF_ATTACHMENTS.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelNodeHideStatus 0x255df` · `recon/engine/DE/Shared/impl_common.cpp::ic_SetModelNodeHideStatus 0x10724` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode 0xf39c`

<a id="api-getmodelnodetransform"></a>

### GetModelNodeTransform

`DBOOL GetModelNodeTransform(HOBJECT hObj, char *pNodeName, DVector *pPos, DRotation *pRot)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1836` · [comparison](#ob-getmodelnodetransform)

NULL/nonmodel, no current animation or missing name match returns false. Use scaled object transform with negated third column, evaluate node at previous/current frames and percent, negate third column again. Read translation. For nonunit scale normalize right and up separately and rebuild forward by right × up. Convert to quaternion. True. [matrix]

`recon/engine/DE/Shared/impl_common.cpp::ic_GetModelNodeTransform 0xf7a8` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindModelNode 0xf39c` · `recon/engine/DE/Shared/impl_common.cpp::ic_SetupModelNodeTransform 0xf3df` · `recon/engine/DE/Shared/model_ops.cpp::model_GetNodeTransform 0x14f57` · `recon/engine/DE/Shared/geomroutines_includes.cpp::gr_SetupTransformation 0xe2c6` · `recon/engine/DE/Shared/impl_common.cpp::quat_ConvertFromMatrix 0xf670`

<a id="api-getanimindex"></a>

### GetAnimIndex

`HMODELANIM GetAnimIndex(HOBJECT hObj, char *pAnimName)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1257` · [comparison](#ob-getanimindex)

NULL or nonmodel returns all-ones animation. First case-insensitive name match gives zero-based model array index. Missing also all ones.

`recon/engine/DE/Shared/impl_common.cpp::ic_GetAnimIndex 0x1088f` · `recon/engine/DE/Shared/model_ops.cpp::model_FindAnim 0x151d0`

<a id="api-setmodelanimation"></a>

### SetModelAnimation

`void SetModelAnimation(HOBJECT hObj, HMODELANIM hAnim)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1970` · [comparison](#ob-setmodelanimation)

Nonmodel or same index ignored. Changed request calls trk_SetCurAnim then marks CF_MODELINFO even if index out of bounds and tracker refused. Valid change saves prior pose, resets percent, key, frame and ms to 0. FLAG_ANIMTRANSITION (bit 7) starts interpolation at 0 ms, otherwise copy current over previous and disable interpolation (FFFF). While transitioning, accumulate word milliseconds. At or below ModelTransitionMS (default 200 ms in recon/engine/DE/Shared/engine_vars.cpp:62), set fraction to elapsed/limit and return before advancing keys. Only strictly above the limit reset, disable transition and advance by the excess. Key callbacks later per [L F06](../lifecycle/SPEC.md#f06--model-key-delivery).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelAnimation 0x25615` · `recon/engine/DE/Shared/animtracker.cpp::trk_SetCurAnim 0x10e1` · `recon/engine/DE/Shared/animtracker.cpp::trk_ScanToKeyFrame 0x118b`

<a id="api-getmodelanimation"></a>

### GetModelAnimation

`HMODELANIM GetModelAnimation(HOBJECT hObj)` · slot · caller `ObjectDLL/AI_Shared.CPP:1152` · [comparison](#ob-getmodelanimation)

Nonmodel returns all ones. For model return current animation pointer difference from array base. Requires object.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetModelAnimation 0x2566f`

<a id="api-resetmodelanimation"></a>

### ResetModelAnimation

`DRESULT ResetModelAnimation(HOBJECT hObj)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1954` · [comparison](#ob-resetmodelanimation)

NULL or nonmodel ERR. If current animation exists, set both poses to its first frame, reset key, times and percent to zero. Mark CF_MODELINFO even without current animation, OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_ResetModelAnimation 0x25696` · `recon/engine/DE/Shared/animtracker.cpp::trk_Reset 0x115d`

<a id="api-getmodelplaybackstate"></a>

### GetModelPlaybackState

`DDWORD GetModelPlaybackState(HOBJECT hObj)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1740` · [comparison](#ob-getmodelplaybackstate)

Return MS_PLAYDONE=1 only on model with current nonlooping animation and current time exactly last key ms + 1. Otherwise 0. Requires object.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetModelPlaybackState 0x256fa` · `recon/engine/DE/Shared/animtracker.cpp::trk_IsStopped 0x106f`

<a id="api-setmodellooping"></a>

### SetModelLooping

`void SetModelLooping(HOBJECT hObj, DBOOL bLoop)` · slot · caller `ObjectDLL/AI_Mgr.cpp:1259` · [comparison](#ob-setmodellooping)

Ignore nonmodel. Compare truth of input to AT_LOOPING, toggle only that bit and mark CF_MODELINFO on difference. Does not rewind. Requires object.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetModelLooping 0x2571b`

<a id="api-getmodelanimuserdims"></a>

### GetModelAnimUserDims

`DRESULT GetModelAnimUserDims(HOBJECT hObj, DVector *pDims, HMODELANIM hAnim)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1962` · [comparison](#ob-getmodelanimuserdims)

NULL/nonmodel or unsigned index ≥ animation count INVALID without writing. Else copy animation user dims unscaled, OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetModelAnimUserDims 0x21e54` · `recon/engine/DE/Shared/impl_common.cpp::SharedCommonLT::GetModelAnimUserDims 0xeaba`

<a id="api-getmodelfilenames"></a>

### GetModelFilenames

`DBOOL GetModelFilenames(HOBJECT hObj, char *pFilename, int fileBufLen, char *pSkinName, int skinBufLen)` · slot · caller `ObjectDLL/AI_Mgr.cpp:3779` · [comparison](#ob-getmodelfilenames)

NULL or nonmodel false. For each file and skin independently, copy used name via strncpy(N−1) or write empty first byte if absent. True even if file absent.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetModelFilenames 0x25783`

<a id="api-setobjectfilenames"></a>

### SetObjectFilenames

`DRESULT SetObjectFilenames(HOBJECT hObj, char *pFilename, char *pSkinName)` · slot · caller `ObjectDLL/Weapon.cpp:1614` · [comparison](#ob-setobjectfilenames)

NULL, type outside model/sprite, or NULL file INVALID. Zero creation state, unit scale, identity spin, copy up to 100 bytes of file and skin (NULL skin becomes empty input). Back up file/skin and model tracker, terminate and initialize extra data. See replacement details F. Failure restores backup and propagates code. OK after notification and socket remap.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFilenames 0x2580f` · `recon/engine/units/managers/server_extradata.cpp::BackupExtraData 0x2039c` · `recon/engine/units/managers/server_extradata.cpp::sm_TermExtraData 0x2037c` · `recon/engine/units/managers/server_extradata.cpp::sm_InitExtraData 0x20357` · `recon/engine/units/managers/server_extradata.cpp::se_InitModel 0x20058` · `recon/engine/units/managers/server_extradata.cpp::se_InitSprite 0x20187` · `recon/engine/units/managers/server_extradata.cpp::RestoreExtraData 0x20411` · `recon/engine/units/managers/server_extradata.cpp::se_LoadModel 0x1feec`

<a id="api-setmodelfilenames"></a>

### SetModelFilenames

`DRESULT SetModelFilenames(HOBJECT hObj, char *pFilename, char *pSkinName)` · slot · caller `ObjectDLL/DestructableModel.cpp:822` · [comparison](#ob-setmodelfilenames)

Same function pointer as SetObjectFilenames, including sprite acceptance, reinitialization, rollback, message and socket order. See F.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetObjectFilenames 0x2580f` · `recon/engine/units/managers/server_extradata.cpp::se_InitModel 0x20058` · `recon/engine/units/managers/server_extradata.cpp::se_InitSprite 0x20187` · `recon/engine/units/managers/server_extradata.cpp::RestoreExtraData 0x20411`

## World, resources and persistence

<a id="api-getpointshade"></a>

### GetPointShade

`DBOOL GetPointShade(DVector *pPoint, DVector *pColor)` · slot · caller `ObjectDLL/movement.cpp:222` · [comparison](#ob-getpointshade)

No world false. Else q=(point−lookup start)*inverse block size. Clamp truncated base indices to [0,dimsMinus1] but use q−floor(q) fractions. Read eight neighbors, interpolate Y then X then Z. Truncate RGB to bytes and return as floats 0..255, true. No neighbor checks in lookup.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPointShade 0x211c6` · `recon/engine/DE/MiniServ/serverde_impl.cpp::w_DoLightLookup 0x2121d`

<a id="api-getportalflags"></a>

### GetPortalFlags

`DRESULT GetPortalFlags(char *pPortalName, DDWORD *pFlags)` · slot · caller `ObjectDLL/Door.cpp:996` · [comparison](#ob-getportalflags)

No world NW. First exact strcmp name in BSP portal array, NF on miss. Write full stored flags only on OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetPortalFlags 0x22ee0` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_FindPortal 0x7dcd`

<a id="api-setportalflags"></a>

### SetPortalFlags

`DRESULT SetPortalFlags(char *pPortalName, DDWORD flags)` · slot · caller `ObjectDLL/Door.cpp:1003` · [comparison](#ob-setportalflags)

Same world and name errors. Mask flags to bit 0. If changed send in-world message 19 with portal index then byte flag before storing word. OK even unchanged.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetPortalFlags 0x22f72` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SetPortalFlags 0x283b6` · `recon/engine/DE/Common/World/de_mainworld.cpp::w_FindPortal 0x7dcd`

<a id="api-setskydef"></a>

### SetSkyDef

`DRESULT SetSkyDef(struct SkyDef_t *pDef)` · slot · caller `AppHeaders/engineobjects.c:680` · [comparison](#ob-setskydef)

Copy entire definition without validation. Mark all current clients SENDSKYDEF for subsequent update. OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetSkyDef 0x24018` · `recon/engine/DE/MiniServ/s_client.cpp::sm_SetSendSkyDef 0x1d422`

<a id="api-addobjecttosky"></a>

### AddObjectToSky

`DRESULT AddObjectToSky(HOBJECT hObj, DDWORD index)` · slot · caller `AppHeaders/engineobjects.c:685` · [comparison](#ob-addobjecttosky)

NULL or unsigned index ≥30 ERR. Already INSKY returns OK without moving. Else set bit, overwrite indexed ID without clearing displaced bit, mark all clients SENDSKYDEF. OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_AddObjectToSky 0x24040` · `recon/engine/DE/MiniServ/s_client.cpp::sm_SetSendSkyDef 0x1d422`

<a id="api-cachefile"></a>

### CacheFile

`DRESULT CacheFile(DDWORD fileType, char *pFilename)` · slot · caller `ObjectDLL/AI_Mgr.cpp:6980` · [comparison](#ob-cachefile)

If caching disabled OK immediately. Otherwise NULL filename or outside building-cache phase ERR. Type 0 load model and mark cached. 1 sprite or 2 texture register and append unique file ID/type in blocks of 20. 3 sound register and OR data flags with 1 if available. Lookup failure NF. Unknown type OK. No direct send.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_CacheFile 0x23e77` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CacheFile 0x2864e` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_StartCachingFiles 0x27690` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_EndCachingFiles 0x276ee`

<a id="api-getfilelist"></a>

### GetFileList

`FileEntry* GetFileList(char *pDirName)` · slot · caller `ObjectDLL/VoiceMgr.cpp:101` · [comparison](#ob-getfilelist)

NULL directory returns NULL. Enumerate first 30 resource trees in link order. Deduplicate base names case-insensitively, first wins. Prepend each file/directory with base and directory-backslash-base (or base only for empty path), 256-byte path scratch. NULL when empty.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetFileList 0x25cba` · `recon/engine/units/managers/server_filemgr.cpp::sf_GetFileList 0x206ed` · `recon/engine/DE/Shared/impl_common.cpp::ic_GetFileList 0x108d9` · `recon/engine/DE/Shared/impl_common.cpp::ic_FindFileInList 0x10a11`

<a id="api-freefilelist"></a>

### FreeFileList

`void FreeFileList(FileEntry *pHead)` · slot · caller `ObjectDLL/VoiceMgr.cpp:126` · [comparison](#ob-freefilelist)

NULL safe. Free each node including its inline names from head to tail.

`recon/engine/DE/Shared/impl_common.cpp::ic_FreeFileList 0x10a3a`

<a id="api-loadworld"></a>

### LoadWorld

`DRESULT LoadWorld(char *pszWorldFileName, DDWORD flags)` · slot · caller `ObjectDLL/BloodServerShell.cpp:952` · [comparison](#ob-loadworld)

Pass manager last time to DoStartWorld. Seed 543 and call shell SRand. Mask 0x4 reuses geometry only on a case-insensitive match to the used filename stripped at .DAT. File assembly uses a 256-byte local buffer with no range guard. PreStartWorld(switching), end running world, clear sky IDs and changes, zero game time. Open/register name.dat (failure 41), load geometry unless reused (failed world decode gives 42). Reset cache count, clear sound usage marks and clear cached model bits. Enable cache building only without reuse. Pass flags & 0x1 to LoadObjects. Create the world object or tear down and return the add error. Reset clocks and step counters. Mask 0x2 invokes RunWorld ignoring its result. OK. [N F09](../servernet/SPEC.md#f09-world-start-and-restored-time), W03.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_LoadWorld 0x2266c` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoStartWorld 0x27859` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::LoadWorld 0x26fcc` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_StartCachingFiles 0x27690` · `recon/engine/DE/MiniServ/S_Object.cpp::CreateTheWorldObject 0x1ec6f`

<a id="api-runworld"></a>

### RunWorld

`DRESULT RunWorld()` · slot · caller `ObjectDLL/BloodServerShell.cpp:985` · [comparison](#ob-runworld)

No world NW. Cache current model files, skins and sprites. Call shell CacheFiles before clearing the build bit, retain live models and purge unused models and sound data. Then enter running state, latch FPS, call PostStartWorld, finish update frame now, OK. No already-running guard.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RunWorld 0x2268a` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::DoRunWorld 0x27ae7` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_CacheEasyStuff 0x2779e` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_EndCachingFiles 0x276ee` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_FinishUpdateFrame 0x26a44`

<a id="api-saveobjects"></a>

### SaveObjects

`DRESULT SaveObjects(char *pszSaveFileName, ObjectList *pList, DDWORD dwParam, DDWORD flags)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1058` · [comparison](#ob-saveobjects)

Open wb or ERR, list required. Preserve link order except ALWAYSLOAD classes. Assign word serialization IDs. Write version 1113, count and clocks. Mask 0x2 saves portal words when world exists, otherwise count FFFFFFFF. Mask 0x1 writes console pairs, each preceded by byte 1. Always write a zero byte to end the block. Object data with float(dwParam) and MID_SAVEOBJECT, then packet DataLen, all DataLen bytes and GetWordCRC for each object. Write FFFFFFFF, per-object attachments then links, trailing zero. Release, OK even on helper early return. [L C12](../lifecycle/SPEC.md#c12--restore-messages-and-relationship-pass).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SaveObjects 0x2258c` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveObjects 0xcc07` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveObjectData 0xced6` · `recon/engine/DE/NewNet/NetMgr.cpp::GetWordCRC 0x18518` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveAttachments 0xd35e` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_SaveInterlinks 0xd403`

<a id="api-restoreobjects"></a>

### RestoreObjects

`DRESULT RestoreObjects(char *pszRestoreFileName, DDWORD dwParam, DDWORD flags)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1090` · [comparison](#ob-restoreobjects)

Open rb or ERR. Read version/count and consume clocks, mask 0x1 applies clocks. Supplied portals require matching world/count else NI. Apply flags, recompute offset target−(now+offset), then check version 1113 (69 on mismatch). Read cvars as no-command assignments, string stream error 77. Create all, assign word IDs, rewind to restore MID_LOADOBJECT payloads with float(dwParam), then attachments and links. Missing class or sky index ≥30 gives 58. Payload CRC mismatch before callback or unread bytes after it gives 77. Attachment/link target outside object count gives ERR. Propagate add errors, normalize FINISHED (2) to OK and release. Earlier mutations can survive failure. [L C12](../lifecycle/SPEC.md#c12--restore-messages-and-relationship-pass).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_RestoreObjects 0x225fc` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreObjects 0xd4b2` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_CreateNextObject 0xd89b` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreNextObject 0xdedc` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreAttachments 0xe05f` · `recon/engine/units/engine_avp2/game_serialize.cpp::sm_RestoreInterlinks 0xe128` · `recon/engine/DE/NewNet/NetMgr.cpp::GetWordCRC 0x18518`

## Server audio handles

<a id="api-playsound"></a>

### PlaySound

`DRESULT PlaySound(PlaySoundInfo *pPlaySoundInfo)` · slot · caller `AppHeaders/engineobjects.c:412` · [comparison](#ob-playsound)

ERR on NULL request, no world, attached without object or used-file failure. Ambient/3D clamp inner and outer independently to [1,65000]. Any GETHANDLE, LOOP, TIME, TIMESYNC or ATTACHED selects track. ATTACHED clears CLIENTLOCAL. Nonloop TIME/TIMESYNC/ATTACHED needs sound data else ERR. Allocate track or ERR, expose only with GETHANDLE, initialize at game time, clear handle and free on init failure. Track init also requires an object for CLIENTLOCAL, creates a sound link for ATTACHED or stores the local object otherwise. Spatial origin is the attached position or supplied position. Allocate shared object-map ID or fail, mark sound changes 3 and prepend success. Otherwise copy request to EVENT_PLAYSOUND. OK, delivery later.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_PlaySound 0x2462c` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::AddSound 0x27cff` · `recon/engine/DE/MiniServ/SoundTrack.cpp::CSoundTrack::Init 0x29038` · `recon/engine/DE/MiniServ/SoundTrack.cpp::CSoundTrack::Update 0x2922d`

<a id="api-getsoundduration"></a>

### GetSoundDuration

`DRESULT GetSoundDuration(HSOUNDDE hSound, DFLOAT *fDuration)` · slot · caller `ObjectDLL/SoundFX.cpp:493` · [comparison](#ob-getsoundduration)

NULL or no associated sound data INVALID. Else copy stored duration in seconds and OK. Requires output on success.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetSoundDuration 0x24641` · `recon/engine/DE/MiniServ/SoundTrack.cpp::CSoundTrack::Init 0x29038`

<a id="api-issounddone"></a>

### IsSoundDone

`DRESULT IsSoundDone(HSOUNDDE hSound, DBOOL *bDone)` · slot · caller `ObjectDLL/Anim_Sound.cpp:556` · [comparison](#ob-issounddone)

NULL INVALID. Else write true iff sound data exists and time left is not greater than zero. Untimed track always false. Timed tracks start at duration + min(0.5 s, duration/2). Each simulation step before shell Update subtract frame seconds with a floor of zero. Attached spatial tracks follow changed owner position unless removing. OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_IsSoundDone 0x2468d` · `recon/engine/DE/MiniServ/SoundTrack.cpp::CSoundTrack::Init 0x29038` · `recon/engine/DE/MiniServ/SoundTrack.cpp::CSoundTrack::Update 0x2922d` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::UpdateSounds 0x26b66` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b`

<a id="api-killsound"></a>

### KillSound

`DRESULT KillSound(HSOUNDDE hSound)` · slot · caller `ObjectDLL/AI_Mgr.cpp:263` · [comparison](#ob-killsound)

Requires handle. Only GETHANDLE tracks get time left zero and removal requested. After sm_FinishUpdateFrame, RemoveSounds unlinks, terminates and frees marked tracks only at zero client refs. Unretained nonloops can mark themselves on expiry with zero refs. Always OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_KillSound 0x246eb` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::RemoveSounds 0x26ba0` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::Update 0x26c3b` · `recon/engine/DE/MiniServ/SoundTrack.cpp::CSoundTrack::Update 0x2922d`

## Clients, input and session

<a id="api-getnextclient"></a>

### GetNextClient

`HCLIENT GetNextClient(HCLIENT hPrev)` · slot · caller `ObjectDLL/BloodServerShell.cpp:2062` · [comparison](#ob-getnextclient)

NULL starts at first live client in manager link order, empty gives NULL. Otherwise successor, NULL at head. No in-world test.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetNextClient 0x24260`

<a id="api-getnextclientref"></a>

### GetNextClientRef

`HCLIENTREF GetNextClientRef(HCLIENTREF hRef)` · slot · caller `ObjectDLL/BloodServerShell.cpp:206` · [comparison](#ob-getnextclientref)

Separate saved-reference list. NULL starts at head.next. Advance one link, NULL at head. Used to match rejoining clients.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetNextClientRef 0x24298`

<a id="api-getclientrefinfoflags"></a>

### GetClientRefInfoFlags

`DDWORD GetClientRefInfoFlags(HCLIENTREF hClient)` · slot · caller `ObjectDLL/BloodServerShell.cpp:210` · [comparison](#ob-getclientrefinfoflags)

Only CFLAG_LOCAL maps to CIF_LOCAL=1. NULL or other flags alone give 0.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClientRefInfoFlags 0x242be`

<a id="api-getclientrefname"></a>

### GetClientRefName

`DBOOL GetClientRefName(HCLIENTREF hClient, char *pName, int maxLen)` · slot · caller `ObjectDLL/BloodServerShell.cpp:216` · [comparison](#ob-getclientrefname)

NULL reference writes first byte zero and returns false. Otherwise copy saved name via strncpy(N−1), true.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClientRefName 0x242d1`

<a id="api-getclientrefobject"></a>

### GetClientRefObject

`HOBJECT GetClientRefObject(HCLIENTREF hClient)` · slot · caller `ObjectDLL/BloodServerShell.cpp:230` · [comparison](#ob-getclientrefobject)

NULL reference returns NULL. Resolve saved object ID now. Require in-range object record, else NULL.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClientRefObject 0x242fc` · `recon/engine/DE/MiniServ/S_Object.cpp::sm_FindObject 0x1f726`

<a id="api-getclientid"></a>

### GetClientID

`DDWORD GetClientID(HCLIENT hClient)` · slot · caller `ObjectDLL/BloodServerShell.cpp:267` · [comparison](#ob-getclientid)

NULL returns unsigned FFFFFFFF. Otherwise return manager client ID without checking connection or world.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClientID 0x24318`

<a id="api-getclientping"></a>

### GetClientPing

`DRESULT GetClientPing(HCLIENT hClient, float &ping)` · virtual · caller `ObjectDLL/BloodServerShell.cpp:2065` · [comparison](#ob-getclientping)

NULL INVALID. Missing connection NI. Copy current connection ping in seconds, OK. Scoreboard converts to word milliseconds in BloodServerShell.cpp:2067–2068.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::GetClientPing 0x21a82` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::CheckUnguaranteedInternal 0x1995a`

<a id="api-getclientname"></a>

### GetClientName

`DBOOL GetClientName(HCLIENT hClient, char *pName, int maxLen)` · slot · caller `ObjectDLL/BloodServerShell.cpp:203` · [comparison](#ob-getclientname)

NULL false with output untouched. Else copy live name with strncpy(N−1), true. Unlike saved reference, no clearing on failure.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClientName 0x2432c`

<a id="api-setclientuserdata"></a>

### SetClientUserData

`void SetClientUserData(HCLIENT hClient, void *pData)` · slot · caller `ObjectDLL/BloodServerShell.cpp:322` · [comparison](#ob-setclientuserdata)

NULL client ignored. Store arbitrary borrowed pointer including NULL, no ownership validation, callbacks or movement mutation.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetClientUserData 0x243cc`

<a id="api-getclientuserdata"></a>

### GetClientUserData

`void* GetClientUserData(HCLIENT hClient)` · slot · caller `ObjectDLL/BloodServerShell.cpp:177` · [comparison](#ob-getclientuserdata)

NULL client returns NULL. Otherwise read last stored pointer, no liveness or type checks.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetClientUserData 0x243df`

<a id="api-setclientviewpos"></a>

### SetClientViewPos

`DRESULT SetClientViewPos(HCLIENT hClient, DVector *pPos)` · slot · caller `ObjectDLL/PlayerObj.cpp:1834` · [comparison](#ob-setclientviewpos)

NULL client INVALID. Copy view point immediately and return OK. Position pointer required. Later visibility uses client view per [N O01](../servernet/SPEC.md#o01-per-recipient-visibility).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SetClientViewPos 0x24408`

<a id="api-iscommandon"></a>

### IsCommandOn

`DBOOL IsCommandOn(HCLIENT hClient, int command)` · slot · caller `ObjectDLL/PlayerObj.cpp:769` · [comparison](#ob-iscommandon)

NULL client or signed command ≥255 false. Else return byte at current command buffer index. Negative values pass guard and are unsafe. No consumption. [N I03](../servernet/SPEC.md#i03-server-command-and-completion-dispatch).

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_IsCommandOn 0x244c4`

<a id="api-updatesessionname"></a>

### UpdateSessionName

`DRESULT UpdateSessionName(const char* sName)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1596` · [comparison](#ob-updatesessionname)

No main driver NI, base driver ERR. TCP reuses sufficient storage or reallocates length+1, OK or allocation ERR, NULL unsafe. DirectPlay requires name, active state, interface and host, refreshes name then calls SetSessionDesc, ERR on failure.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_UpdateSessionName 0x22695` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::SetSessionName 0x188fd` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CBaseDriver::SetSessionName 0x8ec8` · `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::SetSessionName 0x2a693` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CDPlayDriver2::SetSessionName 0x9c56`

<a id="api-getsessionname"></a>

### GetSessionName

`DRESULT GetSessionName(char* sName, DDWORD dwBufferSize)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1532` · [comparison](#ob-getsessionname)

NULL buffer INVALID. Missing driver clears first byte then NI. Base driver ERR. TCP clears first byte, copies up to N with N−1 forced NUL if named, OK, N=0 unsafe. DirectPlay requires active interface, N>0 and strlen<N, else ERR. Full copy on OK.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_GetSessionName 0x226aa` · `recon/engine/DE/NewNet/NetMgr.cpp::CNetMgr::GetSessionName 0x188d8` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CBaseDriver::GetSessionName 0x593a` · `recon/engine/DE/NewNet/tcpdriver.cpp::TCPDriver::GetSessionName 0x2a665` · `recon/engine/DE/NewNet/DPlayDriver2.cpp::CDPlayDriver2::GetSessionName 0x9cb1`

<a id="api-sendtoserverapp"></a>

### SendToServerApp

`DRESULT SendToServerApp(char *pMsg)` · slot · caller `ObjectDLL/BloodServerShell.cpp:1699` · [comparison](#ob-sendtoserverapp)

If app handler installed invoke ShellMessageFn now with original pointer and return its result. Otherwise NF.

`recon/engine/DE/MiniServ/serverde_impl.cpp::si_SendToServerApp 0x22752`

## Routing and message ownership

<a id="api-startmessage"></a>

### StartMessage

`HMESSAGEWRITE StartMessage(HCLIENT hSendTo, DBYTE messageID)` · virtual · caller `ObjectDLL/AncientOne.cpp:116` · [comparison](#ob-startmessage)

Allocate server message, store TOCLIENT, client (NULL broadcasts) and byte ID outside payload. No send until End. [N M01](../servernet/SPEC.md#m01-game-message-envelope-and-routing).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartMessage 0x21fa3` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::GetPacket 0x2881a`

<a id="api-startmessagetoobject"></a>

### StartMessageToObject

`HMESSAGEWRITE StartMessageToObject(LPBASECLASS pSender, HOBJECT hSendTo, DDWORD messageID)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1490` · [comparison](#ob-startmessagetoobject)

Either sender instance or receiver NULL returns NULL. Otherwise allocate and capture sender handle, target and dword ID. Callback only at End. [L M06](../lifecycle/SPEC.md#m06--synchronous-object-transport).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartMessageToObject 0x21f38`

<a id="api-startspecialeffectmessage"></a>

### StartSpecialEffectMessage

`HMESSAGEWRITE StartSpecialEffectMessage(LPBASECLASS pObject)` · virtual · caller `ObjectDLL/BulletImpactSFX.cpp:39` · [comparison](#ob-startspecialeffectmessage)

NULL instance gives NULL. Store its handle and OBJECTSFX route. On End replace persistent payload excluding byte 0, update BSP eligibility, no separate dirty delta. Delivered on NEW per [N M08](../servernet/SPEC.md#m08-persistent-and-instant-special-effects).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartSpecialEffectMessage 0x22095` · `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SetObjectSFXMessage 0x22306` · `recon/engine/DE/MiniServ/S_Object.cpp::sm_SetObjectSpecialEffectMessage 0x1f79d`

<a id="api-startinstantspecialeffectmessage"></a>

### StartInstantSpecialEffectMessage

`HMESSAGEWRITE StartInstantSpecialEffectMessage(DVector *pPos)` · virtual · caller `ObjectDLL/ClientExplosionSFX.cpp:61` · [comparison](#ob-startinstantspecialeffectmessage)

NULL position gives NULL. Snapshot position. On End send ID 18 without game ID suffix, sole local client directly, otherwise origin PVS objects with clients. No retained object state. [N M08](../servernet/SPEC.md#m08-persistent-and-instant-special-effects).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::StartInstantSpecialEffectMessage 0x2203a` · `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendSFXMessage 0x22324` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendToVisibleClients 0x28536` · `recon/engine/DE/MiniServ/ServerMgr.cpp::sm_SendClientInfo 0x28628`

<a id="api-endmessage"></a>

### EndMessage

`DRESULT EndMessage(HMESSAGEWRITE hMessage)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1492` · [comparison](#ob-endmessage)

Equivalent to EndMessage2(h,128), including NULL INVALID and release after dispatch.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage 0x22211` · `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage2 0x22112`

<a id="api-endmessage2"></a>

### EndMessage2

`DRESULT EndMessage2(HMESSAGEWRITE hMessage, DDWORD flags)` · virtual · caller `ObjectDLL/BaseCharacter.cpp:263` · [comparison](#ob-endmessage2)

NULL INVALID. Client appends byte game ID after payload, sends ID 13 to one or all. Object invokes SendToObject now. Persistent SFX replaces data. These release then return route result. Instant SFX and shell routes release and return OK even if sender reports error. Unknown route ERR without release. Local, no grouping bits or length >255 sends directly, else group by guaranteed mask 0x80 and fast mask 0x2. Masks 0x1 and 0x2 enable grouping. [N N05](../servernet/SPEC.md#n05-grouping-capacity-and-compression), M01, M08.

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::EndMessage2 0x22112` · `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToClient 0x22225` · `recon/engine/DE/MiniServ/S_Net.cpp::sm_AddOrQueueClientMessage 0x1e15d` · `recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToServer 0x2234a`

<a id="api-sendtoobject"></a>

### SendToObject

`DRESULT SendToObject(LMessage &msg, DDWORD msgID, HOBJECT hSender, HOBJECT hSendTo, DDWORD flags)` · virtual · caller `ObjectDLL/SoccerObjects.cpp:342` · [comparison](#ob-sendtoobject)

NULL target INVALID. Reset cursor to 1, set ID, invoke target ObjectMessageFn synchronously with supplied sender (may be NULL), dword ID and same message. Ignore callback result and flags. OK without release. [L M06](../lifecycle/SPEC.md#m06--synchronous-object-transport).

`recon/engine/DE/MiniServ/serverde_impl.cpp::LTServerDE::SendToObject 0x22298`

<a id="api-c.createmessage"></a>

### CommonLT::CreateMessage

`DRESULT CreateMessage(LMessage* &pMsg)` · virtual · caller `ObjectDLL/SoccerObjects.cpp:339` · [comparison](#ob-c.createmessage)

Get server packet, return its LMessage by reference and OK. No routing metadata set here. Caller owns release. SoccerObjects.cpp:339–345 writes once and sends twice.

`recon/engine/DE/MiniServ/serverde_impl.cpp::ServerCommonLT::CreateMessage 0x21a4f` · `recon/engine/DE/MiniServ/ServerMgr.cpp::CServerMgr::GetPacket 0x2881a`

<a id="api-l.writebyte"></a>

### LMessage::WriteByte

`DRESULT WriteByte(DBYTE val)` · virtual · caller `ObjectDLL/SoccerObjects.cpp:341` · [comparison](#ob-l.writebyte)

Append team byte at current packet cursor, OK even on overflow per B. No send.

`recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteByte 0x12de6`

<a id="api-l.release"></a>

### LMessage::Release

`DRESULT Release()` · virtual · caller `ObjectDLL/SoccerObjects.cpp:345` · [comparison](#ob-l.release)

Drop packet reference and return OK. Soccer goal explicitly does this after both synchronous deliveries.

`recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::Release 0x12a63`

## CSBase field operations

<a id="api-writetomessagefloat"></a>

### WriteToMessageFloat

`DRESULT WriteToMessageFloat(HMESSAGEWRITE hMessage, float val)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6778` · [comparison](#ob-writetomessagefloat)

B write one IEEE binary32, 4 bytes, no numeric rejection.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageFloat 0x485f` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteFloat 0x12e19`

<a id="api-writetomessagebyte"></a>

### WriteToMessageByte

`DRESULT WriteToMessageByte(HMESSAGEWRITE hMessage, DBYTE val)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6805` · [comparison](#ob-writetomessagebyte)

B write one unsigned byte.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageByte 0x48aa` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteByte 0x12de6`

<a id="api-writetomessageword"></a>

### WriteToMessageWord

`DRESULT WriteToMessageWord(HMESSAGEWRITE hMessage, D_WORD val)` · virtual · caller `ObjectDLL/BloodServerShell.cpp:2067` · [comparison](#ob-writetomessageword)

B write unsigned 16-bit little endian.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageWord 0x48f1` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteWord 0x12df7`

<a id="api-writetomessagedword"></a>

### WriteToMessageDWord

`DRESULT WriteToMessageDWord(HMESSAGEWRITE hMessage, DDWORD val)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6774` · [comparison](#ob-writetomessagedword)

B write unsigned 32-bit little endian.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageDWord 0x4938` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteDWord 0x12e08`

<a id="api-writetomessagestring"></a>

### WriteToMessageString

`DRESULT WriteToMessageString(HMESSAGEWRITE hMessage, char *pStr)` · virtual · caller `ObjectDLL/BloodServerShell.cpp:610` · [comparison](#ob-writetomessagestring)

B raw write through NUL, NULL input writes single zero. Length including NUL narrows to word, no prefix.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageString 0x497f` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteString 0x12e2e` · `recon/libs/packet/Packet.cpp::CPacket::WriteString 0x1b0fd` · `recon/libs/packet/Packet.cpp::CPacket::WriteRaw 0x1b130`

<a id="api-writetomessagevector"></a>

### WriteToMessageVector

`DRESULT WriteToMessageVector(HMESSAGEWRITE hMessage, DVector *pVal)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6767` · [comparison](#ob-writetomessagevector)

B, NULL vector INVALID. Three separate floats x,y,z (12 bytes). Partial writes possible.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageVector 0x49c6` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteVector 0x12e66`

<a id="api-writetomessagerotation"></a>

### WriteToMessageRotation

`DRESULT WriteToMessageRotation(HMESSAGEWRITE hMessage, DRotation *pVal)` · virtual · caller `ObjectDLL/BulletImpactSFX.cpp:42` · [comparison](#ob-writetomessagerotation)

B, NULL rotation INVALID. Four separate floats x,y,z,spin (16 bytes), no compression.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageRotation 0x4ab0` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteRotation 0x12edf`

<a id="api-writetomessagecompvector"></a>

### WriteToMessageCompVector

`DRESULT WriteToMessageCompVector(HMESSAGEWRITE hMessage, DVector *pVal)` · virtual · caller `ObjectDLL/ClientGibFX.cpp:108` · [comparison](#ob-writetomessagecompvector)

B, NULL vector INVALID. Nine bytes. Largest absolute component A wins, ties X then Y then Z. Remaining B,C in xyz order truncate abs(v)/abs(A)*262143 without zero guard. Write signed float A, low words B,C and order byte. Bits 7:6 axis 0/1/2, 5 and 2 relative sign differences (zero positive), 4:3 and 1:0 high pairs B,C. [N M05](../servernet/SPEC.md#m05-compressed-position-and-vector).

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageCompVector 0x4a14` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteCompVector 0x12ea1` · `recon/engine/DE/Shared/impl_common.cpp::ic_WriteCompressVector 0xfb89`

<a id="api-writetomessagecompposition"></a>

### WriteToMessageCompPosition

`DRESULT WriteToMessageCompPosition(HMESSAGEWRITE hMessage, DVector *pVal)` · virtual · caller `ObjectDLL/ClientGibFX.cpp:107` · [comparison](#ob-writetomessagecompposition)

B, NULL vector INVALID. Requires helper world. Per axis truncate (value−min)*inverseExtent*65536 to unsigned and write low word XYZ. No saturation, normalized 1 wraps to 0. Combined high byte computed but omitted. Six bytes despite SDK comment. [N M05](../servernet/SPEC.md#m05-compressed-position-and-vector).

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageCompPosition 0x4a62` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteCompPos 0x12eb4` · `recon/engine/DE/Shared/impl_common.cpp::ic_WriteCompressWorldPosition 0xfe80` · `recon/engine/DE/Shared/impl_common.cpp::ic_EncodeCompressWorldPosition 0xfddd` · `recon/engine/DE/Shared/impl_common.cpp::ic_ReallyWriteCompressWorldPosition 0xfe50`

<a id="api-writetomessagehstring"></a>

### WriteToMessageHString

`DRESULT WriteToMessageHString(HMESSAGEWRITE hMessage, HSTRING hString)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:1491` · [comparison](#ob-writetomessagehstring)

B write word FFFF for NULL, 0 for empty singleton, otherwise byte count including NUL then raw bytes, count narrowed to word.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageHString 0x4afe` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteHString 0x12fcc` · `recon/engine/DE/win/stringmgr.cpp::str_GetStringBytes 0x2991b`

<a id="api-writetomessagehmessageread"></a>

### WriteToMessageHMessageRead

`DRESULT WriteToMessageHMessageRead(HMESSAGEWRITE hMessage, HMESSAGEREAD hDataMessage)` · virtual · caller `ObjectDLL/PlayerObj.cpp:6678` · [comparison](#ob-writetomessagehmessageread)

B write word child length minus reserved byte then copy all payload bytes from index 1 regardless of cursor. NULL child takes FFFF branch in callee. Does not release child. Self nesting unsafe.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageHMessageRead 0x4b8c` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteMessage 0x12f3c`

<a id="api-writetomessageobject"></a>

### WriteToMessageObject

`DRESULT WriteToMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObj)` · virtual · caller `ObjectDLL/ClientCastLineSFX.cpp:43` · [comparison](#ob-writetomessageobject)

B write object ID word, FFFF NULL. Saving mask 0x1 selects serialization ID instead. OK. [N M04](../servernet/SPEC.md#m04-object-references).

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToMessageObject 0x4c26` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::WriteObject 0x12e54` · `recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::WriteObject 0x28b38`

<a id="api-writetoloadsavemessageobject"></a>

### WriteToLoadSaveMessageObject

`DRESULT WriteToLoadSaveMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObject)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6766` · [comparison](#ob-writetoloadsavemessageobject)

Same as WriteToMessageObject even outside save. The packet selects saving mode.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::WriteToLoadSaveMessageObject 0x4c26` · `recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::WriteObject 0x28b38`

<a id="api-readfrommessagefloat"></a>

### ReadFromMessageFloat

`float ReadFromMessageFloat(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:790` · [comparison](#ob-readfrommessagefloat)

B read binary32, NULL message gives 0.0f.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageFloat 0x4c6d` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadFloatFL 0x12af1`

<a id="api-readfrommessagebyte"></a>

### ReadFromMessageByte

`DBYTE ReadFromMessageByte(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:789` · [comparison](#ob-readfrommessagebyte)

B read unsigned byte, NULL message gives 0.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageByte 0x4cbd` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadByteFL 0x12a6e`

<a id="api-readfrommessageword"></a>

### ReadFromMessageWord

`D_WORD ReadFromMessageWord(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/PlayerObj.cpp:6473` · [comparison](#ob-readfrommessageword)

B read unsigned LE word, NULL message gives 0.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageWord 0x4d09` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadWordFL 0x12ab0`

<a id="api-readfrommessagedword"></a>

### ReadFromMessageDWord

`DDWORD ReadFromMessageDWord(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6869` · [comparison](#ob-readfrommessagedword)

B read unsigned LE dword, NULL message gives 0.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageDWord 0x4d57` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadDWordFL 0x12ad1`

<a id="api-readfrommessagestring"></a>

### ReadFromMessageString

`char* ReadFromMessageString(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/BloodServerShell.cpp:405` · [comparison](#ob-readfrommessagestring)

NULL message returns NULL. Borrow pointer into packet at cursor. Advance through first NUL or max/allocation boundary then one more, without DataLen check or automatic rewind.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageString 0x4da3` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadStringPointer 0x12a5b` · `recon/libs/packet/Packet.cpp::CPacket::ReadString 0x1b064`

<a id="api-readfrommessagevector"></a>

### ReadFromMessageVector

`void ReadFromMessageVector(HMESSAGEREAD hMessage, DVector *pVal)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6862` · [comparison](#ob-readfrommessagevector)

B read three floats x,y,z then one rewind check. Either NULL leaves output untouched.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageVector 0x4de5` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadVectorFL 0x12c2b`

<a id="api-readfrommessagerotation"></a>

### ReadFromMessageRotation

`void ReadFromMessageRotation(HMESSAGEREAD hMessage, DRotation *pVal)` · virtual · caller `ObjectDLL/KeyData.cpp:153` · [comparison](#ob-readfrommessagerotation)

B read four floats x,y,z,spin then one rewind check. Either NULL leaves output untouched.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageRotation 0x4ec6` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadRotationFL 0x12cc3`

<a id="api-readfrommessagecompvector"></a>

### ReadFromMessageCompVector

`void ReadFromMessageCompVector(HMESSAGEREAD hMessage, DVector *pVal)` · virtual · caller `ObjectDLL/PlayerObj.cpp:2536` · [comparison](#ob-readfrommessagecompvector)

Either NULL no write. Read A, low B,C words and order. Merge high pairs, multiply A by each integer then divide by 262144, flip by sign bits, undo permutation. Axis 3 defaults to X. B rewind once. [N M05](../servernet/SPEC.md#m05-compressed-position-and-vector).

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageCompVector 0x4e30` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadCompVectorFL 0x12c73` · `recon/engine/DE/Shared/impl_common.cpp::ic_ReadCompressVector 0xfd04`

<a id="api-readfrommessageobject"></a>

### ReadFromMessageObject

`HOBJECT ReadFromMessageObject(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/BloodServerShell.cpp:435` · [comparison](#ob-readfrommessageobject)

NULL message NULL. Read word and resolve R, then B rewind. Missing or FFFF returns NULL.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageObject 0x4f11` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadObjectFL 0x12c07` · `recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::ReadObjectFL 0x28aa8`

<a id="api-readfromloadsavemessageobject"></a>

### ReadFromLoadSaveMessageObject

`DRESULT ReadFromLoadSaveMessageObject(HMESSAGEREAD hMessage, HOBJECT *hObject)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:6861` · [comparison](#ob-readfromloadsavemessageobject)

Either NULL INVALID. Otherwise R resolution, B rewind and OK even on unmapped ID. No separate mode switch.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromLoadSaveMessageObject 0x4fa9` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadObjectFL 0x12c07` · `recon/engine/DE/MiniServ/slmessagehelper.cpp::SLMessageHelper::ReadObjectFL 0x28aa8`

<a id="api-readfrommessagehstring"></a>

### ReadFromMessageHString

`HSTRING ReadFromMessageHString(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/AI_Mgr.cpp:991` · [comparison](#ob-readfrommessagehstring)

NULL message NULL. Word FFFF gives NULL, 0 creates empty singleton. Else construct owned string from cursor bytes then advance by count without checking termination against count. B rewind.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageHString 0x4f5d` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadHStringFL 0x12b8b` · `recon/engine/DE/win/stringmgr.cpp::str_CreateString 0x29791` · `recon/engine/DE/win/stringmgr.cpp::str_GetStringBytes 0x2991b`

<a id="api-readfrommessagehmessageread"></a>

### ReadFromMessageHMessageRead

`HMESSAGEREAD ReadFromMessageHMessageRead(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/BloodServerShell.cpp:407` · [comparison](#ob-readfrommessagehmessageread)

NULL message NULL. Allocate packet, read word. FFFF returns NULL before parent rewind. Else copy that many bytes one by one, retain child, child cursor 1, B rewind parent. Empty child valid.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ReadFromMessageHMessageRead 0x4ff7` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ReadMessageFL 0x12d3a`

<a id="api-endhmessageread"></a>

### EndHMessageRead

`void EndHMessageRead(HMESSAGEREAD hMessage)` · virtual · caller `ObjectDLL/PlayerObj.cpp:524` · [comparison](#ob-endhmessageread)

NULL no-op apart from diagnostic. Otherwise release one packet reference, no routing or reader-kind check.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::EndHMessageRead 0x5047` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::Release 0x12a63`

<a id="api-resetread"></a>

### ResetRead

`void ResetRead(HMESSAGEREAD hRead)` · virtual · caller `ObjectDLL/Gib.cpp:234` · [comparison](#ob-resetread)

NULL ignored after diagnostic. Set cursor to 1 only, retain data and flags.

`recon/engine/units/engine_avp2/CSBase.cpp::CSBase::ResetRead 0x50c5` · `recon/engine/units/engine_avp2/lmessage.cpp::LMessageImpl::ResetPos 0x12f99`

## OpenBlood2 divergences

121 divergent · 50 missing · 18 equivalent within the stated scope. The 171 gaps comprise 5 critical, 69 high, 70 medium and 27 low. Rank reflects likely visible reach and consequence, with the five first fixes ordered individually. Other entries share rank within a tier. Critical identifies the first implementation and regression tests suggested here, not a measured frequency.

Paths below are relative to D:/Prog/OpenBlood2. The public surface checked for missing methods is src/game/legacy/server_de.h::ServerDE (line 94) and its base CSBase (line 34), plus src/game/server_adapter.h::ServerAdapter and the server implementation files. Constructor lambda names identify the assigned slot. Missing means no corresponding general callable operation on this surface. A specialized workaround may still exist. Divergent includes substantially related services with a different signature or semantics. Equivalent covers the stated valid domain and observable outputs, without requiring identical storage layout, diagnostics or unsafe behavior. Each port target refers to the strict implementation linked from the rule name, including its cited helpers. For missing SDK inlines recreate the thin SDK forwarding step as well.


### Critical impact

<a id="ob-createobjectprops"></a>

**1. [CreateObjectProps](#api-createobjectprops) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::CreateObjectProps L99`

src/engine/objects.cpp::Objects::parse_properties rejects unknown keys, duplicates and input over 16 KiB, and accepts an optional equals sign. Objects::create_props parses by class schema, injects Pos, Rotation and sometimes Name, then uses stacked contexts. Keep raw strings and expose the temporary head only during PRECREATE. This changes spawned AI and trigger defaults. Use cp_Parse for the token cursor and _FindProp for lookup. Do not expose fabricated missing fields. Port target `si_CreateObjectProps`.

<a id="ob-findobjectstouchingsphere"></a>

**2. [FindObjectsTouchingSphere](#api-findobjectstouchingsphere) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::CollectObjectsTouchingSphere L29`

CollectObjectsTouchingSphere uses alive slot order, rejects r outside 0..1e6, prefilters by per-axis dims+r and recomputes radius in double. Remove the box rejection, use cached terms, BSP membership and reverse visit order for area effects. Port si_RecurseAndFindObjectsInSphere with the cached terms maintained by ChangeObjectDimensions and SetupWorldModelDims. Port target `si_FindObjectsTouchingSphere`.

<a id="ob-findnamedobjects"></a>

**3. [FindNamedObjects](#api-findnamedobjects) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::FindNamedObjects L428`

Ascending slot snapshot plus prepend reverses fresh equal-name recipients and can include unnamed objects. Maintain insertion sequence and deliver oldest first, including across slot reuse. src/engine/objects.cpp::Objects::snapshot returns occupied records sorted by slot, so an address or slot sort cannot recover history. Port target `si_FindNamedObjects`.

<a id="ob-getpropgeneric"></a>

**4. [GetPropGeneric](#api-getpropgeneric) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetPropGeneric L281`

generic_property clears all fields, sets color from vector-like strings, clamps long, tests nonzero and uses parse_value and property_text. Restore native casts, partial scans, formatting and write set, including untouched data on miss. The conversion is in src/engine/objects.cpp::generic_property, also used during base-class setup. Port target `si_GetPropGeneric`.

<a id="ob-setobjectflags"></a>

**5. [SetObjectFlags](#api-setobjectflags) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetObjectFlags L145`

Rejects physical attached children, container gravity/solidity and various world/body changes. Writes flags without wake, dirty mask or spatial update. Restore ordered transition and refresh membership before another query. Port CanOptimizeObject and sm_UpdateInBspStatus together with the setter. Port target `si_SetObjectFlags`.

### High impact

<a id="ob-getclass"></a>

**6. [GetClass](#api-getclass) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetClass L69`

CaseLess registry accepts different case and an unknown name sets UnknownClass. Use exact keys and a nonfatal miss. See src/engine/objects.cpp::Objects::find_class and the CaseLess ordering in src/engine/objects.h. Port target `si_GetClass`.

<a id="ob-createobject"></a>

**7. [CreateObject](#api-createobject) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::CreateObject L90`

Objects::create uses copied creation state, validation and its own publication order. Adopt [L C03](../lifecycle/SPEC.md#c03--runtime-precreate-and-publication) and C08 failure and callback boundaries. src/engine/objects.cpp::Objects::create_object publishes a handle before PRECREATE and can reject a zero callback return. Share the caller creation struct and delay publication. Port target `si_CreateObject`.

<a id="ob-removeobject"></a>

**8. [RemoveObject](#api-removeobject) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::RemoveObject L108`

Objects::remove detaches now and marks pending. Delay detach and preserve [L R02](../lifecycle/SPEC.md#r02--frame-finish-and-cascade-order) cascade order. Port target `si_RemoveObject`.

<a id="ob-getnextobject"></a>

**9. [GetNextObject](#api-getnextobject) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetNextObject L182`

Objects::next_alive scans slots ascending and skips non-active entries. Walk live head order, stopping at partition boundary. Port target `si_GetNextObject`.

<a id="ob-getpropstring"></a>

**10. [GetPropString](#api-getpropstring) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetPropString L292`

Clears output first, rejects wrong type or oversized text with INVALID and otherwise copies NUL. Preserve miss buffer and emulate bounded prefix. Port target `si_GetPropString`.

<a id="ob-getpropreal"></a>

**11. [GetPropReal](#api-getpropreal) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetPropReal L307`

Uses generic conversion then writes even on miss. Check type first and leave caller default on failure. Port target `si_GetPropReal`.

<a id="ob-getpropbool"></a>

**12. [GetPropBool](#api-getpropbool) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetPropBool L317`

Uses generic truth test and writes even on miss. Require BOOL and preserve raw byte. Port target `si_GetPropBool`.

<a id="ob-getproprotationeuler"></a>

**13. [GetPropRotationEuler](#api-getproprotationeuler) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetPropRotationEuler entry)`

No typed Euler getter. Expose original Euler components before conversion. src/game/original/RotatingDoor.cpp::RotatingDoor::EngineMessageFn gets generic m_Vec and checks quaternion agreement. That bypass depends on generic conversion. Port target `si_GetPropRotationEuler`.

<a id="ob-parse"></a>

**14. [Parse](#api-parse) · missing**  
`src/game/legacy/server_de.h::ServerDE (no Parse entry)`

No public command tokenizer. Expose this cursor API to scripts and property construction. Port target `si_Parse`.

<a id="ob-random"></a>

**15. [Random](#api-random) · divergent**  
`src/game/server_lights.cpp::ServerAdapter::RandomFloat L9`

RandomFloat uses minstd_rand seeded 1 and rejects reversed, nonfinite or magnitude >1e6. Reproduce the shared CRT draw sequence and float intermediate. Port target `ic_Random`.

<a id="ob-intrandom"></a>

**16. [IntRandom](#api-intrandom) · divergent**  
`src/game/server_audio.cpp::ServerAdapter::RandomInt L145`

RandomInt uses uniform_int_distribution and rejects reversed bounds. Share the CRT stream and modulo rule. Port target `si_IntRandom`.

<a id="ob-getserverflags"></a>

**17. [GetServerFlags](#api-getserverflags) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetServerFlags entry)`

No combined flag getter. Expose live bits to the shell and cache callbacks. Port target `si_GetServerFlags`.

<a id="ob-setserverflags"></a>

**18. [SetServerFlags](#api-setserverflags) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SetServerFlags entry)`

No shell pause setter. Mask writes and gate simulation at the server step. Port target `si_SetServerFlags`.

<a id="ob-setnextupdate"></a>

**19. [SetNextUpdate](#api-setnextupdate) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetNextUpdate L113`

Objects::set_next_update rejects negatives and computes a double deadline. Keep a remaining float per object and subtract on its own turn. Port target `si_SetNextUpdate`.

<a id="ob-setobjectstate"></a>

**20. [SetObjectState](#api-setobjectstate) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetObjectState L265`

Rejects unknown states and mode 3 without positive period. Stores enum without relinking. Use the partition and global gate. Port target `si_SetObjectState`.

<a id="ob-pingobjects"></a>

**21. [PingObjects](#api-pingobjects) · divergent**  
`src/game/server_activation.cpp::ServerAdapter::PingObjects L47`

Filters candidates, excludes self, may ray-test and omits frame padding. Reuse PVS activation and exact timer reset. Port target `si_PingObjects`.

<a id="ob-createattachment"></a>

**22. [CreateAttachment](#api-createattachment) · divergent**  
`src/game/server_attachments.cpp::ServerAdapter::CreateAttachment L4`

Requires offsets and output, restricts chains and resolves pose eagerly. Adopt parent-list creation, optional arguments and [L A03](../lifecycle/SPEC.md#a03--attachment-motion-versus-display-pose) timing. Port target `si_CreateAttachment`.

<a id="ob-setobjectpos"></a>

**23. [SetObjectPos](#api-setobjectpos) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::TeleportObject L245`

No void slot. TeleportObject directly replaces position and clears contacts. Share native relocation path including riders. Port target `si_SetObjectPos`.

<a id="ob-teleportobject"></a>

**24. [TeleportObject](#api-teleportobject) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::TeleportObject L245`

Rejects attachments and world models, updates pose revision and writes position. Use teleport flags through FullMoveObject. Port target `si_TeleportObject`.

<a id="ob-moveobject"></a>

**25. [MoveObject](#api-moveobject) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::MoveObject L312`

Rejects reentrancy, limited types and separate solvers. Restore ordered nested moves with native flags and success contract. Port target `LTServerDE::MoveObject`.

<a id="ob-setobjectdims"></a>

**26. [SetObjectDims](#api-setobjectdims) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetObjectDims L203`

Direct assignment after validation. Run obstruction handling and return adjusted extents on failure. Port target `LTServerDE::SetObjectDims`.

<a id="ob-setobjectdims2"></a>

**27. [SetObjectDims2](#api-setobjectdims2) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::ResizeObject L106`

ResizeObject tests a proposed box, may shift height, cannot push or write adjusted extents. Implement push variant for stance changes. Port target `LTServerDE::SetObjectDims2`.

<a id="ob-setvelocity"></a>

**28. [SetVelocity](#api-setvelocity) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::SetVelocity L281`

Always writes accepted vectors, rejects attachments, containers and static brushes. Restore threshold and wake behavior. Port target `LTServerDE::SetVelocity`.

<a id="ob-setacceleration"></a>

**29. [SetAcceleration](#api-setacceleration) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::SetAcceleration L302`

Unconditional assignment on selected body types. Implement deadband and wake bit. Port target `LTServerDE::SetAcceleration`.

<a id="ob-setforceignorelimit"></a>

**30. [SetForceIgnoreLimit](#api-setforceignorelimit) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SetForceIgnoreLimit entry)`

No per-object threshold setter. Persist squared cutoff for touch force tests. src/game/original/WorldModelDebris.cpp::WorldModelDebris::Start relies on retaining all contacts for its zero-limit case. Port target `LTServerDE::SetForceIgnoreLimit`.

<a id="ob-setfrictioncoefficient"></a>

**31. [SetFrictionCoefficient](#api-setfrictioncoefficient) · divergent**  
`src/game/server_activation.cpp::ServerAdapter::ConfigureCharacterBody L7`

ConfigureCharacterBody binds mass too and restricts friction to 0..20005. Expose independent coefficient for integration. Port target `LTServerDE::SetFrictionCoefficient`.

<a id="ob-getstandingon"></a>

**32. [GetStandingOn](#api-getstandingon) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::GetMovementState L180`

GetMovementState derives movement state via probes. Provide stored support, exact handle and partial output writes. Port target `LTServerDE::GetStandingOn`.

<a id="ob-getlastcollision"></a>

**33. [GetLastCollision](#api-getlastcollision) · missing**  
`src/game/server_physics.cpp::ServerAdapter::GetContactNormal L187`

GetContactNormal only exposes record history. Add scoped collision context with restoration after nested callbacks. Port target `si_GetLastCollision`.

<a id="ob-intersectsegment"></a>

**34. [IntersectSegment](#api-intersectsegment) · divergent**  
`src/game/server_weapons.cpp::ServerAdapter::IntersectSegment L88`

World sweep then slot snapshot with preset filters and cleared output. Use native eligibility, callback and BSP tie order. Port target `ServerIntersectSegment`.

<a id="ob-castray"></a>

**35. [CastRay](#api-castray) · divergent**  
`src/game/server_sprites.cpp::ServerAdapter::CastRay L7`

bound_collision_ray uses 1e−8 and extends to ±1e7 bounds, no caller mutation. Use 10000-unit segment and exact cutoff. Port target `si_CastRay`.

<a id="ob-getobjectcontainers"></a>

**36. [GetObjectContainers](#api-getobjectcontainers) · divergent**  
`src/game/server_containers.cpp::ServerAdapter::GetContainers L47`

GetContainers retests geometric overlap in snapshot order. Enumerate existing links with caller cap. Port target `si_GetObjectContainers`.

<a id="ob-getpointcontainers"></a>

**37. [GetPointContainers](#api-getpointcontainers) · divergent**  
`src/game/server_containers.cpp::ServerAdapter::GetPointContainerCode L26`

GetPointContainerCode picks one snapshot match and may hide it. Supply ordered list and side effect. Guard physical buffer size separately. Port target `si_GetPointContainers`.

<a id="ob-alignrotation"></a>

**38. [AlignRotation](#api-alignrotation) · divergent**  
`src/game/server_cameras.cpp::ServerAdapter::AlignRotation L47`

Adapter uses only world up and atan2 yaw/pitch. engine/rotation_math.cpp::alignment_axes has a different first perturbation. Match native two-step fallback for vertical aim. Port target `ic_AlignRotation`.

<a id="ob-setobjectrotation"></a>

**39. [SetObjectRotation](#api-setobjectrotation) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::SetObjectRotation L275`

Normalizes, rejects tiny, attached, container and world model input. Restore brush dispatch, equality check and snap flag. Port target `si_SetObjectRotation`.

<a id="ob-rotateobject"></a>

**40. [RotateObject](#api-rotateobject) · divergent**  
`src/game/server_rotation.cpp::ServerAdapter::RotateWorldModel L10`

RotateWorldModel is a specialized mover. Provide same non-snap path for all supported handles. Port target `si_RotateObject`.

<a id="ob-getmodelnodetransform"></a>

**41. [GetModelNodeTransform](#api-getmodelnodetransform) · divergent**  
`src/game/server_models.cpp::ServerAdapter::GetModelNodeTransform L129`

Refreshes attachment before object_node_transform and samples fork animation clock. Use stored pose and tracker pair for muzzle and attachment queries. Review src/engine/model.cpp::pose_interval for time-to-key selection. Port target `ic_GetModelNodeTransform`.

<a id="ob-setmodelanimation"></a>

**42. [SetModelAnimation](#api-setmodelanimation) · divergent**  
`src/game/server_models.cpp::ServerAdapter::SetModelAnimation L58`

Reports invalid model/index as failure, resets single track on change. Preserve prior pose, transition flag and silent invalid-index handling. Port target `si_SetModelAnimation`.

<a id="ob-getmodelplaybackstate"></a>

**43. [GetModelPlaybackState](#api-getmodelplaybackstate) · divergent**  
`src/game/server_models.cpp::ServerAdapter::GetModelPlaybackState L91`

Reads cached done including at duration. Derive status from looping and the exact tracker sentinel, especially after loop changes. See src/engine/model.cpp::advance_animation for the completion latch. Port target `si_GetModelPlaybackState`.

<a id="ob-setobjectfilenames"></a>

**44. [SetObjectFilenames](#api-setobjectfilenames) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::SetModelFilenames L306`

SetModelFilenames covers only models, rejects NULL skin, lacks fallback and remap. Implement the shared model/sprite path. Port target `si_SetObjectFilenames`.

<a id="ob-setmodelfilenames"></a>

**45. [SetModelFilenames](#api-setmodelfilenames) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::SetModelFilenames L306`

Rejects long names, skips tracker reset on same model, clears hidden nodes on model change. Use shared replacement even for same file. Port target `si_SetObjectFilenames`.

<a id="ob-setportalflags"></a>

**46. [SetPortalFlags](#api-setportalflags) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SetPortalFlags entry)`

No mutation entry. Keep live portal state, replicate changes and feed visibility traversal. src/game/original/Door.cpp::Door::Move and Door::SetClosed flip a local portal_open bool. They do not update a named BSP portal. Port target `si_SetPortalFlags`.

<a id="ob-loadworld"></a>

**47. [LoadWorld](#api-loadworld) · missing**  
`src/game/legacy/server_de.h::ServerDE (no LoadWorld entry)`

No matching shell load entry. Preserve pre-start, reuse, object flag, partial failures and optional run phase. Port target `si_LoadWorld`.

<a id="ob-runworld"></a>

**48. [RunWorld](#api-runworld) · missing**  
`src/game/legacy/server_de.h::ServerDE (no RunWorld entry)`

No separate run entry. Expose post-load barrier with this callback and frame flush. Port target `si_RunWorld`.

<a id="ob-saveobjects"></a>

**49. [SaveObjects](#api-saveobjects) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SaveObjects L455`

save_objects validates support and flags, writes fork image with class versions, maps helper failure to ERR. Preserve ID allocation, payload and optional blocks for interoperable saves. Port target `si_SaveObjects`.

<a id="ob-restoreobjects"></a>

**50. [RestoreObjects](#api-restoreobjects) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::RestoreObjects L468`

restore_objects uses fork save store and blanket ERR mapping. Preserve native pass ordering, clock/portal timing and distinct failures. Port target `si_RestoreObjects`.

<a id="ob-playsound"></a>

**51. [PlaySound](#api-playsound) · divergent**  
`src/game/server_audio.cpp::ServerAdapter::PlayCharacterSound L32`

PlayCharacterSound and PlayObjectLoopSound split selected cases into local audio voices. Centralize flag handling, tracked versus event selection and writeback. Port target `si_PlaySound`.

<a id="ob-issounddone"></a>

**52. [IsSoundDone](#api-issounddone) · divergent**  
`src/game/server_audio.cpp::ServerAdapter::IsSoundDone L154`

Reads voice.done, rejects errored voices. Separate server time tracking from local clip completion. Port target `si_IsSoundDone`.

<a id="ob-setclientviewpos"></a>

**53. [SetClientViewPos](#api-setclientviewpos) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SetClientViewPos entry)`

No explicit view setter. Supply independent camera origin for visibility selection. Port target `si_SetClientViewPos`.

<a id="ob-iscommandon"></a>

**54. [IsCommandOn](#api-iscommandon) · missing**  
`src/game/legacy/server_de.h::ServerDE (no IsCommandOn entry)`

No current command table getter. Preserve held command state separately from input edge dispatch. src/game/original/PlayerUse.cpp::CPlayerObj::OnCommandUse handles a specific command, without serving arbitrary held-state queries. Port target `si_IsCommandOn`.

<a id="ob-startmessage"></a>

**55. [StartMessage](#api-startmessage) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::SendToClient L149`

SendToClient validates typed PlayerEvent and requires player. Support arbitrary byte ID, delayed finalization and broadcast. Port target `LTServerDE::StartMessage`.

<a id="ob-startmessagetoobject"></a>

**56. [StartMessageToObject](#api-startmessagetoobject) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::StartMessageToObject L649`

Allows NULL sender, rejects nonalive recipient and unregistered sender. Match original pointer checks and pending lifetime. Port target `LTServerDE::StartMessageToObject`.

<a id="ob-startspecialeffectmessage"></a>

**57. [StartSpecialEffectMessage](#api-startspecialeffectmessage) · divergent**  
`src/game/server_effects.cpp::ServerAdapter::PublishObjectParticles L226`

PublishObjectParticles and other typed publishers implement selected effects. Add persistent object-bound byte payload for newly visible clients. Port target `LTServerDE::StartSpecialEffectMessage`.

<a id="ob-startinstantspecialeffectmessage"></a>

**58. [StartInstantSpecialEffectMessage](#api-startinstantspecialeffectmessage) · divergent**  
`src/game/server_effects.cpp::ServerAdapter::PublishSparks L67`

PublishSparks and other typed publishers lack general PVS-routed instant packet. Route transient bytes by captured point. Port target `LTServerDE::StartInstantSpecialEffectMessage`.

<a id="ob-endmessage"></a>

**59. [EndMessage](#api-endmessage) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::EndMessage L670`

Only routed object messages, failure can follow receiver result. Share full routing and guaranteed default. Port target `LTServerDE::EndMessage`.

<a id="ob-endmessage2"></a>

**60. [EndMessage2](#api-endmessage2) · missing**  
`src/game/legacy/server_de.h::ServerDE (no EndMessage2 entry)`

No flags-bearing end. Restore route-specific release, suffix and grouping. Port target `LTServerDE::EndMessage2`.

<a id="ob-sendtoobject"></a>

**61. [SendToObject](#api-sendtoobject) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SendToObject entry)`

No reusable direct dispatch. Permit the same message to be read from the beginning by player and ball before one final release. Port target `LTServerDE::SendToObject`.

<a id="ob-writetomessagestring"></a>

**62. [WriteToMessageString](#api-writetomessagestring) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageString L227`

Writes 32-bit length and text without NUL, limit 4096. Use original terminator framing. Port target `CSBase::WriteToMessageString`.

<a id="ob-writetomessagecompvector"></a>

**63. [WriteToMessageCompVector](#api-writetomessagecompvector) · missing**  
`src/game/legacy/server_de.h::CSBase (no WriteToMessageCompVector entry)`

No compact vector method. Add exact encoder for effect directions. Port target `CSBase::WriteToMessageCompVector`.

<a id="ob-writetomessagecompposition"></a>

**64. [WriteToMessageCompPosition](#api-writetomessagecompposition) · missing**  
`src/game/legacy/server_de.h::CSBase (no WriteToMessageCompPosition entry)`

No compact position method. Use three words and test following field alignment. Port target `CSBase::WriteToMessageCompPosition`.

<a id="ob-writetomessagehstring"></a>

**65. [WriteToMessageHString](#api-writetomessagehstring) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageHString L280`

Writes dword sentinel or length excluding NUL. Restore word count and storage bytes. Port target `CSBase::WriteToMessageHString`.

<a id="ob-writetomessagehmessageread"></a>

**66. [WriteToMessageHMessageRead](#api-writetomessagehmessageread) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageHMessageRead L348`

nest uses dword size, 16 KiB limit and rejects NULL. Preserve distinct empty and NULL encodings. Port target `CSBase::WriteToMessageHMessageRead`.

<a id="ob-writetomessageobject"></a>

**67. [WriteToMessageObject](#api-writetomessageobject) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageObject L353`

Outside save unsupported. During save always writes dword null. Encode actual live or serialization ID by packet mode. Port target `CSBase::WriteToMessageObject`.

<a id="ob-writetoloadsavemessageobject"></a>

**68. [WriteToLoadSaveMessageObject](#api-writetoloadsavemessageobject) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToLoadSaveMessageObject L372`

Requires save payload and writes 32-bit list index or null. Use shared word-ID helper. Port target `CSBase::WriteToLoadSaveMessageObject`.

<a id="ob-readfrommessagestring"></a>

**69. [ReadFromMessageString](#api-readfrommessagestring) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageString L421`

read_text decodes length prefix and retains a copy, returns empty text on failure. Use a packet-backed NUL view and special cursor rule. Port target `CSBase::ReadFromMessageString`.

<a id="ob-readfrommessagecompvector"></a>

**70. [ReadFromMessageCompVector](#api-readfrommessagecompvector) · missing**  
`src/game/legacy/server_de.h::CSBase (no ReadFromMessageCompVector entry)`

No compact vector decoder. Preserve asymmetric 262143/262144 scaling. Port target `CSBase::ReadFromMessageCompVector`.

<a id="ob-readfrommessageobject"></a>

**71. [ReadFromMessageObject](#api-readfrommessageobject) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageObject L485`

Only load context allowed and field must be dword null. Resolve current object IDs also on ordinary packets. Port target `CSBase::ReadFromMessageObject`.

<a id="ob-readfromloadsavemessageobject"></a>

**72. [ReadFromLoadSaveMessageObject](#api-readfromloadsavemessageobject) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromLoadSaveMessageObject L522`

Requires loading, reads dword, invalid index ERR. Use mode-aware word lookup with successful NULL result. Port target `CSBase::ReadFromLoadSaveMessageObject`.

<a id="ob-readfrommessagehstring"></a>

**73. [ReadFromMessageHString](#api-readfrommessagehstring) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageHString L513`

Reads nullable dword-sized text without embedded NUL. Restore original count and ownership while validating backing memory. Port target `CSBase::ReadFromMessageHString`.

<a id="ob-readfrommessagehmessageread"></a>

**74. [ReadFromMessageHMessageRead](#api-readfrommessagehmessageread) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageHMessageRead L562`

Dword size and 16 KiB checked reader. Restore word and null branch, fresh cursor and reference. Port target `CSBase::ReadFromMessageHMessageRead`.

### Medium impact

<a id="ob-getgameinfo"></a>

**75. [GetGameInfo](#api-getgameinfo) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::set_game_settings L504`

Only derived net_game_type and two variables. Keep the opaque startup block and expose it with its length. Port target `si_GetGameInfo`.

<a id="ob-getnextinactiveobject"></a>

**76. [GetNextInactiveObject](#api-getnextinactiveobject) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetNextInactiveObject L193`

Filters ascending alive slots. Traverse inactive tail backwards, including newly moved entries. Port target `si_GetNextInactiveObject`.

<a id="ob-removeobjectfromlist"></a>

**77. [RemoveObjectFromList](#api-removeobjectfromlist) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::RemoveObjectFromList L418`

remove_from_list erases every match. Return after first unlink. Port target `si_RemoveObjectFromList`.

<a id="ob-getpropvector"></a>

**78. [GetPropVector](#api-getpropvector) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetPropVector L327`

Clears on miss and returns INVALID on wrong type. Preserve output and accept both native tags. Port target `si_GetPropVector`.

<a id="ob-getpropcolor"></a>

**79. [GetPropColor](#api-getpropcolor) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetPropVector L327`

No color slot. Route both tags to a corrected vector getter. Port target `si_GetPropVector`.

<a id="ob-getproplongint"></a>

**80. [GetPropLongInt](#api-getproplongint) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetPropLongInt entry)`

No typed long getter. Retain the source tag and truncate after float storage. src/game/original/SparksObj.cpp::SparksObj::ReadProp uses the generic bool for SparkSwitch. A typed LONGINT read of a BOOL must miss. Port target `si_GetPropLongInt`.

<a id="ob-setgameconvar"></a>

**81. [SetGameConVar](#api-setgameconvar) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetGameConVar L352`

Only assigns map text with limits 100 name bytes, 4096 value bytes and 1024 variables. Restore engine bindings, cached conversion and creation callback. Port target `si_SetGameConVar`.

<a id="ob-getvarvaluefloat"></a>

**82. [GetVarValueFloat](#api-getvarvaluefloat) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetVarValueFloat L372`

from_chars requires a complete finite number. Cache original prefix parse on assignment. Port target `si_GetVarValueFloat`.

<a id="ob-formatstring"></a>

**83. [FormatString](#api-formatstring) · divergent**  
`src/game/server_objectives.cpp::ServerAdapter::GetClientResourceString L43`

GetClientResourceString retrieves client text only. Add server resource selection, argument expansion and owned result. Port target `si_FormatString`.

<a id="ob-bprint"></a>

**84. [BPrint](#api-bprint) · missing**  
`src/game/legacy/server_de.h::ServerDE (no BPrint entry)`

No broadcast print entry. Add reliable text delivery with safe format handling. Port target `si_BPrint`.

<a id="ob-gettime"></a>

**85. [GetTime](#api-gettime) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetTime L118`

Casts Objects double time. Feed native frame clock and reset points through this getter. Port target `si_GetTime`.

<a id="ob-getframetime"></a>

**86. [GetFrameTime](#api-getframetime) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetFrameTime L123`

Casts Objects::frame_time. Use server step interval and pause semantics. Port target `si_GetFrameTime`.

<a id="ob-setdeactivationtime"></a>

**87. [SetDeactivationTime](#api-setdeactivationtime) · divergent**  
`src/game/server_activation.cpp::ServerAdapter::SetDeactivationTime L33`

Bounds seconds to 0..1e6, uses absolute deadlines. Use stored countdown, wake and update BSP membership. Port target `si_SetDeactivationTime`.

<a id="ob-setobjectuserflags"></a>

**88. [SetObjectUserFlags](#api-setobjectuserflags) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetObjectUserFlags L217`

Void assignment without replication or status. Restore change test, mark and status. Port target `si_SetObjectUserFlags`.

<a id="ob-setnetflags"></a>

**89. [SetNetFlags](#api-setnetflags) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SetNetFlags entry)`

No per-object network flag setter. Persist masked flags for stream choice. Port target `LTServerDE::SetNetFlags`.

<a id="ob-createinterobjectlink"></a>

**90. [CreateInterObjectLink](#api-createinterobjectlink) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::CreateInterObjectLink L445`

Objects::link agrees on normal pairs, maps invalid to ERR and rejects pending. Preserve statuses and pending window. Port target `si_CreateInterObjectLink`.

<a id="ob-removeattachment"></a>

**91. [RemoveAttachment](#api-removeattachment) · divergent**  
`src/game/server_attachments.cpp::ServerAdapter::RemoveAttachment L10`

Requires live endpoints and child backlink. Map errors separately and dirty parent after unlink. Port target `si_RemoveAttachment`.

<a id="ob-getworldbox"></a>

**92. [GetWorldBox](#api-getworldbox) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetWorldBox entry)`

No bounds pair accessor. Expose original BSP bounds for player checks. Port target `LTServerDE::GetWorldBox`.

<a id="ob-getobjectpos"></a>

**93. [GetObjectPos](#api-getobjectpos) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetObjectPos L229`

Refreshes attachment during read and returns status. Read stored server position without a pose update. Port target `si_GetObjectPos`.

<a id="ob-setobjectmass"></a>

**94. [SetObjectMass](#api-setobjectmass) · divergent**  
`src/game/server_activation.cpp::ServerAdapter::ConfigureCharacterBody L7`

ConfigureCharacterBody combines settings, requires positive mass ≤1e6 and model. Allow independent mass changes for each object. Port target `LTServerDE::SetObjectMass`.

<a id="ob-p.getfrictioncoefficient"></a>

**95. [PhysicsLT::GetFrictionCoefficient](#api-p.getfrictioncoefficient) · missing**  
`src/game/legacy/server_de.h::ServerDE (no PhysicsLT::GetFrictionCoefficient entry)`

No PhysicsLT getter. Return stored per-object friction to player code. Port target `PhysicsLT::GetFrictionCoefficient`.

<a id="ob-getpolytextureflags"></a>

**96. [GetPolyTextureFlags](#api-getpolytextureflags) · divergent**  
`src/game/server_weapons.cpp::ServerAdapter::IntersectSegment L88`

SegmentHit has flags but no independent packed-handle lookup. Expose original BSP mapping for later surface queries. Port target `LTServerDE::GetPolyTextureFlags`.

<a id="ob-getcontainercode"></a>

**97. [GetContainerCode](#api-getcontainercode) · divergent**  
`src/game/server_containers.cpp::ServerAdapter::GetContainers L47`

GetContainers derives ContainerInfo from an overlap. Provide direct code by handle. Port target `si_GetContainerCode`.

<a id="ob-getrotationvectors"></a>

**98. [GetRotationVectors](#api-getrotationvectors) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetRotationVectors entry)`

No four-pointer basis getter. Use the LT column convention for aim and view offsets. For example src/game/original/PlayerUse.cpp::CPlayerObj::OnCommandUse constructs a forward vector from angles, without a complete basis. Port target `LTServerDE::GetRotationVectors`.

<a id="ob-setuprotationmatrix"></a>

**99. [SetupRotationMatrix](#api-setuprotationmatrix) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SetupRotationMatrix entry)`

No matrix entry. Expose identity fallback and scale-independent quaternion conversion. Port target `ic_SetupRotationMatrix`.

<a id="ob-setupeuler"></a>

**100. [SetupEuler](#api-setupeuler) · divergent**  
`src/engine/properties.cpp::rotation_from_euler`

rotation_from_euler uses a direct half-angle quaternion. Preserve native signs and operation order by converting via matrix. Port target `LTServerDE::SetupEuler`.

<a id="ob-rotatearoundaxis"></a>

**101. [RotateAroundAxis](#api-rotatearoundaxis) · missing**  
`src/game/legacy/server_de.h::ServerDE (no RotateAroundAxis entry)`

No in-place arbitrary axis API. Preserve multiplication side and non-unit behavior. Port target `ic_RotateAroundAxis`.

<a id="ob-eulerrotatex"></a>

**102. [EulerRotateX](#api-eulerrotatex) · missing**  
`src/game/legacy/server_de.h::ServerDE (no EulerRotateX entry)`

No local X increment. Use current right for the X rotation. Port target `ic_EulerRotateX`.

<a id="ob-eulerrotatey"></a>

**103. [EulerRotateY](#api-eulerrotatey) · missing**  
`src/game/legacy/server_de.h::ServerDE (no EulerRotateY entry)`

No local Y increment. Use current up after preceding rotations. Port target `ic_EulerRotateY`.

<a id="ob-eulerrotatez"></a>

**104. [EulerRotateZ](#api-eulerrotatez) · missing**  
`src/game/legacy/server_de.h::ServerDE (no EulerRotateZ entry)`

No local Z increment. Preserve current forward as roll axis. Port target `ic_EulerRotateZ`.

<a id="ob-interpolaterotation"></a>

**105. [InterpolateRotation](#api-interpolaterotation) · divergent**  
`src/game/server_keyframes.cpp::ServerAdapter::InterpolateRotation L19`

Normalizes inputs/output, rejects extrapolation and switches at dot .9995. Use exact branch and weights for keyframes. Port target `ic_InterpolateRotation`.

<a id="ob-getobjectrotation"></a>

**106. [GetObjectRotation](#api-getobjectrotation) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetObjectRotation L249`

Refreshes attachment and reports INVALID on missing record. Read stored pose and restore status. Port target `si_GetObjectRotation`.

<a id="ob-scaleobject"></a>

**107. [ScaleObject](#api-scaleobject) · divergent**  
`src/game/server_activation.cpp::ServerAdapter::ScaleObject L20`

Rejects several types, attachments, negative and zero model scales. Apply raw scale separately from collision dimensions. Port target `si_ScaleObject`.

<a id="ob-getobjectcolor"></a>

**108. [GetObjectColor](#api-getobjectcolor) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetObjectColor L34`

Restricts to live models/sprites, returns unquantized floats together. Allow selective RGBA reads on all types. Port target `si_GetObjectColor`.

<a id="ob-setobjectcolor"></a>

**109. [SetObjectColor](#api-setobjectcolor) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::SetObjectColor L44`

Only accepts finite 0..1 on live models/sprites and stores floats. Quantize at write and compare bytes before dirtying. Port target `si_SetObjectColor`.

<a id="ob-setlightcolor"></a>

**110. [SetLightColor](#api-setlightcolor) · divergent**  
`src/game/server_lights.cpp::ServerAdapter::PublishLightEffect L19`

PublishLightEffect requires selected source classes and initializes a descriptor. Apply direct byte color updates preserving alpha. Port target `si_SetLightColor`.

<a id="ob-setlightradius"></a>

**111. [SetLightRadius](#api-setlightradius) · divergent**  
`src/game/server_lights.cpp::ServerAdapter::PublishLightEffect L19`

PublishLightEffect replaces an effect descriptor. Maintain independent light radius without clamping at this boundary. Port target `si_SetLightRadius`.

<a id="ob-getmodelnodehidestatus"></a>

**112. [GetModelNodeHideStatus](#api-getmodelnodehidestatus) · divergent**  
`src/game/server_models.cpp::ServerAdapter::GetModelNodeHideStatus L23`

node_index returns NF on miss, limits node count to 256 and requires live record. Restore node error code and lookup. Port target `ic_GetModelNodeHideStatus`.

<a id="ob-setmodelnodehidestatus"></a>

**113. [SetModelNodeHideStatus](#api-setmodelnodehidestatus) · divergent**  
`src/game/server_models.cpp::ServerAdapter::SetModelNodeHideStatus L35`

Uses per-node array and returns OK even on redundant writes. Restore NC, NODE and dirty notification. Port target `si_SetModelNodeHideStatus`.

<a id="ob-resetmodelanimation"></a>

**114. [ResetModelAnimation](#api-resetmodelanimation) · divergent**  
`src/game/server_models.cpp::ServerAdapter::ResetModelAnimation L81`

Invalid returns INVALID. Single animation.reset() omits paired pose and notification. Restore reset contract. Port target `si_ResetModelAnimation`.

<a id="ob-setmodellooping"></a>

**115. [SetModelLooping](#api-setmodellooping) · divergent**  
`src/game/server_models.cpp::ServerAdapter::SetModelLooping L98`

Assigns bool, faults invalid model and leaves cached done. Ignore nonmodel, derive completion and dirty on toggle. Port target `si_SetModelLooping`.

<a id="ob-getpointshade"></a>

**116. [GetPointShade](#api-getpointshade) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetPointShade entry)`

No server grid entry. Implement this sampler for AI light tests, independent of presentation mesh shading. src/game/original/AISave.cpp:330 names the unintegrated FindPosAroundObj/GetPointShade recovery case. Port target `si_GetPointShade`.

<a id="ob-getportalflags"></a>

**117. [GetPortalFlags](#api-getportalflags) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetPortalFlags entry)`

No named lookup. Preserve names and flags discarded at src/engine/world.cpp lines 316–323. Port target `si_GetPortalFlags`.

<a id="ob-setskydef"></a>

**118. [SetSkyDef](#api-setskydef) · divergent**  
`src/game/server_sky.cpp::ServerAdapter::SetSkyDefinition L4`

SetSkyDefinition validates through SkyState::set and only updates local state. Retain raw definition and per-client pending flag. Port target `si_SetSkyDef`.

<a id="ob-addobjecttosky"></a>

**119. [AddObjectToSky](#api-addobjecttosky) · divergent**  
`src/game/server_sky.cpp::ServerAdapter::AddSkyObject L13`

AddSkyObject uses registered IDs but only accepts bound brushes and sprites. Broaden acceptance and mark sky definition pending. Port target `si_AddObjectToSky`.

<a id="ob-cachefile"></a>

**120. [CacheFile](#api-cachefile) · missing**  
`src/game/legacy/server_de.h::ServerDE (no CacheFile entry)`

No shell cache entry. Bind to world cache phase and typed used-file registry. Port target `si_CacheFile`.

<a id="ob-getfilelist"></a>

**121. [GetFileList](#api-getfilelist) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetFileList entry)`

No directory list entry. Restore ordered merged list for voice enumeration. Port target `si_GetFileList`.

<a id="ob-getsoundduration"></a>

**122. [GetSoundDuration](#api-getsoundduration) · divergent**  
`src/game/server_audio.cpp::ServerAdapter::GetSoundDuration L163`

Checks voice clip, clears output first, returns bool. Require time-tracked data and preserve failure output. Port target `si_GetSoundDuration`.

<a id="ob-killsound"></a>

**123. [KillSound](#api-killsound) · divergent**  
`src/game/server_audio.cpp::ServerAdapter::KillSound L173`

retire_sound sends remote stop and calls audio.kill. Schedule removal on retained tracks and leave others unchanged. Port target `si_KillSound`.

<a id="ob-getnextclient"></a>

**124. [GetNextClient](#api-getnextclient) · missing**  
`src/game/server_clients.cpp::ServerAdapter::connect_client L11`

No iterator over connect_client records. Supply stable connection order and sentinel. Port target `si_GetNextClient`.

<a id="ob-getnextclientref"></a>

**125. [GetNextClientRef](#api-getnextclientref) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetNextClientRef entry)`

No reference cursor. Keep restore identities distinct from current clients. Port target `si_GetNextClientRef`.

<a id="ob-getclientrefname"></a>

**126. [GetClientRefName](#api-getclientrefname) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetClientRefName entry)`

No saved-name accessor. Provide original bounded prefix for rejoin matching. Port target `si_GetClientRefName`.

<a id="ob-getclientrefobject"></a>

**127. [GetClientRefObject](#api-getclientrefobject) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetClientRefObject entry)`

No saved reference lookup. Resolve IDs after object recreation. Port target `si_GetClientRefObject`.

<a id="ob-getclientid"></a>

**128. [GetClientID](#api-getclientid) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetClientID entry)`

No ID accessor at shell boundary. Expose stable numeric IDs separate from local tokens. Port target `si_GetClientID`.

<a id="ob-getclientname"></a>

**129. [GetClientName](#api-getclientname) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetClientName entry)`

No shell name copier. Preserve failure behavior and live display name. Port target `si_GetClientName`.

<a id="ob-setclientuserdata"></a>

**130. [SetClientUserData](#api-setclientuserdata) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::SetClientUserData L114`

Associates a unique live CPlayerObj handle, changes client_movement and may clear events. Separate opaque user slot from gameplay binding. Port target `si_SetClientUserData`.

<a id="ob-getclientuserdata"></a>

**131. [GetClientUserData](#api-getclientuserdata) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::GetClientUserData L34`

Validates player and clears stale player and events. Keep getter free of side effects. Port target `si_GetClientUserData`.

<a id="ob-c.createmessage"></a>

**132. [CommonLT::CreateMessage](#api-c.createmessage) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::StartHMessageWrite L112`

StartHMessageWrite creates adapter token without CommonLT or reusable SendToObject. Add an owned reusable packet view. Port target `ServerCommonLT::CreateMessage`.

<a id="ob-writetomessagefloat"></a>

**133. [WriteToMessageFloat](#api-writetomessagefloat) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageFloat L201`

Valid float bytes agree. Use B typed capacity and overflow status instead of append rejection. Port target `CSBase::WriteToMessageFloat`.

<a id="ob-writetomessagebyte"></a>

**134. [WriteToMessageByte](#api-writetomessagebyte) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageByte L208`

Same in-bounds byte. Restore B limit and overflow bit. Port target `CSBase::WriteToMessageByte`.

<a id="ob-writetomessageword"></a>

**135. [WriteToMessageWord](#api-writetomessageword) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageWord L213`

Same valid width. Restore B limit and overflow bit. Port target `CSBase::WriteToMessageWord`.

<a id="ob-writetomessagedword"></a>

**136. [WriteToMessageDWord](#api-writetomessagedword) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageDWord L220`

Same valid width. Restore B limit and overflow bit. Port target `CSBase::WriteToMessageDWord`.

<a id="ob-writetomessagevector"></a>

**137. [WriteToMessageVector](#api-writetomessagevector) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageVector L245`

Twelve-byte atomic append and invalid pointer poisons message. Use three B writes and return INVALID without poisoning. Port target `CSBase::WriteToMessageVector`.

<a id="ob-writetomessagerotation"></a>

**138. [WriteToMessageRotation](#api-writetomessagerotation) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageRotation L262`

Correct valid sequence, atomic rejection. Preserve individual field overflow behavior. Port target `CSBase::WriteToMessageRotation`.

<a id="ob-readfrommessagefloat"></a>

**139. [ReadFromMessageFloat](#api-readfrommessagefloat) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageFloat L397`

Same valid bits, zero on truncation. Restore B cursor and error behavior. Port target `CSBase::ReadFromMessageFloat`.

<a id="ob-readfrommessagebyte"></a>

**140. [ReadFromMessageByte](#api-readfrommessagebyte) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageByte L403`

Same valid byte. Restore immediate rewind and B overrun status. Port target `CSBase::ReadFromMessageByte`.

<a id="ob-readfrommessageword"></a>

**141. [ReadFromMessageWord](#api-readfrommessageword) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageWord L409`

Same valid word. Restore B cursor and failure handling. Port target `CSBase::ReadFromMessageWord`.

<a id="ob-readfrommessagedword"></a>

**142. [ReadFromMessageDWord](#api-readfrommessagedword) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageDWord L415`

Same valid dword. Restore B cursor and failure handling. Port target `CSBase::ReadFromMessageDWord`.

<a id="ob-readfrommessagevector"></a>

**143. [ReadFromMessageVector](#api-readfrommessagevector) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageVector L459`

Atomic 12-byte take or zero vector. Use ordered reads and preserve output on NULL. Port target `CSBase::ReadFromMessageVector`.

<a id="ob-readfrommessagerotation"></a>

**144. [ReadFromMessageRotation](#api-readfrommessagerotation) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::ReadFromMessageRotation L471`

Atomic 16-byte take or default quaternion. Preserve output on NULL and use component reads. Port target `CSBase::ReadFromMessageRotation`.

### Low impact

<a id="ob-common"></a>

**145. [Common](#api-common) · missing**  
`src/game/legacy/server_de.h::ServerDE (no Common entry)`

No Common accessor. Expose a session-owned view over the common services. Bind the view during `LTServerDE::CreateLTServerDE`.

<a id="ob-physics"></a>

**146. [Physics](#api-physics) · missing**  
`src/game/legacy/server_de.h::ServerDE (no Physics entry)`

No Physics accessor. Supply a session view including the friction getter. Bind the view during `LTServerDE::CreateLTServerDE`.

<a id="ob-getobjecttype"></a>

**147. [GetObjectType](#api-getobjecttype) · divergent**  
`src/game/server_cameras.cpp::ServerAdapter::GetObjectType L13`

Returns byte OT_NORMAL for unknown handle. Use the actual type on success and report invalid input separately. CommonLT::GetObjectType itself returns INVALID on NULL. Preserve this distinction in a checked wrapper. Port target `SharedCommonLT::GetObjectType`.

<a id="ob-getobjectname"></a>

**148. [GetObjectName](#api-getobjectname) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::GetObjectName L223`

State name or nullptr on miss. Return stable empty storage on miss. Port target `si_GetObjectName`.

<a id="ob-createobjectlist"></a>

**149. [CreateObjectList](#api-createobjectlist) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::CreateObjectList L408`

make_list consumes one of 65536 lifetime tokens. Recycle storage on release to avoid eventual exhaustion. Port target `si_CreateObjectList`.

<a id="ob-addobjecttolist"></a>

**150. [AddObjectToList](#api-addobjecttolist) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::AddObjectToList L413`

add_to_list rejects NULL objects. Allow sentinel values in a validated list. Port target `si_AddObjectToList`.

<a id="ob-relinquishlist"></a>

**151. [RelinquishList](#api-relinquishlist) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::RelinquishList L423`

release_list deletes links but retains the list token and zeros count. Reuse tokens after invalidation. Port target `si_RelinquishList`.

<a id="ob-createstring"></a>

**152. [CreateString](#api-createstring) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::CreateString L388`

make_string allocates unique empty tokens too, caps length at 4096 and session tokens at 65536. Intern empty and recycle freed allocations. Port target `si_CreateString`.

<a id="ob-freestring"></a>

**153. [FreeString](#api-freestring) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::FreeString L398`

free_string also expires empty tokens. Protect shared empty storage. Port target `ic_FreeString`.

<a id="ob-cprint"></a>

**154. [CPrint](#api-cprint) · missing**  
`src/game/legacy/server_de.h::ServerDE (no CPrint entry)`

No console print entry. Route bounded text to server console. Port target `si_CPrint`.

<a id="ob-debugout"></a>

**155. [DebugOut](#api-debugout) · missing**  
`src/game/legacy/server_de.h::ServerDE (no DebugOut entry)`

No debug entry. Route to platform debug sink. Port target `DebugOut`.

<a id="ob-breakinterobjectlink"></a>

**156. [BreakInterObjectLink](#api-breakinterobjectlink) · divergent**  
`src/game/server_adapter.cpp::ServerAdapter::BreakInterObjectLink L450`

Objects::unlink erases directed ordinary pair only. Add sound bookkeeping. Port target `si_BreakInterObjectLink`.

<a id="ob-getworldobject"></a>

**157. [GetWorldObject](#api-getworldobject) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetWorldObject entry)`

No world handle getter. Keep a distinct world object for hit comparisons. Port target `LTServerDE::GetWorldObject`.

<a id="ob-getobjectdims"></a>

**158. [GetObjectDims](#api-getobjectdims) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::GetObjectDims L264`

Prezeros output and returns a code. Preserve output on invalid object. Port target `LTServerDE::GetObjectDims`.

<a id="ob-getvelocity"></a>

**159. [GetVelocity](#api-getvelocity) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::GetVelocity L270`

Prezeros output before validation. Only write on success. Port target `LTServerDE::GetVelocity`.

<a id="ob-getacceleration"></a>

**160. [GetAcceleration](#api-getacceleration) · divergent**  
`src/game/server_physics.cpp::ServerAdapter::GetAcceleration L291`

Clears output on error. Keep it unchanged. Port target `LTServerDE::GetAcceleration`.

<a id="ob-getobjectscale"></a>

**161. [GetObjectScale](#api-getobjectscale) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetObjectScale entry)`

No scale getter. Expose the stored vector without recomputing from dimensions. Port target `si_GetObjectScale`.

<a id="ob-getmodelanimuserdims"></a>

**162. [GetModelAnimUserDims](#api-getmodelanimuserdims) · divergent**  
`src/game/server_models.cpp::ServerAdapter::GetModelAnimUserDims L118`

Correct valid dimensions, prezeros on failure. Preserve output until validated. Port target `LTServerDE::GetModelAnimUserDims`.

<a id="ob-getmodelfilenames"></a>

**163. [GetModelFilenames](#api-getmodelfilenames) · divergent**  
`src/game/server_clients.cpp::ServerAdapter::GetModelFilenames L296`

Requires loaded model and nonempty filename, returns full strings. Read resolved names and respect separate legacy limits. Port target `si_GetModelFilenames`.

<a id="ob-freefilelist"></a>

**164. [FreeFileList](#api-freefilelist) · missing**  
`src/game/legacy/server_de.h::ServerDE (no FreeFileList entry)`

No paired release. Own names and entries together and dispose on release. Port target `ic_FreeFileList`.

<a id="ob-getclientrefinfoflags"></a>

**165. [GetClientRefInfoFlags](#api-getclientrefinfoflags) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetClientRefInfoFlags entry)`

No reference flags. Preserve locality when constructing saved clients. Port target `si_GetClientRefInfoFlags`.

<a id="ob-getclientping"></a>

**166. [GetClientPing](#api-getclientping) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetClientPing entry)`

No ping API. Expose connection sample with unit conversion at caller only. The game consumes this as seconds even though the scoreboard payload uses milliseconds. Port target `LTServerDE::GetClientPing`.

<a id="ob-updatesessionname"></a>

**167. [UpdateSessionName](#api-updatesessionname) · missing**  
`src/game/legacy/server_de.h::ServerDE (no UpdateSessionName entry)`

No shell rename entry. Adapt session metadata through selected transport. Port target `si_UpdateSessionName`.

<a id="ob-getsessionname"></a>

**168. [GetSessionName](#api-getsessionname) · missing**  
`src/game/legacy/server_de.h::ServerDE (no GetSessionName entry)`

No matching getter. Provide per-driver buffer and failure rules. Port target `si_GetSessionName`.

<a id="ob-sendtoserverapp"></a>

**169. [SendToServerApp](#api-sendtoserverapp) · missing**  
`src/game/legacy/server_de.h::ServerDE (no SendToServerApp entry)`

No host shell callback. Add optional synchronous sink. Port target `si_SendToServerApp`.

<a id="ob-l.release"></a>

**170. [LMessage::Release](#api-l.release) · missing**  
`src/game/legacy/server_de.h::ServerDE (no LMessage::Release entry)`

No general reference release on reusable message. Add reference-counted lifetime independent of route. Port target `LMessageImpl::Release`.

<a id="ob-endhmessageread"></a>

**171. [EndHMessageRead](#api-endhmessageread) · divergent**  
`src/game/server_messages.cpp::ServerAdapter::EndHMessageRead L609`

Only accepts owned nested readers. Model packet references separately from callback borrowing. Port target `CSBase::EndHMessageRead`.

### Equivalent within scope

<a id="ob-getobjectclass"></a>

**172. [GetObjectClass](#api-getobjectclass) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::GetObjectClass L78`

Record type is the registered class for this instance. Keep the direct lookup. Successful queries concern initialized objects only.

<a id="ob-iskindof"></a>

**173. [IsKindOf](#api-iskindof) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::IsKindOf L84`

Registered handles use inclusive Objects::is_kind_of. Keep the membership check.

<a id="ob-objecttohandle"></a>

**174. [ObjectToHandle](#api-objecttohandle) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::ObjectToHandle L134`

Objects::handle_of scans occupied slots. Same association on bound instances. Preserve the prepublication boundary in [L C03](../lifecycle/SPEC.md#c03--runtime-precreate-and-publication).

<a id="ob-handletoobject"></a>

**175. [HandleToObject](#api-handletoobject) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::HandleToObject L128`

Record game.get() returns the live instance. Preserve lifetime through deletion.

<a id="ob-getgameconvar"></a>

**176. [GetGameConVar](#api-getgameconvar) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::GetGameConVar L343`

CaseLess map finds the stored handle. Keep hit and miss behavior. This is query equivalence for populated entries. Compare initial population and binding effects separately.

<a id="ob-getvarvaluestring"></a>

**177. [GetVarValueString](#api-getvarvaluestring) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::GetVarValueString L364`

Map entry data agrees while valid. Keep borrowing and reacquire on mutation.

<a id="ob-copystring"></a>

**178. [CopyString](#api-copystring) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::CopyString L393`

copy_string retains identity and increments for valid handles. Preserve sharing.

<a id="ob-getstringdata"></a>

**179. [GetStringData](#api-getstringdata) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::GetStringData L403`

string_data exposes stored text.data(). Keep lifetime tied to references.

<a id="ob-comparestringsupper"></a>

**180. [CompareStringsUpper](#api-comparestringsupper) · equivalent**  
`src/game/server_clients.cpp::ServerAdapter::CompareStringsUpper L289`

CaseLess in both directions agrees for ASCII game names. Keep this, verify locale separately for extended bytes.

<a id="ob-getobjectflags"></a>

**181. [GetObjectFlags](#api-getobjectflags) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::GetObjectFlags L139`

Reads stored flags or 0. Keep getter and repair mutation sites.

<a id="ob-getobjectuserflags"></a>

**182. [GetObjectUserFlags](#api-getobjectuserflags) · equivalent**  
`src/game/server_cameras.cpp::ServerAdapter::GetObjectUserFlags L7`

Reads user_flags or zero. Keep separate storage.

<a id="ob-getglobalforce"></a>

**183. [GetGlobalForce](#api-getglobalforce) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::GetGlobalForce L524`

Same readback of stored gravity for valid vectors. Retain.

<a id="ob-setglobalforce"></a>

**184. [SetGlobalForce](#api-setglobalforce) · equivalent**  
`src/game/server_adapter.cpp::ServerAdapter::SetGlobalForce L516`

Finite vector round trip agrees. Rejects nonfinite values. Keep round trip, derive direction for physics using this threshold.

<a id="ob-setblockingpriority"></a>

**185. [SetBlockingPriority](#api-setblockingpriority) · equivalent**  
`src/game/server_world_bodies.cpp::ServerAdapter::SetBlockingPriority L37`

Same byte for live objects. Keep store independent of solver changes.

<a id="ob-getanimindex"></a>

**186. [GetAnimIndex](#api-getanimindex) · equivalent**  
`src/game/server_models.cpp::ServerAdapter::GetAnimIndex L51`

engine/model.cpp::animation_index does first ASCII-insensitive match. Keep sentinel and order.

<a id="ob-getmodelanimation"></a>

**187. [GetModelAnimation](#api-getmodelanimation) · equivalent**  
`src/game/server_models.cpp::ServerAdapter::GetModelAnimation L74`

Same current index or no_animation on valid loaded objects. Keep sentinel.

<a id="ob-l.writebyte"></a>

**188. [LMessage::WriteByte](#api-l.writebyte) · equivalent**  
`src/game/server_messages.cpp::ServerAdapter::WriteToMessageByte L208`

WriteToMessageByte agrees for one in-bounds byte. Keep width and expose on reusable view.

<a id="ob-resetread"></a>

**189. [ResetRead](#api-resetread) · equivalent**  
`src/game/server_messages.cpp::ServerAdapter::ResetRead L636`

Cursor 0 in headerless storage gives same first payload byte. Keep logical reset.
