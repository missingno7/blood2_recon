{
    DDWORD flags;
    if(!hClient)
        return 0;
    flags = ((SIClientRef*)hClient)->m_ClientFlags;
    return (flags >> 1) & CIF_LOCAL;
}