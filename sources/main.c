//*****************************************************************************
//
// CARLOS ACEVEDO ECE485 RTOS LAB2B
//
//
// freertos_demo.c - Simple FreeRTOS example.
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
// Standard C headers
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
//TM4C123 related header, you can find all these files under 
//\ece485_tiva_823_freertos_demo_with_LCD\TivaWare
// The following header files include the register address and configuration bit-wise setting information.
#include "inc/hw_adc.h"
//#include "inc/hw_aes.h"
#include "inc/hw_can.h"
//#include "inc/hw_ccm.h"
#include "inc/hw_comp.h"
//#include "inc/hw_des.h"
#include "inc/hw_eeprom.h"
//#include "inc/hw_emac.h"
//#include "inc/hw_epi.h"
//#include "inc/hw_fan.h"
//#include "inc/hw_flash.h"
#include "inc/hw_gpio.h"
#include "inc/hw_hibernate.h"
#include "inc/hw_i2c.h"
#include "inc/hw_ints.h"
//#include "inc/hw_lcd.h"
#include "inc/hw_memmap.h"
#include "inc/hw_nvic.h"
//#include "inc/hw_onewire.h"
#include "inc/hw_pwm.h"
//#include "inc/hw_qei.h"
//#include "inc/hw_shamd5.h"
#include "inc/hw_ssi.h"
#include "inc/hw_sysctl.h"
//#include "inc/hw_sysexc.h"
#include "inc/hw_timer.h"
#include "inc/hw_types.h"
#include "inc/hw_uart.h"
//#include "inc/hw_udma.h"
//#include "inc/hw_usb.h"
#include "inc/hw_watchdog.h"


//Driver library file 
#include "driverlib/adc.h"
//#include "driverlib/aes.h"
#include "driverlib/can.h"
#include "driverlib/comp.h"
//#include "driverlib/cpu.h"
//#include "driverlib/crc.h"
#include "driverlib/debug.h"
//#include "driverlib/des.h"
#include "driverlib/eeprom.h"
//#include "driverlib/emac.h"
//#include "driverlib/epi.h"
//#include "driverlib/flash.h"
#include "driverlib/fpu.h"
#include "driverlib/gpio.h"
//#include "driverlib/hibernate.h"
#include "driverlib/i2c.h"
#include "driverlib/interrupt.h"
//#include "driverlib/lcd.h"
//#include "driverlib/mpu.h"
//#include "driverlib/onewire.h"
#include "driverlib/pin_map.h"
#include "driverlib/pwm.h"
//#include "driverlib/qei.h"
#include "driverlib/rom.h"
//#include "driverlib/rom_map.h"
//#include "driverlib/rtos_bindings.h"
//#include "driverlib/shamd5.h"
#include "driverlib/ssi.h"
#include "driverlib/sw_crc.h"
#include "driverlib/sysctl.h"
//#include "driverlib/sysexc.h"
#include "driverlib/systick.h"
#include "driverlib/timer.h"
#include "driverlib/uart.h"
//#include "driverlib/udma.h"
//#include "driverlib/usb.h"
#include "driverlib/watchdog.h"

//LCD ST7735 related file 
#include "ST7735.h"

//UART related IO header file 
#include "utils/uartstdio.h"
//All Free RTOS related header
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "event_groups.h"
//Placeholder for your applicaton header file 

//Actual LED task header 
#include "led_task.h"
#include "switch_task.h"
#include "uart_gatekeeper_task.h"
#include "priorities.h"

//*****************************************************************************
//
// Queue size definitions
//
//*****************************************************************************
#define LED_QUEUE_SIZE          10
#define UART_QUEUE_SIZE         20

void DelayWait10ms(uint32_t n);

