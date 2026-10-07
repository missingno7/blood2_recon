{
    DWORD iSmallest;
    HBNode *pRet;

    iSmallest = 0;
    for(DWORD i=0; i < nodes.GetSize(); i++)
    {
        if(nodes[i]->m_Count < nodes[iSmallest]->m_Count)
            iSmallest = i;
    }

    pRet = nodes[iSmallest];
    nodes.Remove(iSmallest);
    return pRet;
}