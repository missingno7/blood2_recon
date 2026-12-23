// Reconstructed source, not original Monolith source.
// Reasons to ping the local client during loading. Original header name unknown.
// Shogo Linux names PingReason in clienthack_Ping. Value names are OURS.
#ifndef __PINGREASON_H__
#define __PINGREASON_H__

enum PingReason
{
	PINGREASON_LOADWORLD = 0,	// between loading world models
	PINGREASON_CACHEFILE = 1	// after caching a model
};

#endif
