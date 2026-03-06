//*****************************************************************************
//
// switch_task.c - A task to monitor button presses.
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
#include "buttons.h"
#include "utils/uartstdio.h"
#include "switch_task.h"
#include "uart_gatekeeper_task.h"
#include "priorities.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

//*****************************************************************************
//
// The stack size for the switch task.
//
//*****************************************************************************
#define SWITCHTASKSTACKSIZE        128         // Stack size in words

//*****************************************************************************
//
// UART message strings
//
//*****************************************************************************
#define LEFTSEND "LEFT SEND\r\n"
#define RIGHTSEND "RIGT SEND\r\n"

//*****************************************************************************
//
// External references to global queues and mutex
//
//*****************************************************************************
extern QueueHandle_t g_pLEDQueue;
extern QueueHandle_t g_pUARTQueue;
extern SemaphoreHandle_t g_pUARTMutex;

//*****************************************************************************
//
// This task monitors button presses and sends messages to LED task and UART.
//
//*****************************************************************************
static void
SwitchTask(void *pvParameters)
{
    uint8_t ui8CurButtonState;
    uint8_t ui8Delta, ui8RawState;
    uint8_t ui8Message;
    UARTMessage_t uartMsg;

    // Initialize button state
    ui8CurButtonState = ButtonsPoll(&ui8Delta, &ui8RawState);

    // Loop forever
    while(1)
    {
        extern volatile uint32_t g_ulSwitchCount;
        g_ulSwitchCount++;
        // Poll the buttons
        ui8CurButtonState = ButtonsPoll(&ui8Delta, &ui8RawState);

        // Check if left button was pressed
        if(BUTTON_PRESSED(LEFT_BUTTON, ui8CurButtonState, ui8Delta))
        {
            // Send message to LED task
            ui8Message = LEFT_BUTTON_MSG;
            if(xQueueSend(g_pLEDQueue, &ui8Message, portMAX_DELAY) != pdPASS)
            {
                UARTprintf("Error: LED queue send failed\n");
            }

            // Send message to UART gatekeeper
            strncpy(uartMsg.taskName, "SWITCH", MAX_TASK_NAME_LEN - 1);
            uartMsg.taskName[MAX_TASK_NAME_LEN - 1] = '\0';
            strncpy(uartMsg.message, LEFTSEND, MAX_UART_MSG_LEN - 1);
            uartMsg.message[MAX_UART_MSG_LEN - 1] = '\0';
            
            if(xQueueSend(g_pUARTQueue, &uartMsg, portMAX_DELAY) != pdPASS)
            {
                // Queue full, message lost
            }
        }

        // Check if right button was pressed
        if(BUTTON_PRESSED(RIGHT_BUTTON, ui8CurButtonState, ui8Delta))
        {
            // Send message to LED task
            ui8Message = RIGHT_BUTTON_MSG;
            if(xQueueSend(g_pLEDQueue, &ui8Message, portMAX_DELAY) != pdPASS)
            {
                UARTprintf("Error: LED queue send failed\n");
            }

            // Send message to UART gatekeeper
            strncpy(uartMsg.taskName, "SWITCH", MAX_TASK_NAME_LEN - 1);
            uartMsg.taskName[MAX_TASK_NAME_LEN - 1] = '\0';
            strncpy(uartMsg.message, RIGHTSEND, MAX_UART_MSG_LEN - 1);
            uartMsg.message[MAX_UART_MSG_LEN - 1] = '\0';
            
            if(xQueueSend(g_pUARTQueue, &uartMsg, portMAX_DELAY) != pdPASS)
            {
                // Queue full, message lost
            }
        }

        // Wait for 25ms
        vTaskDelay(25 / portTICK_RATE_MS);
    }
}

//*****************************************************************************
//
// Initializes the switch task.
//
//*****************************************************************************
uint32_t
SwitchTaskInit(void)
{
    // Initialize the buttons
    ButtonsInit();
    
    UARTprintf("SwitchTaskInit\n");

    // Create the switch task
    if(xTaskCreate(SwitchTask, (const portCHAR *)"Switch", SWITCHTASKSTACKSIZE, NULL,
                   tskIDLE_PRIORITY + PRIORITY_SWITCH_TASK, NULL) != pdTRUE)
    {
        return(1);
    }

    // Success
    return(0);
}

