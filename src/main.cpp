#include <SPI.h>
#include <SD.h>
#include <XPT2046_Touchscreen.h>
#include <TFT_eSPI.h>
#include "app_context.h"
#include "bsp.h"
#include "digit_network_14x14.h"
#include "shape_network_7x7.h"
#include "main.h"
#include "ui.h"
#include <mode.h>
#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

void tftTask(void *pvParameters);
void touchTask(void *pvParameters);
void shapeNetwork7x7Task(void *pvParameters);
void digitNetwork14x14Task(void *pvParameters);
void neuralTaskManager(void *pvParameters);

extern "C" void app_main()
{
  initArduino();
  Serial.begin(115200);

  mySpi.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  ts.begin(mySpi);
  tft.init();
  ts.setRotation(0);
  MenuButtonInit();
  tft.fillScreen(TFT_PINK);
  buttonStructInit();
  MenuButtonInit();

  resSprite.setColorDepth(16);
  resSprite.setTextSize(2);
  resSprite.setTextColor(TFT_PURPLE);
  resSprite.setTextDatum(MC_DATUM);
  resSprite.createSprite(80, 28);
  resSprite.fillSprite(TFT_PINK);

  RtosToolsInit();
  bsp::registerSpiDevices(&mySpi, &ts, &vspiM);
  xTaskCreatePinnedToCore(tftTask, "tftTask", 4096, NULL, 1, &tftTask_t, 0);
  xTaskCreatePinnedToCore(touchTask, "touchTask", 2048, NULL, 2, &touchTask_t, 0);
  xTaskCreatePinnedToCore(neuralTaskManager, "neuralTaskManager", 4096, NULL, 2, &NeuroInitParentTask_t, 1);
}

void tftTask(void *pvParams)
{
  tPoint P = {0};
  bool check = 1;

  TickType_t last_time = 0, current_time = 0;
  while (1)
  {
    if (xQueueReceive(touchQ, &P, portMAX_DELAY) == pdTRUE)
    {
      current_time = xTaskGetTickCount();
      switch (app_state)
      {
      case MENU:
        break;

      case MODE:
        check = m.handleTouch(P.x, P.y, P.z);
        break;

      case SANDBOX:
        check = m.handleTouch(P.x, P.y, P.z);
      }
      if(current_time - last_time > pdMS_TO_TICKS(200))
      checkButtons(&P, check);
      last_time = current_time;
    }
  }
}

uint16_t median5(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e)
{
    if (a > b) { uint16_t t=a; a=b; b=t; }
    if (c > d) { uint16_t t=c; c=d; d=t; }
    if (a > c) { uint16_t t=a; a=c; c=t; }
    if (b > d) { uint16_t t=b; b=d; d=t; }
    if (b > c) { uint16_t t=b; b=c; c=t; }
    if (c > e) { uint16_t t=c; c=e; e=t; }
    if (b > c) { uint16_t t=b; b=c; c=t; }

    return c; 
}

void touchTask(void *pvParams)
{
  tPoint p1, p2 = {0};

  uint16_t z0=0, z1=0, z2=0, z3=0, z4=0;

  while (1)
  {
      if (bsp::readTouchData(&p1.x, &p1.y, &p1.z, pdMS_TO_TICKS(100)) && p1.z > 50) {
        z0 = z1;
        z1 = z2;
        z2 = z3;
        z3 = z4;
        z4 = p1.z;
        uint16_t mz = median5(z0, z1, z2, z3, z4);
        p2.x = (calibData[0] * p1.x + calibData[1] * p1.y + calibData[2]) / 100000;
        p2.y = (calibData[3] * p1.x + calibData[4] * p1.y + calibData[5]) / 100000;
        p2.z = (mz >> 1) - 5;
        xQueueSend(touchQ, &p2, portMAX_DELAY);
      }
      vTaskDelay(pdMS_TO_TICKS(15));
  }
}

