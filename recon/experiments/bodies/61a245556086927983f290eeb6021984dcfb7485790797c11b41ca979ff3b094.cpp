{
	DRESULT dResult;

	dResult = GetHelper()->ReadObjectFL(this, hObj);
	if(dResult == LT_OK)
		{
        CPacket *pPacket = m_pPacket;
        if((int)(pPacket->m_DataLen - pPacket->m_ReadWritePos) <= 0 && !(pPacket->m_ErrorFlags & 1))
            pPacket->m_ReadWritePos = 1;
    }

	return dResult;
}