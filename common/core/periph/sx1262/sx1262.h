/**
 * @file sx1262.h
 * @author Kent Hong, Alex Pulido
 * @brief SX1262 RF Transceiver Driver Interface
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "gpio_cs.h"
#include "spi.h"
#include "sx1262_enums.h"

namespace LBR
{

/**
 * @brief LoRa link settings programmed by init() and set_settings().
 *
 * Both radios must use the same frequency, spreading factor, bandwidth,
 * coding rate, sync word, header type, CRC, and IQ polarity.
 */
struct Sx1262Settings
{
    // US 902-928 MHz. 915 MHz is an exact PLL step (0x39300000).
    uint32_t frequency_hz = 915'000'000;

    // 5..12. SF9 is the rocket default: longer range than SF7, still a
    // short packet. SF11/SF12 at 125 kHz need low-data-rate optimize.
    LoRaSpreadingFactor spreading_factor = LoRaSpreadingFactor::SF9;

    LoRaBandwidth bandwidth = LoRaBandwidth::KHZ_125;

    // 4/5. Raise this only if the link is marginal.
    CodingRate coding_rate = CodingRate::CR_4_5;

    // ON forces LDRO; OFF still enables it automatically when symbol time
    // is equal to or greater than 16.38 ms.
    LoRaLowDataRateOptimize low_data_rate_optimize =
        LoRaLowDataRateOptimize::OFF;

    // Datasheet default. 8 is the practical minimum. Do not use 65535.
    uint16_t preamble_symbols = 12;

    HeaderType header = HeaderType::EXPLICIT;
    CrcType crc = CrcType::ON;
    InvertIQ iq = InvertIQ::STANDARD;

    // Private network. 0x3444 is the public LoRaWAN sync word.
    uint16_t sync_word = 0x1424;

    // SX1262 maximum. Requires the PA pair below and ocp_trim of 0x38.
    int8_t tx_power_dbm = 22;
    uint8_t pa_duty_cycle = 0x04;
    uint8_t hp_max = 0x07;

    // 200 us ramp (datasheet ramp-time code 0x04).
    uint8_t ramp_time = 0x04;

    // SetTx timeout in 15.625 us steps. 0 disables the chip timeout.
    uint32_t tx_timeout = 0;

    // SetRx timeout in 15.625 us steps. 0x00FA00 is 1 second, single RX.
    // 0x000000 never times out. 0xFFFFFF is continuous RX, not a timeout.
    uint32_t rx_timeout = 0x00FA00;

    // Over-current limit. 0x38 is about 140 mA, the SX1262 default.
    uint8_t ocp_trim = 0x38;

    // True only if the module has the DC-DC inductor. Otherwise stay on
    // the LDO, or the radio will not run.
    bool use_dcdc = false;

    // True only if a TCXO is wired to XTA and controlled by DIO3. Leaving
    // this false on a TCXO module holds BUSY high and init() fails.
    bool use_tcxo = false;
    TcxoVoltage tcxo_voltage = TcxoVoltage::V_3_3;

    // TCXO start timeout in 15.625 us steps. 320 is 5 ms.
    uint32_t tcxo_timeout = 320;

    // True when the module uses DIO2 to enable the TX RF switch. Most
    // E22-style modules need this, or the PA never reaches the antenna.
    bool dio2_as_rf_switch = false;
};

struct Sx1262Params
{
    Sx1262Settings settings;
    Spi& spi;
    GpioChipSelect& cs;
    Gpio& reset;
    Gpio& busy;
};

class Sx1262
{
public:
    /**
     * @brief Create a driver using the supplied settings and hardware interfaces.
     *
     * SPI must be mode 0 (CPOL 0, CPHA 0), MSB first. NSS is active low
     * through GpioChipSelect. reset is active-low NRESET. busy is the
     * SX1262 BUSY pin, high while a command is being processed.
     *
     * The SPI and GPIO objects must outlive this driver.
     *
     * @param params_ Settings and references to SPI, chip select, reset, and BUSY.
     * @note The referenced hardware interfaces must outlive the driver.
     */
    explicit Sx1262(Sx1262Params& params_);

