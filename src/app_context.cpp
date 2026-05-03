#include "app_context.h"

const int32_t calibData[6] = {
    6500, 54, -1471400,
    -25, 8868, -1452000
};

volatile uint8_t ImageArray7[7][7];
volatile uint8_t ImageArray14[14][14];
volatile uint8_t res;
volatile uint8_t currentMode = 0;

String size = "1";

TaskHandle_t tftTask_t;
TaskHandle_t touchTask_t;
TaskHandle_t NeuroInitParentTask_t;

QueueHandle_t touchQ;
QueueHandle_t ResultQ;

SemaphoreHandle_t ImageSendedS;
SemaphoreHandle_t ImageTakenS;
SemaphoreHandle_t NeuroReadyS;
SemaphoreHandle_t touchS;
SemaphoreHandle_t NeuroOverS;
SemaphoreHandle_t vspiM;
SemaphoreHandle_t giveResponseS;
SemaphoreHandle_t cleanS;
SemaphoreHandle_t DeleteTaskS;

eNotifyAction NeuroActivationN;

SPIClass mySpi = SPIClass(VSPI);
XPT2046_Touchscreen ts(XPT2046_CS, XPT2046_IRQ);
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite SQ = TFT_eSprite(&tft);
TFT_eSprite resSprite = TFT_eSprite(&tft);
TFT_eSprite ButtonSprite = TFT_eSprite(&tft);
ClassicMode m(&tft, &SQ);

button_pos_t m7btns[5];
button_pos_t menubtns[3];
button_pos_t mdbtns[12];

app_states_t app_state = MENU;
