{
    if(!hClient)
        return 0;
    return (((DDWORD)((SIClientRef*)hClient)->m_ClientFlags) >> 1) & CIF_LOCAL;
}