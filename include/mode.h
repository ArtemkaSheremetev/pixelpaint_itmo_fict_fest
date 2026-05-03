#pragma once

#include <SPI.h>
#include <SD.h>
#include <TFT_eSPI.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

class ClassicMode {
public:
    ClassicMode(TFT_eSPI* display, TFT_eSprite* sprite);
    ~ClassicMode();

    void deactivate();
    void init();
    void drawGrid();
    bool handleTouch(uint16_t x, uint16_t y, uint8_t z);
    void setMode(uint8_t modeValue);
    void sendImage();
    void setRad(uint8_t radiusValue);
    void setColor(uint16_t colorValue);
    uint8_t getMode();

private:
    struct LayoutState {
        uint8_t gridSize = 7;
        uint8_t cellSize = 30;
        uint8_t totalCellSize = 32;
    };

    struct BrushState {
        uint8_t radius = 1;
        uint16_t color = TFT_BLACK;
    };

    struct ImageBuffers {
        uint8_t grid7[7][7] = {};
        uint8_t grid14[14][14] = {};
        uint8_t grid30[30][30] = {};
        uint8_t* activeImage = nullptr;
    };

    static constexpr uint8_t kSpacing = 2;
    static constexpr uint8_t kGridPixels = 222;
    static constexpr uint8_t kXOffset = 9;
    static constexpr uint8_t kYOffset = 89;

    TFT_eSPI* display;
    TFT_eSprite* sprite;
    uint8_t mode;
    LayoutState layout;
    BrushState brush;
    ImageBuffers buffers;

    void configureMode();
    void resetSprite();
    void clearActiveBuffer();
    void clearGrid30();
    void paintCell(uint8_t x, uint8_t y);
    void applyBrush(uint8_t cellX, uint8_t cellY);
    void copyActiveImageToOutput();
};
