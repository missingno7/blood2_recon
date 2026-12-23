// Reconstructed source, not original Monolith source.
// Matrix-to-Euler declarations from Shogo Linux symbols. Original header name unknown.
#ifndef ENGINE_EULERANGLES_H
#define ENGINE_EULERANGLES_H

void Eul_FromHMatrix(float matrix[4][4], int order, float angles[3]);
void Eul_FromHMatrix(float matrix[4][4], float angles[3]);

#endif
