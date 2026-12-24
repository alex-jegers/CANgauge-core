/**
 * @file stm32_qspi.h
 * @brief Low level control of QSPI peripheral.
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

/**********     TYPEDEFS         **********/
typedef enum
{
	QSPI_KERNEL_CLK_HCLK,
	QSPI_KERNEL_CLK_PLL1Q,
	QSPI_KERNEL_CLK_PLL2R,
	QSPI_KERNEL_CLK_PER_CK,
}qspi_kernel_clk_t;
/**********     DEFINES      **********/

/**********     GLOBAL VARIABLE DECLRATIONS     **********/

/**********		GLOBAL FUNCTION DECLRATIONS		**********/
/**
 * @brief Inits the bus clock (AHB3) and kernel clock.
 * @param clk_src The source of the kernel clock.
 */
void qspi_init_clk(qspi_kernel_clk_t clk_src);

/**
 * @brief set the prescaler to apply to the kernel clock.
 * @param div How much to divide the kernel clock frequency by.
 */
void qspi_set_clk_prescaler(uint8_t div);


#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif  //_STM32_QSPI_H_
