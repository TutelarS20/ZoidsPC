/* HSD_ByteCodeEval: the HSD expression interpreter that robj constraints run (the decomp only
   has it as Metrowerks asm, src/sdk/bytecode/HSD_ByteCodeEval.c). This is that asm in C,
   opcode for opcode; doldecomp/melee's bytecode.c has the same machine.

   A stack machine over 32-bit slots, read as int or float by each opcode. Each instruction is
   an opcode byte then, for some opcodes, a big-endian operand: 1 byte (0x05 pop n, 0x3C copy
   the nth slot, 0xFF), 2 bytes (0x02 push args[n], 0x03 jump n bytes forward when the popped
   top is nonzero, 0x04 jump), 4 bytes (0x06 push the value). Binary operations replace the
   two top slots with (slot below) OP (top). Angles are in degrees. The original keeps the
   stack in an HSD_SList; a fixed array behaves the same. */
#include "types.h"
#include "random.h"
/* the game builds without the C headers; these come from the host C library */
extern f32 sinf(f32), cosf(f32), tanf(f32), asinf(f32), acosf(f32), atanf(f32), atan2f(f32, f32);
extern f32 logf(f32), expf(f32), fabsf(f32), sqrtf(f32), powf(f32, f32);

extern void OSReport(const char *format, ...);
extern void HSD_Panic(const char *file, u32 line, const char *message);

typedef union Slot {
    s32 i;
    f32 f;
} Slot;

#define STACK_MAX 256
#define DEG2RAD 0.017453292519943295
#define RAD2DEG 57.29577951308232

