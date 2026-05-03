#include "ui.h"

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_system.h"

#include "app_context.h"
#include "mode.h"

namespace {

void drawTextButtons(button_pos_t* buttons, int count, uint16_t width, uint16_t height, uint8_t colorDepth) {
    ButtonSprite.deleteSprite();
    ButtonSprite.createSprite(width, height);
    ButtonSprite.setColorDepth(colorDepth);
    ButtonSprite.fillSprite(TFT_BLACK);
    ButtonSprite.setTextSize(2);
    ButtonSprite.setTextDatum(MC_DATUM);

    for (int i = 0; i < count; ++i) {
        ButtonSprite.fillSprite(TFT_BLACK);
        ButtonSprite.drawString(buttons[i].name, width / 2, height / 2);
        ButtonSprite.pushSprite(buttons[i].x, buttons[i].y);
    }
}

void prepareInferenceMode(uint32_t taskId, uint8_t modeValue) {
    mySpi.end();
    vTaskDelay(pdMS_TO_TICKS(50));
    xTaskNotify(NeuroInitParentTask_t, taskId, eSetValueWithoutOverwrite);
    portMEMORY_BARRIER();
    xSemaphoreTake(NeuroReadyS, portMAX_DELAY);
    mySpi.end();
    mySpi.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
    ts.begin(mySpi);
    m.setMode(modeValue);
    ButtonInit();
    m.init();
    m.drawGrid();
    app_state = MODE;
}

void drawPaletteButton(uint16_t x, uint16_t y, uint16_t color) {
    TFT_eSprite paletteSprite = TFT_eSprite(&tft);
    paletteSprite.setColorDepth(16);
    paletteSprite.createSprite(30, 30);
    paletteSprite.fillSprite(TFT_BLACK);
    paletteSprite.fillCircle(15, 15, 10, color);
    paletteSprite.pushSprite(x, y);
    paletteSprite.deleteSprite();
}

}

void checkButtons(tPoint* p, bool check) {
    if (check == 0) {
        return;
    }

    switch (app_state) {
        case MENU:
            for (int i = 0; i < 3; ++i) {
                if (p->x > menubtns[i].x && p->x < menubtns[i].x + menubtns[i].width &&
                    p->y > menubtns[i].y && p->y < menubtns[i].y + menubtns[i].height) {
                    menubtns[i].buttonHandler();
                }
            }
            break;
        case MODE:
            for (int i = 0; i < 5; ++i) {
                if (p->x > m7btns[i].x && p->x < m7btns[i].x + m7btns[i].width &&
                    p->y > m7btns[i].y && p->y < m7btns[i].y + m7btns[i].height) {
                    m7btns[i].buttonHandler();
                }
            }
            break;
        case SANDBOX:
            for (int i = 0; i < 12; ++i) {
                if (!mdbtns[i].active) {
                    continue;
                }
                if (p->x > mdbtns[i].x && p->x < mdbtns[i].x + mdbtns[i].width &&
                    p->y > mdbtns[i].y && p->y < mdbtns[i].y + mdbtns[i].height) {
                    mdbtns[i].buttonHandler();
                }
            }
            break;
    }
}

void MenuButtonInit() {
    tft.fillScreen(TFT_PINK);
    drawTextButtons(menubtns, 3, 130, 40, 1);
    ButtonSprite.deleteSprite();
}

void ButtonInit() {
    tft.fillScreen(TFT_PINK);
    drawTextButtons(m7btns, 5, 68, 28, 8);
}

