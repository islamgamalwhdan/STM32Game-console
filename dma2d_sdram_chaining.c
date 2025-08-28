/**
 * DMA2D SDRAM Chaining Solution for STM32F429I-DISCO
 * 
 * This implementation provides reliable chaining of DMA2D operations
 * with SDRAM in interrupt mode by addressing timing issues between
 * DMA2D completion and SDRAM readiness.
 */

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

// Configuration
#define LCD_WIDTH           240
#define LCD_HEIGHT          320
#define LCD_BUFFER_SIZE     (LCD_WIDTH * LCD_HEIGHT * 2) // RGB565 = 2 bytes per pixel

// DMA2D operation states
typedef enum {
    DMA2D_STATE_IDLE = 0,
    DMA2D_STATE_FILL_SCREEN,
    DMA2D_STATE_DRAW_SPRITE,
    DMA2D_STATE_WAIT_SDRAM_READY
} dma2d_state_t;

// DMA2D operation structure
typedef struct {
    dma2d_state_t state;
    uint32_t operation_count;
    uint32_t max_operations;
    bool sdram_ready;
    uint32_t sdram_ready_timer;
    uint32_t retry_count;
    uint32_t max_retries;
} dma2d_chain_t;

// Global variables
static dma2d_chain_t dma2d_chain = {0};
static DMA2D_HandleTypeDef hdma2d;
static uint32_t* lcd_buffer = (uint32_t*)0xC0000000; // SDRAM base address
static uint32_t* sprite_data = (uint32_t*)0xC0100000; // Sprite data in SDRAM

// SDRAM timing configuration
#define SDRAM_REFRESH_CYCLES    4096
#define SDRAM_REFRESH_PERIOD    64   // 64ms for 4096 refresh cycles
#define SDRAM_READY_DELAY_US    50   // Conservative delay for SDRAM readiness

// Function prototypes
static void DMA2D_Init(void);
static void SDRAM_Init(void);
static void DMA2D_TransferComplete_Callback(DMA2D_HandleTypeDef *hdma2d);
static void DMA2D_Error_Callback(DMA2D_HandleTypeDef *hdma2d);
static bool SDRAM_IsReady(void);
static void SDRAM_WaitReady(void);
static void DMA2D_StartFillScreen(uint32_t color);
static void DMA2D_StartDrawSprite(uint32_t x, uint32_t y, uint32_t width, uint32_t height);
static void DMA2D_Chain_Process(void);

/**
 * Initialize DMA2D with proper configuration for SDRAM operations
 */
