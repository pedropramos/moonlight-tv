#include "unity.h"

#include "backend/pcmanager/discovery/discovery.h"
#include "backend/pcmanager/discovery/impl/impl.h"
#include "logging.h"

#include <SDL2/SDL.h>

static discovery_t discovery;
static int worker_mode; // 0 = exit immediately, 1 = wait for stop

void discovery_throttle_init(discovery_throttle_t *throttle, discovery_callback callback, void *user_data) {
    (void) throttle;
    (void) callback;
    (void) user_data;
}

void discovery_throttle_deinit(discovery_throttle_t *throttle) {
    (void) throttle;
}

void discovery_throttle_on_discovered(discovery_throttle_t *throttle, const sockaddr_t *addr, Uint32 ttl) {
    (void) throttle;
    (void) addr;
    (void) ttl;
}

void commons_log_printf(commons_log_level level, const char *tag, const char *fmt, ...) {
    (void) level;
    (void) tag;
    (void) fmt;
}

int discovery_worker(discovery_task_t *task) {
    if (worker_mode == 0) {
        return 0;
    }
    for (;;) {
        SDL_LockMutex(task->lock);
        bool stop = task->stop;
        SDL_UnlockMutex(task->lock);
        if (stop) {
            return 0;
        }
        SDL_Delay(1);
    }
}

void discovery_worker_stop(discovery_task_t *task) {
    SDL_LockMutex(task->lock);
    task->stop = true;
    SDL_UnlockMutex(task->lock);
}

void setUp(void) {
    worker_mode = 1;
    discovery_init(&discovery, NULL, NULL);
}

void tearDown(void) {
    discovery_deinit(&discovery);
}

static void test_start_stop_running_worker(void) {
    worker_mode = 1;
    for (int i = 0; i < 50; i++) {
        discovery_start(&discovery);
        SDL_Delay(1);
        discovery_stop(&discovery);
    }
}

static void test_start_stop_early_exit(void) {
    worker_mode = 0;
    for (int i = 0; i < 50; i++) {
        discovery_start(&discovery);
        SDL_Delay(2);
        discovery_stop(&discovery);
    }
}

static void test_restart_after_early_exit(void) {
    worker_mode = 0;
    discovery_start(&discovery);
    SDL_Delay(2);
    discovery_start(&discovery);
    discovery_stop(&discovery);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_start_stop_running_worker);
    RUN_TEST(test_start_stop_early_exit);
    RUN_TEST(test_restart_after_early_exit);
    return UNITY_END();
}
