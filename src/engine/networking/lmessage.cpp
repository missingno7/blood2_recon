// OURS: Shogo Mac and Linux packet calls and method order, with LT1 inferences below.
// lmessage.cpp -- LMessageImpl, the engine's LMessage implementation embedded in every CPacket.
// Blood II 2.1 Server.dll 0x12a5b..0x13047 (the whole TU; vtable 0x426a0), between the lasm and
// LocalDriver.cpp TUs in link order.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/shared/lmessage.cpp (Talon's ILTMessage
//   implementation; file name from there) -- method set and most bodies; the vtable order is the
//   released AppHeaders lmessage.h (LT1).
// LT1 vs the seed: the methods call the packet directly (ReadType / WriteType / ReadRaw / WriteRaw /
//   ReadString / WriteString of CPacket, not the LMessage helpers); after every read a shared inline
//   auto-reset check taking the message (CheckAutoReset, name OURS) resets the read position at the end of
//   a message unless the packet's flag bit 0 (saving, slmessagehelper.cpp) is set; ReadStringFL copies the
//   packet's string (strncpy) and reports errors as "LMessage::ReadStringFL"; ReadHStringFL creates the
//   string from the packet data in place; ReadMessageFL builds the copy through SmartPointer<CPacket>;
//   WriteHString / WriteMessage write through the packet; object references, the world and string
//   resources come from the LMessageHelper at +0x04 (lmessagehelper.h).
// Names: class and methods (Shogo Linux ReadStringFL__12LMessageImplPcUl; released lmessage.h);
//   ReadStringPointer (the non-virtual string reader CSBase::ReadFromMessageString calls, 0x12a5b) OURS
//   as in CSBase.cpp; ic_ReadCompressVector / ic_ReadCompressWorldPosition: Shogo Linux names
//   (impl_common.h lists them as not located before this TU).
// Ours: the edits and comments.
//   Method order follows both retail images and Shogo Linux. The client header split is inferred
//   from the two message helper implementations. The original includes are unknown.
#define __PACKET_ACCESSORS__     // OURS: measured LT1 typed-reader context
#define __LMESSAGE_PACKET_ACCESSORS__ // OURS: typed packet writes in compound methods
#define __LMESSAGE_IMPL__        // OURS: packet.h message and packet state accessors
#include <string.h>
#include <stdarg.h>
#include "bdefs.h"
#include "packet.h"
#include "lmessage.h"
#ifdef DE_CLIENT_COMPILE
#include "clmessagehelper.h"
#else
#include "lmessagehelper.h"
#endif
#include "impl_common.h"
#include "stringmgr.h"

#define GetHelper()		((LMessageHelper*)m_Unknown04)

void	ic_ReadCompressVector(CPacket *pPacket, DVector *pVec);								// Server.dll 0xfd04 (S)
void	ic_ReadCompressWorldPosition(CPacket *pPacket, DVector *pVec, struct MainWorld_t *pWorld);	// 0xfea7 (S)

// Reading past the end of a message resets it so it can be read again (not while saving / loading).
// OURS: Shogo MaybeResetRead reloads the packet for GetFlags. The branch local and direct
// position store are inferred. Shogo calls ResetRead for the same store.
inline void CheckAutoReset(LMessageImpl *pMsg)
{
	if(pMsg->m_pPacket->NumBytesToRead() <= 0)
	{
		CPacket *pPacket = pMsg->m_pPacket;
		if(!(pPacket->GetFlags() & 1))
			pPacket->m_ReadWritePos = 1;
	}
}


char* LMessageImpl::ReadStringPointer()
{
	return m_pPacket->ReadString();
}

DRESULT LMessageImpl::Release()
{
	m_pPacket->Release();
			return LT_OK;
	}

