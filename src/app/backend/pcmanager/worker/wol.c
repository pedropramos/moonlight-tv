#include "worker.h"
#include "app.h"
#include "logging.h"
#include "../pclist.h"
#include "../priv.h"

#include "wol.h"

#include <errno.h>
#include <SDL.h>

int worker_wol(worker_context_t *context) {
    // Do not hold a reference to node->server: it can be replaced and freed by
    // a concurrent PC-manager update while this worker is running.
    PSERVER_DATA server = pclist_server_clone(context->manager, &context->uuid);
    if (server == NULL || server->serverInfo.address == NULL) {
        serverdata_free(server);
        return ENOENT;
    }
    wol_broadcast(server->mac);
    Uint32 timeout = SDL_GetTicks() + 15000;
    GS_CLIENT gs = app_gs_client_new(context->app);
    int ret = 0;
    while (!SDL_TICKS_PASSED(SDL_GetTicks(), timeout)) {
        PSERVER_DATA tmpserver = serverdata_new();
        ret = gs_get_status(gs, tmpserver, strdup(server->serverInfo.address), server->extPort, false);
        serverdata_free(tmpserver);
        commons_log_debug("WoL", "gs_get_status returned %d, errno=%d", (int) ret, errno);
        if (ret == 0 || errno == ECONNREFUSED) {
            break;
        }
        SDL_Delay(3000);
    }
    gs_destroy(gs);
    serverdata_free(server);
    return ret;
}
