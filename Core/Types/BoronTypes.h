#pragma once

typedef signed char         BS8;    // 8-bit signed integer   (-128 to 127)
typedef unsigned char       BU8;    // 8-bit unsigned integer (0 to 255)
typedef signed short        BS16;   // 16-bit signed integer  (-32,768 to 32,767)
typedef unsigned short      BU16;   // 16-bit unsigned integer(0 to 65,535)
typedef signed int          BS32;   // 32-bit signed integer  (-2,147,483,648 to 2,147,483,647)
typedef unsigned int        BU32;   // 32-bit unsigned integer(0 to 4,294,967,295)
typedef signed long long    BS64;   // 64-bit signed integer  (-9,223,372,036,854,775,808 to 9,223,372,036,854,775,807)
typedef unsigned long long  BU64;   // 64-bit unsigned integer(0 to 18,446,744,073,709,551,615)

typedef float               BF32;   // 32-bit float  (~3.4e-38 to ~3.4e+38)
typedef double              BF64;   // 64-bit double (~1.7e-308 to ~1.7e+308)

static_assert(sizeof(BS8) == 1 && sizeof(BU8) == 1, "8-bit type size mismatch");
static_assert(sizeof(BS16) == 2 && sizeof(BU16) == 2, "16-bit type size mismatch");
static_assert(sizeof(BS32) == 4 && sizeof(BU32) == 4, "32-bit type size mismatch");
static_assert(sizeof(BS64) == 8 && sizeof(BU64) == 8, "64-bit type size mismatch");
static_assert(sizeof(BF32) == 4 && sizeof(BF64) == 8, "Float type size mismatch");

#define BS8_MIN  (-128)
#define BS8_MAX  127
#define BU8_MAX  255u

#define BS16_MIN (-32768)
#define BS16_MAX 32767
#define BU16_MAX 65535u

#define BS32_MIN (-2147483647 - 1)
#define BS32_MAX 2147483647
#define BU32_MAX 4294967295u

#define BS64_MIN (-9223372036854775807LL - 1)
#define BS64_MAX 9223372036854775807LL
#define BU64_MAX 18446744073709551615ULL

#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__)
typedef BU64 BUSize;   // 64-bit: 0 to 18,446,744,073,709,551,615
typedef BS64 BSSize;   // 64-bit ecuals to ptrdiff_t
#else
typedef BU32 BUSize;   // 32-bit: 0 to 4,294,967,295
typedef BS32 BSSize;   // 32-bit -4,294,967,295 to 4,294,967,295
#endif

static_assert(sizeof(BUSize) == sizeof(void*), "BUSize must match pointer size");

//Filesizes
#define BKilobytes(value)  ((value) * 1024ULL)
#define BMegabytes(value)  (BKilobytes(value) * 1024ULL)
#define BGigabytes(value)  (BMegabytes(value) * 1024ULL)
#define BTerabytes(value)  (BGigabytes(value) * 1024ULL)
#define BPetabytes(value)  (BTerabytes(value) * 1024ULL)
#define BExabytes(value)   (BPetabytes(value) * 1024ULL)

#define BZettabytes(value) ((BF64)(BExabytes(value)) * 1024.0)
#define BYottabytes(value) (BZettabytes(value) * 1024.0)
#define BRonnabytes(value) (BYottabytes(value) * 1024.0)
#define BQuettabytes(value) (BRonnabytes(value) * 1024.0) //note: i need these

//array
#define BArrayCount(array) (sizeof(array) / sizeof((array)[0]))

//compilers
#if defined(_MSC_VER)
#define BCOMPILER_MSVC 1
#elif defined(__clang__)
#define BCOMPILER_CLANG 1
#elif defined(__GNUC__)
#define BCOMPILER_GCC 1
#else
#error "Unsupported compiler"
#endif