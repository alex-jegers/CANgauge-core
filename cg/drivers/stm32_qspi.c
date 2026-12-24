/**********     INCLUDES        **********/
#include "stm32_qspi.h"
/**********     TYPEDEFS         **********/

/**********		DEFINES		**********/

/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/

/**********		STATIC FUNCTION DECLRATIONS		**********/

/**********		STATIC FUNCTION DEFINITIONS		**********/

/**********		GLOBAL FUNCTION DEFINITIONS		**********/
void qspi_init_clk(qspi_kernel_clk_t clk_src)
{
	RCC->D1CCIPR &= ~(RCC_D1CCIPR_QSPISEL_Msk);				//Clear the bits.
	RCC->D1CCIPR |= clk_src << RCC_D1CCIPR_QSPISEL_Pos;		//Set the bits.
	RCC->AHB3ENR |= RCC_AHB3ENR_QSPIEN;						//Enable the bus clock.
}

void qspi_set_clk_prescaler(uint8_t div)
{
	div--;
	QUADSPI->CR = div << 24;
}
