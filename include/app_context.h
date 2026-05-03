#pragma once

#include <SPI.h>
#include <XPT2046_Touchscreen.h>
#include <TFT_eSPI.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "main.h"
#include "mode.h"

extern const int32_t calibData[6];

extern volatile uint8_t ImageArray7[7][7];
extern volatile uint8_t ImageArray14[14][14];
extern volatile uint8_t res;
extern volatile uint8_t currentMode;

extern String size;

extern TaskHandle_t tftTask_t;
extern TaskHandle_t touchTask_t;
extern TaskHandle_t NeuroInitParentTask_t;

extern QueueHandle_t touchQ;
extern QueueHandle_t ResultQ;

extern SemaphoreHandle_t ImageSendedS;
extern SemaphoreHandle_t ImageTakenS;
extern SemaphoreHandle_t NeuroReadyS;
extern SemaphoreHandle_t touchS;
extern SemaphoreHandle_t NeuroOverS;
extern SemaphoreHandle_t vspiM;
extern SemaphoreHandle_t giveResponseS;
extern SemaphoreHandle_t cleanS;
extern SemaphoreHandle_t DeleteTaskS;

extern eNotifyAction NeuroActivationN;

extern SPIClass mySpi;
extern XPT2046_Touchscreen ts;
extern TFT_eSPI tft;
extern TFT_eSprite SQ;
extern TFT_eSprite resSprite;
extern TFT_eSprite ButtonSprite;
extern ClassicMode m;

extern button_pos_t m7btns[5];
extern button_pos_t menubtns[3];
extern button_pos_t mdbtns[12];

extern app_states_t app_state;
