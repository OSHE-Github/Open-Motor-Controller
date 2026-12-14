/*
	Open Motor Controller - OSHE VESC V1.0.1

    THIS IS A RELEASE FILE AND NOT TO BE EDITED
	PROVEN WORKING ON 12/3/2026
	revisions to be made according to V(release).(boardRev).(rev#)
	Copy file before any changes are made

    
	Control board that plugs into a Hyundai Sonata hybrid FET/IGBT module.

	This file is part of the VESC firmware.

	The VESC firmware is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    The VESC firmware is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
    */

/*
 * Pin map (STM32F405RGT6, 8 MHz HSE)
 *
 * PWM (TIM1)     PA8/PA9/PA10 = UH/VH/WH,  PB13/PB14/PB15 = UL/VL/WL
 * EN_GATE        PB5  -> module RST (high = run, pulse low = clear faults)
 * FAULT          PB7  <- module fault (pulled down by R9 9.1k)
 * LEDs           PB0 green, PB1 red
 * Halls          PC6/PC7/PC8 (J9)
 * Temp motor     PC4 (J9 pin 2)
 * CAN            PB8 RX / PB9 TX (TCAN330)
 * USB            PA11/PA12
 * Servo/PPM      PB6 (TIM4)
 * COMM (J8)      PB10 TX/SCL + PA7 MOSI (same net), PB11 RX/SDA + PA4 NSS (same net),
 *                PA5 SCK/ADC_EXT, PA6 MISO/ADC_EXT2, PC5 ADC_15
 * NRF24 (J11)    PB12 CSN, PB4 SCK, PB3 MOSI, PD2 MISO, CE tied to 3.3V
 *
 * ADC
 *   PC0  IN10  CURRENT_1  (phase U sensor, J3)
 *   PC1  IN11  CURRENT_2  (phase V sensor, J5)
 *   PC2  IN12  CURRENT_3  (not connected)
 *   PA0  IN0   VOLTAGE_1  (phase voltage - not working on this HW, ignored)
 *   PA1  IN1   VOLTAGE_2  (phase voltage - not working on this HW, ignored)
 *   PA2  IN2   VOLTAGE_3  (not connected)
 *   PA3  IN3   ADC_TEMP   (module NTC, 5k pull-up to 3.3V)
 *   PC3  IN13  AN_IN      (HV_SENSE, 5x100k / 5k divider)
 *   PC4  IN14  TEMP_MOTOR
 *   PC5  IN15  ADC_15
 *   PA5  IN5   ADC_EXT
 *   PA6  IN6   ADC_EXT2
 */

#ifndef HW_OSHE_VESC_CORE_H_
#define HW_OSHE_VESC_CORE_H_

#ifdef HW_OSHE_VESC_V1
#define HW_NAME					"OSHE_VESC"
#else
#error "Must include hardware type"
#endif

#define HW_MAJOR				1
#define HW_MINOR				0

// HW properties
// Only two current sensors (phase U and V), in line with the motor phases.
//
// IMPORTANT: without HW_HAS_3_SHUNTS, VESC assumes the old VESC4 2-shunt layout
// and swaps PWM channels 2 and 3 (phase 2 -> TIM1 CH3, phase 3 -> TIM1 CH2),
// because VESC4's sensors sat on phases 1 and 3. On this board the sensors are
// on U (CH1) and V (CH2), so that swap makes sensor 2 measure the wrong phase
// and the current loop runs away regardless of sign. Declaring 3 shunts
// removes the swap; the third "sensor" is synthesised as -(I1 + I2) below.
#define HW_HAS_3_SHUNTS
#define HW_HAS_PHASE_SHUNTS

