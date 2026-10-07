{
    CSoundTrack *pSoundTrack;
    pSoundTrack = (CSoundTrack*)hSound;
    if(!pSoundTrack)
        RETURN_ERROR(1, ServerDE::GetSoundDuration, DE_INVALIDPARAMS);
    if(!pSoundTrack->m_pSoundData) {
        *bDone = FALSE;
        return LT_OK;
    }
    if(pSoundTrack->m_fTimeLeft > 0.0f) {
        *bDone = FALSE;
        return LT_OK;
    }
    *bDone = TRUE;
    return LT_OK;
}