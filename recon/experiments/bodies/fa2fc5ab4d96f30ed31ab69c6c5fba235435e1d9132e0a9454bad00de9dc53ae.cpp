{
    if(!hClient)
        return 0;
    return (DBYTE)((((SIClientRef*)hClient)->m_ClientFlags >> 1) & CIF_LOCAL);
}