//*****************************************************************************
//  This laboratory exercise demonstrates the implementation of a real-time task monitoring system (Scoreboard) 
//  on the Texas Instruments TM4C123 microcontroller using
//  the FreeRTOS operating system. The objective was to design and deploy a task execution statistics
//  collector that periodically monitors, collects, and displays runtime
//  behavior of all active FreeRTOS tasks across both UART and LCD (ST7735) interfaces. The implementation 
//  utilized FreeRTOS runtime statistics APIs, specifically
//  uxTaskGetSystemState(), to capture task state, priority, execution time, and scheduling frequency. 
//  Manual counters were added to track each task’s schedule count. The
//  system was developed in two stages: UART-based verification for correctness validation, followed 
//  by LCD-based display integration. Results confirmed the system’s ability
//  to introspect RTOS internal state and dynamically present this information on external
//  interfaces. The implementation achieved high code organization through modular file
//  structure with dedicated source/header pairs for each functional module, parametrization through
//  configuration macros, and comprehensive documentation. This work reinforces core RTOS concepts including 
//  task scheduling, runtime statistics collection,
//  legacy task reuse, and multi-task communication in embedded systems.
//*****************************************************************************
#ifdef DEBUG
void
__error__(char *pcFilename, uint32_t ui32Line)
{
}

#endif

//*****************************************************************************
// Global variables
//*****************************************************************************
QueueHandle_t g_pLEDQueue;
QueueHandle_t g_pUARTQueue;
SemaphoreHandle_t g_pUARTMutex;
// Lab02b RTOS objects
SemaphoreHandle_t g_pAdcAverageReady;
EventGroupHandle_t g_pAdcEvents;
volatile uint32_t g_lastAdcAvg = 0;
uint32_t g_ui32SysClock;

// Manual Task Counters
volatile uint32_t g_ulADCCount = 0;
volatile uint32_t g_ulPWMCount = 0;
volatile uint32_t g_ulLCDCount = 0;
volatile uint32_t g_ulLEDCount = 0;
volatile uint32_t g_ulSwitchCount = 0;
volatile uint32_t g_ulUARTCount = 0;

// Runtime stats counter
volatile uint32_t g_ulRunTimeCounter = 0;

// Event bits for ADC thresholds
#define EVT_ADC_HIGH   (1U << 0)
#define EVT_ADC_LOW    (1U << 1)

// Prototypes
static void ADCSampleTask(void *pvParameters);
static void PwmTask(void *pvParameters);
static void LCDTask(void *pvParameters);
void Timer0AIntHandler(void);
void Timer1AIntHandler(void);
void vConfigureTimerForRunTimeStats(void);
uint32_t ulGetRunTimeCounterValue(void);

//*****************************************************************************
// Function declaration
//*****************************************************************************
 
 
//*****************************************************************************
//
// This hook is called by FreeRTOS when an stack overflow error is detected.
//
//*****************************************************************************
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    (void)xTask;
    (void)pcTaskName;
    //
    // This function can not return, so loop forever.  Interrupts are disabled
    // on entry to this function, so no processor interrupts will interrupt
    // this loop.
    //
    while(1)
    {
    }
}

