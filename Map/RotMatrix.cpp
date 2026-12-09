#include "render.h"

FIXP32 RMTXp[9]=
{
#if 0
    0x3FFF,0,0,
    0,0x3FFF,0,
    0,0,0x3FFF
#else
        0,0,0x4000,
        0,0x4000,0,
        0,0,0x4000,
#endif
};

FIXP32 RMTX[9]=
{
    0x3FFF,0,0,
    0,0x3FFF,0,
    0,0,0x3FFF
};

FIXP32 BMATRIX[256 * 3 * 3];

#define BM_BITS (7)

void ConstructBMATRIX(FIXP32* m)
{
    FIXP32 cc[3];
    cc[0] = CamX;
    cc[1] = CamY;
    cc[2] = CamZ;
    FIXP32* D = BMATRIX;
    for (int j = 0; j < 3; j++)
    {
        FIXP32 Z;
        FIXP32 dZ;
        FIXP32 X;
        FIXP32 dX;
        FIXP32 Y;
        FIXP32 dY;

        D += 3 * (128 - (1UL << BM_BITS));

        //X
        dX = m[0];
        X = dX >> 1;
        X -= dX << BM_BITS;
        X -= (dX * cc[j]) >> 9;
        //Y
        dY = m[1] * 160 / 100;
        Y = dY >> 1;
        Y -= dY << BM_BITS;
        Y -= (dY * cc[j]) >> 9;
        //Z
        dZ = m[2];
        Z = dZ >> 1;
        Z -= dZ << BM_BITS;
        Z -= (dZ * cc[j]) >> 9;
        Z += 14189 / 3;
        //
        for (int i = 0; i < (2<<BM_BITS); i++)
        {
            *D++ = Z;
            Z += dZ;
            *D++ = X;
            X += dX;
            *D++ = Y;
            Y += dY;
        }

        D += 3 * (128 - (1UL << BM_BITS));

        m += 3;
    }
}

//FIXP32 IMATRIX[256 * 3 * 3];

void UpdateIMTX(void)
{
    ConstructBMATRIX(RMTX);
#if 0
    FIXP32* d = IMATRIX;
    //x-координата
    FIXP32 v0,v1,v2;
    FIXP32 dv0, dv1, dv2;
    int i;
    //Координата X
    v0 = -(dv0 = RMTX[0]) << 7;
    v1 = -(dv1 = RMTX[1] * 160 / 100) << 7;
    v2 = -(dv2 = RMTX[2]) << 7;
    v0 += dv0 >> 1;
    v1 += dv1 >> 1;
    v2 += dv2 >> 1;
    v0 -= (CamX * dv0) >> 9;
    v1 -= (CamX * dv1) >> 9;
    v2 -= (CamX * dv2) >> 9;
    i = 256;
    do
    {
        *d++ = v0; v0 += dv0;
        *d++ = v1; v1 += dv1;
        *d++ = v2; v2 += dv2;
    } while (--i);
    //Координата Y
    //Тут мы учтем, что Y у нас надо увеличить на пропорции экрана, чтобы правильно обрезать
    v0 = -(dv0 = RMTX[3]) << 7;
    v1 = -(dv1 = RMTX[4] * 160 / 100) << 7;
    v2 = -(dv2 = RMTX[5]) << 7;
    v0 += dv0 >> 1;
    v1 += dv1 >> 1;
    v2 += dv2 >> 1;
    v0 -= (CamY * dv0) >> 9;
    v1 -= (CamY * dv1) >> 9;
    v2 -= (CamY * dv2) >> 9;
    i = 256;
    do
    {
        *d++ = v0; v0 += dv0;
        *d++ = v1; v1 += dv1;
        *d++ = v2; v2 += dv2;
    } while (--i);
    //Координата Z, тут мы сразу прибавим R
    v0 = -(dv0 = RMTX[6]) << 7;
    v1 = -(dv1 = RMTX[7] * 160 / 100) << 7;
    v2 = -(dv2 = RMTX[8]) << 7;
    v0 += dv0 >> 1;
    v1 += dv1 >> 1;
    v2 += dv2 >> 1;
    v0 -= (CamZ * dv0) >> 9;
    v1 -= (CamZ * dv1) >> 9;
    v2 -= (CamZ * dv2) >> 9;
    v2 += 14189; //sqrt(3)/2*16384
    i = 256;
    do
    {
        *d++ = v0; v0 += dv0;
        *d++ = v1; v1 += dv1;
        *d++ = v2; v2 += dv2;
    } while (--i);
#endif
}

FIXP32 mtx_error;

