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

#include "hw.h"

#include "ch.h"
#include "hal.h"
#include "stm32f4xx_conf.h"
#include "utils_math.h"
#include "terminal.h"
#include "commands.h"
#include "mc_interface.h"
#include "timeout.h"

#include <stdio.h>
#include <math.h>

// Private functions
static void terminal_phase_map(int argc, const char **argv);

// Variables
static volatile bool i2c_running = false;

// I2C configuration
static const I2CConfig i2cfg = {
		OPMODE_I2C,
		100000,
		STD_DUTY_CYCLE
};

void hw_init_gpio(void) {
	// GPIO clock enable
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);

	// LEDs
	palSetPadMode(LED_GREEN_GPIO, LED_GREEN_PIN,
			PAL_MODE_OUTPUT_PUSHPULL |
			PAL_STM32_OSPEED_HIGHEST);
	palSetPadMode(LED_RED_GPIO, LED_RED_PIN,
			PAL_MODE_OUTPUT_PUSHPULL |
			PAL_STM32_OSPEED_HIGHEST);

	// EN_GATE / module RST. Hold the module in reset until the PWM
	// pins are configured, then release it.
	DISABLE_GATE();
	palSetPadMode(GATE_EN_GPIO, GATE_EN_PIN,
			PAL_MODE_OUTPUT_PUSHPULL |
			PAL_STM32_OSPEED_HIGHEST);

	// TIM1 channel 1 to 3 (high side) as alternate function push-pull
	palSetPadMode(GPIOA, 8, PAL_MODE_ALTERNATE(GPIO_AF_TIM1) |
			PAL_STM32_OSPEED_HIGHEST |
			PAL_STM32_PUDR_FLOATING);
	palSetPadMode(GPIOA, 9, PAL_MODE_ALTERNATE(GPIO_AF_TIM1) |
			PAL_STM32_OSPEED_HIGHEST |
			PAL_STM32_PUDR_FLOATING);
	palSetPadMode(GPIOA, 10, PAL_MODE_ALTERNATE(GPIO_AF_TIM1) |
			PAL_STM32_OSPEED_HIGHEST |
			PAL_STM32_PUDR_FLOATING);

	// TIM1 complementary channels (low side)
	palSetPadMode(GPIOB, 13, PAL_MODE_ALTERNATE(GPIO_AF_TIM1) |
			PAL_STM32_OSPEED_HIGHEST |
			PAL_STM32_PUDR_FLOATING);
	palSetPadMode(GPIOB, 14, PAL_MODE_ALTERNATE(GPIO_AF_TIM1) |
			PAL_STM32_OSPEED_HIGHEST |
			PAL_STM32_PUDR_FLOATING);
	palSetPadMode(GPIOB, 15, PAL_MODE_ALTERNATE(GPIO_AF_TIM1) |
			PAL_STM32_OSPEED_HIGHEST |
			PAL_STM32_PUDR_FLOATING);

	ENABLE_GATE();

	// Hall sensors (external pull-ups selectable with JP1/JP2)
	palSetPadMode(HW_HALL_ENC_GPIO1, HW_HALL_ENC_PIN1, PAL_MODE_INPUT_PULLUP);
	palSetPadMode(HW_HALL_ENC_GPIO2, HW_HALL_ENC_PIN2, PAL_MODE_INPUT_PULLUP);
	palSetPadMode(HW_HALL_ENC_GPIO3, HW_HALL_ENC_PIN3, PAL_MODE_INPUT_PULLUP);

	// Fault pin (external pull-down R9 for the active-high case)
#if HW_FAULT_ACTIVE_LOW
	palSetPadMode(FAULT_GPIO, FAULT_PIN, PAL_MODE_INPUT_PULLUP);
#else
	palSetPadMode(FAULT_GPIO, FAULT_PIN, PAL_MODE_INPUT_PULLDOWN);
