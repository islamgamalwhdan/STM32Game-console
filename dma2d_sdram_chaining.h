/**
 * DMA2D SDRAM Chaining Header File
 * 
 * Provides reliable chaining of DMA2D operations with SDRAM in interrupt mode
 * for STM32F429I-DISCO and similar platforms.
 */

#ifndef DMA2D_SDRAM_CHAINING_H
#define DMA2D_SDRAM_CHAINING_H

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Configuration options
#define DMA2D_CHAINING_ENABLED    1
#define SDRAM_REFRESH_SYNC_ENABLED 1
#define DMA2D_TIMEOUT_MS          1000
#define SDRAM_READY_DELAY_MS      1
#define MAX_RETRY_COUNT           3

// Color definitions for RGB565
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0x001F
#define COLOR_WHITE   0xFFFF
#define COLOR_BLACK   0x0000
#define COLOR_YELLOW  0xFFE0
#define COLOR_CYAN    0x07FF
#define COLOR_MAGENTA 0xF81F

// Public function declarations
void DMA2D_Start_Chaining(void);
void DMA2D_Main_Loop(void);
void DMA2D_Stop_Chaining(void);

// Configuration functions
void DMA2D_Set_Max_Operations(uint32_t max_ops);
void DMA2D_Set_Max_Retries(uint32_t max_retries);
void DMA2D_Set_SDRAM_Ready_Delay(uint32_t delay_ms);

// Status functions
bool DMA2D_Is_Busy(void);
uint32_t DMA2D_Get_Operation_Count(void);
uint32_t DMA2D_Get_Retry_Count(void);

// Custom operation functions
void DMA2D_Start_Custom_Fill(uint32_t color, uint32_t x, uint32_t y, uint32_t width, uint32_t height);
void DMA2D_Start_Custom_Sprite(uint32_t src_addr, uint32_t x, uint32_t y, uint32_t width, uint32_t height);

// Error handling
typedef enum {
    DMA2D_ERROR_NONE = 0,
    DMA2D_ERROR_TIMEOUT,
    DMA2D_ERROR_SDRAM_NOT_READY,
    DMA2D_ERROR_MAX_RETRIES_EXCEEDED,
    DMA2D_ERROR_INVALID_PARAMETERS
} dma2d_error_t;

dma2d_error_t DMA2D_Get_Last_Error(void);
const char* DMA2D_Get_Error_String(dma2d_error_t error);

// Callback function types
typedef void (*DMA2D_Operation_Complete_Callback)(void);
typedef void (*DMA2D_Error_Callback)(dma2d_error_t error);

// Set callback functions
void DMA2D_Set_Operation_Complete_Callback(DMA2D_Operation_Complete_Callback callback);
void DMA2D_Set_Error_Callback(DMA2D_Error_Callback callback);

#ifdef __cplusplus
}
#endif

#endif // DMA2D_SDRAM_CHAINING_H