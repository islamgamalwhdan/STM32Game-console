/**
 * DMA2D SDRAM Chaining Configuration File
 * 
 * This file contains all configurable parameters for the DMA2D chaining solution.
 * Adjust these values based on your specific hardware and timing requirements.
 */

#ifndef DMA2D_CONFIG_H
#define DMA2D_CONFIG_H

// ============================================================================
// SYSTEM CONFIGURATION
// ============================================================================

// Hardware configuration
#define SYSTEM_CPU_FREQ_MHZ        180
#define SYSTEM_SDRAM_FREQ_MHZ      90
#define SYSTEM_LTDC_FREQ_MHZ       3

// LCD configuration
#define LCD_WIDTH                   240
#define LCD_HEIGHT                  320
#define LCD_COLOR_DEPTH             16  // RGB565
#define LCD_BUFFER_SIZE             (LCD_WIDTH * LCD_HEIGHT * 2)

// Memory addresses (adjust for your system)
#define SDRAM_BASE_ADDRESS          0xC0000000
#define LCD_BUFFER_ADDRESS          SDRAM_BASE_ADDRESS
#define SPRITE_DATA_ADDRESS         (SDRAM_BASE_ADDRESS + 0x100000)  // 1MB offset

// ============================================================================
// TIMING CONFIGURATION
// ============================================================================

// SDRAM timing parameters
#define SDRAM_REFRESH_CYCLES        4096
#define SDRAM_REFRESH_PERIOD_MS     64   // 64ms for 4096 refresh cycles
#define SDRAM_READY_DELAY_US        50   // Conservative delay for SDRAM readiness
#define SDRAM_READY_DELAY_MS        1    // Minimum delay between operations

// DMA2D timing parameters
#define DMA2D_TIMEOUT_MS            1000 // Timeout for DMA2D operations
#define DMA2D_MIN_DELAY_MS          1    // Minimum delay between DMA2D operations
#define DMA2D_RETRY_DELAY_MS        10   // Delay before retry after error

// ============================================================================
// OPERATION CONFIGURATION
// ============================================================================

// Operation limits
#define MAX_OPERATIONS_PER_CYCLE    10   // Maximum operations before reset
#define MAX_RETRY_COUNT             3    // Maximum retry attempts
#define MAX_TIMEOUT_COUNT           5    // Maximum timeout occurrences

// Operation priorities
#define DMA2D_IRQ_PRIORITY          5    // DMA2D interrupt priority (0-15)
#define DMA2D_IRQ_SUBPRIORITY       0    // DMA2D interrupt subpriority

// ============================================================================
// DEBUG AND MONITORING
// ============================================================================

// Debug options
#define DEBUG_ENABLED               1    // Enable debug output
#define DEBUG_PRINT_INTERVAL        100  // Print debug info every N operations
#define DEBUG_ERROR_PRINT           1    // Print error messages

// Performance monitoring
#define PERFORMANCE_MONITOR_ENABLED 1    // Enable performance monitoring
#define PERFORMANCE_PRINT_INTERVAL  60   // Print performance stats every N frames

// ============================================================================
// ADVANCED CONFIGURATION
// ============================================================================

// SDRAM refresh synchronization
#define SDRAM_REFRESH_SYNC_ENABLED  1    // Enable refresh synchronization
#define SDRAM_REFRESH_WAIT_MS       2    // Wait time for refresh completion

// Error recovery
#define ERROR_RECOVERY_ENABLED      1    // Enable automatic error recovery
#define ERROR_RECOVERY_DELAY_MS     100  // Delay before recovery attempt

// Memory management
#define MEMORY_ALIGNMENT            32   // Memory alignment requirement
#define CACHE_ENABLED               1    // Enable cache if available

// ============================================================================
// FEATURE FLAGS
// ============================================================================

// Enable/disable features
#define FEATURE_CUSTOM_OPERATIONS   1    // Enable custom fill/sprite operations
#define FEATURE_ERROR_CALLBACKS     1    // Enable error callback functions
#define FEATURE_PERFORMANCE_MONITOR 1    // Enable performance monitoring
#define FEATURE_SDRAM_REFRESH_SYNC  1    // Enable SDRAM refresh synchronization
#define FEATURE_RETRY_MECHANISM     1    // Enable retry mechanism
#define FEATURE_TIMEOUT_HANDLING    1    // Enable timeout handling

