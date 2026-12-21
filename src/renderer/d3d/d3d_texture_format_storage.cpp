// BINARY_DECOMPILED: ordinary storage/initializer model for B2 d3d.ren RVA 0x22980.
// The original semantic owner and class are unresolved. Names and the payload type are OURS; the
// shape records only the two observed 0x34-byte blocks and their initial values. The later AVP2
// PFormat is ancestry evidence for a similar payload/enum, not a claimed type identity or seed.
#include "r_common.h"
#include <stddef.h>

// BINARY_GUIDED, OURS layout. In both images ICL groups the eight stores at +18h..+24h
// across both records, after the integer fields. F32 zeroes give this ordering. The last
// two DWORDs clear in opposite orders in the two records, consistent with an indexed pair.
// The zero values alone do not prove the member types or original assignment syntax.
struct OURS_D3DFormatPayload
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

    OURS_D3DFormatPayload(uint32 typeTag)
        : m_TypeTag(typeTag)
    {
        m_Unknown14 = m_Unknown10 = m_Unknown0c = m_Unknown08 = m_Unknown04 = 0;
        m_Unknown24 = m_Unknown18 = m_Unknown1c = m_Unknown20 = 0.0f;
        m_Unknown28 = 0;
        m_Unknown2c[0] = m_Unknown2c[1] = 0;
    }
};

typedef char OURS_D3DFormatWordSize[(sizeof(uint32) == 4) ? 1 : -1];
typedef char OURS_D3DFormatPayloadSize[(sizeof(OURS_D3DFormatPayload) == 0x34) ? 1 : -1];
typedef char OURS_D3DFormatWordOffset[(offsetof(OURS_D3DFormatPayload,m_Unknown0c) == 0x0c) ? 1 : -1];
typedef char OURS_D3DFormatTailOffset[(offsetof(OURS_D3DFormatPayload,m_Unknown10) == 0x10) ? 1 : -1];

// B2 places the tag-2 record at the lower address and tag-1 immediately after it.
// The pointer pair's observed order is the reverse: tag 1, then tag 2.
OURS_D3DFormatPayload g_OURS_D3DFormatPayloadTag1(1);
OURS_D3DFormatPayload g_OURS_D3DFormatPayloadTag2(2);
OURS_D3DFormatPayload *g_OURS_D3DFormatPayloadsByObservedTag[2] =
{
    &g_OURS_D3DFormatPayloadTag1,
    &g_OURS_D3DFormatPayloadTag2
};