// ADC sample accumulation in ISR
void Timer0AIntHandler(void){
    TimerIntClear(TIMER0_BASE, TIMER_TIMA_TIMEOUT);

    static uint32_t sampleCount = 0;
    static uint32_t runningSum = 0;
    uint32_t value;

    // Trigger and read single sample from ADC0 SS3 (AIN1/PE2)
    ADCIntClear(ADC0_BASE, 3);
    ADCProcessorTrigger(ADC0_BASE, 3);
    while(!ADCIntStatus(ADC0_BASE, 3, false)) { }
    ADCSequenceDataGet(ADC0_BASE, 3, &value);

    runningSum += value;
    sampleCount++;

    if(sampleCount >= 100U) {
        uint32_t avg = runningSum / 100U;
        runningSum = 0U;
        sampleCount = 0U;
        g_lastAdcAvg = avg;

        // Turn on Blue LED (PF2)
        GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, GPIO_PIN_2);

        // Set threshold events
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if(avg > 4090U) {
            xEventGroupSetBitsFromISR(g_pAdcEvents, EVT_ADC_HIGH, &xHigherPriorityTaskWoken);
        } else if(avg < 10U) {
            xEventGroupSetBitsFromISR(g_pAdcEvents, EVT_ADC_LOW, &xHigherPriorityTaskWoken);
        }

        // Notify ADCSample task
        xSemaphoreGiveFromISR(g_pAdcAverageReady, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

static void ADCSampleTask(void *pvParameters){
    (void)pvParameters;
    UARTMessage_t uartMsg;
    for(;;){
        g_ulADCCount++; // Increment manual counter
        // Wait for averaged ADC ready
        if(xSemaphoreTake(g_pAdcAverageReady, portMAX_DELAY) == pdTRUE){
            uint32_t avg = g_lastAdcAvg;
            // Convert to a formatted string (xxxx.xx from raw count)
            // Here we simply print raw average as a float with 2 decimals
            float fval = (float)avg;
            uartMsg.adcValue = fval;
            strncpy(uartMsg.taskName, "ADC", MAX_TASK_NAME_LEN - 1);
            uartMsg.taskName[MAX_TASK_NAME_LEN - 1] = '\0';
            // Format "ADC avg: xxxx.xx\r\n"
            // Avoid snprintf footprint; use UARTprintf style format length bound
            // but we construct via ustdlib vsnprintf if available
            // Use simple sprintf as this task is low-frequency
            sprintf(uartMsg.message, "ADC avg: %.2f\r\n", fval);
            (void)xQueueSend(g_pUARTQueue, &uartMsg, portMAX_DELAY);

            vTaskDelay(pdMS_TO_TICKS(500));
            // Turn off Blue LED (PF2)
            GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, 0);
        }
    }
}

static void PwmTask(void *pvParameters){
    (void)pvParameters;
    uint32_t duty0 = 50U, duty1 = 50U; // percent
    const uint32_t minD = 1U, maxD = 99U;
    for(;;){
        g_ulPWMCount++; // Increment manual counter
        EventBits_t ev = xEventGroupWaitBits(g_pAdcEvents, EVT_ADC_HIGH | EVT_ADC_LOW,
                                             pdTRUE, pdFALSE, portMAX_DELAY);
        if(ev & EVT_ADC_HIGH){
            if(duty0 < maxD) duty0++;
            if(duty1 > minD) duty1--;
        }
        if(ev & EVT_ADC_LOW){
            if(duty0 > minD) duty0--;
            if(duty1 < maxD) duty1++;
        }
        uint32_t load = PWMGenPeriodGet(PWM1_BASE, PWM_GEN_0);
        PWMPulseWidthSet(PWM1_BASE, PWM_OUT_0, (load * duty0) / 100U);
        PWMPulseWidthSet(PWM1_BASE, PWM_OUT_1, (load * duty1) / 100U);
    }
}

// Timer1A Interrupt Handler for Runtime Stats
void Timer1AIntHandler(void){
    TimerIntClear(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
    g_ulRunTimeCounter++;
}

void vConfigureTimerForRunTimeStats(void){
    // Enable Timer1
    SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER1);
    while(!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER1)){}
    
    TimerDisable(TIMER1_BASE, TIMER_A);
    TimerConfigure(TIMER1_BASE, TIMER_CFG_PERIODIC);
    
    // Run at 20kHz (50MHz / 20000 = 2500)
    // This gives 50us resolution, 20x tick rate (1kHz)
    TimerLoadSet(TIMER1_BASE, TIMER_A, (g_ui32SysClock / 20000) - 1);
    
    IntRegister(INT_TIMER1A, Timer1AIntHandler);
    IntEnable(INT_TIMER1A);
    TimerIntEnable(TIMER1_BASE, TIMER_TIMA_TIMEOUT);
    TimerEnable(TIMER1_BASE, TIMER_A);
}

uint32_t ulGetRunTimeCounterValue(void){
    return g_ulRunTimeCounter;
}

// Helper to draw string
void LCD_DrawString(uint16_t x, uint16_t y, const char *pt, int16_t textColor){
    while(*pt){
        ST7735_DrawChar(x, y, *pt, textColor, ST7735_BLACK, 1);
        x += 6;
        pt++;
    }
}

// Helper to format large numbers
void FormatNumber(uint32_t n, char *buf){
    if(n >= 1000000000){
        sprintf(buf, "%luB", n/1000000000);
    } else if(n >= 1000000){
        sprintf(buf, "%luM", n/1000000);
    } else if(n >= 1000){
        sprintf(buf, "%luK", n/1000);
    } else {
        sprintf(buf, "%lu", n);
    }
}

