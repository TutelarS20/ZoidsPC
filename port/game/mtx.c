/* Dolphin MTX library in plain C (the SDK's PS* versions use paired-single asm).
   Mtx is f32[3][4], row-major, applied to column vectors: v' = M * (x, y, z, 1). */
#include "types.h"
#include "matrix.h"

extern f32 sqrtf(f32 x);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);

f32 sqrtf__Ff(f32 value) { return sqrtf(value); }

void PSMTXIdentity(Mtx m)
{
    s32 r, c;
    for (r = 0; r < 3; r++)
        for (c = 0; c < 4; c++)
            m[r][c] = r == c ? 1.0f : 0.0f;
}

void PSMTXCopy(Mtx src, Mtx dst)
{
    s32 r, c;
    if (src == dst)
        return;
    for (r = 0; r < 3; r++)
        for (c = 0; c < 4; c++)
            dst[r][c] = src[r][c];
}

/* ab = a * b; ab may alias a or b */
void PSMTXConcat(Mtx a, Mtx b, Mtx ab)
{
    Mtx t;
    s32 r;
    for (r = 0; r < 3; r++) {
        t[r][0] = a[r][0] * b[0][0] + a[r][1] * b[1][0] + a[r][2] * b[2][0];
        t[r][1] = a[r][0] * b[0][1] + a[r][1] * b[1][1] + a[r][2] * b[2][1];
        t[r][2] = a[r][0] * b[0][2] + a[r][1] * b[1][2] + a[r][2] * b[2][2];
        t[r][3] = a[r][0] * b[0][3] + a[r][1] * b[1][3] + a[r][2] * b[2][3] + a[r][3];
    }
    PSMTXCopy(t, ab);
}

void PSMTXTranspose(Mtx src, Mtx xpose)
{
    Mtx t;
    s32 r, c;
    for (r = 0; r < 3; r++)
        for (c = 0; c < 3; c++)
            t[r][c] = src[c][r];
    t[0][3] = t[1][3] = t[2][3] = 0.0f;
    PSMTXCopy(t, xpose);
}

/* inverse of the 3x4 affine matrix; 0 if singular (dst untouched) */
u32 PSMTXInverse(Mtx src, Mtx inv)
{
    Mtx t;
    f32 det = src[0][0] * src[1][1] * src[2][2] + src[0][1] * src[1][2] * src[2][0] +
              src[0][2] * src[1][0] * src[2][1] - src[2][0] * src[1][1] * src[0][2] -
              src[1][0] * src[0][1] * src[2][2] - src[0][0] * src[2][1] * src[1][2];
    f32 d;
    if (det == 0.0f)
        return 0;
    d = 1.0f / det;
    t[0][0] = (src[1][1] * src[2][2] - src[2][1] * src[1][2]) * d;
    t[0][1] = -(src[0][1] * src[2][2] - src[2][1] * src[0][2]) * d;
    t[0][2] = (src[0][1] * src[1][2] - src[1][1] * src[0][2]) * d;
    t[1][0] = -(src[1][0] * src[2][2] - src[2][0] * src[1][2]) * d;
    t[1][1] = (src[0][0] * src[2][2] - src[2][0] * src[0][2]) * d;
    t[1][2] = -(src[0][0] * src[1][2] - src[1][0] * src[0][2]) * d;
    t[2][0] = (src[1][0] * src[2][1] - src[2][0] * src[1][1]) * d;
    t[2][1] = -(src[0][0] * src[2][1] - src[2][0] * src[0][1]) * d;
    t[2][2] = (src[0][0] * src[1][1] - src[1][0] * src[0][1]) * d;
    t[0][3] = -t[0][0] * src[0][3] - t[0][1] * src[1][3] - t[0][2] * src[2][3];
    t[1][3] = -t[1][0] * src[0][3] - t[1][1] * src[1][3] - t[1][2] * src[2][3];
    t[2][3] = -t[2][0] * src[0][3] - t[2][1] * src[1][3] - t[2][2] * src[2][3];
    PSMTXCopy(t, inv);
    return 1;
}

/* inverse-transpose of the 3x3 part (normal matrix), translation 0 */
u32 PSMTXInvXpose(Mtx src, Mtx invx)
{
    Mtx t;
    f32 det = src[0][0] * src[1][1] * src[2][2] + src[0][1] * src[1][2] * src[2][0] +
              src[0][2] * src[1][0] * src[2][1] - src[2][0] * src[1][1] * src[0][2] -
              src[1][0] * src[0][1] * src[2][2] - src[0][0] * src[2][1] * src[1][2];
    f32 d;
    if (det == 0.0f)
        return 0;
    d = 1.0f / det;
    t[0][0] = (src[1][1] * src[2][2] - src[2][1] * src[1][2]) * d;
    t[0][1] = -(src[1][0] * src[2][2] - src[2][0] * src[1][2]) * d;
    t[0][2] = (src[1][0] * src[2][1] - src[2][0] * src[1][1]) * d;
    t[1][0] = -(src[0][1] * src[2][2] - src[2][1] * src[0][2]) * d;
    t[1][1] = (src[0][0] * src[2][2] - src[2][0] * src[0][2]) * d;
    t[1][2] = -(src[0][0] * src[2][1] - src[2][0] * src[0][1]) * d;
    t[2][0] = (src[0][1] * src[1][2] - src[1][1] * src[0][2]) * d;
    t[2][1] = -(src[0][0] * src[1][2] - src[1][0] * src[0][2]) * d;
    t[2][2] = (src[0][0] * src[1][1] - src[1][0] * src[0][1]) * d;
    t[0][3] = t[1][3] = t[2][3] = 0.0f;
    PSMTXCopy(t, invx);
    return 1;
}

