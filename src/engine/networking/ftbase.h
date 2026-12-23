// File transfer protocol constants. Header name from LithTech Jupiter.
// Reconstructed source, not original Monolith source.
#ifndef __FTBASE_H__
#define __FTBASE_H__

// Blocks that are sent before the server waits for an answer.
#define NUM_UNVERIFIED_BLOCKS		6

#define STC_FILEDESC				50
#define STC_CANCELFILETRANSFER		52
#define STC_FILEBLOCK				53

#define CTS_FILESTATUS				54
#define CTS_DATARECEIVED			56

#endif