    /**
     * @brief Reset the radio, apply the settings, and check its standby status.
     *
     * @return true if initialization completes and the radio reports STDBY_RC;
     *         false if settings, reset, communication, or the status check fails.
     * @note Requires a running millisecond tick for reset delays and BUSY polling.
     */
    bool init();

    /**
     * @brief Send one LoRa packet and block until completion or failure.
     *
     * Enters standby, sets the packet length and IRQ mask, writes the payload,
     * starts TX, and polls for TxDone or Timeout. A 20-second host guard also
     * limits the polling loop when the millisecond tick is running.
     *
     * SX1262 Datasheet:
     * - Section 15.2 LoRa Packet Transmission
     * - Table 13-51 SetPacketParams
     * - Table 13-26 WriteBuffer
     * - Table 13-6 SetTx
     *
     * @param tx_buf Payload of 1 to 255 bytes.
     * @return true if TxDone is observed without Timeout; false for invalid
     *         length, a communication failure, or a radio/host timeout.
     * @pre init() has completed successfully.
     */
    bool transmit(const std::span<const uint8_t>& tx_buf);

    /**
     * @brief Receive one LoRa packet into rx_buf.
     *
     * Enters standby, starts RX, and polls for an RX event. For a valid packet,
     * reads its length and starting offset before copying it without truncation.
     * In implicit-header mode, the buffer size is the expected packet length.
     * A 20-second host guard limits polling when the millisecond tick is running.
     *
     * SX1262 Datasheet:
     * - Section 15.3 LoRa Packet Reception
     * - Table 13-8 SetRx
     * - Table 13-27 ReadBuffer
     * - Table 13-79 GetRxBufferStatus
     *
     * @param[out] rx_buf Destination for the payload; must not be empty.
     * @return Number of bytes copied, or 0 for an empty/oversized packet,
     *         timeout, header or CRC error, invalid buffer, or communication
     *         failure. A zero-length payload is therefore not distinguishable
     *         from an error.
     * @pre init() has completed successfully.
     */
    std::size_t receive(const std::span<uint8_t>& rx_buf);

    /**
     * @brief Store and apply new settings, restoring the old settings on failure.
     *
     * A failed application restores the previous settings and marks the driver
     * uninitialized; call init() to reapply those settings. If the driver is not
     * initialized, the settings are stored for the next init() without
     * communicating with the radio.
     *
     * @param new_settings Replacement settings.
     * @return true if the settings pass validation and any application succeeds;
     *         false otherwise.
     */
    bool set_settings(Sx1262Settings new_settings);

private:
    /**
     * @brief Wait until the radio's BUSY pin goes low.
     * @return true when the radio is ready, or false after the host BUSY timeout.
     * @note The millisecond tick must advance for the timeout to expire.
     */
    bool wait_busy();

    /**
     * @brief Send a complete command frame under one chip-select assertion.
     * @param command Opcode followed by its command parameters.
     * @return true if the nonempty frame was written; false on BUSY timeout or
     *         SPI failure. This does not independently check radio command status.
     */
    bool write_command(std::span<uint8_t> command);

    /**
     * @brief Send a read opcode and collect its status and response bytes.
     *
     * Chip select remains asserted across the SPI write and read. The first
     * response byte is the status byte; subsequent bytes are command data.
     *
     * @param command Read-command opcode.
     * @param[out] response Nonempty buffer for status and command data.
     * @return true if the SPI operations succeed; false for an empty buffer,
     *         BUSY timeout, or SPI failure. The caller interprets the status.
     */
    bool read_command(uint8_t command, std::span<uint8_t> response);