// Sensor-to-phase mapping, measured with the oshe_phase_map terminal command
// on 2026-12-03 (DC vector along each PWM channel, motor stopped):
//   J3 / PC0 (ADC_IND_CURR1) measures the phase driven by TIM1 CH3 (PA10/PB15)
//   J5 / PC1 (ADC_IND_CURR2) measures the phase driven by TIM1 CH2 (PA9/PB14)
//   Both rise with current flowing out to the motor (no inversion).
// No sensor on CH1 (PA8/PB13): its current is synthesised as -(I2 + I3).
// The synthetic channel is written in raw-ADC form so the normal offset
// calibration works: offset1 = 6144 - offset2 - offset3, hence
// (GET_CURRENT1() - offset1) = -(GET_CURRENT2() - offset2) - (GET_CURRENT3() - offset3).
// Its zero point is ~1580 counts, inside the +-620 offset check around 2048.
#ifndef HW_NO_CURRENT_SENSE
#define GET_CURRENT2()			((float)ADC_Value[ADC_IND_CURR2])
#define GET_CURRENT3()			((float)ADC_Value[ADC_IND_CURR1])
#define GET_CURRENT1()			(6144.0 - GET_CURRENT2() - GET_CURRENT3())
#else
#define GET_CURRENT3()			(2048.0)
#endif
#define HW_HAS_PERMANENT_NRF

// ---------------------------------------------------------------------------
// Module interface (J2)
// ---------------------------------------------------------------------------

// EN_GATE drives the module RST input. High = normal operation.
#define GATE_EN_GPIO			GPIOB
#define GATE_EN_PIN				5
#define ENABLE_GATE()			palSetPad(GATE_EN_GPIO, GATE_EN_PIN)
#define DISABLE_GATE()			palClearPad(GATE_EN_GPIO, GATE_EN_PIN)

// Module fault input. On the bench PB7 sits high with no fault present, so
// the module fault output is treated as active low (low = fault).
// Set HW_FAULT_ACTIVE_LOW to 0 if a fault is ever seen to drive it high.
#define FAULT_GPIO				GPIOB
#define FAULT_PIN				7
#ifndef HW_FAULT_ACTIVE_LOW
#define HW_FAULT_ACTIVE_LOW		1
#endif
#if HW_FAULT_ACTIVE_LOW
#define IS_DRV_FAULT()			(!palReadPad(FAULT_GPIO, FAULT_PIN))
#else
#define IS_DRV_FAULT()			(palReadPad(FAULT_GPIO, FAULT_PIN))
#endif

// Called by mc_interface when the fault line has been active for
// m_fault_stop_time_ms: pulse RST low to clear the latched module fault.
#define HW_RESET_DRV_FAULTS()	hw_oshe_reset_faults()

#define DCCAL_ON()
#define DCCAL_OFF()

// ---------------------------------------------------------------------------
// LEDs
// ---------------------------------------------------------------------------
#define LED_GREEN_GPIO			GPIOB
#define LED_GREEN_PIN			0
#define LED_RED_GPIO			GPIOB
#define LED_RED_PIN				1
#define LED_GREEN_ON()			palSetPad(LED_GREEN_GPIO, LED_GREEN_PIN)
#define LED_GREEN_OFF()			palClearPad(LED_GREEN_GPIO, LED_GREEN_PIN)
#define LED_RED_ON()			palSetPad(LED_RED_GPIO, LED_RED_PIN)
#define LED_RED_OFF()			palClearPad(LED_RED_GPIO, LED_RED_PIN)

/*
 * ADC Vector
 *
 * 0:	IN10	CURR1
 * 1:	IN11	CURR2
 * 2:	IN12	CURR3 (NC)
 * 3:	IN0		SENS1
 * 4:	IN1		SENS2
 * 5:	IN2		SENS3 (NC)
 * 6:	IN5		ADC_EXT1
 * 7:	IN6		ADC_EXT2
 * 8:	IN3		TEMP_MOS (module NTC)
 * 9:	IN14	TEMP_MOTOR
 * 10:	IN15	ADC_EXT3 (ADC_15)
 * 11:	IN13	AN_IN (HV_SENSE)
 * 12:	Vrefint
 * 13:	IN0		SENS1
 * 14:	IN1		SENS2
 */

#define HW_ADC_INJ_CHANNELS		3
#define HW_ADC_NBR_CONV			5
#define HW_ADC_CHANNELS			(HW_ADC_NBR_CONV * 3)

