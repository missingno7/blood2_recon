// packet.h -- engine network packet (LithTech 1.0 / Blood II 2.1 engine).
//
// SEED-PASS CANDIDATE HEADER (Blood II reconstruction, packet strand) -- NOT original Monolith source.
// Original: C:\proj\DE\NewNet\Packet.h (referenced as \Proj\De\NewNet\Packet.h / packet.h by the Shogo 2.2
//   debug server.dll, Jan 1999, whose ASSERTs at lines 148 and 166 read
//   "( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen" -> original member names m_ReadWritePos, m_wMaxPacketLen).
// Seed: AVP2-Reconstructed include/packet.h (community byte-matching reconstruction of LithTech 2.2 "Talon"
//   lithtech.exe), back-evolved to the LT1 form shown by Blood II 2.1 Server.dll / Client.exe:
//   - layout identical to Talon at every offset Blood II code touches: vtable 0x00, m_RefCount 0x04,
//     embedded LMessage implementation 0x08 (its vtable at 0x08, m_pPacket at 0x10), m_DataLen 0x34,
//     m_wMaxPacketLen 0x36, m_ReadWritePos 0x38, 0x3a (=1 in ctor/Init), m_ErrorFlags 0x40, m_FreeLink 0x44
//     (released StdLith CMLLNode), m_Data 0x50 (CMoArray<DBYTE>), sizeof 0x5c (operator new(0x5c) in packet_Get);
//   - base class RefObj (refobj.h; vtable 0 deleting dtor, 1 AddRef, 2 Release -> slot 3, 3 ShutdownRefObj);
//   - LT1 names from the unstripped Shogo Linux server.dll (GCC 2.95.2): RefObj, SmartPointer<CPacket>, LMessageImpl,
//     CPacket::ShutdownRefObj / Append / WriteRaw (out of line) / ReadType<T>(T) / Init(unsigned short, unsigned short),
//     packet_Init / packet_Term / packet_Get();
//   - MAX_PACKET_LEN = 1024 (ctor 0x1a156 and packet_Get pass 0x400, 0x400; Talon: 1100);
//   - GENERATE_ERROR(1, CPacket::WriteType/ReadType, LT_ERROR, "ERROR: Packet write/read overrun!");
//   - LT1 has no WriteType->WriteTypeImpl double wrapper (not needed by any verified copy).
// Ours / unknown: names of 0x3a, 0x3c, the LMessage implementation's class and fields beyond m_pPacket, the
//   order of declarations, the line layout (the debug build puts WriteType's ASSERT at line 148).

#ifndef __PACKET_H__
#define __PACKET_H__

#include "bdefs.h"
#include "lmessage.h"           // released AppHeaders: LMessage interface (DRESULT, DVector, DRotation, HSTRING, HOBJECT)
#include "Dynarray.h"           // StdLith CMoArray -- the SHIPPING revision (recon/patches/b2_21 0001+0002)
#include "MultiLinkList.h"      // StdLith CMLLNode / CMultiLinkList
#include "refobj.h"             // RefObj, SmartPointer (LT1 names)

