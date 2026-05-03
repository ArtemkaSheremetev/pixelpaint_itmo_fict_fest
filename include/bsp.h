#pragma once

#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace bsp {

void registerSpiDevices(SPIClass* spi, XPT2046_Touchscreen* touch, SemaphoreHandle_t* spiMutex);
bool beginStorageSession(TickType_t timeout = portMAX_DELAY);
void endStorageSession();
bool readTouchData(uint16_t* x, uint16_t* y, uint8_t* z, TickType_t timeout = pdMS_TO_TICKS(100));

}
