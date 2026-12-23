# Faults in the original programs

Places where the original Blood II code looks wrong. The matching source keeps every one of them, because the original programs do the
same. Anyone who builds something new on this source should decide about each of them. They were found by reading the reconstructed
source, whose functions match the original bytes. Unless a row says so, nobody has observed the effect in the running game.

## Can lose data, leak or misbehave

| Function | File | Fault |
|---|---|---|
| `cf_GetFileIdentifier` | `src/engine/filesystem/client_filemgr.cpp` | For a file in the cache tree without an identifier of the requested type, `pFilename` is used without being set |
| Restoring a model object | `src/engine/objects/game_serialize.cpp` | The restore path uses `STREAM_WRITE(curTime)` where it should read the animation time |
| `sm_DetachClient` | `src/engine/server/s_client.cpp` | Writes through a packet reference that was never allocated |
| `LoadSprite`, `LoadModel` | `src/engine/client/setupobject.cpp` | An invalid file is reported, but its stream is not released |
| Streaming sound start | `src/engine/audio/SoundBuffer.cpp` | After a corrupt file the released stream pointer stays set |
| `CDirectSoundMgrInstance::Play` and similar calls | `src/drivers/audio/dsndmgr/DSNDMGR.CPP` | `hr = call != DS_OK` stores true or false, so the test for a lost buffer never succeeds |
| 16 to 8 bit fill | `src/drivers/audio/dsndmgr/DSNDMGR.CPP` | The second part reads from the wrong place: the source advances by 8-bit bytes instead of 16-bit samples |
| `CDirectSoundMgrStreamThread::Init` | `src/drivers/audio/dsndmgr/DSMStrmThread.cpp` | The failure path calls `Unlock` without a `Lock` |
| Index list of the polygon grids | `src/renderer/d3d/drawpolygrid.cpp` | Growing the list leaks the old allocation |
| Model shadows | `src/renderer/d3d/d3d_model_backend.cpp` | After a skipped light the projection reads a slot that was not written |
| Session list, server connection | `src/engine/networking/DPlayDriver2.cpp` | A failed array insertion is reported as success and the object is lost |
| `lasm_RunFunction` | `src/engine/core/lasm.cpp` | An invalid opcode leaves a nested call before the caller's frame is restored |
| `CLTGUIOnOffCtrl::SetOn` | `src/libraries/ltguimgr/LTGUIOnOffCtrl.cpp` | The temporary string is never freed |
| `Create` of the fading item | `src/libraries/ltguimgr/LTGUIFadeItemCtrl.cpp` | `bOwnSurfaces` is accepted but not stored, although `Destroy` depends on it |

## Wrong value or wrong test

| Function | File | Fault |
|---|---|---|
| Pushing objects | `src/engine/physics/MoveObject.cpp` | One case uses the other object's `m_MaxBox`. Jupiter has the same line |
| Reverb properties | `src/engine/audio/SoundMgr.cpp` | Damping is returned under the decay time flag |
| Static voice search | `src/drivers/audio/softsound/voicemgr.cpp` | A better candidate goes into the wrong variable and is ignored |
| `r_CalcRamps` | `src/renderer/software/soft_texture.cpp` | With bright ramps the green channel comes from the blue byte |
| Scene start | `src/renderer/common/common_draw.cpp` | An unsigned value is tested for less than zero, so the check never applies |
| Vector compression | `src/engine/core/impl_common.cpp` | A zero vector leads to a division by zero |
| Console font | `src/engine/console/console.cpp` | Character 127 reads the font height as its position or width |

## Wrong text in a message

| Function | File | Fault |
|---|---|---|
| `bm_GetInstanceHandle` | `src/engine/modules/bindmgr.cpp` | Reports errors as `bm_SetInstanceHandle` |
| `ClientCommonLT::GetPointShade` | `src/engine/client/clientde_impl.cpp` | Reports errors as `ClientDE::OpenFile` |
| `CSBase::ReadFromMessageString` | `src/engine/core/CSBase.cpp` | Reports errors as `CSBase::ReadFromMessageWord` |
| `CDPlayDriver2::ReceiveClient` | `src/engine/networking/DPlayDriver2.cpp` | Logs every DirectPlay system message as a destroyed player |
