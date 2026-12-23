// Reconstructed source, not original Monolith source.
// Network packets and their embedded LMessage interface.
// Shogo 2.2 debug assertions record C:\Proj\DE\NewNet\Packet.h.
// Adapted from AVP2-Reconstructed include/packet.h.
// Shogo symbols supply the packet API names. Declaration order is OURS.

#ifndef __PACKET_H__
#define __PACKET_H__

#include "bdefs.h"
#include "lmessage.h"           // released AppHeaders: LMessage interface (DRESULT, DVector, DRotation, HSTRING, HOBJECT)
#include "Dynarray.h"           // StdLith CMoArray -- the SHIPPING revision (docs/game_source.md)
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

// Packet ID byte: the low 6 bits are the ID, the top bits are the MESSAGE_ send flags.
#define PACKETID_MASK           0x3f

// CPacket::m_Flags bits (error names from Talon)
#define PACKETERR_READOVERFLOW		(1<<1)
#define PACKETERR_WRITEOVERFLOW		(1<<2)
#define PACKETFLAG_SAVING       1       // saving / loading: a message is not rewound after its end

class CPacket;

// The LMessage implementation embedded in every packet (vtable Server.dll 0x426a0; methods elsewhere).
// Shogo symbols identify LMessageImpl; packet initialization supplies its back-pointer.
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

#ifdef __LMESSAGE_IMPL__
    char*               OLD_ReadString();    // Server.dll 0x12a5b (non-virtual; CSBase::ReadFromMessageString)
#endif

public:
    DDWORD      m_pHelper;          // +0x04 LMessageHelper* (set by SetupPacket)
    CPacket     *m_pPacket;         // +0x08 Back-pointer to the containing packet.
    DDWORD      m_MsgInfo[5];     // +0x0c..+0x1f (LMessageInfo, serverde_impl.cpp: type, client, sender, object, id)
    DVector     m_Pos;              // +0x20 Instant effect position. Type from the Shogo Mac constructor.
    // Its constructor affects inlining throughout the Client.exe packet users.
};


// vtable Server.dll 0x42690
class CPacket : public RefObj
{
public:
	CPacket()
	{
		m_ExtraHeaderBytes = 1;
        m_Flags = 0;     // AVP2 and Client.exe initialize m_ExtraHeaderBytes first.
		Init(MAX_PACKET_LEN, MAX_PACKET_LEN);
	}

    virtual void    ShutdownRefObj();   // returns the packet to the free list (Packet.cpp); Talon: Free

    void    Init(D_WORD maxSize, D_WORD cacheSize);

