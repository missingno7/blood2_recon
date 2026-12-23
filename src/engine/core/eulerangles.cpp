// Reconstructed source, not original Monolith source.
// Matrix-to-Euler conversion, derived from Ken Shoemake's EulerAngles (1993).
// Original file name unknown. Shogo Linux and debug builds have both functions.
#include <math.h>
#include "eulerangles.h"

static int EulSafe[4] = { 0, 1, 2, 0 };
static int EulNext[4] = { 1, 2, 0, 1 };

// Server.dll retains the lookup tables and the 0.016 constant; the converters are unreferenced.
void Eul_FromHMatrix(float matrix[4][4], int order, float angles[3])
{
    unsigned int bits = order;
    int frame = bits & 1;
    bits >>= 1;
    int repetition = bits & 1;
    bits >>= 1;
    int parity = bits & 1;
    bits >>= 1;
    int i = EulSafe[bits & 3];
    int j = EulNext[i + parity];
    int k = EulNext[i + 1 - parity];

    if(repetition)
    {
        float sy = (float)sqrt(matrix[i][j]*matrix[i][j] + matrix[i][k]*matrix[i][k]);
        if(sy > 0.016)
        {
            angles[0] = (float)atan2(matrix[i][j], matrix[i][k]);
            angles[1] = (float)atan2(sy, matrix[i][i]);
            angles[2] = (float)atan2(matrix[j][i], -matrix[k][i]);
        }
        else
        {
            angles[0] = (float)atan2(-matrix[j][k], matrix[j][j]);
            angles[1] = (float)atan2(sy, matrix[i][i]);
            angles[2] = 0.0f;
        }
    }
    else
    {
        double cy = sqrt(matrix[i][i]*matrix[i][i] + matrix[j][i]*matrix[j][i]);
        if(cy > 0.016)
        {
            angles[0] = (float)atan2(matrix[k][j], matrix[k][k]);
            angles[1] = (float)atan2(-matrix[k][i], cy);
            angles[2] = (float)atan2(matrix[j][i], matrix[i][i]);
        }
        else
        {
            angles[0] = (float)atan2(-matrix[j][k], matrix[j][j]);
            angles[1] = (float)atan2(-matrix[k][i], cy);
            angles[2] = 0.0f;
        }
    }

    if(parity)
    {
        angles[0] = -angles[0];
        angles[1] = -angles[1];
        angles[2] = -angles[2];
    }

    if(frame)
    {
        float temp = angles[0];
        angles[0] = angles[2];
        angles[2] = temp;
    }
}

void Eul_FromHMatrix(float matrix[4][4], float angles[3])
{
    double cy = sqrt(matrix[0][0]*matrix[0][0] + matrix[1][0]*matrix[1][0]);
    if(cy > 0.016)
    {
        angles[0] = (float)atan2(matrix[2][1], matrix[2][2]);
        angles[1] = (float)atan2(-matrix[2][0], cy);
        angles[2] = (float)atan2(matrix[1][0], matrix[0][0]);
    }
    else
    {
        angles[0] = (float)atan2(-matrix[1][2], matrix[1][1]);
        angles[1] = (float)atan2(-matrix[2][0], cy);
        angles[2] = 0.0f;
    }

    float temp = angles[0];
    angles[0] = angles[2];
    angles[2] = temp;
}
