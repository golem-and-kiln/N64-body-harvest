#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;
typedef uint64_t u64;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;
typedef void    *OpaquePtr;
typedef u8      *BytePtr;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef ABS
#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef ARRAY_COUNT
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef STATIC_ASSERT
#define STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)
#endif

/* Typed N64 Hardware MMIO Register Macros */
#define HW_SP_STATUS_REG (*(volatile u32 *)0xA4040010U)
#define HW_DP_STATUS_REG (*(volatile u32 *)0xA410000CU)
#define HW_MI_INTR_REG   (*(volatile u32 *)0xA4300008U)
#define HW_VI_STATUS_REG (*(volatile u32 *)0xA4400000U)
#define HW_AI_DRAM_REG   (*(volatile u32 *)0xA4500000U)
#define HW_PI_STATUS_REG (*(volatile u32 *)0xA4600010U)
#define HW_SI_STATUS_REG (*(volatile u32 *)0xA4800018U)

#endif /* COMMON_H */
