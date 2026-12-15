#include "matrix.h"
#include "../game/zoid_pose.c"

extern int printf(const char *, ...);
extern void HSD_MtxSRT(Mtx, Vec3 *, Vec3 *, Vec3 *, Vec3 *);
extern void HSD_MtxSRTQuat(Mtx, Vec3 *, Quaternion *, Vec3 *, Vec3 *);
extern void PSMTXConcat(Mtx, Mtx, Mtx);
static int failures;
/* Unused HSD allocation entry points retained by the standalone matrix TU. */
char vec_alloc_data[256], mtx_alloc_data[256];
void *HSD_ObjAlloc(void *data) { (void)data; return 0; }
void HSD_ObjFree(void *data, void *object) { (void)data; (void)object; }
void HSD_ObjAllocInit(void *data, unsigned size, unsigned alignment)
{ (void)data; (void)size; (void)alignment; }
void __assert(const char *file, unsigned line, const char *message)
{ (void)file; (void)line; (void)message; }
void OSReport(const char *format, ...) { (void)format; }
void HSD_JObjSetMtxDirtySub(HSD_JObj *joint) { joint->flags |= 64; }
int port_menu_scene_active(void) { return 1; }
static float absolute(float v) { return v < 0 ? -v : v; }
static void check(int ok, const char *name)
{
    if (!ok) { printf("FAIL: %s\n", name); ++failures; }
}
static void product_test(float x, float y, float z, int quat)
{
    HSD_JObj joint = {0};
    Delta d = {0};
    Vec3 one = {1, 1, 1}, zero = {0, 0, 0}, rotation = {x, y, z};
    Mtx base, change, expected, actual;
    Quaternion dq = {0.2f, -0.3f, 0.1f, 0.9f};
    int r, c;
    d.q[0]=dq.x; d.q[1]=dq.y; d.q[2]=dq.z; d.q[3]=dq.w;
    normalize(d.q);
    dq.x=d.q[0]; dq.y=d.q[1]; dq.z=d.q[2]; dq.w=d.q[3];
    HSD_MtxSRT(base, &one, &rotation, &zero, 0);
    HSD_MtxSRTQuat(change, &one, &dq, &zero, 0);
    PSMTXConcat(base, change, expected);
    joint.rotation[0]=x; joint.rotation[1]=y; joint.rotation[2]=z;
    d.joint=&joint;
    if (quat) {
        float sx=sinf(x/2), cx=cosf(x/2), sy=sinf(y/2), cy=cosf(y/2), sz=sinf(z/2), cz=cosf(z/2);
        joint.flags=QUATERNION;
        joint.rotation[0]=sx*cy*cz-cx*sy*sz; joint.rotation[1]=cx*sy*cz+sx*cy*sz;
        joint.rotation[2]=cx*cy*sz-sx*sy*cz; joint.rotation[3]=cx*cy*cz+sx*sy*sz;
    }
    apply(&d);
    if (quat) HSD_MtxSRTQuat(actual, &one, (Quaternion *)joint.rotation, &zero, 0);
    else HSD_MtxSRT(actual, &one, (Vec3 *)joint.rotation, &zero, 0);
    for (r=0; r<3; ++r) for (c=0; c<4; ++c)
        check(absolute(actual[r][c]-expected[r][c]) < 2e-5f, "HSD product matrix");
    restore(&d);
    if (!quat) check(joint.rotation[0]==x && joint.rotation[1]==y && joint.rotation[2]==z, "restore exact");
}
static void singular_test(float y)
{
    HSD_JObj joint={0};
    Delta d={0};
    Vec3 one={1,1,1}, zero={0,0,0}, original={0.83f,y,-0.62f};
    Mtx expected, actual;
    int r,c;
    joint.rotation[0]=original.x; joint.rotation[1]=y; joint.rotation[2]=original.z;
    d.joint=&joint; d.q[3]=1;
    HSD_MtxSRT(expected, &one, &original, &zero, 0);
    apply(&d);
    HSD_MtxSRT(actual, &one, (Vec3 *)joint.rotation, &zero, 0);
    for (r=0;r<3;++r) for (c=0;c<4;++c)
        check(absolute(actual[r][c]-expected[r][c]) < 2e-5f, "Euler gimbal lock");
}
int main(void)
{
    int i;
    HSD_JObj joint={0};
    Delta d={0};
    for (i=0; i<100; ++i) {
        product_test(i*0.137f, i*0.197f, -i*0.213f, 0);
        product_test(i*0.137f, i*0.197f, -i*0.213f, 1);
    }
    singular_test(1.57079632679f);
    singular_test(-1.57079632679f);
    d.joint=&joint; d.q[3]=1; d.t[0]=3; d.t[1]=-2; d.t[2]=1;
    for (i=0; i<1000; ++i) {
        apply(&d);
        check(joint.translation.x==3 && joint.translation.y==-2 && joint.translation.z==1, "no accumulation");
        restore(&d);
    }
    cursor="{\"index\":11,\"quat\":[0,0,0,1],\"loc\":[1,2,3]}";
    check(delta(&d, 1) && d.index==11 && d.t[2]==3, "parse E3b joint");
    cursor="{\"index\":11,\"quat\":[0,0,0,0],\"loc\":[1,2,3]}";
    check(!delta(&d, 1), "reject zero quaternion");
    cursor="[1e999,0,0]";
    check(!array(d.t, 3), "reject infinity");
    {
        HSD_JObj root={0}, child={0};
        root.child=&child;
        child.parent=&root;
        checked=enabled=1;
        bound=0;
        count=2;
        pose_type=34;
        deltas[0].index=0; deltas[0].q[3]=1; deltas[0].t[0]=4;
        deltas[1].index=1; deltas[1].q[3]=1; deltas[1].t[1]=5;
        offset.q[3]=1; offset.t[2]=6;
        for (i=0; i<1000; ++i) {
            port_zoid_pose_restore(&root);
            check(port_zoid_pose_tick(&root, 34), "bind/apply DFS");
            port_zoid_pose_root_before(&root);
            port_zoid_pose_root_after(&root);
            check(root.translation.x==4 && root.translation.z==6, "root offsets");
            check(child.translation.y==5, "child offset");
            check(port_zoid_pose_overrides(&child), "solver bypass only while applied");
            port_zoid_pose_root_before(&root);
            port_zoid_pose_root_after(&root);
            check(root.translation.x==4 && root.translation.z==6, "root re-placement no accumulation");
        }
        port_zoid_pose_restore(&root);
        check(!port_zoid_pose_overrides(&child), "solver restored");
        check(root.translation.x==0 && root.translation.z==0 && child.translation.y==0, "restore all");
        port_zoid_pose_forget();
        check(!bound && !pose_root, "forget old roster");
    }
    {
        HSD_JObj root={0}, child={0};
        int r,c;
        root.child=&child; child.parent=&root;
        root.flags=0x10000000; child.flags=0x10200001;
        frozen_count=2; bound=0; enabled=checked=1; count=1;
        deltas[0].index=1;
        for(i=0;i<4;++i) deltas[0].q[i]=0;
        deltas[0].q[2]=deltas[0].q[3]=0.707106781f;
        for(i=0;i<3;++i) { deltas[0].t[i]=0; offset.t[i]=0; offset.q[i]=0; }
        offset.q[3]=1;
        for(i=0;i<2;++i) for(r=0;r<3;++r) for(c=0;c<4;++c)
            frozen[i].rest[r][c]=r==c ? 1 : 0;
        frozen[0].rest[0][3]=-400;
        frozen[1].rest[0][3]=-398;
        for(i=0;i<1000;++i) {
            port_zoid_pose_restore(&root);
            check(child.flags==0x10200001, "frozen flags restored");
            check(child.matrix[0][3]==0 && child.matrix[0][0]==0, "simulation matrices restored");
            port_zoid_pose_tick(&root,34);
            check(absolute(child.matrix[0][0])<1e-6f &&
                  absolute(child.matrix[1][0]-1)<1e-6f, "frozen solved base rotation");
            check(child.matrix[0][3]==-398, "frozen pivot/nonaccumulation");
            check((child.flags & (1u<<23))!=0, "frozen matrix owned");
        }
        port_zoid_pose_restore(&root);
        port_zoid_pose_forget();
        frozen_count=0;
    }
    printf("pose tests: %d failures\n", failures);
    return failures != 0;
}