static void LCDTask(void *pvParameters){
    (void)pvParameters;
    
    // Initialize LCD
    ST7735_InitR(INITR_REDTAB);
    ST7735_FillScreen(ST7735_BLACK);
    ST7735_SetRotation(1); // Landscape
    
    // Draw Header on LCD
    // Cols: Task(4) St(1) Pr(1) Time(4) Cnt(3) Mem(3)
    LCD_DrawString(0, 0, "Task St Pr Time Cnt Mem", ST7735_WHITE);
    
    TaskStatus_t *pxTaskStatusArray;
    volatile UBaseType_t uxArraySize, x;
    uint32_t ulTotalRunTime;
    char line[40]; // Buffer for LCD and UART output

    for(;;){
        g_ulLCDCount++; // Increment manual counter
        vTaskDelay(pdMS_TO_TICKS(2000));
        
        uxArraySize = uxTaskGetNumberOfTasks();
        pxTaskStatusArray = pvPortMalloc( uxArraySize * sizeof( TaskStatus_t ) );
        
        if(pxTaskStatusArray != NULL){
            // Generate raw status information about each task.
            uxArraySize = uxTaskGetSystemState( pxTaskStatusArray, uxArraySize, &ulTotalRunTime );
            
            // Print Header to UART for verification (Stage 1)
            UARTprintf("\nTask St Pr Time Cnt Mem\n");
            UARTprintf("-----------------------\n");

            int row = 1;
            for(x=0; x<uxArraySize; x++){
                char stateChar;
                switch(pxTaskStatusArray[x].eCurrentState){
                    case eRunning: stateChar = 'R'; break;
                    case eReady:   stateChar = 'r'; break;
                    case eBlocked: stateChar = 'B'; break;
                    case eSuspended: stateChar = 'S'; break;
                    case eDeleted: stateChar = 'D'; break;
                    default:       stateChar = '?'; break;
                }
                
                char timeStr[6];
                FormatNumber(pxTaskStatusArray[x].ulRunTimeCounter, timeStr);
                
                // Map task name to manual counter
                uint32_t ulScheduleCount = 0;
                if(strncmp(pxTaskStatusArray[x].pcTaskName, "ADC", 3) == 0) ulScheduleCount = g_ulADCCount;
                else if(strncmp(pxTaskStatusArray[x].pcTaskName, "PWM", 3) == 0) ulScheduleCount = g_ulPWMCount;
                else if(strncmp(pxTaskStatusArray[x].pcTaskName, "LCD", 3) == 0) ulScheduleCount = g_ulLCDCount;
                else if(strncmp(pxTaskStatusArray[x].pcTaskName, "LED", 3) == 0) ulScheduleCount = g_ulLEDCount;
                else if(strncmp(pxTaskStatusArray[x].pcTaskName, "Swit", 4) == 0) ulScheduleCount = g_ulSwitchCount;
                else if(strncmp(pxTaskStatusArray[x].pcTaskName, "UART", 4) == 0) ulScheduleCount = g_ulUARTCount;
                else ulScheduleCount = 0; // IDLE or others

                // Format: Tsk St Pr Time Cnt Mem
                // Ensure fixed width for LCD alignment
                // Increased Task Name to 4 chars to fit "UART"
                snprintf(line, sizeof(line), "%-4.4s %c %1d %4s %3d %3d",
                    pxTaskStatusArray[x].pcTaskName,
                    stateChar,
                    pxTaskStatusArray[x].uxCurrentPriority,
                    timeStr,
                    ulScheduleCount,
                    pxTaskStatusArray[x].usStackHighWaterMark
                );
                
                // Stage 1: UART Output
                UARTprintf("%s\n", line);

                // Stage 2: LCD Output
                LCD_DrawString(0, row*10, line, ST7735_YELLOW);
                row++;
            }
            vPortFree(pxTaskStatusArray);
        }
    }
}



//*****************************************************************************
//
// Configure the UART and its pins.  This must be called before UARTprintf().
//
//*****************************************************************************
void
ConfigureUART(void) {
    /*// Enable the GPIO Peripheral used by the UART.
    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    ROM_SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0); // Enable UART0
    // Configure GPIO Pins for UART mode.
    ROM_GPIOPinConfigure(GPIO_PA0_U0RX);
    ROM_GPIOPinConfigure(GPIO_PA1_U0TX);
    ROM_GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    // Use the internal 16MHz oscillator as the UART clock source.
    // UARTClockSourceSet(UART0_BASE, UART_CLOCK_PIOSC);
    // Initialize the UART for console I/O.
    // UARTStdioConfig(0, 115200, 16000000);
	*/
    // Enable the GPIO Peripheral used by the UART.
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    // Enable UART0
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    // Configure GPIO Pins for UART mode.
    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    // Use the system clock as the UART clock source.
    UARTClockSourceSet(UART0_BASE, UART_CLOCK_SYSTEM);
    // Set the baud rate based on the clock source.
    UARTStdioConfig(0, 115200, SysCtlClockGet());
}