f32 HSD_ByteCodeEval(u8 *bytecode, f32 *args, u32 nb_args)
{
    Slot stack[STACK_MAX];
    s32 sp = 0; /* slots in use; the top is stack[sp - 1] */
    u32 operand = 0, opcode = 0;
    s32 pending = 0; /* operand bytes still to read for opcode */

    if (bytecode == 0)
        return 0.0f;
#define NEED(n)                                                                                    \
    if (sp < (n)) {                                                                                \
        HSD_Panic("bytecode.c", __LINE__, "stack");                                                \
        return 0.0f;                                                                               \
    }
#define PUSH(field, v)                                                                             \
    do {                                                                                           \
        if (sp == STACK_MAX) {                                                                     \
            HSD_Panic("bytecode.c", __LINE__, "stack overflow");                                   \
            return 0.0f;                                                                           \
        }                                                                                          \
        stack[sp++].field = (v);                                                                   \
    } while (0)
#define TOP stack[sp - 1]
/* binary: a is the slot below the top, b the top; the result goes into a's slot */
#define BINARY(field) NEED(2) Slot b = stack[--sp]; Slot *a = &stack[sp - 1]; (void)b; (void)a;

    for (;;) {
        if (pending > 0) {
            while (pending > 0) {
                operand = operand << 8 | *bytecode++;
                pending--;
            }
            switch (opcode) {
            case 0x02:
                if (operand >= nb_args) {
                    HSD_Panic("bytecode.c", 0x119, "operand < nb_args");
                    return 0.0f;
                }
                PUSH(f, args[operand]);
                break;
            case 0x03: {
                NEED(1);
                s32 taken = stack[sp - 1].i != 0;
                sp--;
                if (taken)
                    bytecode += operand;
                break;
            }
            case 0x04:
                bytecode += operand;
                break;
            case 0x05:
                for (u32 k = 0; k < operand && sp > 0; k++)
                    sp--;
                break;
            case 0x06:
                PUSH(i, (s32)operand);
                break;
            case 0x3C:
                if (operand >= (u32)sp) {
                    OSReport("specified stack doesn't exist (%d).\n", operand);
                    HSD_Panic("bytecode.c", 0x12b, "");
                    break;
                }
                PUSH(i, stack[sp - 1 - operand].i);
                break;
            case 0xFF:
                HSD_Panic("bytecode.c", 0x143, "not yet implemented.\n");
                /* fall through */
            default:
                HSD_Panic("bytecode.c", 0x146, "unexpected byte code.\n");
                break;
            }
            continue;
        }

        opcode = *bytecode++;
        switch (opcode) {
        case 0x00:
            break;
        case 0x01: {
            NEED(1);
            return TOP.f;
        }
        case 0x05:
        case 0x3C:
        case 0xFF:
            pending = 1, operand = 0;
            break;
        case 0x02:
        case 0x03:
        case 0x04:
            pending = 2, operand = 0;
            break;
        case 0x06:
            pending = 4, operand = 0;
            break;
        case 0x07: NEED(1) TOP.i = (s32)TOP.f; break;
        case 0x08: NEED(1) TOP.f = (f32)TOP.i; break;
        case 0x09: NEED(1) TOP.f = -TOP.f; break;
        case 0x0A: NEED(1) TOP.i = -TOP.i; break;
        case 0x0B: PUSH(i, HSD_Randi(2)); break;
        case 0x0C: PUSH(f, HSD_Randf()); break;
        case 0x0D: NEED(1) TOP.f = sinf((f32)(TOP.f * DEG2RAD)); break;
        case 0x0E: NEED(1) TOP.f = cosf((f32)(TOP.f * DEG2RAD)); break;
        case 0x0F: NEED(1) TOP.f = tanf((f32)(TOP.f * DEG2RAD)); break;
        case 0x10: NEED(1) TOP.f = (f32)(asinf(TOP.f) * RAD2DEG); break;
        case 0x11: NEED(1) TOP.f = (f32)(acosf(TOP.f) * RAD2DEG); break;
        case 0x12: NEED(1) TOP.f = (f32)(atanf(TOP.f) * RAD2DEG); break;
        case 0x13: NEED(1) TOP.f = logf(TOP.f); break;
        case 0x14: NEED(1) TOP.f = expf(TOP.f); break;
        case 0x15: NEED(1) TOP.f = fabsf(TOP.f); break;
        case 0x16: NEED(1) if (TOP.f > 0.0f) TOP.f = sqrtf(TOP.f); break; /* left as is otherwise */
        case 0x28: NEED(1) if (TOP.i < 0) TOP.i = -TOP.i; break;
        case 0x17: { BINARY() a->f = a->f + b.f; break; }
        case 0x18: { BINARY() a->f = a->f - b.f; break; }
        case 0x19: { BINARY() a->f = a->f * b.f; break; }
        case 0x1A: { BINARY() a->f = a->f / b.f; break; }
        case 0x1B: { /* fmod by truncating the quotient through an unsigned 64-bit integer */
            BINARY()
            if (fabsf(b.f) <= fabsf(a->f)) {
                f32 q = a->f / b.f;
                f32 n = q > 0.0f ? (f32)(u64)q : 0.0f;
                a->f = a->f - b.f * n;
            }
            break;
        }
        case 0x1C: { BINARY() a->i = a->i + b.i; break; }
        case 0x1D: { BINARY() a->i = a->i - b.i; break; }
        case 0x1E: { BINARY() a->i = a->i * b.i; break; }
        case 0x1F: { BINARY() a->i = b.i ? a->i / b.i : 0; break; }
        case 0x20: { BINARY() a->i = b.i ? a->i % b.i : 0; break; }
        case 0x21: { BINARY() a->f = powf(a->f, b.f); break; }
        case 0x22: { BINARY() if (a->f > b.f) a->f = b.f; break; }
        case 0x23: { BINARY() if (a->f < b.f) a->f = b.f; break; }
        case 0x24: { BINARY() if (a->i > b.i) a->i = b.i; break; }
        case 0x25: { BINARY() if (a->i < b.i) a->i = b.i; break; }
        case 0x26: { /* atan2(y = below, x = top) in degrees; x == 0 gives +-90 */
            BINARY()
            f32 r;
            if (b.f == 0.0f)
                r = a->f >= 0.0f ? 1.5707963705062866f : -1.5707963705062866f;
            else
                r = atan2f(a->f, b.f);
            a->f = (f32)(r * RAD2DEG);
            break;
        }
        case 0x27: { BINARY() a->i = a->i + HSD_Randi(b.i - a->i + 1); break; }
        case 0x29: { BINARY() a->i = a->i < b.i; break; }
        case 0x2A: { BINARY() a->i = a->i > b.i; break; }
        case 0x2B: { BINARY() a->i = a->i <= b.i; break; }
        case 0x2C: { BINARY() a->i = a->i >= b.i; break; }
        case 0x2D: { BINARY() a->i = a->i == b.i; break; }
        case 0x2E: { BINARY() a->i = a->i != b.i; break; }
        case 0x2F: { BINARY() a->i = a->i != 0 && b.i != 0; break; }
        case 0x30: { BINARY() a->i = a->i != 0 || b.i != 0; break; }
        case 0x31: NEED(1) TOP.i = TOP.i == 0; break;
        case 0x32: { BINARY() a->i = (a->i != 0) != (b.i != 0); break; }
        case 0x33: { BINARY() a->i = a->f < b.f; break; }
        case 0x34: { BINARY() a->i = a->f > b.f; break; }
        case 0x35: { BINARY() a->i = a->f <= b.f; break; }
        case 0x36: { BINARY() a->i = a->f >= b.f; break; }
        case 0x37: { BINARY() a->i = a->f == b.f; break; }
        case 0x38: { BINARY() a->i = a->f != b.f; break; }
        case 0x39: { BINARY() a->i = a->i & b.i; break; }
        case 0x3A: { BINARY() a->i = a->i | b.i; break; }
        case 0x3B: { BINARY() a->i = a->i ^ b.i; break; }
        default:
            OSReport("unexpected opcode 0x%x.\n", opcode);
            HSD_Panic("bytecode.c", 0x2b5, "");
            break;
        }
    }
#undef NEED
#undef PUSH
#undef TOP
#undef BINARY
}

/* src/sdk/animation/HSD_FObjRemoveAll_group.c defines HSD_FObjRemove 'inline' only, which in
   C99 gives no external definition: the link took a stub and FObjs were never freed. */
typedef struct HSD_FObj HSD_FObj;
extern void HSD_FObjFree(HSD_FObj *function);
void HSD_FObjRemove(HSD_FObj *function)
{
    if (function != 0)
        HSD_FObjFree(function);
}
