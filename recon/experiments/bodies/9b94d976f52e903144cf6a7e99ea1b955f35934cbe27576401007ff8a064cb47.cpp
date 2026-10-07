{
    if(!hClient) return 0;
    DDWORD flags = *(DDWORD*)&((SIClientRef*)hClient)->m_ClientFlags;
    return ((flags & 0xff) >> 1) & CIF_LOCAL;
}