void neuralTaskManager(void *pvParameters) 
{
  uint32_t NotifiedValue;
  TaskHandle_t currentNeuroTask = NULL; 

  while(1) {
    xTaskNotifyWait(0, 0, &NotifiedValue, portMAX_DELAY);

    if (currentNeuroTask != NULL) {
      if (eTaskGetState(currentNeuroTask) != eDeleted) {
        xSemaphoreGive(DeleteTaskS);
      } else 
        Serial.println("Task already selfdeleted");
    currentNeuroTask = NULL;
    }

    switch (NotifiedValue) {
        case 0:
            xTaskCreatePinnedToCore(shapeNetwork7x7Task, "shapeNetwork7x7Task", 8192, NULL, 1, &currentNeuroTask, 1);
            currentMode = 0;
            Serial.println("Created shapeNetwork7x7Task");
            break;

        case 1:
            xTaskCreatePinnedToCore(digitNetwork14x14Task, "digitNetwork14x14Task", 12288, NULL, 1, &currentNeuroTask, 1);
            currentMode = 1;
            Serial.println("Created digitNetwork14x14Task");
            break;

        case 4:
            currentMode = 255;
            Serial.println("Все задачи остановлены");
            break;
    }
        vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void shapeNetwork7x7Task(void *pvParameters)
{
    Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());

    float Image[50];   

    ShapeNetwork7x7* nn = new ShapeNetwork7x7(Image, "/shape_cnn_7x7.bin");

    xSemaphoreGive(NeuroReadyS);

    while(!(xSemaphoreTake(DeleteTaskS, 0))) {

        if (xSemaphoreTake(ImageSendedS, pdMS_TO_TICKS(200)) == pdTRUE) {
          for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 7; ++col) {
                int idx = row * 7 + col;
                Image[idx + 1] = ImageArray7[row][col];   
                Serial.printf("%.1f ", Image[idx + 1]);
            }
            Serial.println();
          }
          nn->forward();
          res = nn->get_prediction();
          nn->get_outputs();  // Печать out3[]
          xSemaphoreGive(ImageTakenS);
          Serial.printf("Prediction result: %d\n", res);
        }
    }

    delete nn;

    vTaskDelay(pdMS_TO_TICKS(100));
    Serial.println("TASK DELETED");
    Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());

    vTaskDelete(NULL);
}



void digitNetwork14x14Task(void *pvParameters)
{
  Serial.printf("Free Heap: %d байт\n", ESP.getFreeHeap());
  
  float Image[197];
  
  DigitNetwork14x14* nn = new DigitNetwork14x14(Image, "/digit_cnn_14x14.bin");

  xSemaphoreGive(NeuroReadyS);

  while(!(xSemaphoreTake(DeleteTaskS, 0))){
    if(xSemaphoreTake(ImageSendedS, pdMS_TO_TICKS(200)) == pdTRUE){

      for(int row = 0; row < 14; ++row) {
          for(int col = 0; col < 14; ++col) {
              int idx = row * 14 + col; 
              Image[idx + 1] = ImageArray14[row][col];
              Serial.printf("%.1f ", Image[idx+1]);  
          }
          Serial.println();  
      }
      nn->forward();
      res = (uint8_t)nn->get_prediction();
      nn->get_outputs();
      xSemaphoreGive(ImageTakenS);
      Serial.printf("Prediction result: %d\n", res);
    }
  }

  delete(nn);

  vTaskDelay(pdMS_TO_TICKS(100));
  Serial.println(" TASK DELETED ");
  Serial.printf("Free Heap: %d байт\n", ESP.getFreeHeap());
  vTaskDelete(NULL);
}

void RtosToolsInit()
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE;
  ImageSendedS = xSemaphoreCreateBinary();
  ImageTakenS = xSemaphoreCreateBinary();
  touchQ = xQueueCreate(3, sizeof(tPoint));
  ResultQ = xQueueCreate(1, sizeof(uint8_t));
  NeuroOverS = xSemaphoreCreateBinary();
  giveResponseS = xSemaphoreCreateBinary();
  touchS = xSemaphoreCreateBinary();
  vspiM = xSemaphoreCreateMutex();
  NeuroReadyS = xSemaphoreCreateBinary();
  DeleteTaskS = xSemaphoreCreateBinary();
}
