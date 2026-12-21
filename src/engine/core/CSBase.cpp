// CSBase.cpp -- the obsolete HMESSAGE helpers of CSBase (base of ClientDE and ServerDE), forwarding to
// the LMessage interface.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: name/location OURS. Released interface: AppHeaders CSBase.h / lmessage.h. Original
//   function names: the RETURN_ERROR strings of Blood II 2.1 Server.dll (0x485f..0x5104); in link
//   order the file lies between counter.cpp and the file manager (df_*), consistent with "CSBase".
// Seed: AVP2-Reconstructed src/shared/csbase.cpp (ILTCSBase, later generation) -- statement shapes
//   (CHECK_PARAMS / GENERATE_ERROR + default return).
// Back-evolved to 2.1: LMessage vtable of the released lmessage.h; RETURN_ERROR level 2;
//   WriteToLoadSaveMessageObject is a copy of WriteToMessageObject (folded; see there).
// ReadFromMessageString: its RETURN_ERROR prints "CSBase::ReadFromMessageWord" (original copy-paste,
//   kept), and it calls a NON-virtual string reader of the engine's LMessage implementation directly
//   (Server.dll 0x12a5b: forwards to the packet). That class and method name are OURS
//   (LMessageImpl::ReadStringPointer) until lmessage.cpp is reconstructed.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: comments, local names.

#include "bdefs.h"
#include <stdarg.h>
#include "lmessage.h"
#include "CSBase.h"


// OURS (see header comment).
class LMessageImpl : public LMessage
{
public:
    char*   ReadStringPointer();
};


#define CHECK_PARAMS(condition, fnName) \
    if(!(condition)) \
    { RETURN_ERROR(2, fnName, DE_INVALIDPARAMS); }

#define CHECK_PARAMS_NORETURN(fnName) \
    GENERATE_ERROR(2, fnName, DE_INVALIDPARAMS, g_EmptyString)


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

// Vtable slot of the ServerDE/ClientDE tables: Server 0x4c26 / Client 0x18220, the WriteToMessageObject body. No
// "CSBase::WriteToLoadSaveMessageObject" string exists in either image and Shogo Linux has both at 116 bytes: the
// original is a copy of WriteToMessageObject (its RETURN_ERROR name included), folded by the linker.
DRESULT CSBase::WriteToLoadSaveMessageObject(HMESSAGEWRITE hMessage, HOBJECT hObj)
{
    CHECK_PARAMS(hMessage, CSBase::WriteToMessageObject);
	return hMessage->WriteObject(hObj);
}


float CSBase::ReadFromMessageFloat(HMESSAGEREAD hMessage)
{
	float val;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageFloat);
		return 0.0f;
	}

	hMessage->ReadFloatFL(val);
	return val;
}

DBYTE CSBase::ReadFromMessageByte(HMESSAGEREAD hMessage)
{
    DBYTE val;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageByte);
		return 0;
	}

	hMessage->ReadByteFL(val);
	return val;
}

D_WORD CSBase::ReadFromMessageWord(HMESSAGEREAD hMessage)
{
    D_WORD val;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageWord);
		return 0;
	}

	hMessage->ReadWordFL(val);
	return val;
}

DDWORD CSBase::ReadFromMessageDWord(HMESSAGEREAD hMessage)
{
    DDWORD val;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageDWord);
		return 0;
	}

	hMessage->ReadDWordFL(val);
	return val;
}

char* CSBase::ReadFromMessageString(HMESSAGEREAD hMessage)
{
    if(!hMessage)
    {
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageWord);    // sic (original)
        return NULL;
    }

    return ((LMessageImpl*)hMessage)->ReadStringPointer();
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
	HOBJECT hObj;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageObject);
        return NULL;
	}

	hMessage->ReadObjectFL(hObj);
	return hObj;
}

HSTRING CSBase::ReadFromMessageHString(HMESSAGEREAD hMessage)
{
	HSTRING hString;

	if(!hMessage)
	{
        CHECK_PARAMS_NORETURN(CSBase::ReadFromMessageHString);
        return NULL;
	}

	hMessage->ReadHStringFL(hString);
	return hString;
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
