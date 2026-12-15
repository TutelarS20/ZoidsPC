#ifndef PORT_ZOID_AFFINE_H
#define PORT_ZOID_AFFINE_H
/* Affine arithmetic with double intermediates: world translations near 500
   otherwise lose ~1e-4 when deriving the much smaller joint-local offsets. */
static void zoid_affine_concat(double a[3][4], double b[3][4], double out[3][4])
{
    int r,c,k;
    for (r=0;r<3;++r) for (c=0;c<4;++c) {
        out[r][c]=c==3 ? a[r][3] : 0;
        for (k=0;k<3;++k) out[r][c]+=a[r][k]*b[k][c];
    }
}
static int zoid_affine_inverse(double a[3][4], double b[3][4])
{
    double det=a[0][0]*(a[1][1]*a[2][2]-a[1][2]*a[2][1])
              -a[0][1]*(a[1][0]*a[2][2]-a[1][2]*a[2][0])
              +a[0][2]*(a[1][0]*a[2][1]-a[1][1]*a[2][0]);
    int r,c;
    if (det<1e-12 && det>-1e-12) return 0;
    for (r=0;r<3;++r) for (c=0;c<3;++c)
        b[c][r]=(a[(r+1)%3][(c+1)%3]*a[(r+2)%3][(c+2)%3]-
                 a[(r+1)%3][(c+2)%3]*a[(r+2)%3][(c+1)%3])/det;
    for (r=0;r<3;++r) {
        b[r][3]=0;
        for (c=0;c<3;++c) b[r][3]-=b[r][c]*a[c][3];
    }
    return 1;
}
#endif