void SandBoxButtonInit() {
    ButtonSprite.deleteSprite();
    ButtonSprite.createSprite(30, 30);
    ButtonSprite.setColorDepth(16);

    ButtonSprite.fillSprite(TFT_BLACK);
    ButtonSprite.pushSprite(mdbtns[0].x, mdbtns[0].y);
    ButtonSprite.fillSprite(TFT_WHITE);
    ButtonSprite.pushSprite(mdbtns[1].x, mdbtns[1].y);
    ButtonSprite.fillSprite(TFT_SKYBLUE);
    ButtonSprite.pushSprite(mdbtns[2].x, mdbtns[2].y);
    ButtonSprite.fillSprite(TFT_RED);
    ButtonSprite.pushSprite(mdbtns[3].x, mdbtns[3].y);
    ButtonSprite.fillSprite(TFT_GREEN);
    ButtonSprite.pushSprite(mdbtns[4].x, mdbtns[4].y);
    ButtonSprite.fillSprite(TFT_YELLOW);
    ButtonSprite.pushSprite(mdbtns[5].x, mdbtns[5].y);
    ButtonSprite.fillSprite(TFT_PURPLE);
    ButtonSprite.pushSprite(mdbtns[6].x, mdbtns[6].y);
    ButtonSprite.fillSprite(TFT_LIGHTGREY);
    ButtonSprite.pushSprite(mdbtns[7].x, mdbtns[7].y);
    ButtonSprite.fillSprite(TFT_PINK);
    ButtonSprite.pushSprite(mdbtns[8].x, mdbtns[8].y);
    ButtonSprite.fillSprite(TFT_CYAN);
    ButtonSprite.pushSprite(mdbtns[9].x, mdbtns[9].y);

    drawTextButtons(&mdbtns[10], 2, 68, 28, 8);
}

void buttonStructInit() {
    menubtns[0] = {.x = 55, .y = 50, .width = 130, .height = 40, .buttonHandler = buttonMode7Handler, "FIG7x7", 1};
    menubtns[1] = {.x = 55, .y = 110, .width = 130, .height = 40, .buttonHandler = buttonMode14Handler, "NUMBERS", 1};
    menubtns[2] = {.x = 55, .y = 170, .width = 130, .height = 40, .buttonHandler = buttonSettingHandler, "SANDBOX", 1};

    m7btns[0] = {.x = 9, .y = 9, .width = 68, .height = 28, .buttonHandler = buttonExitHandler, "EXIT", 1};
    m7btns[1] = {.x = 86, .y = 9, .width = 68, .height = 28, .buttonHandler = buttonClearHandler, "CLEAR", 1};
    m7btns[2] = {.x = 163, .y = 9, .width = 68, .height = 28, .buttonHandler = buttonReadyHandler, "READY", 1};
    m7btns[3] = {.x = 9, .y = 46, .width = 68, .height = 28, .buttonHandler = buttonChangeSizeHandler, "1", 1};
    m7btns[4] = {.x = 86, .y = 46, .width = 68, .height = 28, .buttonHandler = buttonChangeColorHandler, "COLOUR", 1};

    mdbtns[0] = {.x = 9, .y = 46, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "0", 1};
    mdbtns[1] = {.x = 46, .y = 46, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "1", 1};
    mdbtns[2] = {.x = 83, .y = 46, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "2", 1};
    mdbtns[3] = {.x = 120, .y = 46, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "3", 1};
    mdbtns[4] = {.x = 157, .y = 46, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "4", 1};
    mdbtns[5] = {.x = 194, .y = 46, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "5", 1};
    mdbtns[6] = {.x = 9, .y = 82, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "6", 1};
    mdbtns[7] = {.x = 46, .y = 82, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "7", 1};
    mdbtns[8] = {.x = 83, .y = 82, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "8", 1};
    mdbtns[9] = {.x = 120, .y = 82, .width = 30, .height = 30, .buttonHandler = buttonChangeColorHandler, "9", 1};
    mdbtns[10] = m7btns[0];
    mdbtns[11] = m7btns[1];
}