void PSMTXMultVec(Mtx m, Vec3 *src, Vec3 *dst)
{
    Vec3 v = *src;
    dst->x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3];
    dst->y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3];
    dst->z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3];
}

void PSMTXMultVecArray(Mtx m, Vec3 *src, Vec3 *dst, u32 count)
{
    u32 i;
    for (i = 0; i < count; i++)
        PSMTXMultVec(m, &src[i], &dst[i]);
}

/* rotation/scale part only */
void PSMTXMultVecSR(Mtx m, Vec3 *src, Vec3 *dst)
{
    Vec3 v = *src;
    dst->x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z;
    dst->y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z;
    dst->z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z;
}

void PSMTXQuat(Mtx m, Quaternion *q)
{
    f32 s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;
    f32 n = q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w;
    s = n == 0.0f ? 0.0f : 2.0f / n;
    xs = q->x * s, ys = q->y * s, zs = q->z * s;
    wx = q->w * xs, wy = q->w * ys, wz = q->w * zs;
    xx = q->x * xs, xy = q->x * ys, xz = q->x * zs;
    yy = q->y * ys, yz = q->y * zs, zz = q->z * zs;
    m[0][0] = 1.0f - (yy + zz), m[0][1] = xy - wz, m[0][2] = xz + wy, m[0][3] = 0.0f;
    m[1][0] = xy + wz, m[1][1] = 1.0f - (xx + zz), m[1][2] = yz - wx, m[1][3] = 0.0f;
    m[2][0] = xz - wy, m[2][1] = yz + wx, m[2][2] = 1.0f - (xx + yy), m[2][3] = 0.0f;
}

void PSMTXRotTrig(Mtx m, char axis, f32 s, f32 c)
{
    PSMTXIdentity(m);
    switch (axis) {
    case 'x': case 'X':
        m[1][1] = c, m[1][2] = -s, m[2][1] = s, m[2][2] = c;
        break;
    case 'y': case 'Y':
        m[0][0] = c, m[0][2] = s, m[2][0] = -s, m[2][2] = c;
        break;
    case 'z': case 'Z':
        m[0][0] = c, m[0][1] = -s, m[1][0] = s, m[1][1] = c;
        break;
    }
}

void PSMTXRotRad(Mtx m, u8 axis, f32 rad) { PSMTXRotTrig(m, (char)axis, sinf(rad), cosf(rad)); }

void PSMTXRotAxisRad(Mtx m, Vec3 *axis, f32 rad)
{
    Vec3 v;
    f32 s = sinf(rad), c = cosf(rad), t = 1.0f - c;
    PSVECNormalize(axis, &v);
    m[0][0] = t * v.x * v.x + c, m[0][1] = t * v.x * v.y - s * v.z, m[0][2] = t * v.x * v.z + s * v.y;
    m[1][0] = t * v.x * v.y + s * v.z, m[1][1] = t * v.y * v.y + c, m[1][2] = t * v.y * v.z - s * v.x;
    m[2][0] = t * v.x * v.z - s * v.y, m[2][1] = t * v.y * v.z + s * v.x, m[2][2] = t * v.z * v.z + c;
    m[0][3] = m[1][3] = m[2][3] = 0.0f;
}

void PSMTXScale(Mtx m, f32 x, f32 y, f32 z)
{
    PSMTXIdentity(m);
    m[0][0] = x, m[1][1] = y, m[2][2] = z;
}

void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z)
{
    PSMTXIdentity(m);
    m[0][3] = x, m[1][3] = y, m[2][3] = z;
}

void PSVECAdd(Vec3 *a, Vec3 *b, Vec3 *r) { r->x = a->x + b->x, r->y = a->y + b->y, r->z = a->z + b->z; }
void PSVECSubtract(Vec3 *a, Vec3 *b, Vec3 *r) { r->x = a->x - b->x, r->y = a->y - b->y, r->z = a->z - b->z; }
void PSVECScale(Vec3 *a, Vec3 *r, f32 s) { r->x = a->x * s, r->y = a->y * s, r->z = a->z * s; }
f32 PSVECDotProduct(Vec3 *a, Vec3 *b) { return a->x * b->x + a->y * b->y + a->z * b->z; }
f32 PSVECMag(Vec3 *v) { return sqrtf(PSVECDotProduct(v, v)); }

void PSVECCrossProduct(Vec3 *a, Vec3 *b, Vec3 *r)
{
    Vec3 t;
    t.x = a->y * b->z - a->z * b->y;
    t.y = a->z * b->x - a->x * b->z;
    t.z = a->x * b->y - a->y * b->x;
    *r = t;
}

void PSVECNormalize(Vec3 *a, Vec3 *r)
{
    f32 m = PSVECMag(a);
    f32 inv = m > 0.0f ? 1.0f / m : 0.0f;
    PSVECScale(a, r, inv);
}
