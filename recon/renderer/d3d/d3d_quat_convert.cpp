// OURS: isolated inline quaternion copy. The native copy at 0xac10 owns a distinct constant packet.
extern void quat_ConvertToMatrix(float *, float [4][4]);
#include "../../libs/lt1quat/quat_lt1.h"
