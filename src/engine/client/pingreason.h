// Why the server asks the client of the same process to ping the server (clienthack_Ping). The type name is
// from the Shogo Linux signature clienthack_Ping(PingReason); the value names are OURS.
#ifndef __PINGREASON_H__
#define __PINGREASON_H__

enum PingReason
{
	PINGREASON_LOADWORLD = 0,	// between loading world models
	PINGREASON_CACHEFILE = 1	// after caching a model
};

#endif
