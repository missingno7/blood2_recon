{
    if(!hClient)
        return 0;
    return (((SIClientRef*)hClient)->m_ClientFlags & CFLAG_LOCAL) ? CIF_LOCAL : 0;
}