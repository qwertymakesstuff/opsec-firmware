/* Host implementations of the furi subset used by GUI drawing code. */
#include <furi.h>
#include <furi_hal.h>

const GpioPin gpio_display_rst_n, gpio_display_di;
FuriHalSpiBusHandle furi_hal_spi_bus_handle_display;

void host_crash(const char* msg, const char* file, int line) {
    fprintf(stderr, "furi_check failed: %s at %s:%d\n", msg, file, line);
    abort();
}

struct FuriMutex { int dummy; };
FuriMutex* furi_mutex_alloc(FuriMutexType type) { (void)type; return calloc(1, sizeof(FuriMutex)); }
void furi_mutex_free(FuriMutex* m) { free(m); }
FuriStatus furi_mutex_acquire(FuriMutex* m, uint32_t t) { (void)m; (void)t; return FuriStatusOk; }
FuriStatus furi_mutex_release(FuriMutex* m) { (void)m; return FuriStatusOk; }

uint32_t host_tick = 0;
uint32_t furi_get_tick(void) { return host_tick; }
uint32_t furi_ms_to_ticks(uint32_t ms) { return ms; }
void furi_delay_ms(uint32_t ms) { (void)ms; }
void furi_delay_us(uint32_t us) { (void)us; }

struct FuriString { char* s; size_t n; };
static void fs_assign(FuriString* s, const char* str, size_t n) {
    char* d = malloc(n + 1); memcpy(d, str, n); d[n] = 0; free(s->s); s->s = d; s->n = n;
}
FuriString* furi_string_alloc(void) { FuriString* s = calloc(1, sizeof(*s)); fs_assign(s, "", 0); return s; }
FuriString* furi_string_alloc_set_str(const char* str) { FuriString* s = furi_string_alloc(); fs_assign(s, str, strlen(str)); return s; }
void furi_string_free(FuriString* s) { free(s->s); free(s); }
void furi_string_set_str(FuriString* s, const char* str) { fs_assign(s, str, strlen(str)); }
#undef furi_string_set
#undef furi_string_cat
void furi_string_set(FuriString* s, FuriString* src) { fs_assign(s, src->s, src->n); }
void furi_string_set_strn(FuriString* s, const char* str, size_t n) { fs_assign(s, str, strnlen(str, n)); }
void furi_string_reset(FuriString* s) { fs_assign(s, "", 0); }
const char* furi_string_get_cstr(const FuriString* s) { return s->s; }
size_t furi_string_size(const FuriString* s) { return s->n; }
char furi_string_get_char(const FuriString* s, size_t i) { return s->s[i]; }
void furi_string_left(FuriString* s, size_t i) { if(i < s->n) { s->s[i] = 0; s->n = i; } }
void furi_string_right(FuriString* s, size_t i) { if(i >= s->n) { furi_string_reset(s); return; } char* t = strdup(s->s + i); fs_assign(s, t, strlen(t)); free(t); }
void furi_string_mid(FuriString* s, size_t i, size_t n) { furi_string_right(s, i); furi_string_left(s, n); }
void furi_string_cat_str(FuriString* s, const char* str) { size_t n = strlen(str); char* d = malloc(s->n + n + 1); memcpy(d, s->s, s->n); memcpy(d + s->n, str, n + 1); free(s->s); s->s = d; s->n += n; }
void furi_string_cat(FuriString* s, const FuriString* src) { furi_string_cat_str(s, src->s); }
void furi_string_push_back(FuriString* s, char c) { char b[2] = {c, 0}; furi_string_cat_str(s, b); }
int furi_string_printf(FuriString* s, const char* fmt, ...) { char b[512]; va_list a; va_start(a, fmt); int r = vsnprintf(b, sizeof(b), fmt, a); va_end(a); furi_string_set_str(s, b); return r; }
int furi_string_cat_printf(FuriString* s, const char* fmt, ...) { char b[512]; va_list a; va_start(a, fmt); int r = vsnprintf(b, sizeof(b), fmt, a); va_end(a); furi_string_cat_str(s, b); return r; }
size_t furi_string_search_char(const FuriString* s, char c, size_t start) { if(start >= s->n) return FURI_STRING_FAILURE; char* p = strchr(s->s + start, c); return p ? (size_t)(p - s->s) : FURI_STRING_FAILURE; }
void furi_string_trim(FuriString* s, const char* chars) { (void)s; (void)chars; }

/* Timers are never fired on host */
struct FuriTimer { int dummy; };
FuriTimer* furi_timer_alloc(FuriTimerCallback cb, FuriTimerType type, void* ctx) { (void)cb; (void)type; (void)ctx; return calloc(1, sizeof(FuriTimer)); }
void furi_timer_free(FuriTimer* t) { free(t); }
int furi_timer_start(FuriTimer* t, uint32_t ticks) { (void)t; (void)ticks; return 0; }
int furi_timer_stop(FuriTimer* t) { (void)t; return 0; }
int furi_timer_is_running(FuriTimer* t) { (void)t; return 0; }
FuriString* furi_string_alloc_set_fs(const FuriString* s) { return furi_string_alloc_set_str(s->s); }
bool furi_string_empty(const FuriString* s) { return s->n == 0; }
FuriString* furi_string_alloc_printf(const char* fmt, ...) { char b[512]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof(b), fmt, a); va_end(a); return furi_string_alloc_set_str(b); }
uint32_t furi_kernel_get_tick_frequency(void) { return 1000; }
