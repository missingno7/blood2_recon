// streamsim.h -- DStream implementations over stdio files and memory (streamsim_*).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Names and parameter types: Shogo Linux server.dll symbols (streamsim_Open(const char*, const char*),
//   streamsim_OpenMemStream(), streamsim_MemStreamFromFile(char*)). Ours: this file's text.

#ifndef __STREAMSIM_H__
#define __STREAMSIM_H__

class DStream;

DStream*    streamsim_Open(const char *pFilename, const char *pAccess);
DStream*    streamsim_OpenMemStream();
DStream*    streamsim_MemStreamFromFile(char *pFilename);   // Server.dll 0x295da

#endif  // __STREAMSIM_H__