DRESULT LMessageImpl::ReadByteFL(DBYTE &val)
	{
	val = m_pPacket->ReadByte();
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadWordFL(D_WORD &val)
{
	val = m_pPacket->ReadWord();
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadDWordFL(DDWORD &val)
{
	val = m_pPacket->ReadDWord();
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadFloatFL(float &val)
{
	val = m_pPacket->ReadFloat();
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadStringFL(char *pData, DDWORD maxBytes)
{
	char *pStr;

	if(pData && maxBytes > 0)
	{
		pData[0] = 0;
		pStr = m_pPacket->ReadString();
		if(pStr)
		{
			strncpy(pData, pStr, maxBytes);
			pData[maxBytes-1] = 0;
		}

		CheckAutoReset(this);
		return LT_OK;
	}

	RETURN_ERROR(2, LMessage::ReadStringFL, DE_INVALIDPARAMS);
}

DRESULT LMessageImpl::ReadHStringFL(HSTRING &hString)
{
	D_WORD len;

	hString = NULL;

	len = m_pPacket->ReadWord();
	if(len != 0xFFFF)
	{
		if(len == 0)
		{
			hString = str_CreateString((DBYTE*)g_EmptyString);
		}
		else
		{
			CPacket *pPacket = m_pPacket;	// [STRICT] add ecx, [array]
			hString = str_CreateString(&pPacket->m_Data[pPacket->m_ReadWritePos]);
			m_pPacket->m_ReadWritePos += len;
			}
			}

	CheckAutoReset(this);
	return LT_OK;
			}

DRESULT LMessageImpl::ReadRawFL(void *pData, DDWORD len)
{
	m_pPacket->ReadRaw(pData, (D_WORD)len);
	CheckAutoReset(this);
	return LT_OK;
		}

DRESULT LMessageImpl::ReadObjectFL(HOBJECT &hObj)
{
	DRESULT dResult;

	dResult = GetHelper()->ReadObjectFL(this, hObj);
	if(dResult == LT_OK)
		CheckAutoReset(this);

	return dResult;
}

DRESULT LMessageImpl::ReadVectorFL(DVector &vec)
{
	vec.x = m_pPacket->ReadFloat();
	vec.y = m_pPacket->ReadFloat();
	vec.z = m_pPacket->ReadFloat();
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadCompVectorFL(DVector &vec)
{
	ic_ReadCompressVector(m_pPacket, &vec);
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadCompPosFL(DVector &vec)
{
	struct MainWorld_t *pWorld;

	GetHelper()->GetWorld(pWorld);
	ic_ReadCompressWorldPosition(m_pPacket, &vec, pWorld);
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadRotationFL(DRotation &rot)
{
	rot.m_Vec.x = m_pPacket->ReadFloat();
	rot.m_Vec.y = m_pPacket->ReadFloat();
	rot.m_Vec.z = m_pPacket->ReadFloat();
	rot.m_Spin = m_pPacket->ReadFloat();
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadCompRotationFL(DRotation &rot)
{
	ic_ReadCompressRotation(m_pPacket, &rot);
	CheckAutoReset(this);
	return LT_OK;
}

DRESULT LMessageImpl::ReadMessageFL(LMessage* &pMsg)
{
	SmartPointer<CPacket> pPacket;
	D_WORD len;

	pPacket = packet_Get();
	pMsg = pPacket->GetLMessage();

	len = m_pPacket->ReadWord();
	if(len == 0xFFFF)
	{
		pMsg = NULL;
		return LT_OK;
	}

	while(len--)
	{
		pPacket->WriteByte(m_pPacket->ReadByte());
	}

	pPacket->AddRef();
	pPacket->ResetRead();
	CheckAutoReset(this);
	return LT_OK;
}

// OURS: infer direct forwarding for the four scalar values from the Server WriteType
// calls. Shogo uses typed wrappers here, which also inline to those calls under /O1.
DRESULT LMessageImpl::WriteByte(DBYTE val)
{
	m_pPacket->WriteType(val);
	return LT_OK;
}

DRESULT LMessageImpl::WriteWord(D_WORD val)
{
	m_pPacket->WriteType(val);
	return LT_OK;
}

DRESULT LMessageImpl::WriteDWord(DDWORD val)
{
	m_pPacket->WriteType(val);
	return LT_OK;
}

DRESULT LMessageImpl::WriteFloat(float val)
{
	m_pPacket->WriteType(val);
	return LT_OK;
}

DRESULT LMessageImpl::WriteString(char *pData)
{
	m_pPacket->WriteString(pData);
	return LT_OK;
}

DRESULT LMessageImpl::WriteRaw(void *pData, DDWORD len)
{
	m_pPacket->WriteRaw(pData, (D_WORD)len);
	return LT_OK;
}

DRESULT LMessageImpl::WriteObject(HOBJECT hObj)
{
	return GetHelper()->WriteObject(this, hObj);
}

DRESULT LMessageImpl::WriteVector(DVector &vec)
{
	m_pPacket->WriteFloat(vec.x);
	m_pPacket->WriteFloat(vec.y);
	m_pPacket->WriteFloat(vec.z);
	return LT_OK;
}

DRESULT LMessageImpl::WriteCompVector(DVector &vec)
{
	ic_WriteCompressVector(m_pPacket, &vec);
	return LT_OK;
}

DRESULT LMessageImpl::WriteCompPos(DVector &vec)
{
	struct MainWorld_t *pWorld;

	GetHelper()->GetWorld(pWorld);
	ic_WriteCompressWorldPosition(m_pPacket, &vec, pWorld);
	return LT_OK;
}

DRESULT LMessageImpl::WriteRotation(DRotation &rot)
{
	m_pPacket->WriteFloat(rot.m_Vec.x);
	m_pPacket->WriteFloat(rot.m_Vec.y);
	m_pPacket->WriteFloat(rot.m_Vec.z);
	m_pPacket->WriteFloat(rot.m_Spin);
	return LT_OK;
}

DRESULT LMessageImpl::WriteCompRotation(DRotation &rot)
{
	ic_WriteCompressRotation(m_pPacket, &rot);
	return LT_OK;
}

DRESULT LMessageImpl::WriteMessage(LMessage &msg)
{
	CPacket *pPacket;
	int i;

	// OURS: preserve the null case in both retail bodies (Shogo Linux 0x57b86).
	if(!&msg)
	{
		m_pPacket->WriteWord((D_WORD)0xFFFF);
		return LT_OK;
	}

	pPacket = ((LMessageImpl*)&msg)->m_pPacket;
	m_pPacket->WriteWord((D_WORD)(pPacket->m_DataLen - 1));
	for(i=0; i < pPacket->m_DataLen - 1; i++)
	{
		m_pPacket->WriteByte(pPacket->GetData()[i+1]);
	}

	return LT_OK;
}

DRESULT LMessageImpl::ResetPos()
{
	m_pPacket->ResetRead();
	return LT_OK;
}

DRESULT LMessageImpl::GetStatus(DDWORD &flags)
{
	flags = 0;

	if(m_pPacket->m_ErrorFlags & PACKETERR_READOVERFLOW)
		flags = LMSTAT_READOVERFLOW;

	if(m_pPacket->m_ErrorFlags & PACKETERR_WRITEOVERFLOW)
		flags |= LMSTAT_WRITEOVERFLOW;

	return LT_OK;
}

DRESULT LMessageImpl::WriteHString(HSTRING hString)
{
	int nBytes;
	DBYTE *pBytes;

	if(hString)
	{
		pBytes = str_GetStringBytes(hString, &nBytes);
		m_pPacket->WriteWord((D_WORD)nBytes);
		m_pPacket->WriteRaw(pBytes, (D_WORD)nBytes);
	}
	else
	{
		m_pPacket->WriteWord((D_WORD)0xFFFF);
	}

	return LT_OK;
}

DRESULT LMessageImpl::WriteHStringFormatted(int messageCode, ...)
{
	va_list marker;

	va_start(marker, messageCode);
	return WriteHStringArgList(messageCode, &marker);
}

DRESULT LMessageImpl::WriteHStringArgList(int messageCode, va_list *pList)
{
	return GetHelper()->WriteHStringArgList(this, messageCode, pList);
}