#endif

	// PA4 and PA7 are on the same nets as PB11 / PB10 (UART/I2C on J8).
	// Keep them high impedance so they never fight the UART.
	palSetPadMode(GPIOA, 4, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOA, 7, PAL_MODE_INPUT_ANALOG);

	// ADC Pins
	palSetPadMode(GPIOA, 0, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOA, 1, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOA, 2, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOA, 3, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOA, 5, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOA, 6, PAL_MODE_INPUT_ANALOG);

	palSetPadMode(GPIOC, 0, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOC, 1, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOC, 2, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOC, 3, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOC, 4, PAL_MODE_INPUT_ANALOG);
	palSetPadMode(GPIOC, 5, PAL_MODE_INPUT_ANALOG);

	terminal_register_command_callback(
			"oshe_phase_map",
			"Bypass FOC and apply a small DC voltage vector along each PWM channel "
			"(CH1=PA8/PB13, CH2=PA9/PB14, CH3=PA10/PB15) to find which phase each "
			"current sensor measures and its polarity. Motor must be stopped.",
			"[duty 0.005-0.08, default 0.03] [abort current A, default 20]",
			terminal_phase_map);
}

void hw_setup_adc_channels(void) {
	uint8_t t_samp = ADC_SampleTime_15Cycles;

	// ADC1 regular channels
	ADC_RegularChannelConfig(ADC1, ADC_Channel_10, 1, t_samp);		// CURR1
	ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 2, t_samp);		// SENS1
	ADC_RegularChannelConfig(ADC1, ADC_Channel_5, 3, t_samp);		// EXT
	ADC_RegularChannelConfig(ADC1, ADC_Channel_14, 4, t_samp);		// TEMP_MOTOR
	ADC_RegularChannelConfig(ADC1, ADC_Channel_Vrefint, 5, t_samp);	// Vrefint

	// ADC2 regular channels
	ADC_RegularChannelConfig(ADC2, ADC_Channel_11, 1, t_samp);		// CURR2
	ADC_RegularChannelConfig(ADC2, ADC_Channel_1, 2, t_samp);		// SENS2
	ADC_RegularChannelConfig(ADC2, ADC_Channel_6, 3, t_samp);		// EXT2
	ADC_RegularChannelConfig(ADC2, ADC_Channel_15, 4, t_samp);		// EXT3 (ADC_15)
	ADC_RegularChannelConfig(ADC2, ADC_Channel_0, 5, t_samp);		// SENS1

	// ADC3 regular channels
	ADC_RegularChannelConfig(ADC3, ADC_Channel_12, 1, t_samp);		// CURR3
	ADC_RegularChannelConfig(ADC3, ADC_Channel_2, 2, t_samp);		// SENS3
	ADC_RegularChannelConfig(ADC3, ADC_Channel_3, 3, t_samp);		// TEMP_MOS
	ADC_RegularChannelConfig(ADC3, ADC_Channel_13, 4, t_samp);		// VIN (HV_SENSE)
	ADC_RegularChannelConfig(ADC3, ADC_Channel_1, 5, t_samp);		// SENS2

	// Injected channels
	ADC_InjectedChannelConfig(ADC1, ADC_Channel_10, 1, t_samp);
	ADC_InjectedChannelConfig(ADC2, ADC_Channel_11, 1, t_samp);
	ADC_InjectedChannelConfig(ADC3, ADC_Channel_12, 1, t_samp);
	ADC_InjectedChannelConfig(ADC1, ADC_Channel_10, 2, t_samp);
	ADC_InjectedChannelConfig(ADC2, ADC_Channel_11, 2, t_samp);
	ADC_InjectedChannelConfig(ADC3, ADC_Channel_12, 2, t_samp);
	ADC_InjectedChannelConfig(ADC1, ADC_Channel_10, 3, t_samp);
	ADC_InjectedChannelConfig(ADC2, ADC_Channel_11, 3, t_samp);
	ADC_InjectedChannelConfig(ADC3, ADC_Channel_12, 3, t_samp);
}

/**
 * Clear a latched fault in the module by pulsing RST low.
 * Called from the mc_interface timer thread (and the terminal), never from an ISR.
 */
