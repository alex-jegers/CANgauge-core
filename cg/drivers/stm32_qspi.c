/**********     INCLUDES        **********/
#include "stm32_qspi.h"
#include "drivers.h"
/**********     TYPEDEFS         **********/
typedef enum
{
	QSPI_MODE_NONE,
	QSPI_MODE_SINGLE,
	QSPI_MODE_DUAL,
	QSPI_MODE_QUAD,
}qspi_mode_t;

typedef enum
{
	QSPI_ADDRESS_SIZE_8,
	QSPI_ADDRESS_SIZE_16,
	QSPI_ADDRESS_SIZE_24,
	QSPI_ADDRESS_SIZE_32,
}qspi_address_size_t;

/**********		DEFINES		**********/
#define QSPI_CS_PORT		GPIOB
#define QSPI_CS_PIN			GPIO_PIN10_Msk
#define QSPI_SCK_PORT		GPIOB
#define QSPI_SCK_PIN		GPIO_PIN2_Msk
#define QSPI_SI_PORT		GPIOF//IO0
#define QSPI_SI_PIN			GPIO_PIN9_Msk
#define QSPI_SO_PORT		GPIOF//IO1
#define QSPI_SO_PIN			GPIO_PIN8_Msk
#define QSPI_WP_PORT		GPIOF//IO2
#define QSPI_WP_PIN			GPIO_PIN7_Msk
#define QSPI_HOLD_PORT		GPIOF//IO3
#define QSPI_HOLD_PIN		GPIO_PIN6_Msk

#define INST_WE					0x06
#define INST_NORMAL_READ		0x03
#define INST_READ_JEDEC_CODE 	0x9F

#define prv_get_sts_busy()				(QUADSPI->SR & QUADSPI_SR_BUSY)
#define prv_get_sts_tcf()				(QUADSPI->SR & QUADSPI_SR_TCF)

#define prv_set_hold()					io_pin_out_clr(QSPI_HOLD_PORT, QSPI_HOLD_PIN)		//Hold is active low, this enables the hold by pulling the IO pin low.
#define prv_set_wp()					io_pin_out_clr(QSPI_WP_PORT, QSPI_WP_PIN)

/**
 * @brief Set the data length of a transmission. Can not be written when the 
 * busy status flag is set. 
 */
#define prv_set_data_length(len)		QUADSPI->DLR = len - 1


#define prv_clr_hold()					io_pin_out_set(QSPI_HOLD_PORT, QSPI_HOLD_PIN)		//Hold is active low, this disables the hold by pulling the IO pin high.
#define prv_clr_wp()					io_pin_out_set(QSPI_WP_PORT, QSPI_WP_PIN)
#define prv_clr_sts_tcf()				(QUADSPI->FCR |= QUADSPI_FCR_CTCF)
/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/

/**********		STATIC FUNCTION DECLRATIONS		**********/
void prv_set_instruction_mode(qspi_mode_t mode);
void prv_set_functional_mode(qspi_functional_mode_t mode);
void prv_set_instruction(uint8_t inst);
void prv_set_address_size(qspi_address_size_t size);
void prv_set_address_mode(qspi_mode_t mode);
void prv_set_dummy_cycles(uint8_t cycles);
void prv_set_alternate_byte_mode(qspi_mode_t mode);
void prv_set_data_mode(qspi_mode_t mode);

qspi_functional_mode_t prv_get_functional_mode();		

/**********		STATIC FUNCTION DEFINITIONS		**********/
void prv_set_instruction_mode(qspi_mode_t mode)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_IMODE_Msk);
	QUADSPI->CCR |= mode << QUADSPI_CCR_IMODE_Pos;
}

void prv_set_functional_mode(qspi_functional_mode_t mode)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_FMODE_Msk);
	QUADSPI->CCR |= mode << QUADSPI_CCR_FMODE_Pos;
}

