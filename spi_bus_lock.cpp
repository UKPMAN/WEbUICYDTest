#include "spi_bus_lock.h"

SemaphoreHandle_t g_spiBusMutex = xSemaphoreCreateMutex();
