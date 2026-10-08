// Client.exe 0x27920 (123 bytes), recovered from the native bit loop.
// Ordinary-source reconstruction; local names are ours. Requires the parent-integrated declaration:
// BOOL Huffman::Decode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen);

BOOL Huffman::Decode(void *pInput, DWORD inputLen, void *pOutput, DWORD &outputLen)
{
    unsigned char *pIn;
    unsigned char *pOut;
    unsigned char *pOutStart;
    DWORD bitPos;
    DWORD bitEnd;
    DWORD bit;
    HNode *pNode;

    pIn = (unsigned char*)pInput;
    pOut = (unsigned char*)pOutput;
    pOutStart = pOut;

    bitEnd = inputLen * 8;
    bitEnd -= pIn[0] & 7;
    bitPos = 3;

    if(bitEnd > bitPos)
    {
        do
        {
            pNode = m_Nodes.GetArray();

            do
            {
                bit = (pIn[bitPos >> 3] >> (bitPos & 7)) & 1;
                bitPos++;
                pNode = pNode->m_Children[bit];
            }
            while(pNode->m_Children[0]);

            *pOut = (unsigned char)pNode->m_Value;
            pOut++;
        }
        while(bitPos < bitEnd);
    }

    outputLen = (DWORD)(pOut - pOutStart);
    return TRUE;
}