void prv_set_instruction(uint8_t inst)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_INSTRUCTION_Msk);
	if (inst > 0xFF) inst = 0xFF;
	QUADSPI->CCR |= inst << QUADSPI_CCR_INSTRUCTION_Pos;
}

void prv_set_address_size(qspi_address_size_t size)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_ADSIZE_Msk);
	QUADSPI->CCR |= size << QUADSPI_CCR_ADSIZE_Pos;
}

void prv_set_address_mode(qspi_mode_t mode)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_ADMODE_Msk);
	QUADSPI->CCR |= mode << QUADSPI_CCR_ADMODE_Pos;
}

void prv_set_dummy_cycles(uint8_t cycles)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_DCYC_Msk);
	if (cycles > 31) cycles = 31;
	QUADSPI->CCR |= cycles << QUADSPI_CCR_DCYC_Pos;
}

void prv_set_alternate_byte_mode(qspi_mode_t mode)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_ABMODE_Msk);
	QUADSPI->CCR |= mode << QUADSPI_CCR_ABMODE_Pos;
}

void prv_set_data_mode(qspi_mode_t mode)
{
	QUADSPI->CCR &= ~(QUADSPI_CCR_DMODE_Msk);
	QUADSPI->CCR |= mode << QUADSPI_CCR_DMODE_Pos;
}

qspi_functional_mode_t prv_get_functional_mode()
{
	return (QUADSPI->CCR >> QUADSPI_CCR_FMODE_Pos) & 0x3;
}

/**********		GLOBAL FUNCTION DEFINITIONS		**********/
void qspi_init_clk(qspi_kernel_clk_t clk_src)
{
	RCC->D1CCIPR &= ~(RCC_D1CCIPR_QSPISEL_Msk);				//Clear the bits.
	RCC->D1CCIPR |= clk_src << RCC_D1CCIPR_QSPISEL_Pos;		//Set the bits.
	RCC->AHB3ENR |= RCC_AHB3ENR_QSPIEN;						//Enable the bus clock.
}

void qspi_init_io_normal()
{
	io_set_pin_mux(QSPI_CS_PORT, QSPI_CS_PIN, GPIO_AFR_AF9);
	io_set_pin_mux(QSPI_SCK_PORT, QSPI_SCK_PIN, GPIO_AFR_AF9);
	io_set_pin_mux(QSPI_SI_PORT, QSPI_SI_PIN, GPIO_AFR_AF10);
	io_set_pin_mux(QSPI_SO_PORT, QSPI_SO_PIN, GPIO_AFR_AF10);
	io_set_pin_dir_out(QSPI_WP_PORT, QSPI_WP_PIN);
	io_set_pin_dir_out(QSPI_HOLD_PORT, QSPI_HOLD_PIN);
	prv_clr_hold();
	prv_clr_wp();
}

void qspi_set_clk_prescaler(uint8_t div)
{
	div--;
	if (div > 255) { div = 255; }
	QUADSPI->CR = div << 24;
}

bool qspi_set_mode(qspi_functional_mode_t mode)
{
	uint32_t counter = 0;
	while (prv_get_sts_busy())
	{
		counter++;
		if (counter > 0xFFFF){ return false; }
	}
	prv_set_functional_mode(mode);
	return true;
}

uint32_t qspi_read_device_mfg_id()
{
	/**
	 * One instruction, read three data bytes.
	 */
	prv_clr_sts_tcf();
	prv_set_functional_mode(QSPI_FUNCTIONAL_MODE_INDIRECT_READ);
	prv_set_instruction_mode(QSPI_MODE_SINGLE);
	prv_set_address_mode(QSPI_MODE_NONE);
	prv_set_data_mode(QSPI_MODE_SINGLE);
	prv_set_alternate_byte_mode(QSPI_MODE_NONE);
	
	prv_set_dummy_cycles(0);

	prv_set_data_length(3);

	prv_set_instruction(0x9F);

	while (!prv_get_sts_tcf());
	return QUADSPI->DR;
}
