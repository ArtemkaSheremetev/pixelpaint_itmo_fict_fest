#include "mode.h"

extern volatile uint8_t ImageArray7[7][7];
extern volatile uint8_t ImageArray14[14][14];

ClassicMode::ClassicMode(TFT_eSPI* display, TFT_eSprite* sprite)
    : display(display),
      sprite(sprite),
      mode(0) {}

ClassicMode::~ClassicMode() {
    if (sprite->created()) {
        sprite->deleteSprite();
    }
}

void ClassicMode::configureMode() {
    switch (mode) {
        case 0:
            layout.gridSize = 7;
            layout.cellSize = 30;
            buffers.activeImage = &buffers.grid7[0][0];
            break;
        case 1:
            layout.gridSize = 14;
            layout.cellSize = 14;
            buffers.activeImage = &buffers.grid14[0][0];
            break;
        case 2:
            layout.gridSize = 30;
            layout.cellSize = 5;
            buffers.activeImage = &buffers.grid30[0][0];
            break;
        default:
            mode = 0;
            layout.gridSize = 7;
            layout.cellSize = 30;
            buffers.activeImage = &buffers.grid7[0][0];
            break;
    }

    layout.totalCellSize = layout.cellSize + kSpacing;
}

void ClassicMode::resetSprite() {
    if (sprite->created()) {
        sprite->deleteSprite();
    }
    sprite->setColorDepth(16);
    sprite->createSprite(layout.cellSize, layout.cellSize);
}

void ClassicMode::clearGrid30() {
    for (int row = 0; row < 30; ++row) {
        for (int col = 0; col < 30; ++col) {
            buffers.grid30[row][col] = 0;
        }
    }
}

void ClassicMode::clearActiveBuffer() {
    switch (mode) {
        case 0:
            for (int row = 0; row < 7; ++row) {
                for (int col = 0; col < 7; ++col) {
                    buffers.grid7[row][col] = 0;
                }
            }
            break;
        case 1:
            for (int row = 0; row < 14; ++row) {
                for (int col = 0; col < 14; ++col) {
                    buffers.grid14[row][col] = 0;
                }
            }
            break;
        case 2:
            clearGrid30();
            break;
        default:
            break;
    }
}

void ClassicMode::paintCell(uint8_t x, uint8_t y) {
    switch (mode) {
        case 0:
            buffers.grid7[y][x] = 1;
            break;
        case 1:
            buffers.grid14[y][x] = 1;
            break;
        case 2:
            buffers.grid30[y][x] = 1;
            break;
        default:
            return;
    }

    sprite->fillSprite(brush.color);
    sprite->pushSprite(kXOffset + x * layout.totalCellSize, kYOffset + y * layout.totalCellSize);
}

void ClassicMode::applyBrush(uint8_t cellX, uint8_t cellY) {
    auto paintIfInside = [this](int x, int y) {
        if (x < 0 || y < 0) {
            return;
        }
        if (x >= layout.gridSize || y >= layout.gridSize) {
            return;
        }
        paintCell(static_cast<uint8_t>(x), static_cast<uint8_t>(y));
    };

    paintIfInside(cellX, cellY);

    if (brush.radius >= 2) {
        paintIfInside(cellX - 1, cellY);
        paintIfInside(cellX + 1, cellY);
        paintIfInside(cellX, cellY - 1);
        paintIfInside(cellX, cellY + 1);
    }

    if (brush.radius >= 3) {
        paintIfInside(cellX - 1, cellY - 1);
        paintIfInside(cellX + 1, cellY - 1);
        paintIfInside(cellX - 1, cellY + 1);
        paintIfInside(cellX + 1, cellY + 1);
    }
}

void ClassicMode::copyActiveImageToOutput() {
    if (mode == 0) {
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 7; ++col) {
                ImageArray7[row][col] = buffers.grid7[row][col];
            }
        }
    } else if (mode == 1) {
        for (int row = 0; row < 14; ++row) {
            for (int col = 0; col < 14; ++col) {
                ImageArray14[row][col] = buffers.grid14[row][col];
            }
        }
    }
}

void ClassicMode::init() {
    configureMode();
    resetSprite();
}

void ClassicMode::drawGrid() {
    display->fillRect(kXOffset, kYOffset, kGridPixels, kGridPixels, TFT_WHITE);

    for (int i = 1; i < layout.gridSize; ++i) {
        const int x = kXOffset + (layout.cellSize * i + kSpacing * (i - 1));
        display->fillRect(x, kYOffset, kSpacing, kGridPixels, TFT_PINK);
    }

    for (int i = 1; i < layout.gridSize; ++i) {
        const int y = kYOffset + (layout.cellSize * i + kSpacing * (i - 1));
        display->fillRect(kXOffset, y, kGridPixels, kSpacing, TFT_PINK);
    }

    clearActiveBuffer();
}

bool ClassicMode::handleTouch(uint16_t x, uint16_t y, uint8_t z) {
    (void)z;
    if (x < kXOffset || y < kYOffset || x >= kXOffset + kGridPixels || y >= kYOffset + kGridPixels) {
        return true;
    }

    const uint8_t cellX = (x - kXOffset) / layout.totalCellSize;
    const uint8_t cellY = (y - kYOffset) / layout.totalCellSize;
    applyBrush(cellX, cellY);
    return false;
}

void ClassicMode::sendImage() {
    copyActiveImageToOutput();
}

void ClassicMode::deactivate() {
    clearActiveBuffer();
    mode = 0;
    if (sprite->created()) {
        sprite->deleteSprite();
    }
}

void ClassicMode::setMode(uint8_t modeValue) {
    mode = modeValue;
}

uint8_t ClassicMode::getMode() {
    return mode;
}

void ClassicMode::setRad(uint8_t radiusValue) {
    brush.radius = radiusValue;
}

void ClassicMode::setColor(uint16_t colorValue) {
    brush.color = colorValue;
}