// ADC Indexes
#define ADC_IND_SENS1			3
#define ADC_IND_SENS2			4
#define ADC_IND_SENS3			5
#define ADC_IND_CURR1			0
#define ADC_IND_CURR2			1
#define ADC_IND_CURR3			2
#define ADC_IND_VIN_SENS		11
#define ADC_IND_EXT				6
#define ADC_IND_EXT2			7
#define ADC_IND_EXT3			10
#define ADC_IND_TEMP_MOS		8
#define ADC_IND_TEMP_MOTOR		9
#define ADC_IND_VREFINT			12

// ---------------------------------------------------------------------------
// Component parameters (can be overridden)
// ---------------------------------------------------------------------------
#ifndef V_REG
#define V_REG					3.3
#endif

// HV_SENSE divider, reworked 2026-12-03: 1M on top, 15k on the bottom.
// Ratio (1M + 15k) / 15k = 67.67:1. Full scale (3.3V on the ADC) is ~223V,
// ~0.055V per ADC count.
#ifndef VIN_R1
#define VIN_R1					1000000.0
#endif
#ifndef VIN_R2
#define VIN_R2					15000.0
#endif

// Current front end, as reworked on HW rev 1:
//   R20/R22 (500R sensor supply) shorted, R16/R24 removed (U2 = unity buffer),
//   2.7k added across C12/C19 -> R14 1k / 2.7k divider in front of the buffer.
//   Gain = 2.7 / (1 + 2.7) = 0.7297
#ifndef CURRENT_AMP_GAIN
#define CURRENT_AMP_GAIN		0.7297
#endif

// Sensitivity of the module hall current sensors in volts per amp (what VESC
// calls the shunt resistance). Measured 2026-12-02 with 10 A DC injected
// U -> V (supply + on U): U +56.8 counts, V -59.2 counts.
//   58.0 counts * 3.3/4095 = 46.7 mV at the ADC / 0.7297 = 64.1 mV per 10 A
// The firmware computes  I = V_adc / (CURRENT_AMP_GAIN * CURRENT_SHUNT_RES).
// One ADC count is ~0.17 A; usable range ~+-390 A (positive) around the zero.
#ifndef CURRENT_SHUNT_RES
#define CURRENT_SHUNT_RES		0.0064
#endif

// Current sign: NOT inverted (sensor reading rises with current out of the
// controller into the motor, matching VESC's convention).
// History: INVERTED_SHUNT_POLARITY was tried while the 2-shunt PWM channel swap
// (see HW_HAS_3_SHUNTS above) was still active, which made both signs fail.
// With the swap removed, inversion gave immediate ABS_OVER_CURRENT faults at
// duty 0.95 with ~-300 A measured (runaway current loop) on 2026-12-03.

// Measured zero point: ~2280 counts (sensor ~2.5V -> ~1.84V at the ADC), well
// inside the default +-620 count offset check, so that check is kept.

// Module NTC on J2 pin 22 (to GND), R1 = 5k pull-up to 3.3V.
// R25 and beta are placeholders until the module NTC is characterised.
#ifndef FET_NTC_PULLUP
#define FET_NTC_PULLUP			5000.0
#endif
#ifndef FET_NTC_R25
#define FET_NTC_R25				5000.0
#endif
#ifndef FET_NTC_BETA
#define FET_NTC_BETA			3380.0
#endif

// Motor NTC on J9 pin 2 (to GND), R27 pull-up to 3.3V.
#ifndef MOTOR_NTC_PULLUP
#define MOTOR_NTC_PULLUP		10000.0
#endif
#ifndef MOTOR_NTC_R25
#define MOTOR_NTC_R25			10000.0
#endif

// Input voltage
#define GET_INPUT_VOLTAGE()		((V_REG / 4095.0) * (float)ADC_Value[ADC_IND_VIN_SENS] * ((VIN_R1 + VIN_R2) / VIN_R2))

// NTC Thermistors (both on the low side, pull-up to V_REG)
#define NTC_RES(adc_val)		(FET_NTC_PULLUP / ((4095.0 / (float)(adc_val)) - 1.0))
#define NTC_TEMP(adc_ind)		(1.0 / ((logf(NTC_RES(ADC_Value[adc_ind]) / FET_NTC_R25) / FET_NTC_BETA) + (1.0 / 298.15)) - 273.15)

