{
    if(!hClient)
        return 0;
    return (((SIClientRef*)hClient)->m_ClientFlags & 2) ? CIF_LOCAL : 0;
}