// ============================================================================
// COLOR DEFINITIONS (RGB565)
// ============================================================================

#define COLOR_RED                   0xF800
#define COLOR_GREEN                 0x07E0
#define COLOR_BLUE                  0x001F
#define COLOR_WHITE                 0xFFFF
#define COLOR_BLACK                 0x0000
#define COLOR_YELLOW                0xFFE0
#define COLOR_CYAN                  0x07FF
#define COLOR_MAGENTA               0xF81F
#define COLOR_GRAY                  0x8410
#define COLOR_DARK_GRAY             0x4208
#define COLOR_LIGHT_GRAY            0xC618

// ============================================================================
// VALIDATION MACROS
// ============================================================================

// Validate configuration
#if (SDRAM_READY_DELAY_MS < 1)
#error "SDRAM_READY_DELAY_MS must be at least 1ms"
#endif

#if (DMA2D_TIMEOUT_MS < 100)
#error "DMA2D_TIMEOUT_MS must be at least 100ms"
#endif

#if (MAX_RETRY_COUNT < 1)
#error "MAX_RETRY_COUNT must be at least 1"
#endif

#if (DMA2D_IRQ_PRIORITY > 15)
#error "DMA2D_IRQ_PRIORITY must be between 0 and 15"
#endif

// ============================================================================
// COMPUTED VALUES
// ============================================================================

// Calculate derived values
#define SDRAM_REFRESH_RATE_HZ       (1000 / SDRAM_REFRESH_PERIOD_MS)
#define DMA2D_MAX_BYTES_PER_OP      (LCD_WIDTH * LCD_HEIGHT * 2)
#define SDRAM_ACCESS_TIME_NS        (1000000000 / SYSTEM_SDRAM_FREQ_MHZ)

// ============================================================================
// CONDITIONAL COMPILATION
// ============================================================================

#ifdef DEBUG_ENABLED
    #define DEBUG_PRINT(fmt, ...) printf("[DMA2D] " fmt "\n", ##__VA_ARGS__)
    #define DEBUG_ERROR(fmt, ...) printf("[DMA2D ERROR] " fmt "\n", ##__VA_ARGS__)
#else
    #define DEBUG_PRINT(fmt, ...)
    #define DEBUG_ERROR(fmt, ...)
#endif

#ifdef PERFORMANCE_MONITOR_ENABLED
    #define PERF_PRINT(fmt, ...) printf("[PERF] " fmt "\n", ##__VA_ARGS__)
#else
    #define PERF_PRINT(fmt, ...)
#endif

// ============================================================================
// CONFIGURATION PRESETS
// ============================================================================

// Conservative timing (more reliable, slower)
#define CONFIG_CONSERVATIVE_TIMING  0

// Aggressive timing (faster, may need tuning)
#define CONFIG_AGGRESSIVE_TIMING    0

// Balanced timing (default)
#define CONFIG_BALANCED_TIMING      1

// Apply preset configurations
#if CONFIG_CONSERVATIVE_TIMING
    #undef SDRAM_READY_DELAY_MS
    #define SDRAM_READY_DELAY_MS    5
    #undef DMA2D_MIN_DELAY_MS
    #define DMA2D_MIN_DELAY_MS      2
    #undef MAX_OPERATIONS_PER_CYCLE
    #define MAX_OPERATIONS_PER_CYCLE 5
#endif

#if CONFIG_AGGRESSIVE_TIMING
    #undef SDRAM_READY_DELAY_MS
    #define SDRAM_READY_DELAY_MS    0
    #undef DMA2D_MIN_DELAY_MS
    #define DMA2D_MIN_DELAY_MS      0
    #undef MAX_OPERATIONS_PER_CYCLE
    #define MAX_OPERATIONS_PER_CYCLE 20
#endif

#endif // DMA2D_CONFIG_H