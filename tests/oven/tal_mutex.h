#pragma once
/* Host LVGL tests run in a single thread. */
typedef void *MUTEX_HANDLE;
#define tal_mutex_create_init(m) ((void)(m))
#define tal_mutex_lock(m) ((void)(m))
#define tal_mutex_unlock(m) ((void)(m))
