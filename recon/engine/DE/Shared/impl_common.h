// Evidence: Shogo Linux symbols, released AppHeaders slots and retail callers.
// Original header: impl_common.h (descendant filename); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// impl_common.h -- helper routines shared by the client and server implementations (impl_common.cpp).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: impl_common.cpp is a Blood II 2.1 translation unit (C:\proj\DE\Shared\impl_common.cpp in the
//   Shogo 2.2 debug build; link order Huffman < impl_common < lasm). The header name is a hypothesis
//   (AVP2-Reconstructed and Jupiter include "impl_common.h" from s_net.cpp).
// Declarations: every name and parameter list is a Shogo Linux server.dll symbol (GCC 2.95 mangling,
//   analysis/sibling_symbols.json), in that build's address order; return types are ours where the
//   mangling does not carry them (from the Blood II callers: void unless a result is used), except that
//   functions stored in the ClientDE / ServerDE tables take the slot types of the released client_de.h /
//   server_de.h (GetModelNodeTransform and UpperStrcmp DBOOL, InterpolateRotation DRESULT [STRICT
//   impl_common.cpp; ci_Init assigns them without casts]; serverde_impl.cpp keeps its identity casts:
//   without them its TU context shifts and si_AnyPointsOnBackside/Frontside stop matching). Only the
//   functions the atlas finds in Blood II 2.1 (Server.dll or Client.exe) are declared; the Linux build
//   also has ic_GetPerpendicularVector, ic_BuildFrameOfReference, ci_GetSphereBSPStatus,
//   ic_FindNodeByPoint, ic_EndCounter, ic_ReadCompressVector, ic_ReadCompressWorldPosition,
//   ic_FreeString and ic_Random (not located in 2.1; left out). ci_IsPointInsideBSP (Linux: same module;
//   2.1: Client.exe only, a client-interface function) is left out too: TU-context evidence -- with it
//   S_Net.cpp's context shifts and OnSoundUpdatePacket stops matching (recon/engine/LOG.md).
// CompWorldPos / CompRot: AVP2 layouts (7 / 6 bytes); Blood II FillPacketFromInfo has them on its stack
//   at the same sizes. Parameter names: ours.

#ifndef __IMPL_COMMON_H__
#define __IMPL_COMMON_H__

class CPacket;
struct MainWorld_t;
struct ModelInstance_t;
struct Model_t;
struct Node_t;
class DObject;

// Compressed position / rotation.
struct CompWorldPos
{
	D_WORD	m_Pos[3];
	DBYTE	m_Extra;
};

struct CompRot
{
	char	m_Bytes[6];
};

struct IC_FileEntry_t;
BOOL	ic_FindModelNode(struct Model_t *pModel, char *pNodeName, DDWORD *pNodeIndex);	// int return [STRICT serverde_impl.cpp: test eax]
void	ic_SetupModelNodeTransform(struct ModelInstance_t *pInstance, DDWORD iNode, DVector *pPos, DRotation *pRot);
DBOOL	ic_GetModelNodeTransform(DObject *pObj, char *pNodeName, DVector *pPos, DRotation *pRot);	// DBOOL: released client_de.h / server_de.h slot type
void	ic_SetupModelNodeTransform2(struct ModelInstance_t *pInstance, DVector *pPos, DRotation *pRot,
			DVector *pScale, DDWORD iNode, DMatrix *pMat);
void	ic_SetupTransformationMatrix(DMatrix *pMat, DVector *pPos, DRotation *pRot);
void	ic_SetupTranslationMatrix(DMatrix *pMat, DVector *pPos);
void	ic_SetupRotationMatrix(DMatrix *pMat, DRotation *pRot);
void	ic_SetupTranslationFromMatrix(DVector *pPos, DMatrix *pMat);
void	ic_SetupRotationFromMatrix(DRotation *pRot, DMatrix *pMat);
void	ic_StartCounter(struct DCounter_t *pCounter);
DRESULT	ic_InterpolateRotation(DRotation *pDest, DRotation *pRot1, DRotation *pRot2, float t);	// DRESULT: slot type [STRICT impl_common.cpp]
DRESULT	ic_SetupEuler(DRotation *pRot, float pitch, float yaw, float roll);
void	ic_GetRotationVectorsFromMatrix(DMatrix *pMat, DVector *pUp, DVector *pRight, DVector *pForward);
void	ic_RotateAroundAxis(DRotation *pRot, DVector *pAxis, float amount);
void	ic_EulerRotateX(DRotation *pRot, float amount);
void	ic_EulerRotateY(DRotation *pRot, float amount);
void	ic_EulerRotateZ(DRotation *pRot, float amount);
DBOOL	ic_UpperStrcmp(char *pStr1, char *pStr2);						// DBOOL: slot type [STRICT impl_common.cpp]
void	ic_WriteCompressVector(CPacket *pPacket, DVector *pVec);
void	ic_EncodeCompressWorldPosition(CompWorldPos *pPos, DVector *pVec, struct MainWorld_t *pWorld);     // 0xfddd
void	ic_ReallyWriteCompressWorldPosition(CPacket *pPacket, CompWorldPos *pPos);                        // 0xfe50
void	ic_WriteCompressWorldPosition(CPacket *pPacket, DVector *pVec, struct MainWorld_t *pWorld);       // 0xfe80
void	ic_EncodeCompressRotation(DRotation *pRot, CompRot *pCompRot);                                    // 0xff47
void	ic_ReallyWriteCompressRotation(CPacket *pPacket, CompRot *pCompRot);                              // 0x10157
void	ic_WriteCompressRotation(CPacket *pPacket, DRotation *pRot);                                      // 0x101aa
void	ic_ReadCompressRotation(CPacket *pPacket, DRotation *pRot);
void	ic_WriteYRotation(CPacket *pPacket, DRotation *pRot);
void	ic_ReadYRotation(CPacket *pPacket, DRotation *pRot);
void	ic_AlignRotation(DRotation *pRot, DVector *pVector, DVector *pUp);
DRESULT	ic_GetNextModelNode(DObject *pObj, DDWORD iNode, DDWORD *pNext);
DRESULT	ic_GetModelNodeName(DObject *pObj, DDWORD iNode, char *pName, DDWORD maxLen);
DRESULT	ic_GetModelNodeHideStatus(DObject *pObj, char *pNodeName, DBOOL *pHidden);
DRESULT	ic_SetModelNodeHideStatus(DObject *pObj, char *pNodeName, DBOOL bHidden);
DDWORD	ic_GetAnimIndex(DObject *pObj, char *pAnimName);
BOOL	ic_FindFileInList(struct IC_FileEntry_t *pList, char *pName);
FileEntry* ic_GetFileList(void **pTrees, int nTrees, char *pDirName);
void	ic_FreeFileList(FileEntry *pList);
void	ic_UncompressSuperRotation(char *pData, DVector *pVec1, DVector *pVec2);
void	ic_UncompressRotation(char *pData, DRotation *pRot);

#endif  // __IMPL_COMMON_H__
