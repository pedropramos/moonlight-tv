#include "discovery.h"
#include "throttle.h"

#include "impl/impl.h"

#include "util/bus.h"
#include "logging.h"

static int discovery_worker_wrapper(void *arg);

static void discovery_task_destroy(discovery_task_t *task) {
    if (task->thread != NULL) {
        SDL_WaitThread(task->thread, NULL);
    }
    if (task->lock != NULL) {
        SDL_DestroyMutex(task->lock);
    }
    free(task);
}

void discovery_init(discovery_t *discovery, discovery_callback callback, void *user_data) {
    discovery->lock = SDL_CreateMutex();
    discovery->task = NULL;
    discovery_throttle_init(&discovery->throttle, callback, user_data);
}

void discovery_deinit(discovery_t *discovery) {
    discovery_throttle_deinit(&discovery->throttle);
    discovery_stop(discovery);
    SDL_DestroyMutex(discovery->lock);
}

void discovery_start(discovery_t *discovery) {
    SDL_LockMutex(discovery->lock);
    for (;;) {
        discovery_task_t *finished = discovery->task;
        if (finished == NULL || !finished->finished) {
            break;
        }
        discovery->task = NULL;
        SDL_UnlockMutex(discovery->lock);
        discovery_task_destroy(finished);
        SDL_LockMutex(discovery->lock);
    }
    if (discovery->task != NULL) {
        SDL_UnlockMutex(discovery->lock);
        return;
    }
    discovery_task_t *task = SDL_calloc(1, sizeof(discovery_task_t));
    if (task == NULL) {
        SDL_UnlockMutex(discovery->lock);
        return;
    }
    task->discovery = discovery;
    task->lock = SDL_CreateMutex();
    task->stop = false;
    task->finished = false;
    task->thread = SDL_CreateThread(discovery_worker_wrapper, "discovery", task);
    if (task->thread == NULL) {
        commons_log_error("Discovery", "Failed to start discovery thread");
        if (task->lock != NULL) {
            SDL_DestroyMutex(task->lock);
        }
        free(task);
        SDL_UnlockMutex(discovery->lock);
        return;
    }
    commons_log_info("Discovery", "Start task %p", task);
    discovery->task = task;
    SDL_UnlockMutex(discovery->lock);
}

void discovery_stop(discovery_t *discovery) {
    SDL_LockMutex(discovery->lock);
    discovery_task_t *task = discovery->task;
    if (task == NULL) {
        SDL_UnlockMutex(discovery->lock);
        return;
    }
    discovery->task = NULL;
    SDL_UnlockMutex(discovery->lock);

    // Keep the task alive until the worker has been joined. Freeing it from
    // the worker allowed this stop path to write into reused memory, which
    // corrupted unrelated allocations (seen as a FreeType cache crash).
    discovery_worker_stop(task);
    discovery_task_destroy(task);
}

void discovery_discovered(struct discovery_t *discovery, const sockaddr_t *addr) {
    discovery_throttle_on_discovered(&discovery->throttle, addr, 10000);
}

int discovery_worker_wrapper(void *arg) {
    discovery_task_t *task = (discovery_task_t *) arg;
    int result = discovery_worker(task);

    // The task is owned by the discovery object and is joined/freed by
    // discovery_stop() or by discovery_start() if the worker exited on its own.
    SDL_LockMutex(task->discovery->lock);
    task->finished = true;
    SDL_UnlockMutex(task->discovery->lock);
    return result;
}
