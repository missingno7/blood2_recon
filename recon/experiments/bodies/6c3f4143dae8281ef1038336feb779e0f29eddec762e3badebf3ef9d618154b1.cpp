{
    CSoundTrack *pSoundTrack;
    pSoundTrack = (CSoundTrack*)hSound;
    if(!pSoundTrack)
        RETURN_ERROR(1, ServerDE::GetSoundDuration, DE_INVALIDPARAMS);
    *bDone = (DBOOL)(pSoundTrack->m_pSoundData && !(pSoundTrack->m_fTimeLeft > 0.0f));
    return LT_OK;
}