#define NTC_RES_MOTOR(adc_val)	(MOTOR_NTC_PULLUP / ((4095.0 / (float)(adc_val)) - 1.0))
#define NTC_TEMP_MOTOR(beta)	(1.0 / ((logf(NTC_RES_MOTOR(ADC_Value[ADC_IND_TEMP_MOTOR]) / MOTOR_NTC_R25) / beta) + (1.0 / 298.15)) - 273.15)

// Voltage on ADC channel
#define ADC_VOLTS(ch)			((float)ADC_Value[ch] / 4096.0 * V_REG)

// COMM-port ADC GPIOs
#define HW_ADC_EXT_GPIO			GPIOA
#define HW_ADC_EXT_PIN			5
#define HW_ADC_EXT2_GPIO		GPIOA
#define HW_ADC_EXT2_PIN			6

// UART Peripheral (J8). PA7 / PA4 share these nets and are left high-Z.
#define HW_UART_DEV				SD3
#define HW_UART_GPIO_AF			GPIO_AF_USART3
#define HW_UART_TX_PORT			GPIOB
#define HW_UART_TX_PIN			10
#define HW_UART_RX_PORT			GPIOB
#define HW_UART_RX_PIN			11

// ICU Peripheral for servo decoding (J7)
#define HW_USE_SERVO_TIM4
#define HW_ICU_TIMER			TIM4
#define HW_ICU_TIM_CLK_EN()		RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE)
#define HW_ICU_DEV				ICUD4
#define HW_ICU_CHANNEL			ICU_CHANNEL_1
#define HW_ICU_GPIO_AF			GPIO_AF_TIM4
#define HW_ICU_GPIO				GPIOB
#define HW_ICU_PIN				6

// I2C Peripheral (J8)
#define HW_I2C_DEV				I2CD2
#define HW_I2C_GPIO_AF			GPIO_AF_I2C2
#define HW_I2C_SCL_PORT			GPIOB
#define HW_I2C_SCL_PIN			10
#define HW_I2C_SDA_PORT			GPIOB
#define HW_I2C_SDA_PIN			11

// Hall/encoder pins (J9)
#define HW_HALL_ENC_GPIO1		GPIOC
#define HW_HALL_ENC_PIN1		6
#define HW_HALL_ENC_GPIO2		GPIOC
#define HW_HALL_ENC_PIN2		7
#define HW_HALL_ENC_GPIO3		GPIOC
#define HW_HALL_ENC_PIN3		8
#define HW_ENC_TIM				TIM3
#define HW_ENC_TIM_AF			GPIO_AF_TIM3
#define HW_ENC_TIM_CLK_EN()		RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE)
#define HW_ENC_EXTI_PORTSRC		EXTI_PortSourceGPIOC
#define HW_ENC_EXTI_PINSRC		EXTI_PinSource8
#define HW_ENC_EXTI_CH			EXTI9_5_IRQn
#define HW_ENC_EXTI_LINE		EXTI_Line8
#define HW_ENC_EXTI_ISR_VEC		EXTI9_5_IRQHandler
#define HW_ENC_TIM_ISR_CH		TIM3_IRQn
#define HW_ENC_TIM_ISR_VEC		TIM3_IRQHandler

// SPI pins (J8, for SPI encoders / external NRF)
#define HW_SPI_DEV				SPID1
#define HW_SPI_GPIO_AF			GPIO_AF_SPI1
#define HW_SPI_PORT_NSS			GPIOB
#define HW_SPI_PIN_NSS			11
#define HW_SPI_PORT_SCK			GPIOA
#define HW_SPI_PIN_SCK			5
#define HW_SPI_PORT_MOSI		GPIOA
#define HW_SPI_PIN_MOSI			7
#define HW_SPI_PORT_MISO		GPIOA
#define HW_SPI_PIN_MISO			6

// NRF24L01 (J11). CE is hard-wired to 3.3V.
#define NRF_PORT_CSN			GPIOB
#define NRF_PIN_CSN				12
#define NRF_PORT_SCK			GPIOB
#define NRF_PIN_SCK				4
#define NRF_PORT_MOSI			GPIOB
#define NRF_PIN_MOSI			3
#define NRF_PORT_MISO			GPIOD
#define NRF_PIN_MISO			2

