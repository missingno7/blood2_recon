// Reconstructed source, not original Monolith source.
// DStream factories for files and memory. Original header name unknown.
// Shogo Linux symbols give the streamsim function names and signatures.

#ifndef __STREAMSIM_H__
#define __STREAMSIM_H__

class DStream;

DStream*    streamsim_Open(const char *pFilename, const char *pAccess);
DStream*    streamsim_OpenMemStream();
DStream*    streamsim_MemStreamFromFile(char *pFilename);   // Server.dll 0x295da

#endif  // __STREAMSIM_H__
