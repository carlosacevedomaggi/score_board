//*****************************************************************************
//
// led_task.c - A simple flashing LED task.
//
// Copyright (c) 2012-2017 Texas Instruments Incorporated.  All rights reserved.
// Software License Agreement
// 
// Texas Instruments (TI) is supplying this software for use solely and
// exclusively on TI's microcontroller products. The software is owned by
// TI and/or its suppliers, and is protected under applicable copyright
// laws. You may not combine this software with "viral" open-source
// software in order to form a larger program.
// 
// THIS SOFTWARE IS PROVIDED "AS IS" AND WITH ALL FAULTS.
// NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING, BUT
// NOT LIMITED TO, IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE. TI SHALL NOT, UNDER ANY
// CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL, OR CONSEQUENTIAL
// DAMAGES, FOR ANY REASON WHATSOEVER.
// 
// This is part of revision 2.1.4.178 of the EK-TM4C123GXL Firmware Package.
//
//*****************************************************************************

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/gpio.h"
#include "driverlib/rom.h"
#include "rgbled.h"
#include "buttons.h"
#include "utils/uartstdio.h"
#include "led_task.h"
#include "switch_task.h"
#include "uart_gatekeeper_task.h"
#include "priorities.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

//*****************************************************************************
//
// The stack size for the LED toggle task.
//
//*****************************************************************************
#define LEDTASKSTACKSIZE        128         // Stack size in words

//*****************************************************************************
//
// UART message strings
//
//*****************************************************************************
#define LEFTRECEIVE "LEFT RECV\r\n"
#define RIGHTRECEIVE "RIGT RECV\r\n"

//*****************************************************************************
//
// External references to global queues and mutex
//
//*****************************************************************************
extern QueueHandle_t g_pLEDQueue;
extern QueueHandle_t g_pUARTQueue;
extern SemaphoreHandle_t g_pUARTMutex;

//*****************************************************************************


//*****************************************************************************
//
// This task toggles the user selected LED at a user selected frequency. User
// can make the selections by pressing the left and right buttons.
//
//*****************************************************************************
static void
LEDTask(void *pvParameters)
{
    portTickType ui16LastTime;
    uint32_t ui32LEDDelay = 500;  // LED display 500 ms
    uint8_t ui8Message;
    UARTMessage_t uartMsg;

    // Get the current tick count
    ui16LastTime = xTaskGetTickCount();

    // Loop forever
    while(1)
    {
        extern volatile uint32_t g_ulLEDCount;
        g_ulLEDCount++;
        // Check if there's a message from the button task
        if(xQueueReceive(g_pLEDQueue, &ui8Message, 0) == pdPASS)
        {
            // Process button message
            if(ui8Message == LEFT_BUTTON_MSG)
            {
                // Toggle red LED
                PF1 ^= (1<<1);
                
                // Send message to UART gatekeeper
                strncpy(uartMsg.taskName, "LED", MAX_TASK_NAME_LEN - 1);
                uartMsg.taskName[MAX_TASK_NAME_LEN - 1] = '\0';
                strncpy(uartMsg.message, LEFTRECEIVE, MAX_UART_MSG_LEN - 1);
                uartMsg.message[MAX_UART_MSG_LEN - 1] = '\0';
                
                if(xQueueSend(g_pUARTQueue, &uartMsg, portMAX_DELAY) != pdPASS)
                {
                    // Queue full, message lost
                }
            }
            else if(ui8Message == RIGHT_BUTTON_MSG)
            {
                // Toggle blue LED
                PF2 ^= (1<<2);
                
                // Send message to UART gatekeeper
                strncpy(uartMsg.taskName, "LED", MAX_TASK_NAME_LEN - 1);
                uartMsg.taskName[MAX_TASK_NAME_LEN - 1] = '\0';
                strncpy(uartMsg.message, RIGHTRECEIVE, MAX_UART_MSG_LEN - 1);
                uartMsg.message[MAX_UART_MSG_LEN - 1] = '\0';
                
                if(xQueueSend(g_pUARTQueue, &uartMsg, portMAX_DELAY) != pdPASS)
                {
                    // Queue full, message lost
                }
            }
        }

        // Toggle green LED for heartbeat
        PF3 ^= (1<<3);

        // Wait for the required amount of time to check back
        vTaskDelayUntil(&ui16LastTime, ui32LEDDelay / portTICK_RATE_MS);
    }
}

//*****************************************************************************
//
// Initializes the LED task.
//
//*****************************************************************************
uint32_t
LEDTaskInit(void)
{
    PortFInit(); 
    UARTprintf("LEDTaskInit\n");

    PF1 = 0;
    PF2 = 0;
    PF3 = 0;  // red, blue, green LEDs off 

    // Create the LED task
    if(xTaskCreate(LEDTask, (const portCHAR *)"LED", LEDTASKSTACKSIZE, NULL,
                   tskIDLE_PRIORITY + PRIORITY_LED_TASK, NULL) != pdTRUE)
    {
        return(1);
    }

    // Success
    return(0);
}