// Measurement macros
// Phase voltage sensing does not work on this hardware. Instead of reading the
// floating SENS inputs, report every phase as sitting at half the bus voltage.
// The offset calibration and the coasting back-EMF tracker then see a
// consistent "zero back-EMF" instead of noise.
#define ADC_V_ZERO				(ADC_Value[ADC_IND_VIN_SENS] / 2)
#define ADC_V_L1				ADC_V_ZERO
#define ADC_V_L2				ADC_V_ZERO
#define ADC_V_L3				ADC_V_ZERO

// Macros
#define READ_HALL1()			palReadPad(HW_HALL_ENC_GPIO1, HW_HALL_ENC_PIN1)
#define READ_HALL2()			palReadPad(HW_HALL_ENC_GPIO2, HW_HALL_ENC_PIN2)
#define READ_HALL3()			palReadPad(HW_HALL_ENC_GPIO3, HW_HALL_ENC_PIN3)

// IGBT module: much longer dead time than the 360ns VESC default.
#ifndef HW_DEAD_TIME_NSEC
#define HW_DEAD_TIME_NSEC		1500.0
#endif

// ---------------------------------------------------------------------------
// Default setting overrides (all can be changed later in VESC Tool)
// ---------------------------------------------------------------------------
#ifndef MCCONF_DEFAULT_MOTOR_TYPE
#define MCCONF_DEFAULT_MOTOR_TYPE		MOTOR_TYPE_FOC
#endif
#ifndef MCCONF_FOC_F_ZV
#define MCCONF_FOC_F_ZV					20000.0	// 10 kHz switching for IGBTs
#endif
#ifndef MCCONF_FOC_DT_US
#define MCCONF_FOC_DT_US				1.5		// Dead time compensation
#endif
#ifndef MCCONF_FOC_SAMPLE_V0_V7
#define MCCONF_FOC_SAMPLE_V0_V7			false
#endif
// No phase voltage sensing on this HW, so the sensorless observer is unreliable.
// In encoder/hall mode, never hand over to the observer (handover happens above
// this ERPM). Must stay below HW_LIM_ERPM.
#ifndef MCCONF_FOC_SL_ERPM
#define MCCONF_FOC_SL_ERPM				150000.0
#endif
#ifndef MCCONF_L_CURRENT_MAX
#define MCCONF_L_CURRENT_MAX			30.0	// Motor current limit (start low)
#endif
#ifndef MCCONF_L_CURRENT_MIN
#define MCCONF_L_CURRENT_MIN			-30.0
#endif
#ifndef MCCONF_L_IN_CURRENT_MAX
#define MCCONF_L_IN_CURRENT_MAX			20.0
#endif
#ifndef MCCONF_L_IN_CURRENT_MIN
#define MCCONF_L_IN_CURRENT_MIN			-10.0
#endif
#ifndef MCCONF_L_MAX_ABS_CURRENT
#define MCCONF_L_MAX_ABS_CURRENT		100.0	// Overcurrent fault
#endif
#ifndef MCCONF_L_MIN_VOLTAGE
#define MCCONF_L_MIN_VOLTAGE			10.0
#endif
#ifndef MCCONF_L_MAX_VOLTAGE
#define MCCONF_L_MAX_VOLTAGE			200.0
#endif
#ifndef MCCONF_L_BATTERY_CUT_START
#define MCCONF_L_BATTERY_CUT_START		10.0
#endif
#ifndef MCCONF_L_BATTERY_CUT_END
#define MCCONF_L_BATTERY_CUT_END		8.0
#endif

// Setting limits
#define HW_LIM_CURRENT			-300.0, 300.0
#define HW_LIM_CURRENT_IN		-300.0, 300.0
#define HW_LIM_CURRENT_ABS		0.0, 400.0
#define HW_LIM_VIN				6.0, 215.0	// ADC saturates at ~223V (1M / 15k divider)
#define HW_LIM_ERPM				-200e3, 200e3
#define HW_LIM_DUTY_MIN			0.0, 0.1
#define HW_LIM_DUTY_MAX			0.0, 0.95
#define HW_LIM_TEMP_FET			-40.0, 120.0

// Functions
void hw_oshe_reset_faults(void);

#endif /* HW_OSHE_VESC_CORE_H_ */