void hw_oshe_reset_faults(void) {
	DISABLE_GATE();
	chThdSleepMilliseconds(1);
	ENABLE_GATE();
}

void hw_start_i2c(void) {
	i2cAcquireBus(&HW_I2C_DEV);

	if (!i2c_running) {
		palSetPadMode(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN,
				PAL_MODE_ALTERNATE(HW_I2C_GPIO_AF) |
				PAL_STM32_OTYPE_OPENDRAIN |
				PAL_STM32_OSPEED_MID1 |
				PAL_STM32_PUDR_PULLUP);
		palSetPadMode(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN,
				PAL_MODE_ALTERNATE(HW_I2C_GPIO_AF) |
				PAL_STM32_OTYPE_OPENDRAIN |
				PAL_STM32_OSPEED_MID1 |
				PAL_STM32_PUDR_PULLUP);

		i2cStart(&HW_I2C_DEV, &i2cfg);
		i2c_running = true;
	}

	i2cReleaseBus(&HW_I2C_DEV);
}

void hw_stop_i2c(void) {
	i2cAcquireBus(&HW_I2C_DEV);

	if (i2c_running) {
		palSetPadMode(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN, PAL_MODE_INPUT);
		palSetPadMode(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN, PAL_MODE_INPUT);

		i2cStop(&HW_I2C_DEV);
		i2c_running = false;
	}

	i2cReleaseBus(&HW_I2C_DEV);
}

/**
 * Try to restore the i2c bus
 */
void hw_try_restore_i2c(void) {
	if (i2c_running) {
		i2cAcquireBus(&HW_I2C_DEV);

		palSetPadMode(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN,
				PAL_STM32_OTYPE_OPENDRAIN |
				PAL_STM32_OSPEED_MID1 |
				PAL_STM32_PUDR_PULLUP);

		palSetPadMode(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN,
				PAL_STM32_OTYPE_OPENDRAIN |
				PAL_STM32_OSPEED_MID1 |
				PAL_STM32_PUDR_PULLUP);

		palSetPad(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN);
		palSetPad(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN);

		chThdSleep(1);

		for(int i = 0;i < 16;i++) {
			palClearPad(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN);
			chThdSleep(1);
			palSetPad(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN);
			chThdSleep(1);
		}

		// Generate start then stop condition
		palClearPad(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN);
		chThdSleep(1);
		palClearPad(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN);
		chThdSleep(1);
		palSetPad(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN);
		chThdSleep(1);
		palSetPad(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN);

		palSetPadMode(HW_I2C_SCL_PORT, HW_I2C_SCL_PIN,
				PAL_MODE_ALTERNATE(HW_I2C_GPIO_AF) |
				PAL_STM32_OTYPE_OPENDRAIN |
				PAL_STM32_OSPEED_MID1 |
				PAL_STM32_PUDR_PULLUP);

		palSetPadMode(HW_I2C_SDA_PORT, HW_I2C_SDA_PIN,
				PAL_MODE_ALTERNATE(HW_I2C_GPIO_AF) |
				PAL_STM32_OTYPE_OPENDRAIN |
				PAL_STM32_OSPEED_MID1 |
				PAL_STM32_PUDR_PULLUP);

		HW_I2C_DEV.state = I2C_STOP;
		i2cStart(&HW_I2C_DEV, &i2cfg);

		i2cReleaseBus(&HW_I2C_DEV);
	}
}

// ---------------------------------------------------------------------------
// Phase map diagnostic
//
// Bypasses the FOC loop: pauses the FOC ADC interrupt, drives TIM1 directly
// with a small DC voltage vector along each PWM channel in turn, and measures
// how each current sensor responds. Ramps up slowly and aborts as soon as
// either sensor exceeds the abort current. The watchdog is fed manually while
// the FOC interrupt is paused.
// ---------------------------------------------------------------------------

static void pm_feed_sleep_ms(int ms) {
	for (int i = 0;i < ms;i++) {
		timeout_feed_WDT(THREAD_MCPWM);
		chThdSleepMilliseconds(1);
	}
	timeout_feed_WDT(THREAD_MCPWM);
}

