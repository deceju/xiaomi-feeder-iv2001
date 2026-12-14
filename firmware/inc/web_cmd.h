/*
 * Web command handoff — spec/40-architecture/task-model.md § Web commands
 *
 * The web server task does not touch feeder state. A POST that changes state
 * is handed to the app task (EVT_WEB_COMMAND) and the web task waits for the
 * answer, like an MQTT command but with a reply. One command at a time.
 */

#ifndef WEB_CMD_H
#define WEB_CMD_H

#include <stdbool.h>
#include <stddef.h>

/* Runs on the app task; writes the JSON reply into resp, returns its length or -1. */
typedef int (*web_cmd_fn_t)(int route, const char *body, size_t body_len,
                            char *resp, size_t resp_len);

/* The app must pick the command up within this time, else the web answers busy. */
#define WEB_CMD_PICKUP_MS  3000u

typedef enum {
    WEB_CMD_RAN = 0,     /* fn ran on the app task; its return value is in *result */
    WEB_CMD_BUSY,        /* another command in flight, queue full, or not picked up in time */
} web_cmd_outcome_t;

void web_cmd_init(void);

/* Web server task. body and resp stay owned by the caller and are used by the
 * app task only while this call is blocked. */
web_cmd_outcome_t web_cmd_run(web_cmd_fn_t fn, int route,
                              const char *body, size_t body_len,
                              char *resp, size_t resp_len, int *result);

/* App task, on EVT_WEB_COMMAND. */
void web_cmd_on_app_event(void);

#endif /* WEB_CMD_H */
