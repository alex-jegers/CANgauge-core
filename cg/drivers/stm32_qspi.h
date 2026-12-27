/**
 * @file stm32_qspi.h
 * @brief Low level control of QSPI peripheral.
 * The hold pin is used to pause serial communication without resetting the clocking sequence
 * and is active low. The hold/reset bit can be configured for the hold pin to behave as a HW
 * reset pin.
 * WP is active low and is used to write protect the banks specified by the block protect bits.
 * The QSPI command sequence can include 5 phases: instruction, address, alternate byte, dummy,
 * and data. Any of these can be configured to be skipped per stm32 RM but at least one other
 * than the dummy cycle must be present.
 * 
 */
#ifndef _STM32_QSPI_H_
#define _STM32_QSPI_H_

#ifdef __cplusplus
extern "C" {
#endif

/**********     INCLUDES        **********/
#include "stm32h745xx.h"
#include <stddef.h>
#include <stdbool.h>

/**********     TYPEDEFS         **********/
typedef enum
{
	QSPI_KERNEL_CLK_HCLK,
	QSPI_KERNEL_CLK_PLL1Q,
	QSPI_KERNEL_CLK_PLL2R,
	QSPI_KERNEL_CLK_PER_CK,
}qspi_kernel_clk_t;

typedef enum
{
	QSPI_FUNCTIONAL_MODE_INDIRECT_WRITE = 0,	
	QSPI_FUNCTIONAL_MODE_INDIRECT_READ,
	QSPI_FUNCTIONAL_MODE_AUTO_STS_POLLING,
	QSPI_FUNCTIONAL_MODE_MEMORY_MAPPED,
}qspi_functional_mode_t;
/**********     DEFINES      **********/
/**
 * @brief Enables the QSPI peripheral.
 */
#define qspi_enable()		QUADSPI->CR |= QUADSPI_CR_EN

/**
 * @brief Disables the QSPI peripheral. 
 */
#define qspi_disable()		QUADSPI->CR &= ~QUADSPI_CR_EN
/**********     GLOBAL VARIABLE DECLRATIONS     **********/

/**********		GLOBAL FUNCTION DECLRATIONS		**********/
/**
 * @brief Inits the bus clock (AHB3) and kernel clock.
 * @param clk_src The source of the kernel clock.
 */
void qspi_init_clk(qspi_kernel_clk_t clk_src);

/**
 * @brief Initializes the IO according the the #defines in the .c file.
 * Makes WP and HOLD normal IO outputs and disables write protection and hold.
 */
void qspi_init_io_normal();

/**
 * @brief set the prescaler to apply to the kernel clock.
 * @param div How much to divide the kernel clock frequency by.
 */
void qspi_set_clk_prescaler(uint8_t div);

/**
 * @brief Sets the QSPI mode to either indirect, auto, or memory mapped.
 * Before the mode bit can be set the busy flag must not be set, this function
 * will wait for busy to clear and return false if it times out waiting for
 * busy to clear.
 * @param mode 
 * @return true The mode was set.
 * @return false Timed out waiting for the busy flag to clear.
 */
bool qspi_set_mode(qspi_functional_mode_t mode);

/**
 * @brief Reads the flash JEDEC code: 
 * 
 * @return uint32_t 
 */
uint32_t qspi_read_jedec_code();

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_STM32_QSPI_H_