    BOOL    Append(CPacket &packet);    // Shogo Linux names this Append.
	char*	ReadString();
    void    ReadRaw(void *pData, D_WORD len);
	void	WriteString(char *pStr);
    void    WriteRaw(void *pData, D_WORD len);  // Shogo Linux names this WriteRaw and emits it out of line.

// These inline names follow Shogo Linux. The Shogo 2.2 debug server
// emits the preceding packet layout's methods at 0x1d5d0-0x1d7e0.
    void    SetPacketID(DBYTE id) { m_Data[0] = id; }
    DBYTE   GetPacketID()       { return m_Data[0] & PACKETID_MASK; }
    void    ResetWrite()        { m_ReadWritePos = 1; m_Len = 1; }
    int     NumBytesWritten()   { return m_Len - 1; }
    int     NumBytesToRead()    { return m_Len - m_ReadWritePos; }   // Server.dll S_Net.cpp handlers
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
//   Linux CPacket symbols, in declaration order).
    DDWORD  IsGuaranteed()          { return m_Data[0] & 0x80; }
    void    SetPacketSender(void *pSender) { m_pSender = pSender; }
    void*   GetPacketSender()       { return m_pSender; }
#endif
#if defined(__LT1_PACKET_MEMBERS__) || defined(__TCP_DRIVER_DECLS__)
    DBYTE   GetFullPacketID()       { return m_Data[0]; }
#endif
#if defined(__LT1_PACKET_MEMBERS__) || defined(__TCP_DRIVER_DECLS__) || defined(__LMESSAGE_IMPL__)
    // Shogo Mac TCPDriver::UpdateQuery calls ResetRead at 0x3be84.
    void    ResetRead()             { m_ReadWritePos = 1; }
#endif
#ifdef __LT1_PACKET_MEMBERS__
    void    ResetReadData()         { m_ReadWritePos = m_ExtraHeaderBytes; }
    void    ResetLen()              { m_Len = 1; }
#endif

#if defined(__LT1_PACKET_MEMBERS__) || defined(__SERVERMGR_IMPL__) || defined(__PACKET_ACCESSORS__) || defined(__LMESSAGE_PACKET_ACCESSORS__)
    void    WriteByte(DBYTE val)    {WriteType(val);}
#endif

#if defined(__LT1_PACKET_MEMBERS__) || defined(__PACKET_ACCESSORS__) || defined(__LMESSAGE_PACKET_ACCESSORS__)
    DBYTE   ReadByte()              {return ReadType((DBYTE)0);}
    D_WORD  ReadWord()              {return ReadType((D_WORD)0);}
    DDWORD  ReadDWord()             {return ReadType((DDWORD)0);}
    float   ReadFloat()             {return ReadType((float)0);}
#endif

#ifdef __LT1_PACKET_MEMBERS__
    void*   ReadPointer()           {return (void*)ReadType((DDWORD)0);}
#endif
#if defined(__LT1_PACKET_MEMBERS__) || defined(__SERVERMGR_IMPL__) || defined(__LMESSAGE_PACKET_ACCESSORS__)
    // OURS: Shogo Mac sm_SetPortalFlags calls WriteWord (0x258b4) and WriteByte (0x258c8).
    void    WriteWord(D_WORD val)   {WriteType(val);}
#endif
#if defined(__LT1_PACKET_MEMBERS__) || defined(__LMESSAGE_PACKET_ACCESSORS__)
    void    WriteDWord(DDWORD val)  {WriteType(val);}
    void    WriteFloat(float val)   {WriteType(val);}
#endif
#ifdef __LT1_PACKET_MEMBERS__
    void    WritePointer(void *ptr) {WriteType((DDWORD)ptr);}
    void    IncWritePos(D_WORD n)   { m_ReadWritePos += n; m_Len += n; }
    void    IncReadPos(D_WORD n)    { m_ReadWritePos += n; }
    // Shogo Linux GetReadPos and GetWritePos both index m_Data (+0x50) by m_ReadWritePos (+0x38).
    DBYTE*  GetReadPos()            { return &m_Data[m_ReadWritePos]; }
    DBYTE*  GetWritePos()           { return &m_Data[m_ReadWritePos]; }
#endif
    // LT1 message and packet-state accessors, used by sm_SaveObjectData,
    // sm_RestoreNextObject and the message handlers (Shogo Linux symbols).
#if defined(__LT1_PACKET_MEMBERS__) || defined(__GAME_SERIALIZE__) || defined(__LMESSAGE_IMPL__)
    DDWORD  GetFlags()          { return m_Flags; }
    void    SetFlags(DDWORD flags) { m_Flags = flags; }
    void    SetExtraHeaderBytes(D_WORD n) { m_ExtraHeaderBytes = n; }
    LMessage* GetLMessage()     { return &m_Message; }
#endif