void RotateMTX(FIXP32* RM, FIXP32 YAW, FIXP32 PITCH, FIXP32 ROLL)
{
    if (YAW > 0x3FFF) YAW = 0x3FFF;
    if (YAW < -0x3FFF) YAW = -0x3FFF;
    if (PITCH > 0x3FFF) PITCH = 0x3FFF;
    if (PITCH < -0x3FFF) PITCH = -0x3FFF;
    if (ROLL > 0x3FFF) ROLL = 0x3FFF;
    if (ROLL < -0x3FFF) ROLL = -0x3FFF;
#if 1
    FIXP32 t0, t1, t2;

    t0 = RM[0];
    t1 = RM[1];
    t2 = RM[2];
    RM[0] += (t1 * ROLL - t2 * YAW) >> 14;
    RM[1] += (-t0 * ROLL - t2 * PITCH) >> 14;
    RM[2] += (t0 * YAW + t1 * PITCH) >> 14;

    RM += 3;

    t0 = RM[0];
    t1 = RM[1];
    t2 = RM[2];
    RM[0] += (t1 * ROLL - t2 * YAW) >> 14;
    RM[1] += (-t0 * ROLL - t2 * PITCH) >> 14;
    RM[2] += (t0 * YAW + t1 * PITCH) >> 14;
#else
    UFIXP16* PY = SQRtab + YAW;
    UFIXP16* MY = SQRtab - YAW;
    UFIXP16* PR = SQRtab + ROLL;
    UFIXP16* MR = SQRtab - ROLL;
    UFIXP16* PP = SQRtab + PITCH;
    UFIXP16* MP = SQRtab - PITCH;

    FIXP32 t0, t1, t2;
    t0 = RM[0];
    t1 = RM[1];
    t2 = RM[2];
    RM[0] += PR[t1] - MR[t1] + MY[t2] - PY[t2]; //  RM[1] * ROLL - RM[2] * YAW;
    RM[1] += MR[t0] - PR[t0] + MP[t2] - PP[t2]; // -RM[0] * ROLL - RM[2] * PITCH;
    RM[2] += PY[t0] - MY[t0] + PP[t1] - MP[t1]; //  RM[0] * YAW  + RM[1] * PITCH;

    RM += 3;

    t0 = RM[0];
    t1 = RM[1];
    t2 = RM[2];

    RM[0] += PR[t1] - MR[t1] + MY[t2] - PY[t2]; //  RM[1] * ROLL - RM[2] * YAW;
    RM[1] += MR[t0] - PR[t0] + MP[t2] - PP[t2]; // -RM[0] * ROLL - RM[2] * PITCH;
    RM[2] += PY[t0] - MY[t0] + PP[t1] - MP[t1]; //  RM[0] * YAW  + RM[1] * PITCH;

#endif
}

void NormalizeMTX(FIXP32* RM)
{
    //Нормализация матрицы
    FIXP32 r;
    FIXP32 um[3];
    //Сначала исправляем ошибки неортогональности осей x и y
    r = RM[0] * RM[3] + RM[1] * RM[4] + RM[2] * RM[5];
    r >>= 14;
    mtx_error = r;
    r = (-r) / 2;
    um[0] = RM[0];
    um[1] = RM[1];
    um[2] = RM[2];
    RM[0] += RM[3] * r >> 14; RM[1] += RM[4] * r >> 14; RM[2] += RM[5] * r >> 14;
    RM[3] += um[0] * r >> 14; RM[4] += um[1] * r >> 14; RM[5] += um[2] * r >> 14;

    //Теперь каждую ось мы нормализуем, ибо ее длина должна быть равна 1
    r = RM[0] * RM[0] + RM[1] * RM[1] + RM[2] * RM[2];
    r >>= 14;
    mtx_error += r;
    r = 16384 * 3 / 2 - r / 2;
    RM[0] = RM[0] * r >> 14;
    RM[1] = RM[1] * r >> 14;
    RM[2] = RM[2] * r >> 14;
    //
    r = RM[3] * RM[3] + RM[4] * RM[4] + RM[5] * RM[5];
    r >>= 14;
    mtx_error += r;
    r = 16384 * 3 / 2 - r / 2;
    RM[3] = RM[3] * r >> 14;
    RM[4] = RM[4] * r >> 14;
    RM[5] = RM[5] * r >> 14;
    //
    //Ось z считаем как векторное произведенние осей x и y
    RM[6] = (RM[1] * RM[5] - RM[2] * RM[4]) >> 14;
    RM[7] = (RM[2] * RM[3] - RM[0] * RM[5]) >> 14;
    RM[8] = (RM[0] * RM[4] - RM[1] * RM[3]) >> 14;
#if 0
    r = RM[6] * RM[6] + RM[7] * RM[7] + RM[8] * RM[8];
    r >>= 14;
    mtx_error += r;
    r = 16384 * 3 / 2 - r / 2;
    RM[6] = RM[6] * r >> 14;
    RM[7] = RM[7] * r >> 14;
    RM[8] = RM[8] * r >> 14;
#endif
    //Сатурация
#if 1
    for (int i = 0; i < 9; i++)
    {
        r = RM[i];
        if (r > 0x3FFF) r = 0x3FFF;
        else if (r < -0x3FFF) r = -0x3FFF;
        RM[i] = r;
    }
#endif
}