void buttonReadyHandler() {
    ButtonSprite.fillSprite(TFT_WHITE);
    ButtonSprite.pushSprite(m7btns[2].x, 9);
    m.sendImage();
    xSemaphoreGive(ImageSendedS);
    vTaskDelay(pdMS_TO_TICKS(10));
    ButtonSprite.fillSprite(TFT_BLACK);
    ButtonSprite.drawString("READY", 34, 14);
    ButtonSprite.pushSprite(m7btns[2].x, 9);
    resSprite.fillSprite(TFT_PINK);
    xSemaphoreTake(ImageTakenS, portMAX_DELAY);
    portMEMORY_BARRIER();

    if (currentMode == 0) {
        switch (res) {
            case 0: resSprite.drawString("SQUARE", 40, 14); break;
            case 1: resSprite.drawString("TRIANG", 40, 14); break;
            case 2: resSprite.drawString("CIRCLE", 40, 14); break;
        }
    } else if (currentMode == 1) {
        switch (res) {
            case 0: resSprite.drawString("NULL", 40, 14); break;
            case 1: resSprite.drawString("ONE", 40, 14); break;
            case 2: resSprite.drawString("TWO", 40, 14); break;
            case 3: resSprite.drawString("THREE", 40, 14); break;
            case 4: resSprite.drawString("FOUR", 40, 14); break;
            case 5: resSprite.drawString("FIVE", 40, 14); break;
            case 6: resSprite.drawString("SIX", 40, 14); break;
            case 7: resSprite.drawString("SEVEN", 40, 14); break;
            case 8: resSprite.drawString("EIGHT", 40, 14); break;
            case 9: resSprite.drawString("NINE", 40, 14); break;
        }
    }

    resSprite.pushSprite(80, 50);
}

void buttonSettingHandler() {
    m.setMode(2);
    m.init();
    SandBoxButtonInit();
    m.drawGrid();
    app_state = SANDBOX;
}

void buttonChangeColorHandler() {
    static uint8_t colorIndex = 0;
    const uint16_t colors[] = {
        TFT_BLACK, TFT_WHITE, TFT_SKYBLUE, TFT_RED, TFT_GREEN,
        TFT_YELLOW, TFT_PURPLE, TFT_LIGHTGREY, TFT_PINK, TFT_CYAN
    };

    colorIndex = (colorIndex + 1) % (sizeof(colors) / sizeof(colors[0]));
    m.setColor(colors[colorIndex]);

    if (app_state == SANDBOX) {
        drawPaletteButton(mdbtns[colorIndex].x, mdbtns[colorIndex].y, colors[colorIndex]);
    } else {
        ButtonSprite.fillSprite(TFT_BLACK);
        ButtonSprite.drawString("COLOUR", 34, 14);
        ButtonSprite.fillCircle(56, 14, 6, colors[colorIndex]);
        ButtonSprite.pushSprite(m7btns[4].x, m7btns[4].y);
    }
}

void buttonChangeSizeHandler() {
    static int kistSize = 1;
    kistSize++;
    if (kistSize > 3) {
        kistSize = 1;
    }
    m.setRad(kistSize);
    ButtonSprite.fillSprite(TFT_BLACK);
    ButtonSprite.drawString(String(kistSize), 34, 14);
    ButtonSprite.pushSprite(m7btns[3].x, m7btns[3].y);
}

void buttonMode7Handler() {
    prepareInferenceMode(0, 0);
}

void buttonMode14Handler() {
    prepareInferenceMode(1, 1);
    Serial.printf("%u", esp_get_free_heap_size());
}

void buttonExitHandler() {
    ButtonSprite.fillSprite(TFT_WHITE);
    ButtonSprite.pushSprite(m7btns[0].x, 9);
    xTaskNotify(NeuroInitParentTask_t, 4, eSetValueWithoutOverwrite);
    vTaskDelay(pdMS_TO_TICKS(50));
    m.deactivate();
    tft.fillScreen(TFT_PINK);
    ButtonSprite.deleteSprite();
    app_state = MENU;
    MenuButtonInit();
}

void buttonClearHandler() {
    ButtonSprite.fillSprite(TFT_WHITE);
    ButtonSprite.pushSprite(m7btns[1].x, 9);
    ButtonSprite.fillSprite(TFT_BLACK);
    ButtonSprite.drawString("CLEAR", 34, 14);
    m.drawGrid();
    vTaskDelay(pdMS_TO_TICKS(10));
    ButtonSprite.pushSprite(m7btns[1].x, 9);
}
