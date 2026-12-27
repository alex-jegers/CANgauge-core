/**********     INCLUDES        **********/
#include "stm32_qspi.h"
#include "drivers.h"
#include "cangauge.h"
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
}qspi_size_t;

/**********		DEFINES		**********/
#define QUADSPI_CCR_FRCM_Msk	(1 << 29)

#define QSPI_CS_PORT		GPIOB
#define QSPI_CS_PIN			GPIO_PIN10_Msk
#define QSPI_SCK_PORT		GPIOB
#define QSPI_SCK_PIN		GPIO_PIN2_Msk
#define QSPI_SI_PORT		GPIOF//IO0
#define QSPI_SI_PIN			GPIO_PIN8_Msk
#define QSPI_SO_PORT		GPIOF//IO1
#define QSPI_SO_PIN			GPIO_PIN9_Msk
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
#define prv_set_data_length(len)		QUADSPI->DLR = ((len) - 1)


#define prv_clr_hold()					io_pin_out_set(QSPI_HOLD_PORT, QSPI_HOLD_PIN)		//Hold is active low, this disables the hold by pulling the IO pin high.
#define prv_clr_wp()					io_pin_out_set(QSPI_WP_PORT, QSPI_WP_PIN)
#define prv_clr_sts_tcf()				(QUADSPI->FCR = QUADSPI_FCR_CTCF)
/**********		EXTERNAL VARIABLE DEFINITIONS		**********/

/**********		STATIC VARIABLES		**********/
static uint32_t prv_ccr_reg = 0;		//Hold the values of the CCR register before writing to it atomically.
/**********		STATIC FUNCTION DECLRATIONS		**********/
static void prv_ccr_clear();

static void prv_set_ccr_instruction(uint8_t inst);
static void prv_set_ccr_instruction_mode(qspi_mode_t mode);
static void prv_set_ccr_address_mode(qspi_mode_t mode);
static void prv_set_ccr_address_size(qspi_size_t size);
static void prv_set_ccr_alternate_byte_mode(qspi_mode_t mode);
static void prv_set_ccr_alternate_byte_size(qspi_size_t size);
static void prv_set_ccr_dummy_cycles(uint8_t cycles);
static void prv_set_ccr_data_mode(qspi_mode_t mode);
static void prv_set_ccr_functional_mode(qspi_functional_mode_t mode);
static void prv_set_ccr_instruction_once(bool val);
static void prv_set_ccr_free_running_clk(bool val);
static void prv_set_ccr_ddr_hold(bool val);
static void prv_set_ccr_ddr_mode(bool val);

qspi_functional_mode_t prv_get_functional_mode();		


/**********		STATIC FUNCTION DEFINITIONS		**********/
static void prv_ccr_clear()
{
	prv_ccr_reg = 0;
	QUADSPI->CCR = 0;
	if (prv_get_sts_busy())
	{
		qspi_disable();
		qspi_enable();
	}
}

static void prv_set_ccr_instruction(uint8_t inst)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_INSTRUCTION_Msk);
	if (inst > 0xFF) inst = 0xFF;
	prv_ccr_reg |= inst << QUADSPI_CCR_INSTRUCTION_Pos;
}

static void prv_set_ccr_instruction_mode(qspi_mode_t mode)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_IMODE_Msk);
	prv_ccr_reg |= mode << QUADSPI_CCR_IMODE_Pos;
}

static void prv_set_ccr_address_mode(qspi_mode_t mode)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_ADMODE_Msk);
	prv_ccr_reg |= mode << QUADSPI_CCR_ADMODE_Pos;
}

static void prv_set_ccr_address_size(qspi_size_t size)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_ADSIZE_Msk);
	prv_ccr_reg |= size << QUADSPI_CCR_ADSIZE_Pos;
}

static void prv_set_ccr_alternate_byte_mode(qspi_mode_t mode)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_ABMODE_Msk);
	prv_ccr_reg |= mode << QUADSPI_CCR_ABMODE_Pos;
}

static void prv_set_ccr_alternate_byte_size(qspi_size_t size)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_ABSIZE_Msk);
	prv_ccr_reg |= size << QUADSPI_CCR_ABSIZE_Pos;
}

static void prv_set_ccr_dummy_cycles(uint8_t cycles)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_DCYC_Msk);
	if (cycles > 31) cycles = 31;
	prv_ccr_reg |= cycles << QUADSPI_CCR_DCYC_Pos;
}

static void prv_set_ccr_data_mode(qspi_mode_t mode)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_DMODE_Msk);
	prv_ccr_reg |= mode << QUADSPI_CCR_DMODE_Pos;
}

static void prv_set_ccr_functional_mode(qspi_functional_mode_t mode)
{
	prv_ccr_reg |= mode << QUADSPI_CCR_FMODE_Pos;
}

static void prv_set_ccr_instruction_once(bool val)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_SIOO);
	if (val == true) { prv_ccr_reg |= QUADSPI_CCR_SIOO; }
}

static void prv_set_ccr_free_running_clk(bool val)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_FRCM_Msk);
	if (val == true)
	{
		prv_ccr_reg |= QUADSPI_CCR_FRCM_Msk;
	}
}

static void prv_set_ccr_ddr_hold(bool val)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_DHHC);
	if (val == true)
	{
		prv_ccr_reg |= QUADSPI_CCR_DHHC;
	}
}

static void prv_set_ccr_ddr_mode(bool val)
{
	prv_ccr_reg &= ~(QUADSPI_CCR_DDRM);
	if (val == true)
	{
		prv_ccr_reg |= QUADSPI_CCR_DDRM;
	}
}

static void prv_set_ccr_reg()
{
	QUADSPI->CCR = prv_ccr_reg;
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
	prv_set_ccr_functional_mode(mode);
	return true;
}

uint32_t qspi_read_jedec_code()
{
	/**
	 * One instruction, read three data bytes.
	 */
	prv_clr_sts_tcf();
	//prv_set_data_length(0);
	prv_ccr_clear();

	prv_set_ccr_ddr_mode(false);
	prv_set_ccr_ddr_hold(false);
	prv_set_ccr_free_running_clk(false);
	prv_set_ccr_instruction_once(false);
	prv_set_ccr_functional_mode(QSPI_FUNCTIONAL_MODE_INDIRECT_READ);
	prv_set_ccr_data_mode(QSPI_MODE_NONE);
	prv_set_ccr_dummy_cycles(0);
	prv_set_ccr_alternate_byte_size(QSPI_ADDRESS_SIZE_8);
	prv_set_ccr_alternate_byte_mode(QSPI_MODE_NONE);
	prv_set_ccr_address_size(QSPI_ADDRESS_SIZE_8);
	prv_set_ccr_address_mode(QSPI_MODE_NONE);
	prv_set_ccr_instruction_mode(QSPI_MODE_SINGLE);
	prv_set_ccr_instruction(INST_READ_JEDEC_CODE);
	
	prv_set_ccr_reg();

	while (!prv_get_sts_tcf());
	return QUADSPI->DR;
}
