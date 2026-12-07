/*
 * xip.cpp
 *
 *  Created on: 3 dic 2026
 *      Author: feder
 */
// Project
#include "bootloader.h"
// C++
// PICO
#include <hardware/structs/xip_ctrl.h>
#include <hardware/structs/ssi.h>

namespace ssi
{

BOOT_FUNC_INLINE void write(uint32_t d)
{
	ssi_hw->dr0 = d;
}

BOOT_FUNC_INLINE uint32_t read()
{
	return ssi_hw->dr0;
}

BOOT_FUNC_INLINE bool is_busy()
{
	return ssi_hw->sr & SSI_SR_BUSY_BITS;
}

BOOT_FUNC_INLINE bool is_txfifo_empty()
{
	return ssi_hw->sr & SSI_SR_TFE_BITS;
}

/*
 * Setup the SSI as standard SPI.
 */
BOOT_FUNC void setup_spi()
{
	ssi_hw->ssienr = 0;

	ssi_hw->baudr = 4;

	ssi_hw->ctrlr0 =
			(0 << SSI_CTRLR0_SCPH_LSB) | (0 << SSI_CTRLR0_SCPOL_LSB) |	// SPI mode 0
			(SSI_CTRLR0_TMOD_VALUE_TX_AND_RX << SSI_CTRLR0_TMOD_LSB) |	// Duplex mode
			(7 << SSI_CTRLR0_DFS_32_LSB) |								// 8 clocks per data frame
			(SSI_CTRLR0_SPI_FRF_VALUE_STD << SSI_CTRLR0_SPI_FRF_LSB);	// Standard SPI

	ssi_hw->spi_ctrlr0 = SSI_SPI_CTRLR0_RESET;

	ssi_hw->ssienr = 1;
}

BOOT_FUNC void setup_qspi()
{
	// Disable SSI
	ssi_hw->ssienr = 0;

	// Max flash frequency = 133 MHz
	ssi_hw->baudr = 4;

	ssi_hw->ctrlr0 =
			(0 << SSI_CTRLR0_SCPH_LSB) | (0 << SSI_CTRLR0_SCPOL_LSB) |		// SPI mode 0
			(SSI_CTRLR0_TMOD_VALUE_EEPROM_READ << SSI_CTRLR0_TMOD_LSB) |	// EEPROM mode
			(31 << SSI_CTRLR0_DFS_32_LSB) |									// 32 clocks per data frame
			(SSI_CTRLR0_SPI_FRF_VALUE_QUAD << SSI_CTRLR0_SPI_FRF_LSB);		// QSPI

	// §8.2.9 Fast Read Quad Output (6Bh)
	ssi_hw->spi_ctrlr0 =
			(SSI_SPI_CTRLR0_TRANS_TYPE_VALUE_1C1A << SSI_SPI_CTRLR0_TRANS_TYPE_LSB) |	// Standard SPI format
			(6 << SSI_SPI_CTRLR0_ADDR_L_LSB) |											// 6*4b = 24b address
			(SSI_SPI_CTRLR0_INST_L_VALUE_8B << SSI_SPI_CTRLR0_INST_L_LSB) |				// 8b instruction
			(8 << SSI_SPI_CTRLR0_WAIT_CYCLES_LSB) |										// 8 wait cycles
			(0x6b << SSI_SPI_CTRLR0_XIP_CMD_LSB);										// opcode 0x6b

	// Enable SSI
	ssi_hw->ssienr = 1;
}

} /* ssi */

namespace flash
{

enum opcode
{
	WRITE_ENABLE = 0x06,
	WRITE_DISABLE = 0x04,
	READ_STATUS_REGISTER_1 = 0x05,
	READ_STATUS_REGISTER_2 = 0x35,
	READ_STATUS_REGISTER_3 = 0x15,
	WRITE_STATUS_REGISTER_1 = 0x01,
	WRITE_STATUS_REGISTER_2 = 0x31,
	WRITE_STATUS_REGISTER_3 = 0x11,
};

// Status Register Lock
BOOT_FUNC_INLINE uint8_t SRL(uint8_t x)
{
	return x & 1;
}

// Quad SPI Enable
BOOT_FUNC_INLINE uint8_t QE(uint8_t x)
{
	return ((x >> 1) & 1);
}

// Security Register Lock
BOOT_FUNC_INLINE uint8_t LB(uint8_t x)
{
	return (x >> 3) & 0b111;
}

// Complement Protect
BOOT_FUNC_INLINE uint8_t CMP(uint8_t x)
{
	return (x >> 6) & 1;
}

// Suspend Status (Read Only)
BOOT_FUNC_INLINE uint8_t SUS(uint8_t x)
{
	return (x >> 7) & 1;
}

BOOT_FUNC uint8_t get_status_register_2()
{
	ssi::write(READ_STATUS_REGISTER_2);
	while(ssi::is_busy() || !ssi::is_txfifo_empty());
	return ssi::read();
}

BOOT_FUNC void enable_qspi()
{
	uint8_t sr2 = get_status_register_2();
	if(QE(sr2) != 1)
	{
		ssi::write(WRITE_ENABLE);
		ssi::write(WRITE_STATUS_REGISTER_2);
		ssi::write(sr2);
		ssi::write(WRITE_DISABLE);
	}
}

} /* flash */

/*
 * Input Clock = clk_sys = clk_ref = 6.5 MHz (nominal) min = 1.8 max = 12
 */
BOOT_FUNC void setup_xip()
{
	ssi::setup_spi();
	flash::enable_qspi();
	ssi::setup_qspi();
}
