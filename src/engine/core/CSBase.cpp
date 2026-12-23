// Reconstructed source, not original Monolith source.
// Legacy HMESSAGE helpers for ClientDE and ServerDE.
// Original CSBase.cpp name inferred from the released CSBase.h and link order.
// Based on AVP2-Reconstructed src/shared/csbase.cpp.
// The method names appear in the released interface and Blood II error strings.

#define __LMESSAGE_IMPL__        // packet.h: OLD_ReadString
#include "bdefs.h"
#include <stdarg.h>
#include "packet.h"
#include "CSBase.h"


#define CHECK_PARAMS(condition, fnName) \
    if(!(condition)) \
    { RETURN_ERROR(2, fnName, DE_INVALIDPARAMS); }

#define CHECK_PARAMS_NORETURN(fnName) \
    GENERATE_ERROR(2, fnName, DE_INVALIDPARAMS, "")


DRESULT CSBase::WriteToMessageFloat(HMESSAGEWRITE hMessage, float val)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageFloat);
	return hMessage->WriteFloat(val);
}

DRESULT CSBase::WriteToMessageByte(HMESSAGEWRITE hMessage, DBYTE val)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageByte);
	return hMessage->WriteByte(val);
}

DRESULT CSBase::WriteToMessageWord(HMESSAGEWRITE hMessage, D_WORD val)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageWord);
	return hMessage->WriteWord(val);
}

DRESULT CSBase::WriteToMessageDWord(HMESSAGEWRITE hMessage, DDWORD val)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageDWord);
	return hMessage->WriteDWord(val);
}

DRESULT CSBase::WriteToMessageString(HMESSAGEWRITE hMessage, char *pStr)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageString);
	return hMessage->WriteString(pStr);
}

DRESULT CSBase::WriteToMessageVector(HMESSAGEWRITE hMessage, DVector *pVal)
{
	if(hMessage && pVal)
		return hMessage->WriteVector(*pVal);

    RETURN_ERROR(2, CSBase::WriteToMessageVector, DE_INVALIDPARAMS);
}

DRESULT CSBase::WriteToMessageCompVector(HMESSAGEWRITE hMessage, DVector *pVal)
{
	if(hMessage && pVal)
		return hMessage->WriteCompVector(*pVal);

    RETURN_ERROR(2, CSBase::WriteToMessageCompVector, DE_INVALIDPARAMS);
}

DRESULT CSBase::WriteToMessageCompPosition(HMESSAGEWRITE hMessage, DVector *pVal)
{
	if(hMessage && pVal)
		return hMessage->WriteCompPos(*pVal);

    RETURN_ERROR(2, CSBase::WriteToMessageCompPosition, DE_INVALIDPARAMS);
}

DRESULT CSBase::WriteToMessageRotation(HMESSAGEWRITE hMessage, DRotation *pVal)
{
	if(hMessage && pVal)
		return hMessage->WriteRotation(*pVal);

    RETURN_ERROR(2, CSBase::WriteToMessageRotation, DE_INVALIDPARAMS);
}

DRESULT CSBase::WriteToMessageHString(HMESSAGEWRITE hMessage, HSTRING hString)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageHString);
	return hMessage->WriteHString(hString);
}

DRESULT CSBase::WriteToMessageHMessageWrite(HMESSAGEWRITE hMessage, HMESSAGEWRITE hDataMessage)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageHMessageWrite);
	return hMessage->WriteMessage(*hDataMessage);
}

DRESULT CSBase::WriteToMessageHMessageRead(HMESSAGEWRITE hMessage, HMESSAGEREAD hDataMessage)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageHMessageRead);
	return hMessage->WriteMessage(*hDataMessage);
}

DRESULT CSBase::WriteToMessageFormattedHString(HMESSAGEWRITE hMessage, int messageCode, ...)
{
	va_list marker;

    CHECK_PARAMS(hMessage, CSBase::WriteToMessageFormattedHString);

	va_start(marker, messageCode);
	hMessage->WriteHStringArgList(messageCode, &marker);
	va_end(marker);
    return DE_OK;
}

DRESULT CSBase::WriteToMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObj)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageObject);
	return hMessage->WriteObject(hObj);
}

// Shares the WriteToMessageObject body (Server.dll 0x4c26, Client.exe 0x18220),
// including its error name. Shogo Linux has same-size copies of both methods.
DRESULT CSBase::WriteToLoadSaveMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObj)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageObject);
	return hMessage->WriteObject(hObj);
}


float CSBase::ReadFromMessageFloat(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageFloat);
		return 0.0f;
	}

	return hMessage->ReadFloat();
}

DBYTE CSBase::ReadFromMessageByte(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageByte);
		return 0;
	}

	return hMessage->ReadByte();
}

D_WORD CSBase::ReadFromMessageWord(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageWord);
		return 0;
	}

	return hMessage->ReadWord();
}

DDWORD CSBase::ReadFromMessageDWord(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageDWord);
		return 0;
	}

	return hMessage->ReadDWord();
}

char* CSBase::ReadFromMessageString(HMESSAGEREAD hMessage)
{
    if(!hMessage)
    {
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageWord);    // The original error names ReadFromMessageWord.
        return NULL;
    }

    return ((LMessageImpl*)hMessage)->OLD_ReadString();
}

void CSBase::ReadFromMessageVector(HMESSAGEREAD hMessage, DVector *pVal)
{
	if(hMessage && pVal)
		hMessage->ReadVectorFL(*pVal);
    else
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageVector);
}

void CSBase::ReadFromMessageCompVector(HMESSAGEREAD hMessage, DVector *pVal)
{
    if(hMessage && pVal)
		hMessage->ReadCompVectorFL(*pVal);
    else
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageCompVector);
}

void CSBase::ReadFromMessageCompPosition(HMESSAGEREAD hMessage, DVector *pVal)
{
	if(hMessage && pVal)
		hMessage->ReadCompPosFL(*pVal);
    else
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageCompPosition);
}

void CSBase::ReadFromMessageRotation(HMESSAGEREAD hMessage, DRotation *pVal)
{
    if(hMessage && pVal)
		hMessage->ReadRotationFL(*pVal);
    else
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageRotation);
}

HOBJECT CSBase::ReadFromMessageObject(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageObject);
        return NULL;
	}

	return hMessage->ReadObject();
}

HSTRING CSBase::ReadFromMessageHString(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageHString);
        return NULL;
	}

	return hMessage->ReadHString();
}

DRESULT CSBase::ReadFromLoadSaveMessageObject(HMESSAGEREAD hMessage, HOBJECT *hObject)
{
	if(hMessage && hObject)
		return hMessage->ReadObjectFL(*hObject);

    RETURN_ERROR(2, CSBase::ReadFromLoadSaveMessageObject, DE_INVALIDPARAMS);
}

HMESSAGEREAD CSBase::ReadFromMessageHMessageRead(HMESSAGEREAD hMessage)
{
    LMessage *pMsg;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageHMessageRead);
        return NULL;
	}

    pMsg = NULL;
	hMessage->ReadMessageFL(pMsg);
	return pMsg;
}

void CSBase::EndHMessageRead(HMESSAGEREAD hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::EndHMessageRead);
		return;
	}

	hMessage->Release();
}

void CSBase::EndHMessageWrite(HMESSAGEWRITE hMessage)
{
	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::EndHMessageWrite);
		return;
	}

	hMessage->Release();
}

void CSBase::ResetRead(HMESSAGEREAD hRead)
{
	if(!hRead)
	{
        CHECK_PARAMS_NORETURN(CSBase::ResetRead);
		return;
	}

	hRead->ResetPos();
}