    /**
     * @brief Write one to eight consecutive radio registers.
     * @param address Address of the first register.
     * @param data Register bytes to write.
     * @return true if the SPI frame is written; false on invalid length,
     *         BUSY timeout, or SPI failure.
     */
    bool write_register(uint16_t address, std::span<const uint8_t> data);

    /**
     * @brief Read one radio register.
     * @param address Register address.
     * @param[out] value Register value, updated only on a successful read.
     * @return true if the SPI read succeeds; false on BUSY timeout or SPI failure.
     */
    bool read_register(uint16_t address, uint8_t& value);

    /**
     * @brief Request the selected standby oscillator mode.
     * @param mode RC or crystal-oscillator standby.
     * @return true if the command frame is written; false on communication failure.
     */
    bool set_standby(StdbyConfig mode);

    /**
     * @brief Apply LoRa packet settings and the IQ-polarity register workaround.
     *
     * SX1262 Datasheet:
     * - Section 13.4.3 SetPacketParams
     * - Table 13-51
     * @param payload_length TX payload length or expected implicit RX length.
     * @return true if the command and register update succeed; false otherwise.
     */
    bool set_packet_params(uint8_t payload_length);

    /**
     * @brief Enable the selected IRQs and map them to DIO1.
     *
     * DIO2 and DIO3 are left unmapped for possible RF-switch or TCXO control.
     *
     * SX1262 Datasheet:
     * - Section 13.5.1
     * - Table 13-29 (IRQ definitions)
     * - Table 13-31 (command format)
     *
     * @param mask Bit mask of IRQs to enable and route to DIO1.
     * @return true if the command frame is written; false on communication failure.
     */
    bool set_dio_irq(uint16_t mask);

    /**
     * @brief Update the IQ-polarity register bit for the configured LoRa mode.
     *
     * SX1262 Datasheet:
     * - Section 15.4 LoRa Inverted IQ Operation
     * - Register 0x0736, bit 2
     *
     * @return true if the register read and write succeed; false otherwise.
     */
    bool fix_iq_polarity();

    /**
     * @brief Update the TX modulation register for the configured bandwidth.
     *
     * SX1262 Datasheet:
     * - Section 15.1 Modulation Quality with 500 kHz LoRa Bandwidth
     * - Register 0x0889, bit 2
     *
     * @return true if the register read and write succeed; false otherwise.
     */
    bool fix_modulation_quality();

    /**
     * @brief Clear the radio IRQ flags selected by a bit mask.
     *
     * SX1262 Datasheet:
     * - Section 13.5.1
     * - Table 13-33 (IRQ clear)
     * @param mask A set bit clears the corresponding IRQ flag.
     * @return true if the command frame is written; false on communication failure.
     */
    bool clear_irq(uint16_t mask);

    /**
     * @brief Read the radio's current IRQ flags.
     *
     * SX1262 Datasheet:
     * - Section 13.5.1
     * - Table 13-32 (IRQ status)
     * @param[out] irq IRQ bit mask, updated only on a successful SPI read.
     * @return true if the SPI read succeeds; false on BUSY timeout or SPI failure.
     */
    bool get_irq(uint16_t& irq);

    /**
     * @brief Check the reported chip mode and command status.
     * @return true if the status indicates STDBY_RC without a reported command
     *         timeout or processing/execution error; false otherwise.
     */
    bool in_standby_rc();

    /**
     * @brief Program the stored board and LoRa settings into the radio.
     *
     * Configures the oscillator control, regulator, RF switch, calibration,
     * frequency, PA, buffers, sync word, modulation, packet parameters, and IRQs.
     * Stops at the first failed command or register operation.
     *
     * @return true if all command and register operations succeed; false otherwise.
     * @note This helper does not reset the radio or check the final standby status.
     */
    bool configure();

    Sx1262Settings settings;
    Spi& spi;
    GpioChipSelect& cs;
    Gpio& reset_pin;
    Gpio& busy_pin;
    bool initialized;
};

}  // namespace LBR
