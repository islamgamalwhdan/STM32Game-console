/**
 * Example main file demonstrating DMA2D SDRAM chaining
 * 
 * This example shows how to integrate the DMA2D chaining solution
 * into your STM32F429I-DISCO application.
 */

#include "main.h"
#include "dma2d_sdram_chaining.h"
#include "stm32f4xx_hal.h"
#include <stdio.h>

// External variables
extern DMA2D_HandleTypeDef hdma2d;
extern LTDC_HandleTypeDef hltdc;

// Global variables
static uint32_t frame_counter = 0;
static bool animation_running = false;

// Callback functions
static void On_Operation_Complete(void)
{
    frame_counter++;
    
    // Optional: Add your custom logic here
    // For example, update animation state, check for user input, etc.
    
    if (frame_counter % 100 == 0) {
        // Print status every 100 frames
        printf("DMA2D: Completed %lu operations, %lu retries\n", 
               DMA2D_Get_Operation_Count(), 
               DMA2D_Get_Retry_Count());
    }
}

static void On_Error(dma2d_error_t error)
{
    printf("DMA2D Error: %s\n", DMA2D_Get_Error_String(error));
    
    // Handle specific errors
    switch (error) {
        case DMA2D_ERROR_SDRAM_NOT_READY:
            // SDRAM timing issue - could reduce frequency or add delays
            printf("SDRAM not ready - consider adjusting timing\n");
            break;
            
        case DMA2D_ERROR_MAX_RETRIES_EXCEEDED:
            // Too many retries - reset the system
            printf("Max retries exceeded - resetting DMA2D\n");
            DMA2D_Stop_Chaining();
            HAL_Delay(100);
            DMA2D_Start_Chaining();
            break;
            
        default:
            break;
    }
}

/**
 * System Clock Configuration
 */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    // Configure the main internal regulator output voltage
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    // Initializes the RCC Oscillators according to the specified parameters
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 8;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 7;
    
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    // Initializes the CPU, AHB and APB buses clocks
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
        Error_Handler();
    }
}

/**
 * Initialize SDRAM
 */
static void SDRAM_Init(void)
{
    // SDRAM initialization for STM32F429I-DISCO
    // This is a simplified example - you should use your actual SDRAM init code
    
    // Enable FMC clock
    __HAL_RCC_FMC_CLK_ENABLE();
    
    // Configure SDRAM for 90MHz operation
    // Your actual SDRAM initialization code goes here
    
    printf("SDRAM initialized at 90MHz\n");
}

/**
 * Initialize LTDC for LCD
 */
static void LTDC_Init(void)
{
    // LTDC initialization for 240x320 RGB565 LCD
    // This is a simplified example - you should use your actual LTDC init code
    
    // Enable LTDC clock
    __HAL_RCC_LTDC_CLK_ENABLE();
    
    // Configure LTDC for 3MHz pixel clock
    // Your actual LTDC initialization code goes here
    
    printf("LTDC initialized at 3MHz\n");
}

/**
 * Initialize GPIO for user interface
 */
static void GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // Enable GPIO clocks
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();

    // Configure user button (PA0 on STM32F429I-DISCO)
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // Enable EXTI interrupt
    HAL_NVIC_SetPriority(EXTI0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(EXTI0_IRQn);
}

/**
 * EXTI0 interrupt handler for user button
 */
void EXTI0_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

/**
 * GPIO callback for button press
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0) {
        // Toggle animation
        animation_running = !animation_running;
        
        if (animation_running) {
            printf("Animation started\n");
            DMA2D_Start_Chaining();
        } else {
            printf("Animation stopped\n");
            DMA2D_Stop_Chaining();
        }
    }
}

/**
 * Main function
 */
int main(void)
{
    // HAL initialization
    HAL_Init();
    
    // Configure system clock
    SystemClock_Config();
    
    // Initialize peripherals
    GPIO_Init();
    SDRAM_Init();
    LTDC_Init();
    
    // Configure DMA2D chaining
    DMA2D_Set_Max_Operations(5);  // Limit to 5 operations per cycle
    DMA2D_Set_Max_Retries(3);     // Allow 3 retries on failure
    DMA2D_Set_SDRAM_Ready_Delay(2); // 2ms delay for SDRAM readiness
    
    // Set callback functions
    DMA2D_Set_Operation_Complete_Callback(On_Operation_Complete);
    DMA2D_Set_Error_Callback(On_Error);
    
    printf("STM32F429I-DISCO DMA2D SDRAM Chaining Demo\n");
    printf("Press user button to start/stop animation\n");
    printf("CPU: 180MHz, SDRAM: 90MHz, LTDC: 3MHz\n");
    
    // Main loop
    while (1) {
        // Process DMA2D operations
        DMA2D_Main_Loop();
        
        // Add your other application logic here
        // For example: handle user input, update game state, etc.
        
        // Optional: Add a small delay to prevent excessive CPU usage
        HAL_Delay(1);
    }
}

/**
 * Error handler
 */
void Error_Handler(void)
{
    printf("Error occurred!\n");
    while (1) {
        // Error handling - could blink LED, reset system, etc.
        HAL_Delay(1000);
    }
}

/**
 * Example of advanced usage with custom operations
 */
void Advanced_Usage_Example(void)
{
    // Example 1: Custom fill operation
    DMA2D_Start_Custom_Fill(COLOR_RED, 0, 0, 100, 100);  // Fill red square
    
    // Example 2: Custom sprite drawing
    uint32_t sprite_addr = 0xC0200000;  // Sprite data in SDRAM
    DMA2D_Start_Custom_Sprite(sprite_addr, 50, 50, 64, 64);
    
    // Example 3: Chain multiple operations
    // This would be handled automatically by the chaining system
    // Just call the start functions and let the interrupt system handle the rest
}

/**
 * Performance monitoring example
 */
void Performance_Monitor(void)
{
    static uint32_t last_frame_time = 0;
    uint32_t current_time = HAL_GetTick();
    
    if (frame_counter % 60 == 0) {  // Every 60 frames
        uint32_t frame_time = current_time - last_frame_time;
        float fps = 60.0f / (frame_time / 1000.0f);
        
        printf("Performance: %.1f FPS, %lu operations, %lu retries\n", 
               fps, DMA2D_Get_Operation_Count(), DMA2D_Get_Retry_Count());
        
        last_frame_time = current_time;
    }
}