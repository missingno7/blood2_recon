{
    unsigned char bHasChildren;
    HNode *pChild;
    DWORD i;

    pStream->Read(&m_Value, 1);
    pStream->Read(&bHasChildren, 1);

    if(bHasChildren)
    {
        for(i=0; i < 2; i++)
        {
            curNode++;
            HNode *pChild = &pHuffman->m_Nodes[curNode];
            if(!pChild->Load(pHuffman, pStream, curNode))
                return FALSE;

            pChild->m_pParent = this;
            m_Children[i] = pChild;
        }
    }
    else
    {
        m_Children[0] = m_Children[1] = NULL;
    }

    return TRUE;
}