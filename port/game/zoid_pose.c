#include "types.h"
#include "joint.h"
#include "zoid_affine.h"

/* Host CRT, not the game's heap/stdio remaps. No JSON dependency. */
extern char *getenv(const char *);
extern int strcmp(const char *, const char *);
extern void *fopen(const char *, const char *);
extern int fclose(void *);
extern int ferror(void *);
extern __SIZE_TYPE__ fread(void *, __SIZE_TYPE__, __SIZE_TYPE__, void *);
extern double strtod(const char *, char **);
extern void OSReport(const char *, ...);
extern int port_menu_scene_active(void);
extern const char *port_resource_base(void);
extern void HSD_JObjSetMtxDirtySub(HSD_JObj *);
extern float sinf(float), cosf(float), sqrtf(float), atan2f(float, float);

enum { MAX_POSE_JOINTS = 4096, QUATERNION = 1 << 17 };
typedef struct Delta {
    int index;
    float q[4], t[3];
    HSD_JObj *joint;
    float rotation[4];
    Vec3 translation;
    int saved;
} Delta;
static Delta deltas[MAX_POSE_JOINTS], offset;
static int checked, enabled, count, pose_type, bound, overlay;
static HSD_JObj *pose_root;
static char text[1024 * 1024];
static char default_path[4096];
static float base_motion[2];
static int has_base_motion, default_pose;
static const char *cursor;
/* E5 frozen effective-world base. Double intermediates avoid cancellation at
   the title scene's +/-500 world coordinates. Original channels stay untouched. */
typedef struct FrozenJoint {
    HSD_JObj *joint;
    int parent;
    u32 flags;
    float saved_matrix[3][4];
    double rest[3][4], world[3][4];
} FrozenJoint;
static FrozenJoint frozen[MAX_POSE_JOINTS];
static int frozen_count, frozen_active;

static void frozen_restore(void)
{
    int i;
    if (!frozen_active) return;
    for (i=0; i<frozen_count; ++i) {
        int r,c;
        FrozenJoint *f=&frozen[i];
        f->joint->flags=f->flags;
        for(r=0;r<3;++r) for(c=0;c<4;++c) f->joint->matrix[r][c]=f->saved_matrix[r][c];
    }
    frozen_active=0;
}

void port_zoid_pose_forget(void)
{
    int i;
    /* Called on roster initialization: old JObjs may already be freed. */
    bound=0;
    overlay=0;
    frozen_active=0;
    pose_root=0;
    offset.saved=0;
    for (i=0; i<count; ++i) { deltas[i].saved=0; deltas[i].joint=0; }
}

