{
    CSoundTrack *pSoundTrack;
    pSoundTrack = (CSoundTrack*)hSound;
    if(!pSoundTrack)
        RETURN_ERROR(1, ServerDE::GetSoundDuration, DE_INVALIDPARAMS);
    if(pSoundTrack->m_pSoundData) {
        if(pSoundTrack->m_fTimeLeft > 0.0f)
            *bDone = FALSE;
        else
            *bDone = TRUE;
    } else {
        *bDone = FALSE;
    }
    return LT_OK;
}