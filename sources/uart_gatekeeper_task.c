//*****************************************************************************
//
// uart_gatekeeper_task.c - A task to handle all UART communications.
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
#include "utils/uartstdio.h"
#include "uart_gatekeeper_task.h"
#include "priorities.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

//*****************************************************************************
//
// The stack size for the UART gatekeeper task.
//
//*****************************************************************************
#define UARTGATEKEEPERSTACKSIZE    128         // Stack size in words

//*****************************************************************************
//
// External reference to UART queue
//
//*****************************************************************************
extern QueueHandle_t g_pUARTQueue;

//*****************************************************************************
//
// This task receives messages from queue and sends them to UART.
//
//*****************************************************************************
static void
UARTGatekeeperTask(void *pvParameters)
{
    UARTMessage_t uartMsg;

    // Loop forever
    while(1)
    {
        extern volatile uint32_t g_ulUARTCount;
        g_ulUARTCount++;
        // Wait for a message from the queue
        if(xQueueReceive(g_pUARTQueue, &uartMsg, portMAX_DELAY) == pdPASS)
        {
            // Send task name and message to UART
            UARTprintf("[%s]: %s", uartMsg.taskName, uartMsg.message);
        }
    }
}

//*****************************************************************************
//
// Initializes the UART gatekeeper task.
//
//*****************************************************************************
uint32_t
UARTGatekeeperTaskInit(void)
{
    UARTprintf("UARTGatekeeperTaskInit\n");

    // Create the UART gatekeeper task
    if(xTaskCreate(UARTGatekeeperTask, (const portCHAR *)"UARTGatekeeper", 
                   UARTGATEKEEPERSTACKSIZE, NULL,
                   tskIDLE_PRIORITY + PRIORITY_UARTGATEKEEPER_TASK, NULL) != pdTRUE)
    {
        return(1);
    }

    // Success
    return(0);
}

