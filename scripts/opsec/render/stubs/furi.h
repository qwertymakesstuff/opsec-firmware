/* Host stub of <furi.h> for the OPSEC screen renderer. Only what the
 * GUI drawing code needs; never used in firmware builds. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <assert.h>

#ifdef __cplusplus
extern "C" {
#endif

/* furi malloc returns zeroed memory, firmware code relies on it */
#define malloc(size) calloc(1, (size))
#define UNUSED(x)    (void)(x)
#define FURI_DEPRECATED
#define FURI_PACKED __attribute__((packed))
#define FURI_WEAK   __attribute__((weak))
typedef struct FuriTimer FuriTimer;
typedef void (*FuriTimerCallback)(void* context);
typedef enum {
    FuriTimerTypeOnce,
    FuriTimerTypePeriodic
} FuriTimerType;
FuriTimer* furi_timer_alloc(FuriTimerCallback cb, FuriTimerType type, void* ctx);
void furi_timer_free(FuriTimer* t);
int furi_timer_start(FuriTimer* t, uint32_t ticks);
int furi_timer_stop(FuriTimer* t);
int furi_timer_is_running(FuriTimer* t);
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef CLAMP
#define CLAMP(x, upper, lower) (MIN(upper, MAX(x, lower)))
#endif
#define COUNT_OF(x)                 (sizeof(x) / sizeof(x[0]))
#define FURI_CONST_ASSIGN(x, y)     (*(typeof(x)*)&(x) = (y))
#define FURI_CONST_ASSIGN_PTR(x, y) (*(void**)&(x) = (void*)(y))

void host_crash(const char* msg, const char* file, int line);
#define furi_crash(...) host_crash("crash", __FILE__, __LINE__)
#define furi_check(x, ...)                           \
    do {                                             \
        if(!(x)) host_crash(#x, __FILE__, __LINE__); \
    } while(0)
#define furi_assert(x, ...) furi_check(x)
#define furi_break(x)       furi_check(x)

#define FURI_LOG_E(tag, ...) \
    do {                     \
        UNUSED(tag);         \
    } while(0)
#define FURI_LOG_W(tag, ...) \
    do {                     \
        UNUSED(tag);         \
    } while(0)
#define FURI_LOG_I(tag, ...) \
    do {                     \
        UNUSED(tag);         \
    } while(0)
#define FURI_LOG_D(tag, ...) \
    do {                     \
        UNUSED(tag);         \
    } while(0)
#define FURI_LOG_T(tag, ...) \
    do {                     \
        UNUSED(tag);         \
    } while(0)

typedef enum {
    FuriStatusOk = 0,
    FuriStatusError = -1
} FuriStatus;
typedef enum {
    FuriMutexTypeNormal,
    FuriMutexTypeRecursive
} FuriMutexType;
typedef struct FuriMutex FuriMutex;
#define FuriWaitForever 0xFFFFFFFFU
FuriMutex* furi_mutex_alloc(FuriMutexType type);
void furi_mutex_free(FuriMutex* m);
FuriStatus furi_mutex_acquire(FuriMutex* m, uint32_t timeout);
FuriStatus furi_mutex_release(FuriMutex* m);

uint32_t furi_get_tick(void);
uint32_t furi_ms_to_ticks(uint32_t ms);
void furi_delay_ms(uint32_t ms);
void furi_delay_us(uint32_t us);

typedef struct FuriPubSub FuriPubSub;
typedef struct FuriString FuriString;
FuriString* furi_string_alloc(void);
FuriString* furi_string_alloc_set_str(const char* s);
void furi_string_free(FuriString* s);
void furi_string_set_str(FuriString* s, const char* str);
void furi_string_set(FuriString* s, FuriString* src);
void furi_string_reset(FuriString* s);
const char* furi_string_get_cstr(const FuriString* s);
size_t furi_string_size(const FuriString* s);
char furi_string_get_char(const FuriString* s, size_t index);
void furi_string_left(FuriString* s, size_t index);
void furi_string_right(FuriString* s, size_t index);
void furi_string_mid(FuriString* s, size_t index, size_t size);
void furi_string_cat_str(FuriString* s, const char* str);
void furi_string_cat(FuriString* s, const FuriString* src);
void furi_string_push_back(FuriString* s, char c);
void furi_string_set_strn(FuriString* s, const char* str, size_t n);
int furi_string_printf(FuriString* s, const char* fmt, ...);
int furi_string_cat_printf(FuriString* s, const char* fmt, ...);
size_t furi_string_search_char(const FuriString* s, char c, size_t start);
#define FURI_STRING_FAILURE ((size_t) - 1)
void furi_string_trim(FuriString* s, const char* chars);
FuriString* furi_string_alloc_set_fs(const FuriString* s);
bool furi_string_empty(const FuriString* s);
FuriString* furi_string_alloc_printf(const char* fmt, ...);
uint32_t furi_kernel_get_tick_frequency(void);
#define furi_string_alloc_set(x)                \
    _Generic(                                   \
        (x),                                    \
        char*: furi_string_alloc_set_str,       \
        const char*: furi_string_alloc_set_str, \
        default: furi_string_alloc_set_fs)(x)
#define furi_string_set(a, b)             \
    _Generic(                             \
        (b),                              \
        char*: furi_string_set_str,       \
        const char*: furi_string_set_str, \
        default: furi_string_set)(a, b)
#define furi_string_cat(a, b)             \
    _Generic(                             \
        (b),                              \
        char*: furi_string_cat_str,       \
        const char*: furi_string_cat_str, \
        default: furi_string_cat)(a, b)

#ifdef __cplusplus
}
#endif
