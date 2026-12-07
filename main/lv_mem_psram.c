// Memoria de LVGL en la PSRAM (CONFIG_LV_USE_CUSTOM_MALLOC).
// Con la de la libc, los objetos pequenos (< 4 KB) iban a la RAM interna y la
// interfaz se comia ~150 KB que necesitan las conexiones TLS (impresora y
// tiempo): mbedTLS se quedaba sin memoria. Los framebuffers no pasan por aqui.
#include "lvgl.h"
#include "esp_heap_caps.h"

#define CAPS (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)

void lv_mem_init(void) {}
void lv_mem_deinit(void) {}
lv_mem_pool_t lv_mem_add_pool(void *mem, size_t bytes) { (void)mem; (void)bytes; return NULL; }
void lv_mem_remove_pool(lv_mem_pool_t pool) { (void)pool; }
void *lv_malloc_core(size_t size) { return heap_caps_malloc(size, CAPS); }
void *lv_realloc_core(void *p, size_t new_size) { return heap_caps_realloc(p, new_size, CAPS); }
void lv_free_core(void *p) { heap_caps_free(p); }

void lv_mem_monitor_core(lv_mem_monitor_t *mon_p)
{
    multi_heap_info_t i;
    heap_caps_get_info(&i, CAPS);
    mon_p->total_size = i.total_free_bytes + i.total_allocated_bytes;
    mon_p->free_size = i.total_free_bytes;
    mon_p->free_biggest_size = i.largest_free_block;
    mon_p->used_cnt = i.allocated_blocks;
    mon_p->free_cnt = i.free_blocks;
    mon_p->used_pct = mon_p->total_size ? 100 - (uint8_t)(100 * i.total_free_bytes / mon_p->total_size) : 0;
    mon_p->frag_pct = 0;
}

lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }
