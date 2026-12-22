#ifndef D3D_WORLD_DRAW_MODE_H
#define D3D_WORLD_DRAW_MODE_H

// Argument of a world draw pass. Shogo types it as an enum WorldDrawMode; the values are OURS.
enum WorldDrawMode
{
	WORLDDRAW_NORMAL,
	WORLDDRAW_BACKSIDE		// both polygon sides are accepted
};

#endif