static float pm_adc_avg(int ind, int n) {
	float sum = 0.0;
	for (int i = 0;i < n;i++) {
		sum += (float)ADC_Value[ind];
		timeout_feed_WDT(THREAD_MCPWM);
		chThdSleepMicroseconds(300);
	}
	return sum / (float)n;
}

static void pm_set_duty(float d1, float d2, float d3) {
	uint32_t top = TIM1->ARR;
	TIM1->CR1 |= TIM_CR1_UDIS;
	TIM1->CCR1 = (uint32_t)(d1 * (float)top);
	TIM1->CCR2 = (uint32_t)(d2 * (float)top);
	TIM1->CCR3 = (uint32_t)(d3 * (float)top);
	TIM1->CR1 &= ~TIM_CR1_UDIS;
}

static void pm_pwm_enable(void) {
	TIM_SelectOCxM(TIM1, TIM_Channel_1, TIM_OCMode_PWM1);
	TIM_CCxCmd(TIM1, TIM_Channel_1, TIM_CCx_Enable);
	TIM_CCxNCmd(TIM1, TIM_Channel_1, TIM_CCxN_Enable);
	TIM_SelectOCxM(TIM1, TIM_Channel_2, TIM_OCMode_PWM1);
	TIM_CCxCmd(TIM1, TIM_Channel_2, TIM_CCx_Enable);
	TIM_CCxNCmd(TIM1, TIM_Channel_2, TIM_CCxN_Enable);
	TIM_SelectOCxM(TIM1, TIM_Channel_3, TIM_OCMode_PWM1);
	TIM_CCxCmd(TIM1, TIM_Channel_3, TIM_CCx_Enable);
	TIM_CCxNCmd(TIM1, TIM_Channel_3, TIM_CCxN_Enable);
	TIM_GenerateEvent(TIM1, TIM_EventSource_COM);
}

// Same as stop_pwm_hw() in mcpwm_foc.c
static void pm_pwm_disable(void) {
	TIM_SelectOCxM(TIM1, TIM_Channel_1, TIM_ForcedAction_InActive);
	TIM_CCxCmd(TIM1, TIM_Channel_1, TIM_CCx_Enable);
	TIM_CCxNCmd(TIM1, TIM_Channel_1, TIM_CCxN_Disable);
	TIM_SelectOCxM(TIM1, TIM_Channel_2, TIM_ForcedAction_InActive);
	TIM_CCxCmd(TIM1, TIM_Channel_2, TIM_CCx_Enable);
	TIM_CCxNCmd(TIM1, TIM_Channel_2, TIM_CCxN_Disable);
	TIM_SelectOCxM(TIM1, TIM_Channel_3, TIM_ForcedAction_InActive);
	TIM_CCxCmd(TIM1, TIM_Channel_3, TIM_CCx_Enable);
	TIM_CCxNCmd(TIM1, TIM_Channel_3, TIM_CCxN_Disable);
	TIM_GenerateEvent(TIM1, TIM_EventSource_COM);
}

