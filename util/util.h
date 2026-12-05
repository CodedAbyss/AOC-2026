#include <stdint.h>
#include <stdbool.h>

typedef uint8_t  u8;
typedef int8_t   i8;
typedef uint16_t u16;
typedef int16_t  i16;
typedef uint32_t u32;
typedef int32_t  i32;
typedef uint64_t u64;
typedef int64_t  i64;

#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#define LZCNT(x) __lzcnt(x)
#else
#define LZCNT(x) __builtin_clz(x)
#endif

#define SWAP(type, a, b) { type tmp = a; a = b; b = tmp; }

#define KEEP(data) data
#define KEEP_ARG(data) data,
#define DEL(data)
#define DEL_ARG(data)

// Binary Radix Sort (quicksort style)
#define RAW_MAKE_BRSORT(name, key_t, data_t, USAGE) \
void name(key_t *keys, key_t mask, USAGE##_ARG(data_t *data) i32 count) { \
    if(count < 2 || !mask) return; \
    i32 i = 0, j = count - 1; \
    while(1) { \
        while (i <= j && !(keys[i] & mask)) i++; \
        while (i <= j && (keys[j] & mask)) j--; \
        if (i >= j) break; \
        SWAP(key_t, keys[i], keys[j]); \
        USAGE(SWAP(data_t, data[i], data[j]);) \
    } \
    name(keys, mask >> 1, USAGE##_ARG(data) i); \
    name(keys + i, mask >> 1, USAGE##_ARG(data + i) count - i); \
}
#define MAKE_BRSORT_SWITCH(name, k, v, u, ...) RAW_MAKE_BRSORT(name, k, v, u)
#define MAKE_BRSORT(name, ...) KEEP(MAKE_BRSORT_SWITCH(name, __VA_ARGS__, KEEP, DEL, 0))

#define RAW_MAKE_QSORT(name, key_t, data_t, USAGE) \
void name(key_t *keys, USAGE##_ARG(data_t *data) i32 count) { \
    if (count < 2) return; \
    SWAP(key_t, keys[0], keys[count / 2]); \
    USAGE(SWAP(data_t, data[0], data[count / 2])); \
    key_t pivot = keys[0]; \
    i32 i = 1, j = count - 1; \
    do { \
        while (keys[i] <= pivot && i < j) i++; \
        while (keys[j] > pivot && i <= j) j--; \
        if (j <= i) i = 0; \
        SWAP(key_t, keys[i], keys[j]); \
        USAGE(SWAP(data_t, data[i], data[j])); \
    } while (i); \
    name(keys, USAGE##_ARG(data) j++); \
    name(keys + j, USAGE##_ARG(data + j) count - j); \
}
#define MAKE_QSORT_SWITCH(name, k, v, u, ...) RAW_MAKE_QSORT(name, k, v, u)
#define MAKE_QSORT(name, ...) KEEP(MAKE_QSORT_SWITCH(name, __VA_ARGS__, KEEP, DEL, 0))

// typedef struct set_t {
//     u64 flags;
//     union {
//         struct set_t *ptr;
//         u64 val;
//     } entry[32];
// } set_t;

// void set_init(set_t *set) {
//     memset(set, 0, sizeof(set_t));
// }

// bool set_add(set_t *set, u64 val) {
//     i32 idx = val % 32;
//     u8 flags = (set->flags >> (idx * 2)) & 3;
//     if(flags == 0) { // no entry
//         set->entry[idx].val = val;
//         set->flags |= 1ull << (idx * 2);
//     } else if(flags == 1) { // value entry
//         u64 copy = set->entry[idx].val;
//         if(copy == val) return false;
//         set_t *leaf = (set_t *)malloc(sizeof(set_t));
//         set_init(leaf);
//         set_add(leaf, (copy >> 1) | (copy << 63));
//         set_add(leaf, (val >> 1) | (val << 63));
//         set->entry[idx].ptr = leaf;
//         set->flags |= 3ull << (idx * 2);
//     } else if(flags == 3) { // pointer entry
//         return set_add(set->entry[idx].ptr, (val >> 1) | (val << 63));
//     }
//     return true;
// }