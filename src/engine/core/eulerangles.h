// LT1 matrix-to-Euler declarations, identified in Shogo Linux.
#ifndef ENGINE_EULERANGLES_H
#define ENGINE_EULERANGLES_H

void Eul_FromHMatrix(float matrix[4][4], int order, float angles[3]);
void Eul_FromHMatrix(float matrix[4][4], float angles[3]);

#endif
