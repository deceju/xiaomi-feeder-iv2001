#ifndef SEMPHR_H
#define SEMPHR_H

#include "FreeRTOS.h"

typedef void *SemaphoreHandle_t;

SemaphoreHandle_t xSemaphoreCreateMutex(void);
SemaphoreHandle_t xSemaphoreCreateBinary(void);
/* Host: a Take that would block first runs this hook (the "other task"),
 * then tries once more. Default: run the app task's pending web commands. */
void freertos_shim_set_block_hook(void (*hook)(void));
void freertos_shim_default_block_hook(void);
void vSemaphoreDelete(SemaphoreHandle_t xSemaphore);
BaseType_t xSemaphoreTake(SemaphoreHandle_t xSemaphore, TickType_t xTicksToWait);
BaseType_t xSemaphoreGive(SemaphoreHandle_t xSemaphore);

#endif /* SEMPHR_H */