static void whitespace(void)
{
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n') ++cursor;
}
static int take(char c)
{
    whitespace();
    if (*cursor != c) return 0;
    ++cursor;
    return 1;
}
static int key(const char *s)
{
    if (!take('"')) return 0;
    while (*s) if (*cursor++ != *s++) return 0;
    return take('"') && take(':');
}
static int number(float *v)
{
    char *end;
    const char *start, *p;
    double d;
    whitespace();
    start=p=cursor;
    if (*p == '-') ++p;
    if (*p == '0') ++p;
    else {
        if (*p < '1' || *p > '9') return 0;
        while (*p >= '0' && *p <= '9') ++p;
    }
    if (*p == '.') {
        ++p;
        if (*p < '0' || *p > '9') return 0;
        while (*p >= '0' && *p <= '9') ++p;
    }
    if (*p == 'e' || *p == 'E') {
        ++p;
        if (*p == '-' || *p == '+') ++p;
        if (*p < '0' || *p > '9') return 0;
        while (*p >= '0' && *p <= '9') ++p;
    }
    d = strtod(cursor, &end);
    if (end == start || end != p || !(d >= -1e10 && d <= 1e10)) return 0;
    *v = (float)d;
    cursor = end;
    return 1;
}
static int array(float *v, int n)
{
    int i;
    if (!take('[')) return 0;
    for (i = 0; i < n; ++i)
        if ((i && !take(',')) || !number(v + i)) return 0;
    return take(']');
}
static int normalize(float *q)
{
    float n = sqrtf(q[0]*q[0]+q[1]*q[1]+q[2]*q[2]+q[3]*q[3]);
    int i;
    if (!(n > 1e-8f)) return 0;
    for (i = 0; i < 4; ++i) q[i] /= n;
    return 1;
}
static int delta(Delta *d, int indexed)
{
    float index;
    if (!take('{')) return 0;
    if (indexed) {
        if (!key("index") || !number(&index) || index < 0 ||
            index >= MAX_POSE_JOINTS || index != (int)index || !take(',')) return 0;
        d->index = (int)index;
    }
    return key("quat") && array(d->q, 4) && normalize(d->q) && take(',') &&
           key("loc") && array(d->t, 3) && take('}');
}
static void load(void)
{
    const char *path = getenv("ZOIDS_SCENE_POSE");
    const char *motion = getenv("ZOIDS_SCENE_MOTION");
    const char *base;
    void *file;
    __SIZE_TYPE__ size;
    float type;
    int i;
    checked = 1;
    default_pose=0;
    if (path && !strcmp(path, "off")) return;
    if (!path || !*path) {
        if ((motion && *motion) || (path && !*path)) return;
        base = port_resource_base();
        if (!base) base = "";
        {
            __SIZE_TYPE__ n=0;
            while (base[n] && n+1<sizeof(default_path)) { default_path[n]=base[n]; ++n; }
            if (n+sizeof("scene/saber_sitting.json")>=sizeof(default_path)) return;
            default_path[n]=0;
            {
                const char *suffix="scene/saber_sitting.json";
                __SIZE_TYPE__ k=0;
                while (suffix[k]) { default_path[n++]=suffix[k]; ++k; }
                default_path[n]=0;
            }
        }
        path=default_path;
        default_pose=1;
    }
    if (!path || !*path) return;
    file = fopen(path, "rb");
    if (!file) { OSReport("scene pose: FAILED opening %s\n", path); return; }
    size = fread(text, 1, sizeof(text) - 1, file);
    i=ferror(file);
    if (fclose(file)) i=1;
    if (i) goto invalid;
    text[size] = 0;
    for (i=0; i<(int)size; ++i) if (!text[i]) goto invalid;
    cursor = text;
    /* Deliberately accepts the small, fixed schema emitted by E3b, in its
       canonical key order. Reject the entire file before touching any joint. */
    if (size == sizeof(text)-1 || !take('{') || !key("zoid_type") ||
        !number(&type) || type < 0 || type > 65535 || type != (int)type ||
        !take(',') || !key("joints") || !take('[')) goto invalid;
    pose_type = (int)type;
    if (!take(']')) {
        do {
            if (count == MAX_POSE_JOINTS || !delta(&deltas[count], 1)) goto invalid;
            for (i = 0; i < count; ++i)
                if (deltas[i].index == deltas[count].index) goto invalid;
            ++count;
        } while (take(','));
        if (!take(']')) goto invalid;
    }
    if (!take(',') || !key("root_offset") || !delta(&offset, 0)) goto invalid;
    if (take(',')) {
        float motion[2], value;
        const char *json_cursor, *env=getenv("ZOIDS_SCENE_MOTION");
        float actual[2];
        if (!key("base_motion") || !array(base_motion, 2)) goto invalid;
        has_base_motion=1;
        json_cursor=cursor;
        if (env && *env) {
            cursor=env;
            if (!number(&actual[0]) || !take(',') || !number(&actual[1]) || *cursor ||
                actual[0]!=base_motion[0] || actual[1]!=base_motion[1]) goto invalid;
        }
        cursor=json_cursor;
        if (!take(',') || !key("base_world") || !take('[')) goto invalid;
        do {
            int r,c;
            if (frozen_count==MAX_POSE_JOINTS || !take('[')) goto invalid;
            for (r=0; r<3; ++r) for (c=0; c<4; ++c) {
                if ((r || c) && !take(',')) goto invalid;
                if (!number(&value)) goto invalid;
                frozen[frozen_count].rest[r][c]=value;
            }
            if (!take(']')) goto invalid;
            ++frozen_count;
        } while (take(','));
        if (!take(']')) goto invalid;
    }
    if (!take('}')) goto invalid;
    whitespace();
    if (*cursor) goto invalid;
    enabled = 1;
    OSReport("scene pose: loaded %d joints, type %d (%s base)\n", count, pose_type,
             frozen_count ? "frozen effective-world" : "legacy animated local");
    return;
invalid:
    count = 0;
    OSReport("scene pose: FAILED invalid E3b JSON %s\n", path);
}
int port_zoid_pose_default_motion(int *animation, float *frame)
{
    if (!checked) load();
    if (!default_pose || !enabled || !has_base_motion) return 0;
    *animation=(int)base_motion[0];
    *frame=base_motion[1];
    return 1;
}
static void multiply(const float *a, const float *b, float *q)
{
    q[0]=a[3]*b[0]+a[0]*b[3]+a[1]*b[2]-a[2]*b[1];
    q[1]=a[3]*b[1]-a[0]*b[2]+a[1]*b[3]+a[2]*b[0];
    q[2]=a[3]*b[2]+a[0]*b[1]-a[1]*b[0]+a[2]*b[3];
    q[3]=a[3]*b[3]-a[0]*b[0]-a[1]*b[1]-a[2]*b[2];
}
static void restore(Delta *d)
{
    int i;
    if (!d->saved) return;
    for (i=0; i<4; ++i) d->joint->rotation[i]=d->rotation[i];
    d->joint->translation=d->translation;
    HSD_JObjSetMtxDirtySub(d->joint);
    d->saved=0;
}
static void apply(Delta *d)
{
    HSD_JObj *j=d->joint;
    float a[4], q[4];
    int i;
    for (i=0; i<4; ++i) d->rotation[i]=j->rotation[i];
    d->translation=j->translation;
    d->saved=1;
    if (j->flags & QUATERNION) {
        for (i=0; i<4; ++i) a[i]=j->rotation[i];
    } else {
        /* HSD_MtxSRT is Rz * Ry * Rx (XYZ Euler channels), radians. */
        float x=j->rotation[0]*0.5f, y=j->rotation[1]*0.5f, z=j->rotation[2]*0.5f;
        float sx=sinf(x), cx=cosf(x), sy=sinf(y), cy=cosf(y), sz=sinf(z), cz=cosf(z);
        a[0]=sx*cy*cz-cx*sy*sz; a[1]=cx*sy*cz+sx*cy*sz;
        a[2]=cx*cy*sz-sx*sy*cz; a[3]=cx*cy*cz+sx*sy*sz;
    }
    multiply(a, d->q, q);
    normalize(q);
    if (j->flags & QUATERNION) {
        for (i=0; i<4; ++i) j->rotation[i]=q[i];
    } else {
        float x=q[0], y=q[1], z=q[2], w=q[3];
        float r00=1-2*(y*y+z*z), r10=2*(x*y+w*z), r20=2*(x*z-w*y);
        float cy=sqrtf(r00*r00+r10*r10);
        j->rotation[1]=atan2f(-r20, cy);
        if (cy > 1e-6f) {
            j->rotation[0]=atan2f(2*(y*z+w*x), 1-2*(x*x+y*y));
            j->rotation[2]=atan2f(r10, r00);
        } else {
            j->rotation[0]=atan2f(-2*(y*z-w*x), 1-2*(x*x+z*z));
            j->rotation[2]=0;
        }
    }
    j->translation.x+=d->t[0]; j->translation.y+=d->t[1]; j->translation.z+=d->t[2];
    HSD_JObjSetMtxDirtySub(j);
}
static void bind_tree(HSD_JObj *j, int *index)
{
    for (; j; j=j->next) {
        int i;
        for (i=0; i<count; ++i) if (deltas[i].index == *index) deltas[i].joint=j;
        ++*index;
        bind_tree(j->child, index);
    }
}
static void frozen_bind(HSD_JObj *j, int parent, int *index)
{
    for (; j; j=j->next) {
        int own=(*index)++;
        if (own<frozen_count) { frozen[own].joint=j; frozen[own].parent=parent; }
        frozen_bind(j->child, own, index);
    }
}
static void frozen_delta(double local[3][4], Delta *d)
{
    double x=d->q[0],y=d->q[1],z=d->q[2],w=d->q[3];
    double rot[3][3]={{1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)},
                      {2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)},
                      {2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)}};
    double scale[3],out[3][3];
    int r,c,k;
    for(c=0;c<3;++c) scale[c]=sqrtf((float)(local[0][c]*local[0][c]+
        local[1][c]*local[1][c]+local[2][c]*local[2][c]));
    for(r=0;r<3;++r) for(c=0;c<3;++c) {
        out[r][c]=0;
        for(k=0;k<3;++k) if(scale[k]>1e-12)
            out[r][c]+=local[r][k]/scale[k]*rot[k][c]*scale[c];
    }
    for(r=0;r<3;++r) {
        for(c=0;c<3;++c) local[r][c]=out[r][c];
        local[r][3]+=d->t[r];
    }
}
static int frozen_apply(void)
{
    int i,d,r,c;
    for(i=0;i<frozen_count;++i) {
        FrozenJoint *f=&frozen[i];
        double local[3][4],inv[3][4];
        if(f->parent<0) {
            for(r=0;r<3;++r) for(c=0;c<4;++c) local[r][c]=f->rest[r][c];
        } else {
            if(!zoid_affine_inverse(frozen[f->parent].rest,inv)) {
                OSReport("scene pose: FAILED singular parent at j%d\n",i);
                enabled=0; return 0;
            }
            zoid_affine_concat(inv,f->rest,local);
        }
        for(d=0;d<count;++d) if(deltas[d].index==i) frozen_delta(local,&deltas[d]);
        if(f->parent<0) {
            frozen_delta(local,&offset);
            for(r=0;r<3;++r) for(c=0;c<4;++c) f->world[r][c]=local[r][c];
        } else zoid_affine_concat(frozen[f->parent].world,local,f->world);
    }
    for(i=0;i<frozen_count;++i) {
        FrozenJoint *f=&frozen[i];
        f->flags=f->joint->flags;
        for(r=0;r<3;++r) for(c=0;c<4;++c) f->saved_matrix[r][c]=f->joint->matrix[r][c];
        /* USER_DEF is appropriate here: we supply the COMPLETE world matrix,
           not SRT channels. Restore flags before the next simulation update. */
        f->joint->flags=(f->flags | (1u<<23)) & ~(1u<<6);
        for(r=0;r<3;++r) for(c=0;c<4;++c) f->joint->matrix[r][c]=(float)f->world[r][c];
    }
    frozen_active=1;
    return 1;
}
void port_zoid_pose_restore(HSD_JObj *root)
{
    int i;
    if (root != pose_root || !bound) return;
    frozen_restore();
    overlay=0;
    restore(&offset);
    for (i=0; i<count; ++i) restore(&deltas[i]);
}
int port_zoid_pose_tick(HSD_JObj *root, int type)
{
    int i, index=0;
    if (!checked) load();
    if (!enabled || !root) return 0;
    if (type != pose_type) {
        OSReport("scene pose: FAILED zoid type %d != %d\n", type, pose_type);
        enabled=0; return 0;
    }
    if (pose_root != root || !bound) {
        pose_root=root;
        for (i=0; i<count; ++i) { deltas[i].joint=0; deltas[i].saved=0; }
        offset.saved=0;
        offset.joint=root;
        bind_tree(root, &index);
        if (frozen_count) {
            if(index!=frozen_count) {
                OSReport("scene pose: FAILED frozen joint count\n"); enabled=0; return 0;
            }
            index=0;
            frozen_bind(root,-1,&index);
        }
        for (i=0; i<count; ++i) if (!deltas[i].joint) {
            OSReport("scene pose: FAILED joint %d outside tree (%d)\n", deltas[i].index, index);
            enabled=0; return 0;
        }
        bound=1;
    }
    if (frozen_count) { frozen_apply(); return 0; }
    overlay=1;
    for (i=0; i<count; ++i) if (deltas[i].joint != root) apply(&deltas[i]);
    return 1;
}
/* zdSetXYZ owns root placement and runs several times a tick. Restore before
   it writes channels, then reapply once after it: never compound the offset. */
void port_zoid_pose_root_before(HSD_JObj *root)
{
    int i;
    if (!enabled || !bound || !overlay || root != pose_root) return;
    restore(&offset);
    for (i=0; i<count; ++i) if (deltas[i].joint == root) restore(&deltas[i]);
}
void port_zoid_pose_root_after(HSD_JObj *root)
{
    int i;
    if (!enabled || !bound || !overlay || root != pose_root) return;
    for (i=0; i<count; ++i) if (deltas[i].joint == root) apply(&deltas[i]);
    apply(&offset);
}
/* Called only at HSD's post-SRT solver gate. Keep the IK metadata intact for
   downstream joints, but don't let a solver overwrite this authored SRT. */
int port_zoid_pose_overrides(HSD_JObj *joint)
{
    int i;
    if (!enabled || !bound || !port_menu_scene_active()) return 0;
    if (offset.saved && offset.joint == joint) return 1;
    for (i=0; i<count; ++i)
        if (deltas[i].saved && deltas[i].joint == joint) return 1;
    return 0;
}
