{
    return hClient ? ((((SIClientRef*)hClient)->m_ClientFlags >> 1) & CIF_LOCAL) : 0;
}