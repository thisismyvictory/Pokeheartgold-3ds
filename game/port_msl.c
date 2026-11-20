/*
 * Metrowerks MSL floating point and 64-bit helpers. The decompiled game calls
 * these by name; on the DS they were Metrowerks runtime routines. Each does the
 * operation its name says, with float arguments and results passed as raw
 * IEEE-754 bit patterns, as the MSL ABI did.
 */
#include <string.h>
#include <nitro.h>

static float BitsToFloat(u32 bits)
{
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

static u32 FloatToBits(float f)
{
    u32 bits;
    memcpy(&bits, &f, sizeof(bits));
    return bits;
}

u32 _fadd(u32 a, u32 b)
{
    return FloatToBits(BitsToFloat(a) + BitsToFloat(b));
}

s32 _ffix(u32 value)
{
    return (s32)BitsToFloat(value);
}

u32 _fflt(s32 value)
{
    return FloatToBits((float)value);
}

f32 _f_lltof(s64 value)
{
    return (f32)value;
}

s64 _ll_mul(s64 a, s64 b)
{
    return a * b;
}

s32 _s32_div_f(s32 dividend, s32 divisor)
{
    return divisor != 0 ? dividend / divisor : 0;
}

void __msl_assertion_failed(const char *expr, const char *file, const char *func, int line)
{
    (void)expr;
    (void)file;
    (void)func;
    (void)line;
    OS_Panic("assertion failed");
}
