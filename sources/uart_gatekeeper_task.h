//*****************************************************************************
//
// uart_gatekeeper_task.h - Prototypes for the UART gatekeeper task.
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

#ifndef __UART_GATEKEEPER_TASK_H__
#define __UART_GATEKEEPER_TASK_H__

//*****************************************************************************
//
// UART message structure definitions
//
//*****************************************************************************
#define MAX_TASK_NAME_LEN   16
#define MAX_UART_MSG_LEN    64

typedef struct {
    char taskName[MAX_TASK_NAME_LEN];
    char message[MAX_UART_MSG_LEN];
    float adcValue; // optional: averaged ADC value when message carries ADC data
} UARTMessage_t;

//*****************************************************************************
//
// Prototypes for the UART gatekeeper task.
//
//*****************************************************************************
extern uint32_t UARTGatekeeperTaskInit(void);

#endif // __UART_GATEKEEPER_TASK_H__

