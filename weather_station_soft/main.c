#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

float temperature = 0.0;
float humidity = 0.0;

float readTemperatureSensor() {
    return (rand() % 1000) / 10.0; 
}

float readHumiditySensor() {
    return (rand() % 101); 
}

void getTimestamp(char* buffer, size_t bufferSize) {
    time_t rawtime;
    struct tm timeinfo;

    time(&rawtime);
    localtime_s(&timeinfo, &rawtime);  

    strftime(buffer, bufferSize, "%Y-%m-%d %H:%M:%S", &timeinfo);
}

void TemperatureMonitoringTask(void* pvParameters);
void HumidityMonitoringTask(void* pvParameters);
void DataLoggingTask(void* pvParameters);
void DisplayTask(void* pvParameters);

FILE* logFile;

void openLogFile() {
    errno_t err = fopen_s(&logFile, "weather_log.txt", "w"); 
    if (err != 0) {
        printf("Failed to open log file!\n");
    }
}

void closeLogFile() {
    if (logFile != NULL) {
        fclose(logFile);
    }
}

void TemperatureMonitoringTask(void* pvParameters) {
    while (1) {
        temperature = readTemperatureSensor();
        vTaskDelay(pdMS_TO_TICKS(5000)); 
    }
}

void HumidityMonitoringTask(void* pvParameters) {
    while (1) {
        humidity = readHumiditySensor();
        vTaskDelay(pdMS_TO_TICKS(7000)); 
    }
}

void DataLoggingTask(void* pvParameters) {
    char timestamp[20];

    while (1) {
        getTimestamp(timestamp, sizeof(timestamp));

        if (logFile != NULL) {
            fprintf(logFile, "[%s] Temperature: %.2f�C, Humidity: %.2f%%\n", timestamp, temperature, humidity);
            fflush(logFile); 
        }

        vTaskDelay(pdMS_TO_TICKS(10000)); 
    }
}

void DisplayTask(void* pvParameters) {
    while (1) {
        
        printf("Current Temperature: %.2f�C, Humidity: %.2f%%\n", temperature, humidity);
        vTaskDelay(pdMS_TO_TICKS(2000)); 
    }
}

int main(void) {
    openLogFile(); 

    
    xTaskCreate(TemperatureMonitoringTask, "TemperatureTask", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(HumidityMonitoringTask, "HumidityTask", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(DataLoggingTask, "LoggingTask", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(DisplayTask, "DisplayTask", configMINIMAL_STACK_SIZE, NULL, 1, NULL);

    vTaskStartScheduler();

    closeLogFile(); 

    for (;;); 
    return 0;
}