int main(void)
{
    //
    // Set the clocking to run at 50 MHz from the PLL.
    //
    ROM_SysCtlClockSet(SYSCTL_SYSDIV_4 | SYSCTL_USE_PLL | SYSCTL_XTAL_16MHZ |
                       SYSCTL_OSC_MAIN);
    g_ui32SysClock = SysCtlClockGet();
    
    // Enable the GPIO port that is used for the on-board LED.
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF); 
    // Check if the peripheral access is enabled.
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF)) {} 
    //PF3-PF1: GBR
    // Enable the GPIO pins for the LED (PF1~PF3).  Set the direction as output, and
    // enable the GPIO pin for digital function.
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_3 | GPIO_PIN_2 | GPIO_PIN_1);

    //
    // Initialize the UART and configure it for 115,200, 8-N-1 operation.
    //
    ConfigureUART();
    UARTprintf("\n\nWelcome to the EK-TM4C123GXL FreeRTOS Demo - Lab 2a!\n");
    
    //
    // Create the LED queue to pass messages between button and LED tasks
    //
    g_pLEDQueue = xQueueCreate(LED_QUEUE_SIZE, sizeof(uint8_t));
    if(g_pLEDQueue == NULL)
    {
        UARTprintf("Error: Failed to create LED queue\n");
        while(1)
        {
        }
    }
    
    //
    // Create the UART queue to pass messages to UART gatekeeper task
    //
    g_pUARTQueue = xQueueCreate(UART_QUEUE_SIZE, sizeof(UARTMessage_t));
    if(g_pUARTQueue == NULL)
    {
        UARTprintf("Error: Failed to create UART queue\n");
        while(1)
        {
        }
    }
    
    //
    // Create a mutex for UART protection (optional for Part 1, 
    // but included for completeness)
    //
    g_pUARTMutex = xSemaphoreCreateMutex();
    if(g_pUARTMutex == NULL)
    {
        UARTprintf("Error: Failed to create UART mutex\n");
        while(1)
        {
        }
    }
    
	// --- Lab02b objects and peripherals ---
	// Binary semaphore to signal averaged ADC sample ready
	g_pAdcAverageReady = xSemaphoreCreateBinary();
	if(g_pAdcAverageReady == NULL)
	{
		UARTprintf("Error: Failed to create ADC semaphore\n");
		while(1){}
	}
	// Event group for ADC threshold events
	g_pAdcEvents = xEventGroupCreate();
	if(g_pAdcEvents == NULL)
	{
		UARTprintf("Error: Failed to create ADC event group\n");
		while(1){}
	}

	// Configure ADC0 on PE2 (AIN1), sequencer 3 single sample
	SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOE);
	SysCtlPeripheralEnable(SYSCTL_PERIPH_ADC0);
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOE)){}
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_ADC0)){}
	GPIOPinTypeADC(GPIO_PORTE_BASE, GPIO_PIN_2);
	ADCSequenceDisable(ADC0_BASE, 3);
	ADCSequenceConfigure(ADC0_BASE, 3, ADC_TRIGGER_PROCESSOR, 0);
	ADCSequenceStepConfigure(ADC0_BASE, 3, 0, ADC_CTL_CH1 | ADC_CTL_IE | ADC_CTL_END);
	ADCSequenceEnable(ADC0_BASE, 3);
	ADCIntClear(ADC0_BASE, 3);

	// Configure Timer0A for 20 ms period
	SysCtlPeripheralEnable(SYSCTL_PERIPH_TIMER0);
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_TIMER0)){}
	TimerDisable(TIMER0_BASE, TIMER_A);
	TimerConfigure(TIMER0_BASE, TIMER_CFG_PERIODIC);
	TimerLoadSet(TIMER0_BASE, TIMER_A, (g_ui32SysClock/50U) - 1U);
	IntRegister(INT_TIMER0A, Timer0AIntHandler);
	IntEnable(INT_TIMER0A);
	TimerIntEnable(TIMER0_BASE, TIMER_TIMA_TIMEOUT);
	TimerEnable(TIMER0_BASE, TIMER_A);

	// Configure PWM1 PD0/M1PWM0 and PD1/M1PWM1 at 1 kHz, 50%
	SysCtlPWMClockSet(SYSCTL_PWMDIV_64);
	SysCtlPeripheralEnable(SYSCTL_PERIPH_PWM1);
	SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOD);
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_PWM1)){}
	while(!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOD)){}
	GPIOPinConfigure(GPIO_PD0_M1PWM0);
	GPIOPinConfigure(GPIO_PD1_M1PWM1);
	GPIOPinTypePWM(GPIO_PORTD_BASE, GPIO_PIN_0 | GPIO_PIN_1);
	PWMGenConfigure(PWM1_BASE, PWM_GEN_0, PWM_GEN_MODE_DOWN | PWM_GEN_MODE_NO_SYNC);
	uint32_t pwmClock = SysCtlClockGet() / 64U;
	uint32_t load = pwmClock / 1000U;
	PWMGenPeriodSet(PWM1_BASE, PWM_GEN_0, load);
	PWMPulseWidthSet(PWM1_BASE, PWM_OUT_0, load/2U);
	PWMPulseWidthSet(PWM1_BASE, PWM_OUT_1, load/2U);
	PWMOutputState(PWM1_BASE, PWM_OUT_0_BIT | PWM_OUT_1_BIT, true);
	PWMGenEnable(PWM1_BASE, PWM_GEN_0);

	// Create ADCSample and PWM tasks
	if(xTaskCreate(ADCSampleTask, (const portCHAR *)"ADCSample", 128, NULL,
	              tskIDLE_PRIORITY + PRIORITY_ADCSAMPLE_TASK, NULL) != pdTRUE)
	{
		UARTprintf("Error: Failed to create ADCSample task\n");
		while(1){}
	}
	if(xTaskCreate(PwmTask, (const portCHAR *)"PWM", 128, NULL,
	              tskIDLE_PRIORITY + PRIORITY_PWM_TASK, NULL) != pdTRUE)
	{
		UARTprintf("Error: Failed to create PWM task\n");
		while(1){}
	}

    // Create LCD Task
    if(xTaskCreate(LCDTask, (const portCHAR *)"LCD", 512, NULL,
                  tskIDLE_PRIORITY + PRIORITY_LCD_TASK, NULL) != pdTRUE)
    {
        UARTprintf("Error: Failed to create LCD task\n");
        while(1){}
    }

	//
    // Create the LED task
    //
    if(LEDTaskInit() != 0)
    {
        UARTprintf("Error: Failed to create LED task\n");
        while(1)
        {
        }
    }
    
    //
    // Create the Switch task
    //
    if(SwitchTaskInit() != 0)
    {
        UARTprintf("Error: Failed to create Switch task\n");
        while(1)
        {
        }
    }
    
    //
    // Create the UART Gatekeeper task
    //
    if(UARTGatekeeperTaskInit() != 0)
    {
        UARTprintf("Error: Failed to create UART Gatekeeper task\n");
        while(1)
        {
        }
    }
    
    UARTprintf("All tasks created successfully!\n");
    UARTprintf("Press left button (SW1) or right button (SW2) to test.\n\n");
    
    //
    // Start the scheduler.  This should not return.
    //
    vTaskStartScheduler();
    //
    // In case we return from the scheduler, loop forever
    //
    UARTprintf("\n");
    UARTprintf("Error: Scheduler returned unexpectedly\n");
/*     while (1) {
      //XOR masking operation make the LED blinks 
      GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_1, GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_1) ^ GPIO_PIN_1);
      DelayWait10ms(100);
      GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_2, GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_2) ^ GPIO_PIN_2);
      DelayWait10ms(100);
      GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_3, GPIOPinRead(GPIO_PORTF_BASE, GPIO_PIN_3) ^ GPIO_PIN_3);
      DelayWait10ms(100);
    } */
}

// Subroutine to wait 10 msec
// Inputs: None
// Outputs: None
// Notes: ...
void DelayWait10ms(uint32_t n) {
  uint32_t volatile time;
  while (n) {
    time = 727240 * 2 / 91; // 10msec
    while (time) {
      time--;
    }
    n--;
  }
}