#ifndef GENERATE_ERROR          // normally from recon/engine bdefs.h (identical expansion)
#define GENERATE_ERROR(debugLevel, fnName, err, msg) \
{ \
    dsi_OnReturnError(err);\
    if (g_DebugLevel >= debugLevel)\
    {\
        dsi_PrintToConsole(g_ReturnErrString, #fnName, #err, msg); \
    }\
}
#endif

#define MAX_PACKET_LEN          1024

// CPacket::m_ErrorFlags (bit values verified; names from Talon)
#define PACKETERR_READOVERFLOW		(1<<1)
#define PACKETERR_WRITEOVERFLOW		(1<<2)

class CPacket;

// The LMessage implementation embedded in every packet (vtable Server.dll 0x426a0; methods elsewhere).
// Class and field names are Talon's (hypotheses); only m_pPacket (+0x08 here, packet +0x10) is verified.
class LMessageImpl : public LMessage
{
public:
    virtual DRESULT     Release();
    virtual DRESULT     ReadByteFL(DBYTE &val);
    virtual DRESULT     ReadWordFL(D_WORD &val);
    virtual DRESULT     ReadDWordFL(DDWORD &val);
    virtual DRESULT     ReadFloatFL(float &val);
    virtual DRESULT     ReadStringFL(char *pData, DDWORD maxBytes);
    virtual DRESULT     ReadHStringFL(HSTRING &hString);
    virtual DRESULT     ReadRawFL(void *pData, DDWORD len);
    virtual DRESULT     ReadVectorFL(DVector &vec);
    virtual DRESULT     ReadCompVectorFL(DVector &vec);
    virtual DRESULT     ReadCompPosFL(DVector &vec);
    virtual DRESULT     ReadRotationFL(DRotation &rot);
    virtual DRESULT     ReadCompRotationFL(DRotation &rot);
    virtual DRESULT     ReadMessageFL(LMessage* &pMsg);
    virtual DRESULT     ReadObjectFL(HOBJECT &hObj);
    virtual DRESULT     WriteByte(DBYTE val);
    virtual DRESULT     WriteWord(D_WORD val);
    virtual DRESULT     WriteDWord(DDWORD val);
    virtual DRESULT     WriteFloat(float val);
    virtual DRESULT     WriteString(char *pData);
    virtual DRESULT     WriteVector(DVector &vec);
    virtual DRESULT     WriteCompVector(DVector &vec);
    virtual DRESULT     WriteCompPos(DVector &vec);
    virtual DRESULT     WriteRotation(DRotation &rot);
    virtual DRESULT     WriteCompRotation(DRotation &rot);
    virtual DRESULT     WriteRaw(void *pData, DDWORD len);
    virtual DRESULT     WriteMessage(LMessage &msg);
    virtual DRESULT     WriteHString(HSTRING hString);
    virtual DRESULT     WriteHStringFormatted(int messageCode, ...);
    virtual DRESULT     WriteHStringArgList(int messageCode, va_list *pList);
    virtual DRESULT     WriteObject(HOBJECT hObj);
    virtual DRESULT     ResetPos();
    virtual DRESULT     GetStatus(DDWORD &flags);

#ifdef __LMESSAGE_IMPL__    // lmessage.cpp only: not seen by the other TUs (their declaration context stays as it was)
    char*               ReadStringPointer();    // Server.dll 0x12a5b (non-virtual; CSBase::ReadFromMessageString) OURS name
#endif

public:
    DDWORD      m_Unknown04;        // +0x04
    CPacket     *m_pPacket;         // +0x08 (verified: CPacket::Init stores this at packet +0x10)
    DDWORD      m_Unknown0C[5];     // +0x0c..+0x1f (Talon: message type, client, sender, object, id)
    DVector     m_Unknown20;        // +0x20 (Talon: m_Pos). OURS: member type from the Shogo Mac LMessageImpl constructor, which calls
                                    //   _CVector<f>::_CVector (its inline expansion costs Client /O2 inline budget in every embedded CPacket)
};


// vtable Server.dll 0x42690
class CPacket : public RefObj
{
public:
	CPacket()
	{
		m_Unknown3A = 1;
        m_ErrorFlags = 0;     // order: AVP2 packet.h; Client.exe inline copy in CSoundMgr::CSoundMgr stores +0x3a first
		Init(MAX_PACKET_LEN, MAX_PACKET_LEN);
	}

    virtual void    ShutdownRefObj();   // returns the packet to the free list (Packet.cpp); Talon: Free

    void    Init(D_WORD maxSize, D_WORD cacheSize);

    BOOL    Append(CPacket &packet);    // LT1 name (Shogo Linux); Talon: WritePacket. Returns int (Client.exe: eax)
	char*	ReadString();
    void    ReadRaw(void *pData, D_WORD len);
	void	WriteString(char *pStr);
    void    WriteRaw(void *pData, D_WORD len);  // out of line in LT1 (Shogo Linux symbol); Talon: WriteData

    // Inline helpers. Names: Shogo Linux symbols (GCC -O0 keeps them out of line); existence in LT1:
    // the Shogo 2.2 debug server.dll (Jan 1999, -Od) has out-of-line copies of SetPacketID, ResetWrite,
    // NumBytesWritten, NumBytesAvailableToWrite -> NumBytesToWrite, GetPacketID and NumBytesToRead
    // (0x1d5d0..0x1d7e0, its older packet layout). Bodies: Blood II code / Linux bodies.
    void    SetPacketID(DBYTE id) { m_Data[0] = id; }
    DBYTE   GetPacketID()       { return m_Data[0] & 0x3f; }
    void    ResetWrite()        { m_ReadWritePos = 1; m_DataLen = 1; }
    int     NumBytesWritten()   { return m_DataLen - 1; }
    int     NumBytesToRead()    { return m_DataLen - m_ReadWritePos; }   // Server.dll S_Net.cpp handlers
    // Clamped in 2.1 (Client.exe Append 0x42950; the Jan 1999 debug copy has no clamp).
    int     NumBytesToWrite()
    {
        int nBytes;

        nBytes = m_wMaxPacketLen - m_ReadWritePos;
        nBytes -= 7;
        if(nBytes < 0)
            nBytes = 0;

        return nBytes;
    }
    // Not inlined by Server.dll /O1: the out-of-line copy is 0xb204 (emitted by an earlier TU).
    int     NumBytesAvailableToWrite() { return NumBytesToWrite(); }
    DBYTE*  GetData()           { return m_Data.GetArray(); }
#ifdef __LT1_PACKET_MEMBERS__  // OURS: TU-context guard for the full LT1 CPacket inline member set (Shogo
                                //   Linux CPacket symbols, in their order); TUs that define it define no other guard.
    DDWORD  IsGuaranteed()          { return m_Data[0] & 0x80; }
    void    SetPacketSender(void *pSender) { m_pSender = pSender; }
    void*   GetPacketSender()       { return m_pSender; }
    DBYTE   GetFullPacketID()       { return m_Data[0]; }
    void    SetExtraHeaderBytes(D_WORD n) { m_Unknown3A = n; }
#endif
#if defined(__LT1_PACKET_MEMBERS__) || defined(__TCP_DRIVER_DECLS__)
    // OURS context guard. Shogo Mac TCPDriver::UpdateQuery calls ResetRead at 0x3be84.
    void    ResetRead()             { m_ReadWritePos = 1; }
#endif
#ifdef __LT1_PACKET_MEMBERS__
    void    ResetReadData()         { m_ReadWritePos = m_Unknown3A; }
    void    ResetLen()              { m_DataLen = 1; }
    DBYTE   ReadByte()              {return ReadType((DBYTE)0);}
    D_WORD  ReadWord()              {return ReadType((D_WORD)0);}
    DDWORD  ReadDWord()             {return ReadType((DDWORD)0);}
    float   ReadFloat()             {return ReadType((float)0);}
    void*   ReadPointer()           {return (void*)ReadType((DDWORD)0);}
#endif
#if defined(__LT1_PACKET_MEMBERS__) || defined(__SERVERMGR_IMPL__)
    // OURS: Shogo Mac sm_SetPortalFlags calls WriteWord (0x258b4) and WriteByte (0x258c8).
    void    WriteByte(DBYTE val)    {WriteType(val);}
    void    WriteWord(D_WORD val)   {WriteType(val);}
#endif
#ifdef __LT1_PACKET_MEMBERS__
    void    WriteDWord(DDWORD val)  {WriteType(val);}
    void    WriteFloat(float val)   {WriteType(val);}
    void    WritePointer(void *ptr) {WriteType((DDWORD)ptr);}
    void    IncWritePos(D_WORD n)   { m_ReadWritePos += n; m_DataLen += n; }
    void    IncReadPos(D_WORD n)    { m_ReadWritePos += n; }
    // OURS: Mac GetReadPos at 0x3fd3c calls byte-array operator[] with m_ReadWritePos.
    DBYTE*  GetReadPos()            { return &m_Data[m_ReadWritePos]; }
    D_WORD  GetWritePos()           { return m_DataLen; }
    DDWORD  GetFlags()              { return m_ErrorFlags; }
    void    SetFlags(DDWORD flags)  { m_ErrorFlags = flags; }
    LMessage* GetLMessage()         { return &m_Message; }
#endif
    // LT1 inline accessors (names: Shogo Linux CPacket::GetFlags / SetFlags / SetExtraHeaderBytes /
    // GetLMessage, which its unoptimized build calls from sm_SaveObjectData, sm_RestoreNextObject,
    // OnMessagePacket, MaybeResetRead, the LTServerDE Start*Message functions, ...). Their use in
    // game_serialize.cpp is [STRICT]: Client.exe's /O2 inline decisions there (CMoArray<BYTE>::_InitArray and
    // ::Init kept out of line) need these inline expansions.
    // OURS: TU-context guard -- declared for every TU they change the declaration context of TUs verified
    // without them (Client CMoArray<BYTE>::Insert, Server OnSoundUpdatePacket, si_AnyPointsOnFront/Backside,
    // NumBytesToWrite); only game_serialize.cpp defines __GAME_SERIALIZE__.
#ifdef __GAME_SERIALIZE__
    DDWORD  GetFlags()          { return m_ErrorFlags; }
    void    SetFlags(DDWORD flags) { m_ErrorFlags = flags; }
    void    SetExtraHeaderBytes(D_WORD n) { m_Unknown3A = n; }
    LMessage* GetLMessage()     { return &m_Message; }
#endif


#ifdef __NETMGR_PACKET_ACCESSORS__ // OURS: NetMgr-only LT1 typed writes
    void    WriteWord(D_WORD val)    {WriteType(val);}
    void    WriteDWord(DDWORD val)   {WriteType(val);}
    void    WriteFloat(float val)    {WriteType(val);}
#endif
#ifdef __IMPL_COMMON_CPP__       // OURS: TU-context guard (impl_common.cpp only): the same LT1 typed helpers,
                                //   plus WriteWord / WriteFloat (Shogo Linux symbols) for the ic_ compressed writers.
    DBYTE   ReadByte()          { return ReadType((DBYTE)0); }
    D_WORD  ReadWord()          { return ReadType((D_WORD)0); }
    float   ReadFloat()         { return ReadType((float)0.0f); }
    void    WriteByte(DBYTE val)    { WriteType(val); }
    void    WriteWord(D_WORD val)   { WriteType(val); }
    void    WriteFloat(float val)   { WriteType(val); }
#endif

	template<class T>
    void    WriteType(T val)
	{
        ASSERT(( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen);   // Shogo 2.2 debug build: packet.h line 148

        if(m_ReadWritePos + sizeof(T) < m_wMaxPacketLen)
		{
			while(m_DataLen + sizeof(T) >= m_Data.GetSize())
				m_Data.Append(0);

            *((T*)&m_Data[m_ReadWritePos]) = val;
            m_ReadWritePos += sizeof(T);
			m_DataLen += sizeof(T);
		}
		else
		{
			GENERATE_ERROR(1, CPacket::WriteType, LT_ERROR, "ERROR: Packet write overrun!");
			m_ErrorFlags |= PACKETERR_WRITEOVERFLOW;
		}
	}

	template<class T>
    T       ReadType(T dummy)       // by value in LT1 (Shogo Linux: CPacket::ReadType<unsigned char>(unsigned char))
	{
		T val;

        ASSERT(( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen);   // Shogo 2.2 debug build: packet.h line 166

        if(m_ReadWritePos + sizeof(T) < m_Data.GetSize() && m_ReadWritePos + sizeof(T) <= m_DataLen)
		{
            val = *((T*)&m_Data[m_ReadWritePos]);
            m_ReadWritePos += sizeof(T);
		}
		else
		{
			m_ErrorFlags |= PACKETERR_READOVERFLOW;
			GENERATE_ERROR(1, CPacket::ReadType, LT_ERROR, "ERROR: Packet read overrun!");
		}

		return val;
	}

    // Removes a value from the end of the written data (LT1 name: Shogo Linux CPacket::PopType<unsigned char>;
    // Server.dll 0x1ec44, out of line, used by OnMessagePacket for the message ID).
	template<class T>
    T       PopType(T dummy)
	{
		T val;

        if((DDWORD)(m_DataLen - m_ReadWritePos) >= sizeof(T))
	{
            val = *((T*)&m_Data.GetArray()[m_DataLen - sizeof(T)]);
            m_DataLen -= sizeof(T);
			return val;
	}

		return 0;
	}

#ifdef __PACKET_ACCESSORS__     // OURS: TU-context guard (shellnet, NetMgr, lmessage). The typed accessors are LT1 CPacket
                                //   members (Shogo Linux symbols CPacket::ReadByte() .. WriteFloat(float)), one-line
                                //   inlines over ReadType / WriteType; declaring them for every TU moves the
                                //   declaration-count windows of S_Net.cpp, serverde_impl.cpp, SMoveAbstract.cpp,
                                //   ... (recon/engine/LOG.md); only the measured callers enable them.
    DBYTE   ReadByte()              {return ReadType((DBYTE)0);}
    D_WORD  ReadWord()              {return ReadType((D_WORD)0);}
    DDWORD  ReadDWord()             {return ReadType((DDWORD)0);}
    float   ReadFloat()             {return ReadType((float)0);}
    void    WriteByte(DBYTE val)    {WriteType(val);}
#endif
#ifdef __LMESSAGE_PACKET_ACCESSORS__ // OURS: LMessageImpl LT1 typed-write context
    void    WriteWord(D_WORD val)    {WriteType(val);}
    void    WriteDWord(DDWORD val)   {WriteType(val);}
    void    WriteFloat(float val)    {WriteType(val);}
#endif

public:
	LMessageImpl	m_Message;		// 0x08
    D_WORD          m_DataLen;          // 0x34 bytes written (byte 0 is the packet ID)
    D_WORD          m_wMaxPacketLen;    // 0x36 (original name: debug ASSERT)
    D_WORD          m_ReadWritePos;     // 0x38 (original name: debug ASSERT)
    D_WORD          m_Unknown3A;        // 0x3a
    void            *m_pSender;         // 0x3c (Talon: CBaseConn*)
    DDWORD          m_ErrorFlags;       // 0x40
	CMLLNode		m_FreeLink;		// 0x44
    CMoArray<DBYTE> m_Data;             // 0x50
};


inline void CPacket::Init(D_WORD maxSize, D_WORD cacheSize)
{
	m_DataLen = 1;
    m_wMaxPacketLen = maxSize;
    m_ReadWritePos = 1;
	m_Unknown3A = 1;
	m_ErrorFlags = 0;
	m_Message.m_pPacket = this;

	if(maxSize > m_Data.GetSize())
	{
		m_Data.Term();
		m_Data.Init(maxSize, cacheSize);
	}
	else
	{
		m_Data.SetCacheSize(cacheSize);
	}
}


void packet_Init();
void packet_Term();
SmartPointer<CPacket>  packet_Get();

#endif
