#include "bsp.h"

#include <SD.h>
#include "main.h"

namespace {

SPIClass* g_spi = nullptr;
XPT2046_Touchscreen* g_touch = nullptr;
SemaphoreHandle_t* g_spiMutex = nullptr;

}

namespace bsp {

void registerSpiDevices(SPIClass* spi, XPT2046_Touchscreen* touch, SemaphoreHandle_t* spiMutex) {
    g_spi = spi;
    g_touch = touch;
    g_spiMutex = spiMutex;
}

bool beginStorageSession(TickType_t timeout) {
    if (g_spi == nullptr || g_touch == nullptr || g_spiMutex == nullptr) {
        return false;
    }

    if (xSemaphoreTake(*g_spiMutex, timeout) != pdTRUE) {
        return false;
    }

    g_spi->end();
    SD.begin(SS, *g_spi, 80000000);
    return true;
}

void endStorageSession() {
    if (g_spi == nullptr || g_touch == nullptr || g_spiMutex == nullptr) {
        return;
    }

    SD.end();
    g_spi->end();
    g_spi->begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
    g_touch->begin(*g_spi);
    xSemaphoreGive(*g_spiMutex);
}

bool readTouchData(uint16_t* x, uint16_t* y, uint8_t* z, TickType_t timeout) {
    if (g_touch == nullptr || g_spiMutex == nullptr) {
        return false;
    }

    if (xSemaphoreTake(*g_spiMutex, timeout) != pdTRUE) {
        return false;
    }

    uint8_t pressure = 0;
    g_touch->readData(x, y, &pressure);
    xSemaphoreGive(*g_spiMutex);
    if (z != nullptr) {
        *z = pressure;
    }
    return true;
}

}
