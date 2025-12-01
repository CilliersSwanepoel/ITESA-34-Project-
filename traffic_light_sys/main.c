#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include <stdio.h>
#include <time.h>

#define NORTH_SOUTH_GREEN_TIME 10
#define NORTH_SOUTH_YELLOW_TIME 3
#define EAST_WEST_GREEN_TIME 8
#define EAST_WEST_YELLOW_TIME 3

#define NS_PED_GREEN_TIME 8
#define EW_PED_GREEN_TIME 6

typedef enum { RED, YELLOW, GREEN } LightState;
typedef enum { WALK, DONT_WALK } PedestrianState;

LightState northSouthLight = RED;
LightState eastWestLight = GREEN;
PedestrianState nsPedSignal = DONT_WALK;
PedestrianState ewPedSignal = WALK;

void TrafficLightTask(void* pvParameters);
void PedestrianSignalTask(void* pvParameters);
void EmergencyDetectionTask(void* pvParameters);
void LoggerTask(void* pvParameters);

FILE* logFile;

void openLogFile() {
    errno_t err = fopen_s(&logFile, "traffic_log.txt", "w");
    if (err != 0) {
        printf("Failed to open file for logging!\n");
    }
}

void closeLogFile() {
    if (logFile != NULL) {
        fclose(logFile);
    }
}

void getTimestamp(char* buffer, size_t bufferSize) {
    time_t rawtime;
    struct tm timeinfo;

    time(&rawtime);
    localtime_s(&timeinfo, &rawtime);

    strftime(buffer, bufferSize, "%Y-%m-%d %H:%M:%S", &timeinfo);
}

TimerHandle_t northSouthTimer;
TimerHandle_t eastWestTimer;

void setTrafficLights(LightState nsLight, LightState ewLight)
{
    char timestamp[20];
    getTimestamp(timestamp, sizeof(timestamp));

    northSouthLight = nsLight;
    eastWestLight = ewLight;
    printf("[%s] North-South Light: %s\n", timestamp, (nsLight == GREEN) ? "Green" : (nsLight == YELLOW) ? "Yellow" : "Red");
    printf("[%s] East-West Light: %s\n", timestamp, (ewLight == GREEN) ? "Green" : (ewLight == YELLOW) ? "Yellow" : "Red");

    if (logFile != NULL) {
        fprintf(logFile, "[%s] North-South Light: %s, East-West Light: %s\n",
            timestamp,
            (nsLight == GREEN) ? "Green" : (nsLight == YELLOW) ? "Yellow" : "Red",
            (ewLight == GREEN) ? "Green" : (ewLight == YELLOW) ? "Yellow" : "Red");
    }
}

void setPedestrianSignals(PedestrianState nsSignal, PedestrianState ewSignal)
{
    char timestamp[20];
    getTimestamp(timestamp, sizeof(timestamp));

    nsPedSignal = nsSignal;
    ewPedSignal = ewSignal;
    printf("[%s] North-South Pedestrian Signal: %s\n", timestamp, (nsSignal == WALK) ? "Walk" : "Don't Walk");
    printf("[%s] East-West Pedestrian Signal: %s\n", timestamp, (ewSignal == WALK) ? "Walk" : "Don't Walk");

    if (logFile != NULL) {
        fprintf(logFile, "[%s] North-South Pedestrian Signal: %s, East-West Pedestrian Signal: %s\n",
            timestamp,
            (nsSignal == WALK) ? "Walk" : "Don't Walk",
            (ewSignal == WALK) ? "Walk" : "Don't Walk");
    }
}

void TrafficLightTask(void* pvParameters)
{
    while (1)
    {
        setTrafficLights(GREEN, RED);
        setPedestrianSignals(WALK, DONT_WALK);
        vTaskDelay(pdMS_TO_TICKS(NORTH_SOUTH_GREEN_TIME * 1000));

        setTrafficLights(YELLOW, RED);
        setPedestrianSignals(DONT_WALK, DONT_WALK);
        vTaskDelay(pdMS_TO_TICKS(NORTH_SOUTH_YELLOW_TIME * 1000));

        setTrafficLights(RED, GREEN);
        setPedestrianSignals(DONT_WALK, WALK);
        vTaskDelay(pdMS_TO_TICKS(EAST_WEST_GREEN_TIME * 1000));

        setTrafficLights(RED, YELLOW);
        setPedestrianSignals(DONT_WALK, DONT_WALK);
        vTaskDelay(pdMS_TO_TICKS(EAST_WEST_YELLOW_TIME * 1000));
    }
}

void PedestrianSignalTask(void* pvParameters)
{
    while (1)
    {
        if (northSouthLight == RED)
        {
            setPedestrianSignals(WALK, DONT_WALK);
            vTaskDelay(pdMS_TO_TICKS(NS_PED_GREEN_TIME * 1000));
            setPedestrianSignals(DONT_WALK, DONT_WALK);
        }

        if (eastWestLight == RED)
        {
            setPedestrianSignals(DONT_WALK, WALK);
            vTaskDelay(pdMS_TO_TICKS(EW_PED_GREEN_TIME * 1000));
            setPedestrianSignals(DONT_WALK, DONT_WALK);
        }
    }
}

void EmergencyDetectionTask(void* pvParameters)
{
    while (1)
    {
        vTaskDelay(pdMS_TO_TICKS(20000));

        printf("Emergency vehicle detected!\n");
        setTrafficLights(GREEN, RED);
        setPedestrianSignals(DONT_WALK, DONT_WALK);

        vTaskDelay(pdMS_TO_TICKS(10000));

        printf("Resuming normal traffic operations\n");
    }
}

void LoggerTask(void* pvParameters)
{
    while (1)
    {
        char timestamp[20];
        getTimestamp(timestamp, sizeof(timestamp));

        printf("[%s] North-South Light: %s, Pedestrian Signal: %s\n",
            timestamp,
            (northSouthLight == GREEN) ? "Green" : (northSouthLight == YELLOW) ? "Yellow" : "Red",
            (nsPedSignal == WALK) ? "Walk" : "Don't Walk");

        printf("[%s] East-West Light: %s, Pedestrian Signal: %s\n",
            timestamp,
            (eastWestLight == GREEN) ? "Green" : (eastWestLight == YELLOW) ? "Yellow" : "Red",
            (ewPedSignal == WALK) ? "Walk" : "Don't Walk");

        if (logFile != NULL) {
            fprintf(logFile, "[%s] North-South Light: %s, Pedestrian Signal: %s\n",
                timestamp,
                (northSouthLight == GREEN) ? "Green" : (northSouthLight == YELLOW) ? "Yellow" : "Red",
                (nsPedSignal == WALK) ? "Walk" : "Don't Walk");

            fprintf(logFile, "[%s] East-West Light: %s, Pedestrian Signal: %s\n",
                timestamp,
                (eastWestLight == GREEN) ? "Green" : (eastWestLight == YELLOW) ? "Yellow" : "Red",
                (ewPedSignal == WALK) ? "Walk" : "Don't Walk");

            fflush(logFile);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

int main(void)
{
    openLogFile();

    xTaskCreate(TrafficLightTask, "TrafficLight", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(PedestrianSignalTask, "PedestrianSignal", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(EmergencyDetectionTask, "EmergencyDetection", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(LoggerTask, "Logger", configMINIMAL_STACK_SIZE, NULL, 1, NULL);

    vTaskStartScheduler();

    closeLogFile();

    for (;;);
    return 0;
}