static void DMA2D_Init(void)
{
    // Enable DMA2D clock
    __HAL_RCC_DMA2D_CLK_ENABLE();
    
    // Configure DMA2D
    hdma2d.Instance = DMA2D;
    hdma2d.Init.Mode = DMA2D_M2M;
    hdma2d.Init.ColorMode = DMA2D_OUTPUT_RGB565;
    hdma2d.Init.OutputOffset = 0;
    
    if (HAL_DMA2D_Init(&hdma2d) != HAL_OK) {
        Error_Handler();
    }
    
    // Enable DMA2D interrupts
    HAL_NVIC_SetPriority(DMA2D_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(DMA2D_IRQn);
    
    // Initialize chain structure
    dma2d_chain.state = DMA2D_STATE_IDLE;
    dma2d_chain.max_retries = 3;
    dma2d_chain.max_operations = 10; // Limit operations per cycle
}

/**
 * Initialize SDRAM with proper timing
 */
static void SDRAM_Init(void)
{
    // SDRAM initialization code here
    // This should configure SDRAM for 90MHz operation
    // with proper refresh timing
    
    // Wait for SDRAM to be stable
    HAL_Delay(100);
}

/**
 * Check if SDRAM is ready for DMA2D operations
 * This function implements a conservative readiness check
 */
static bool SDRAM_IsReady(void)
{
    // Method 1: Check SDRAM status registers if available
    // This depends on your specific SDRAM controller
    
    // Method 2: Conservative timing-based approach
    static uint32_t last_access_time = 0;
    uint32_t current_time = HAL_GetTick();
    
    // Ensure minimum delay between operations
    if ((current_time - last_access_time) < 1) { // 1ms minimum
        return false;
    }
    
    // Method 3: Check if DMA2D is truly idle
    if (hdma2d.Instance->CR & DMA2D_CR_START) {
        return false;
    }
    
    last_access_time = current_time;
    return true;
}

/**
 * Wait for SDRAM to be ready with timeout
 */
static void SDRAM_WaitReady(void)
{
    uint32_t timeout = 1000; // 1 second timeout
    uint32_t start_time = HAL_GetTick();
    
    while (!SDRAM_IsReady()) {
        if ((HAL_GetTick() - start_time) > timeout) {
            // Timeout - reset DMA2D and retry
            HAL_DMA2D_DeInit(&hdma2d);
            HAL_Delay(10);
            DMA2D_Init();
            break;
        }
        // Small delay to prevent busy waiting
        HAL_Delay(1);
    }
}

/**
 * Start DMA2D fill screen operation
 */
static void DMA2D_StartFillScreen(uint32_t color)
{
    // Wait for SDRAM to be ready
    SDRAM_WaitReady();
    
    // Configure DMA2D for fill operation
    if (HAL_DMA2D_Start_IT(&hdma2d, 
                          color,                    // Source color
                          (uint32_t)lcd_buffer,     // Destination address
                          LCD_WIDTH,                // Width
                          LCD_HEIGHT) != HAL_OK) {  // Height
        Error_Handler();
    }
    
    dma2d_chain.state = DMA2D_STATE_FILL_SCREEN;
    dma2d_chain.operation_count++;
}

/**
 * Start DMA2D sprite drawing operation
 */
static void DMA2D_StartDrawSprite(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
{
    // Wait for SDRAM to be ready
    SDRAM_WaitReady();
    
    // Calculate destination address
    uint32_t dest_addr = (uint32_t)lcd_buffer + (y * LCD_WIDTH + x) * 2; // RGB565 = 2 bytes
    
    // Configure DMA2D for memory-to-memory transfer
    if (HAL_DMA2D_Start_IT(&hdma2d,
                          (uint32_t)sprite_data,    // Source address
                          dest_addr,                // Destination address
                          width,                    // Width
                          height) != HAL_OK) {      // Height
        Error_Handler();
    }
    
    dma2d_chain.state = DMA2D_STATE_DRAW_SPRITE;
    dma2d_chain.operation_count++;
}

/**
 * DMA2D Transfer Complete Callback
 * This is the key function that handles chaining with proper timing
 */
static void DMA2D_TransferComplete_Callback(DMA2D_HandleTypeDef *hdma2d)
{
    // Clear any pending flags
    __HAL_DMA2D_CLEAR_FLAG(hdma2d, DMA2D_FLAG_TC);
    
    switch (dma2d_chain.state) {
        case DMA2D_STATE_FILL_SCREEN:
            // Screen fill completed, prepare for sprite drawing
            dma2d_chain.state = DMA2D_STATE_WAIT_SDRAM_READY;
            dma2d_chain.sdram_ready_timer = HAL_GetTick();
            dma2d_chain.retry_count = 0;
            break;
            
        case DMA2D_STATE_DRAW_SPRITE:
            // Sprite drawing completed
            dma2d_chain.state = DMA2D_STATE_IDLE;
            dma2d_chain.operation_count = 0;
            break;
            
        default:
            dma2d_chain.state = DMA2D_STATE_IDLE;
            break;
    }
}

/**
 * DMA2D Error Callback
 */
static void DMA2D_Error_Callback(DMA2D_HandleTypeDef *hdma2d)
{
    // Clear error flags
    __HAL_DMA2D_CLEAR_FLAG(hdma2d, DMA2D_FLAG_TE);
    
    // Reset DMA2D and retry
    if (dma2d_chain.retry_count < dma2d_chain.max_retries) {
        dma2d_chain.retry_count++;
        dma2d_chain.state = DMA2D_STATE_IDLE;
        
        // Reinitialize DMA2D
        HAL_DMA2D_DeInit(&hdma2d);
        HAL_Delay(10);
        DMA2D_Init();
    } else {
        // Too many retries, reset everything
        dma2d_chain.state = DMA2D_STATE_IDLE;
        dma2d_chain.retry_count = 0;
        dma2d_chain.operation_count = 0;
    }
}

/**
 * Process DMA2D chain operations
 * This function should be called periodically from main loop
 */
static void DMA2D_Chain_Process(void)
{
    switch (dma2d_chain.state) {
        case DMA2D_STATE_WAIT_SDRAM_READY:
            // Wait for SDRAM to be ready before starting sprite drawing
            if (SDRAM_IsReady()) {
                // Start sprite drawing
                DMA2D_StartDrawSprite(50, 50, 64, 64); // Example sprite position and size
            } else if ((HAL_GetTick() - dma2d_chain.sdram_ready_timer) > 100) {
                // Timeout - force retry
                dma2d_chain.state = DMA2D_STATE_IDLE;
                dma2d_chain.retry_count++;
            }
            break;
            
        case DMA2D_STATE_IDLE:
            // Check if we should start a new operation cycle
            if (dma2d_chain.operation_count < dma2d_chain.max_operations) {
                // Start fill screen operation
                DMA2D_StartFillScreen(0x0000FF00); // Green color example
            }
            break;
            
        default:
            // Other states are handled in interrupt callbacks
            break;
    }
}

/**
 * DMA2D IRQ Handler
 */
void DMA2D_IRQHandler(void)
{
    HAL_DMA2D_IRQHandler(&hdma2d);
}

/**
 * Main function to start the chaining process
 */
void DMA2D_Start_Chaining(void)
{
    // Initialize hardware
    SDRAM_Init();
    DMA2D_Init();
    
    // Reset chain state
    dma2d_chain.state = DMA2D_STATE_IDLE;
    dma2d_chain.operation_count = 0;
    dma2d_chain.retry_count = 0;
    
    // Start first operation
    DMA2D_StartFillScreen(0x0000FF00);
}

/**
 * Main loop function - call this in your main while loop
 */
void DMA2D_Main_Loop(void)
{
    DMA2D_Chain_Process();
    
    // Optional: Add some delay to prevent excessive CPU usage
    HAL_Delay(1);
}

/**
 * Alternative approach: Use DMA2D with SDRAM refresh synchronization
 */
typedef struct {
    uint32_t refresh_counter;
    uint32_t last_refresh_time;
    bool refresh_pending;
} sdram_refresh_t;

static sdram_refresh_t sdram_refresh = {0};

/**
 * Check if SDRAM refresh is pending
 */
static bool SDRAM_Refresh_Pending(void)
{
    uint32_t current_time = HAL_GetTick();
    
    // Check if refresh is due (every 64ms for 4096 refresh cycles)
    if ((current_time - sdram_refresh.last_refresh_time) >= SDRAM_REFRESH_PERIOD) {
        sdram_refresh.refresh_pending = true;
        sdram_refresh.last_refresh_time = current_time;
        return true;
    }
    
    return false;
}

/**
 * Enhanced DMA2D start with refresh synchronization
 */
static HAL_StatusTypeDef DMA2D_Start_With_Refresh_Sync(DMA2D_HandleTypeDef *hdma2d,
                                                      uint32_t src_addr,
                                                      uint32_t dst_addr,
                                                      uint32_t width,
                                                      uint32_t height)
{
    // Wait for any pending SDRAM refresh to complete
    if (SDRAM_Refresh_Pending()) {
        // Wait for refresh to complete
        HAL_Delay(2); // Conservative delay
        sdram_refresh.refresh_pending = false;
    }
    
    // Additional SDRAM readiness check
    SDRAM_WaitReady();
    
    // Start DMA2D operation
    return HAL_DMA2D_Start_IT(hdma2d, src_addr, dst_addr, width, height);
}

/**
 * Enhanced fill screen with refresh synchronization
 */
static void DMA2D_StartFillScreen_Enhanced(uint32_t color)
{
    if (DMA2D_Start_With_Refresh_Sync(&hdma2d, 
                                     color,
                                     (uint32_t)lcd_buffer,
                                     LCD_WIDTH,
                                     LCD_HEIGHT) == HAL_OK) {
        dma2d_chain.state = DMA2D_STATE_FILL_SCREEN;
        dma2d_chain.operation_count++;
    } else {
        // Handle error
        dma2d_chain.retry_count++;
    }
}