static void terminal_phase_map(int argc, const char **argv) {
	float duty = 0.03;
	float ilim = 20.0;

	if (argc >= 2) {
		sscanf(argv[1], "%f", &duty);
	}
	if (argc >= 3) {
		sscanf(argv[2], "%f", &ilim);
	}

	utils_truncate_number(&duty, 0.005, 0.08);
	utils_truncate_number(&ilim, 2.0, 40.0);

	if (mc_interface_get_fault() != FAULT_CODE_NONE) {
		commands_printf("Active fault, aborting. Clear it first.\n");
		return;
	}

	mc_interface_release_motor();
	chThdSleepMilliseconds(50);

	if (mc_interface_get_state() != MC_STATE_OFF) {
		commands_printf("Motor is not stopped, aborting.\n");
		return;
	}

	const float a_per_count = (V_REG / 4095.0) / (CURRENT_AMP_GAIN * CURRENT_SHUNT_RES);
	const char *ch_name[3] = {"CH1 (PA8/PB13, U)", "CH2 (PA9/PB14, V)", "CH3 (PA10/PB15, W)"};

	commands_printf("Phase map: duty step %.3f, abort at %.1f A, %.3f A/count",
			(double)duty, (double)ilim, (double)a_per_count);

	const float base1 = pm_adc_avg(ADC_IND_CURR1, 64);
	const float base2 = pm_adc_avg(ADC_IND_CURR2, 64);

	float delta[3][2] = {{0}};
	bool aborted = false;
	int abort_vec = -1;
	float abort_c1 = 0.0, abort_c2 = 0.0;

	// Pause the FOC interrupt so it does not overwrite the duty cycles.
	ADC_ITConfig(ADC1, ADC_IT_JEOC, DISABLE);
	pm_feed_sleep_ms(2);

	for (int v = 0;v < 3 && !aborted;v++) {
		pm_set_duty(0.5, 0.5, 0.5);
		pm_pwm_enable();
		pm_feed_sleep_ms(5);

		for (float a = 0.002;a <= duty + 1e-6;a += 0.002) {
			float d[3];
			for (int k = 0;k < 3;k++) {
				d[k] = 0.5 + (k == v ? a : -a / 2.0);
			}
			pm_set_duty(d[0], d[1], d[2]);
			pm_feed_sleep_ms(2);

			float c1 = ((float)ADC_Value[ADC_IND_CURR1] - base1) * a_per_count;
			float c2 = ((float)ADC_Value[ADC_IND_CURR2] - base2) * a_per_count;
			if (fabsf(c1) > ilim || fabsf(c2) > ilim) {
				aborted = true;
				abort_vec = v;
				abort_c1 = c1;
				abort_c2 = c2;
				break;
			}
		}

		if (!aborted) {
			pm_feed_sleep_ms(20);
			delta[v][0] = pm_adc_avg(ADC_IND_CURR1, 32) - base1;
			delta[v][1] = pm_adc_avg(ADC_IND_CURR2, 32) - base2;
		}

		pm_set_duty(0.5, 0.5, 0.5);
		pm_feed_sleep_ms(5);
		pm_pwm_disable();
		pm_feed_sleep_ms(50);
	}

	pm_pwm_disable();
	ADC_ITConfig(ADC1, ADC_IT_JEOC, ENABLE);

	if (aborted) {
		commands_printf("ABORTED on %s: sensor1 %.1f A, sensor2 %.1f A exceeded the limit.",
				ch_name[abort_vec], (double)abort_c1, (double)abort_c2);
		commands_printf("Try a smaller duty, e.g. oshe_phase_map 0.01\n");
		return;
	}

	commands_printf("Vector along        Sensor1 J3/PC0        Sensor2 J5/PC1");
	for (int v = 0;v < 3;v++) {
		commands_printf("%-20s %7.1f cnt %6.1f A   %7.1f cnt %6.1f A",
				ch_name[v],
				(double)delta[v][0], (double)(delta[v][0] * a_per_count),
				(double)delta[v][1], (double)(delta[v][1] * a_per_count));
	}

	for (int s = 0;s < 2;s++) {
		int best = 0;
		for (int v = 1;v < 3;v++) {
			if (fabsf(delta[v][s]) > fabsf(delta[best][s])) {
				best = v;
			}
		}

		float mag = fabsf(delta[best][s]);
		if (mag < 6.0) {
			commands_printf("Sensor%d: too little response (%.1f counts). Increase duty.", s + 1, (double)mag);
			continue;
		}

		commands_printf("Sensor%d measures %s, reading %s when current flows OUT to the motor%s",
				s + 1, ch_name[best],
				delta[best][s] > 0.0 ? "RISES" : "FALLS",
				delta[best][s] > 0.0 ? " (no inversion)." : " (needs INVERTED_SHUNT_POLARITY).");
	}

	commands_printf("Firmware assumes: Sensor1 on CH3, Sensor2 on CH2, both RISE (no inversion).\n");
}
