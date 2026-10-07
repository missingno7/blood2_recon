{
    if(!hClient) return 0;
    DDWORD flags = *(DDWORD*)&((SIClientRef*)hClient)->m_ClientFlags;
    flags &= 0xff;
    flags >>= 1;
    return flags & CIF_LOCAL;
}