{
    if(!hClient)
        return 0;
    return ((((SIClientRef*)hClient)->m_ClientFlags >> 1) != 0) ? CIF_LOCAL : 0;
}