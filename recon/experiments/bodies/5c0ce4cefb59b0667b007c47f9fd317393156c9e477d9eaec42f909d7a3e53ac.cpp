// lmessage.cpp -- LMessageImpl, the engine's LMessage implementation embedded in every CPacket.
// Blood II 2.1 Server.dll 0x12a5b..0x13047 (the whole TU; vtable 0x426a0), between the lasm and
// LocalDriver.cpp TUs in link order.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/engine_avp2): AVP2-Reconstructed src/shared/lmessage.cpp (Talon's ILTMessage
//   implementation; file name from there) -- method set and most bodies; the vtable order is the
//   released AppHeaders lmessage.h (LT1).
// LT1 vs the seed: the methods call the packet directly (ReadType / WriteType / ReadRaw / WriteRaw /
//   ReadString / WriteString of CPacket, not the LMessage helpers); after every read an out-of-line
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
//   The current ReadMessageFL / WriteMessage / WriteRaw definition order is an OURS compiler-context hypothesis;
//   original translation-unit order is unknown.
#define __PACKET_ACCESSORS__     // OURS: measured LT1 typed-reader context
#define __LMESSAGE_PACKET_ACCESSORS__ // OURS: preserve LT1 template inline budget
#define __LMESSAGE_IMPL__        // packet.h: declares the non-virtual ReadStringPointer for this TU
#include <string.h>
#include <stdarg.h>
#include "bdefs.h"
#include "packet.h"
#include "lmessage.h"
#include "lmessagehelper.h"
#include "impl_common.h"
#include "stringmgr.h"

#define GetHelper()		((LMessageHelper*)m_Unknown04)

void	ic_ReadCompressVector(CPacket *pPacket, DVector *pVec);								// Server.dll 0xfd04 (S)
void	ic_ReadCompressWorldPosition(CPacket *pPacket, DVector *pVec, struct MainWorld_t *pWorld);	// 0xfea7 (S)

// Reading past the end of a message resets it so it can be read again (not while saving / loading).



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
	val = m_pPacket->ReadType((DBYTE)0);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadWordFL(D_WORD &val)
{
	val = m_pPacket->ReadType((D_WORD)0);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadDWordFL(DDWORD &val)
{
	val = m_pPacket->ReadType((DDWORD)0);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadFloatFL(float &val)
{
	val = m_pPacket->ReadType((float)0);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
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

		{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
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

	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
			}

DRESULT LMessageImpl::ReadRawFL(void *pData, DDWORD len)
{
	m_pPacket->ReadRaw(pData, (D_WORD)len);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
		}

DRESULT LMessageImpl::ReadObjectFL(HOBJECT &hObj)
{
	DRESULT dResult;

	dResult = GetHelper()->ReadObjectFL(this, hObj);
	if(dResult == LT_OK)
		{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }

	return dResult;
}

DRESULT LMessageImpl::ReadVectorFL(DVector &vec)
{
	vec.x = m_pPacket->ReadType((float)0);
	vec.y = m_pPacket->ReadType((float)0);
	vec.z = m_pPacket->ReadType((float)0);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadCompVectorFL(DVector &vec)
{
	ic_ReadCompressVector(m_pPacket, &vec);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadCompPosFL(DVector &vec)
{
	struct MainWorld_t *pWorld;

	GetHelper()->GetWorld(pWorld);
	ic_ReadCompressWorldPosition(m_pPacket, &vec, pWorld);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadRotationFL(DRotation &rot)
{
	rot.m_Vec.x = m_pPacket->ReadType((float)0);
	rot.m_Vec.y = m_pPacket->ReadType((float)0);
	rot.m_Vec.z = m_pPacket->ReadType((float)0);
	rot.m_Spin = m_pPacket->ReadType((float)0);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadCompRotationFL(DRotation &rot)
{
	ic_ReadCompressRotation(m_pPacket, &rot);
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::ReadMessageFL(LMessage* &pMsg)
{
	SmartPointer<CPacket> pPacket;
	D_WORD len;
	DBYTE theByte;

	pPacket = packet_Get();
	pMsg = &pPacket->m_Message;

	len = m_pPacket->ReadWord();
	if(len == 0xFFFF)
	{
		pMsg = NULL;
		return LT_OK;
	}

	while(len--)
	{
		CPacket *pDest = pPacket;	// [STRICT] the smart pointer is converted before the read, every byte
		theByte = m_pPacket->ReadByte();
		pDest->WriteType(theByte);
	}

	pPacket->AddRef();
	pPacket->m_ReadWritePos = 1;
	{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }
	return LT_OK;
}

DRESULT LMessageImpl::WriteMessage(LMessage &msg)
{
	LMessageImpl *pMsg;
	CPacket *pPacket;
	int i;

	pMsg = (LMessageImpl*)&msg;
	if(!pMsg)
	{
		m_pPacket->WriteType((D_WORD)0xFFFF);
		return LT_OK;
	}

	pPacket = pMsg->m_pPacket;
	m_pPacket->WriteType((D_WORD)(pPacket->m_DataLen - 1));
	for(i=0; i < pPacket->m_DataLen - 1; i++)
	{
		m_pPacket->WriteType(pPacket->m_Data[i+1]);
	}

	return LT_OK;
}

DRESULT LMessageImpl::WriteRaw(void *pData, DDWORD len)
{
	m_pPacket->WriteRaw(pData, (D_WORD)len);
	return LT_OK;
}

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

DRESULT LMessageImpl::WriteObject(HOBJECT hObj)
{
	return GetHelper()->WriteObject(this, hObj);
}

DRESULT LMessageImpl::WriteVector(DVector &vec)
{
	m_pPacket->WriteType(vec.x);
	m_pPacket->WriteType(vec.y);
	m_pPacket->WriteType(vec.z);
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
	m_pPacket->WriteType(rot.m_Vec.x);
	m_pPacket->WriteType(rot.m_Vec.y);
	m_pPacket->WriteType(rot.m_Vec.z);
	m_pPacket->WriteType(rot.m_Spin);
	return LT_OK;
}

DRESULT LMessageImpl::WriteCompRotation(DRotation &rot)
{
	ic_WriteCompressRotation(m_pPacket, &rot);
	return LT_OK;
}

DRESULT LMessageImpl::ResetPos()
{
	m_pPacket->m_ReadWritePos = 1;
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
		m_pPacket->WriteType((D_WORD)nBytes);
		m_pPacket->WriteRaw(pBytes, (D_WORD)nBytes);
	}
	else
	{
		m_pPacket->WriteType((D_WORD)0xFFFF);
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