	template<class T>
    void    WriteType(T val)
	{
        ASSERT(( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen);   // Shogo 2.2 debug build: packet.h line 148

        if(m_ReadWritePos + sizeof(T) < m_wMaxPacketLen)
		{
			while(m_Len + sizeof(T) >= m_Data.GetSize())
				m_Data.Append(0);

            *((T*)&m_Data[m_ReadWritePos]) = val;
            m_ReadWritePos += sizeof(T);
			m_Len += sizeof(T);
		}
		else
		{
			GENERATE_ERROR(1, CPacket::WriteType, LT_ERROR, "ERROR: Packet write overrun!");
			m_Flags |= PACKETERR_WRITEOVERFLOW;
		}
	}

	template<class T>
    T       ReadType(T dummy)       // by value in LT1 (Shogo Linux: CPacket::ReadType<unsigned char>(unsigned char))
	{
		T val;

        ASSERT(( m_ReadWritePos + sizeof( T )) <= m_wMaxPacketLen);   // Shogo 2.2 debug build: packet.h line 166

        if(m_ReadWritePos + sizeof(T) < m_Data.GetSize() && m_ReadWritePos + sizeof(T) <= m_Len)
		{
            val = *((T*)&m_Data[m_ReadWritePos]);
            m_ReadWritePos += sizeof(T);
		}
		else
		{
			m_Flags |= PACKETERR_READOVERFLOW;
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

        if((DDWORD)(m_Len - m_ReadWritePos) >= sizeof(T))
	{
            val = *((T*)&m_Data.GetArray()[m_Len - sizeof(T)]);
            m_Len -= sizeof(T);
			return val;
	}

		return 0;
	}

public:
	LMessageImpl	m_Message;		// 0x08
    D_WORD          m_Len;          // 0x34 bytes written, ID byte included (name: debug ASSERT)
    D_WORD          m_wMaxPacketLen;    // 0x36 (original name: debug ASSERT)
    D_WORD          m_ReadWritePos;     // 0x38 (original name: debug ASSERT)
    D_WORD          m_ExtraHeaderBytes;        // 0x3a
    void            *m_pSender;         // 0x3c (Talon: CBaseConn*)
    DDWORD          m_Flags;       // 0x40
	CMLLNode		m_FreeLink;		// 0x44
    CMoArray<DBYTE> m_Data;             // 0x50
};


inline void CPacket::Init(D_WORD maxSize, D_WORD cacheSize)
{
	m_Len = 1;
    m_wMaxPacketLen = maxSize;
    m_ReadWritePos = 1;
	m_ExtraHeaderBytes = 1;
	m_Flags = 0;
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

// ---------------------------------------------------------------------- //
// Packet identifiers and flags.
// The released Jupiter source has these in PacketDefs.h and ftbase.h, with the same names. Here they stand in this header, which
// all their users include: a further file changes the numbers that the compiler gives to declarations, and with them several
// compiled functions. The values are those of Blood II. OURS marks names of packets that Jupiter no longer has.
// ---------------------------------------------------------------------- //
#define LT_NET_PROTOCOL_VERSION		5

// Preload types, server to client.
#define PRELOADTYPE_START			0	// Start of the preload list.
#define PRELOADTYPE_END				1	// End of the preload list.
#define PRELOADTYPE_MODEL			2
#define PRELOADTYPE_TEXTURE			3
#define PRELOADTYPE_SPRITE			4
#define PRELOADTYPE_SOUND			5

// Flags of an unguaranteed update. They share a word with the object ID.
#define UUF_ANIMINFO				0x1000
#define UUF_ROT						0x2000
#define UUF_POS						0x4000
#define UUF_YROTATION				0x8000
#define UUF_IDMASK					0x0FFF	// OURS: name
#define ID_TIMESTAMP				0xFFFF	// Stands in place of an object ID.


// ---------------------------------------------------------------------- //
// Server packets.
// ---------------------------------------------------------------------- //
#define SMSG_NETPROTOCOLVERSION		4

#define SMSG_UNLOADWORLD			5
#define SMSG_LOADWORLD				6
#define SMSG_CLIENTOBJECTID			7
#define SMSG_UPDATE					8
#define SMSG_COMPRESSEDUPDATE		9		// OURS
#define SMSG_UNGUARANTEEDUPDATE		10
#define SMSG_COMPRESSEDUNGUARANTEEDUPDATE	11	// OURS
#define SMSG_YOURID					12
#define SMSG_MESSAGE				13
#define SMSG_PACKETGROUP			14
#define SMSG_CHANGEOBJECTFILENAMES	15
#define SMSG_CONSOLEVAR				16
#define SMSG_SKYDEF					17
#define SMSG_INSTANTSPECIALEFFECT	18
#define SMSG_PORTALFLAGS			19	// AVP2-Reconstructed has the name.
#define SMSG_FOGLIGHT				20	// OURS
#define SMSG_PRELOADLIST			21
#define SMSG_COMPRESSIONTABLE		22	// OURS

// Subpackets of SMSG_UPDATE.
#define UPDATESUB_PLAYSOUND			0
#define UPDATESUB_SOUNDTRACK		1
#define UPDATESUB_OBJECTREMOVES		3

// Steps of SMSG_COMPRESSIONTABLE. The messages of OnCTablePacket have CTABLE_START, CTABLE_UPDATE and CTABLE_END.
#define CTABLE_START				0
#define CTABLE_UPDATE				1
#define CTABLE_END					2
#define NUM_CTABLES					2	// OURS: name


// ---------------------------------------------------------------------- //
// Change flags: what is sent for an object.
// ---------------------------------------------------------------------- //
#define CF_POSITION					(1<<1)
#define CF_ROTATION					(1<<2)
#define CF_FLAGS					(1<<3)	// Flags and user flags.
#define CF_SCALE					(1<<4)
#define CF_MODELINFO				(1<<5)	// Model or sprite info follows.
#define CF_COLORINFO				(1<<6)	// Colour and light radius. The client's debug output has the name.
#define CF_OTHER					(1<<7)	// A second byte of change flags follows.

// Flags of the second byte.
#define CF_ATTACHMENTS				(1<<8)
#define CF_TELEPORT					(1<<9)
#define CF_SNAPROTATION				(1<<10)


#define CF_OTHERFLAGMASK			(CF_ATTACHMENTS|CF_TELEPORT|CF_SNAPROTATION)


// ---------------------------------------------------------------------- //
// Client packets.
// ---------------------------------------------------------------------- //
#define CMSG_HELLO					35
#define CMSG_GOODBYE				36
#define CMSG_UPDATE					37
#define CMSG_SOUNDUPDATE			38
#define CMSG_CONNECTSTAGE			39
#define CMSG_COMMANDSTRING			40
#define CMSG_MESSAGE				41


// ---------------------------------------------------------------------- //
// File transfer.
// ---------------------------------------------------------------------- //
// Blocks that are sent before the server waits for an answer.
#define NUM_UNVERIFIED_BLOCKS		6

#define STC_FILEDESC				50
#define STC_CANCELFILETRANSFER		52
#define STC_FILEBLOCK				53

#define CTS_FILESTATUS				54
#define CTS_DATARECEIVED			56


#endif
