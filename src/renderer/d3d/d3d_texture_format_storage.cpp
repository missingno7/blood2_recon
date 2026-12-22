// Two tagged records initialized at 0x22980. Only the constructor and pointer table survive in this build.
#include "r_common.h"
#include <stddef.h>

struct D3DFormatRecord
{
    uint32 m_TypeTag;
    uint32 m_Unknown04;
    uint32 m_Unknown08;
    WORD m_Unknown0c;
    // Natural two-byte padding at +0x0e: native initializes only the WORD.
    uint32 m_Unknown10;
    uint32 m_Unknown14;
    float m_Unknown18;
    float m_Unknown1c;
    float m_Unknown20;
    float m_Unknown24;
    uint32 m_Unknown28;
    uint32 m_Unknown2c[2];

    D3DFormatRecord(uint32 typeTag)
        : m_TypeTag(typeTag)
    {
        m_Unknown14 = m_Unknown10 = m_Unknown0c = m_Unknown08 = m_Unknown04 = 0;
        m_Unknown24 = m_Unknown18 = m_Unknown1c = m_Unknown20 = 0.0f;
        m_Unknown28 = 0;
        m_Unknown2c[0] = m_Unknown2c[1] = 0;
    }
};

typedef char D3DFormatWordSize[(sizeof(uint32) == 4) ? 1 : -1];
typedef char D3DFormatPayloadSize[(sizeof(D3DFormatRecord) == 0x34) ? 1 : -1];
typedef char D3DFormatWordOffset[(offsetof(D3DFormatRecord,m_Unknown0c) == 0x0c) ? 1 : -1];
typedef char D3DFormatTailOffset[(offsetof(D3DFormatRecord,m_Unknown10) == 0x10) ? 1 : -1];

// The tag 2 record lies below the tag 1 record; the pointers are in tag order.
D3DFormatRecord g_FormatRecord1(1);
D3DFormatRecord g_FormatRecord2(2);
D3DFormatRecord *g_FormatRecords[2] =
{
    &g_FormatRecord1,
    &g_FormatRecord2
};

