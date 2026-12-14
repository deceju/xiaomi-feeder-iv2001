/*
 * Web command handoff — spec/40-architecture/task-model.md § Web commands
 */

#include "web_cmd.h"

#include <string.h>

#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#include "app_event.h"
#include "app_log.h"

typedef enum {
    WEB_CMD_IDLE = 0,
    WEB_CMD_QUEUED,      /* event posted, app has not picked it up */
    WEB_CMD_RUNNING,     /* app task is running fn: body/resp are in use */
    WEB_CMD_DONE,
    WEB_CMD_CANCELLED,   /* web gave up before pickup; app drops it */
} web_cmd_state_t;

static struct {
    volatile web_cmd_state_t state;
    web_cmd_fn_t fn;
    int route;
    const char *body;
    size_t body_len;
    char *resp;
    size_t resp_len;
    int result;
} s_cmd;

static SemaphoreHandle_t s_done;

void web_cmd_init(void)
{
    if (s_done == NULL) {
        s_done = xSemaphoreCreateBinary();
    }
    s_cmd.state = WEB_CMD_IDLE;
}

web_cmd_outcome_t web_cmd_run(web_cmd_fn_t fn, int route,
                              const char *body, size_t body_len,
                              char *resp, size_t resp_len, int *result)
{
    app_event_t ev;
    bool claimed = false;

    if (s_done == NULL) {
        s_done = xSemaphoreCreateBinary();   /* before app_start (host tests) */
    }
    if (fn == NULL || result == NULL || s_done == NULL) {
        return WEB_CMD_BUSY;
    }

    taskENTER_CRITICAL();
    if (s_cmd.state == WEB_CMD_IDLE) {
        s_cmd.state = WEB_CMD_QUEUED;
        claimed = true;
    }
    taskEXIT_CRITICAL();
    if (!claimed) {
        return WEB_CMD_BUSY;
    }

    s_cmd.fn = fn;
    s_cmd.route = route;
    s_cmd.body = body;
    s_cmd.body_len = body_len;
    s_cmd.resp = resp;
    s_cmd.resp_len = resp_len;
    s_cmd.result = -1;
    (void)xSemaphoreTake(s_done, 0);   /* drop a stale give */

    memset(&ev, 0, sizeof(ev));
    ev.type = EVT_WEB_COMMAND;
    if (!app_event_post(&ev)) {
        s_cmd.state = WEB_CMD_IDLE;
        return WEB_CMD_BUSY;
    }

    if (xSemaphoreTake(s_done, pdMS_TO_TICKS(WEB_CMD_PICKUP_MS)) != pdPASS) {
        bool cancelled = false;

        taskENTER_CRITICAL();
        if (s_cmd.state == WEB_CMD_QUEUED) {
            s_cmd.state = WEB_CMD_CANCELLED;
            cancelled = true;
        }
        taskEXIT_CRITICAL();
        if (cancelled) {
            app_log_warn("web", "command not picked up by the app in %u ms",
                         (unsigned)WEB_CMD_PICKUP_MS);
            return WEB_CMD_BUSY;
        }
        /* Running on the app task with our buffers: wait for the end. */
        while (s_cmd.state != WEB_CMD_DONE &&
               xSemaphoreTake(s_done, pdMS_TO_TICKS(WEB_CMD_PICKUP_MS)) != pdPASS) {
        }
    }

    *result = s_cmd.result;
    s_cmd.state = WEB_CMD_IDLE;
    return WEB_CMD_RAN;
}

void web_cmd_on_app_event(void)
{
    bool run = false;

    taskENTER_CRITICAL();
    if (s_cmd.state == WEB_CMD_QUEUED) {
        s_cmd.state = WEB_CMD_RUNNING;
        run = true;
    } else if (s_cmd.state == WEB_CMD_CANCELLED) {
        s_cmd.state = WEB_CMD_IDLE;
    }
    taskEXIT_CRITICAL();
    if (!run) {
        return;
    }

    s_cmd.result = s_cmd.fn(s_cmd.route, s_cmd.body, s_cmd.body_len,
                            s_cmd.resp, s_cmd.resp_len);
    s_cmd.state = WEB_CMD_DONE;
    (void)xSemaphoreGive(s_done);
}
