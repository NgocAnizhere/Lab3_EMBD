/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fsmc.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "software_timer.h"
#include "led_7seg.h"
#include "button.h"
#include "lcd.h"
#include "picture.h"
#include "ds3231.h"
#include "sensor.h"
#include "buzzer.h"
#include "uart.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void system_init();
void test_LedDebug();
void exercise1_EnvironmentMonitor();
void exercise2_PowerChart();
uint8_t isButtonUp();
uint8_t isButtonDown();
uint8_t isButtonLeft();
uint8_t isButtonRight();
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM2_Init();
  MX_SPI1_Init();
  MX_FSMC_Init();
  MX_I2C1_Init();
  MX_TIM13_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  system_init();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  lcd_Clear(BLACK);
  uint8_t display_mode = 0; // 0: Exercise 1, 1: Exercise 2
  uint8_t mode_changed = 1;
  
  while (1)
  {
	  while(!flag_timer2);
	  flag_timer2 = 0;
	  button_Scan();
	  test_LedDebug();
	  
	  // Button Left - Switch to Exercise 1
	  if(isButtonLeft()){
		  if(display_mode != 0){
			  display_mode = 0;
			  mode_changed = 1;
			  lcd_Clear(BLACK);
		  }
	  }
	  
	  // Button Right - Switch to Exercise 2
	  if(isButtonRight()){
		  if(display_mode != 1){
			  display_mode = 1;
			  mode_changed = 1;
			  lcd_Clear(BLACK);
		  }
	  }
	  
	  // Run selected exercise
	  if(display_mode == 0){
		  exercise1_EnvironmentMonitor();
	  } else {
		  exercise2_PowerChart();
	  }
	  
	  mode_changed = 0;
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 8;
  RCC_OscInitStruct.PLL.PLLN = 168;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV4;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void system_init(){
	  timer_init();
	  led7_init();
	  button_init();
	  lcd_init();
	  ds3231_init();
	  sensor_init();
	  buzzer_init();
	  uart_init_rs232();
	  setTimer2(50);
}

uint8_t count_led_debug = 0;

void test_LedDebug(){
	count_led_debug = (count_led_debug + 1)%20;
	if(count_led_debug == 0){
		HAL_GPIO_TogglePin(DEBUG_LED_GPIO_Port, DEBUG_LED_Pin);
	}
}

// Button helper functions
uint8_t isButtonUp(){
	if(button_count[3] == 1) return 1;
	return 0;
}

uint8_t isButtonDown(){
	if(button_count[7] == 1) return 1;
	return 0;
}

uint8_t isButtonLeft(){
	if(button_count[15] == 1) return 1;
	return 0;
}

uint8_t isButtonRight(){
	if(button_count[11] == 1) return 1;
	return 0;
}

// Exercise 1: Environmental Monitoring System
uint8_t count_sensor_read = 0;
uint8_t count_display_update = 0;
uint8_t count_uart_send = 0;
uint8_t count_alarm_uart_send = 0;
uint8_t count_buzzer_beep = 0;
uint8_t count_led7seg = 0;
uint8_t alarm_state = 0;  // 0: normal, 1: alarm
uint8_t buzzer_beep_state = 0;  // 0: off, 1: on
uint8_t buzzer_enabled = 1;  // 0: disabled, 1: enabled

void exercise1_EnvironmentMonitor(){
	// Button Up - Toggle buzzer on/off
	if(isButtonUp()){
		buzzer_enabled = !buzzer_enabled;
		if(!buzzer_enabled){
			buzzer_SetVolume(0);  // Turn off buzzer immediately
		}
	}
	
	// Read sensors every 1s (20 * 50ms)
	count_sensor_read = (count_sensor_read + 1) % 20;
	if(count_sensor_read == 0){
		sensor_Read();
		ds3231_ReadTime();
	}
	
	// Update LCD display every 500ms (10 * 50ms)
	count_display_update = (count_display_update + 1) % 10;
	if(count_display_update == 0){
		// Calculate values
		float voltage = sensor_GetVoltage();
		float current = sensor_GetCurrent();
		float power = voltage * current;  // Power in mW
		uint16_t light = sensor_GetLight();
		float temperature = sensor_GetTemperature();
		uint16_t potentiometer = sensor_GetPotentiometer();
		
		// Convert potentiometer to humidity (0-4095 -> 0-100%)
		uint8_t humidity = (potentiometer * 100) / 4095;
		
		// Determine light status
		char* light_status = (light > 2000) ? "Strong" : "Weak  ";
		
		// Check alarm condition (humidity > 70%)
		if(humidity > 70){
			alarm_state = 1;
		} else {
			alarm_state = 0;
			buzzer_SetVolume(0);  // Turn off buzzer when not in alarm
			buzzer_beep_state = 0;
			count_alarm_uart_send = 0;
		}
		
		// Display on LCD
		lcd_ShowStr(10, 10, "=== MODE 1: MONITOR ===", YELLOW, BLACK, 16, 0);
		lcd_ShowStr(10, 30, "[L]Menu [U]Buzzer", CYAN, BLACK, 16, 0);
		
		lcd_ShowStr(10, 55, "Power    :", GREEN, BLACK, 16, 0);
		lcd_ShowFloatNum(130, 55, power, 4, WHITE, BLACK, 16);
		lcd_ShowStr(185, 55, "mW ", WHITE, BLACK, 16, 0);
		
		lcd_ShowStr(10, 75, "Light    :", GREEN, BLACK, 16, 0);
		lcd_ShowStr(130, 75, light_status, WHITE, BLACK, 16, 0);
		
		lcd_ShowStr(10, 95, "Temp     :", GREEN, BLACK, 16, 0);
		lcd_ShowFloatNum(130, 95, temperature, 4, WHITE, BLACK, 16);
		lcd_ShowStr(185, 95, "C  ", WHITE, BLACK, 16, 0);
		
		lcd_ShowStr(10, 115, "Humidity :", GREEN, BLACK, 16, 0);
		lcd_ShowIntNum(130, 115, humidity, 3, WHITE, BLACK, 16);
		lcd_ShowStr(170, 115, "%   ", WHITE, BLACK, 16, 0);
		
		// Display alarm status
		if(alarm_state){
			lcd_ShowStr(10, 145, "STATUS: ALARM!      ", RED, BLACK, 16, 0);
			lcd_ShowStr(10, 165, "Humidity > 70%      ", RED, BLACK, 16, 0);
		} else {
			lcd_ShowStr(10, 145, "STATUS: NORMAL      ", GREEN, BLACK, 16, 0);
			lcd_ShowStr(10, 165, "                    ", BLACK, BLACK, 16, 0);
		}
		
		// Display buzzer status
		if(buzzer_enabled){
			lcd_ShowStr(10, 185, "Buzzer: ON ", CYAN, BLACK, 16, 0);
		} else {
			lcd_ShowStr(10, 185, "Buzzer: OFF", GRAY, BLACK, 16, 0);
		}
		
		// Display voltage and current info
		lcd_ShowStr(10, 205, "V:", CYAN, BLACK, 16, 0);
		lcd_ShowFloatNum(40, 205, voltage, 4, CYAN, BLACK, 16);
		lcd_ShowStr(95, 205, "I:", CYAN, BLACK, 16, 0);
		lcd_ShowFloatNum(125, 205, current, 4, CYAN, BLACK, 16);
	}
	
	// Send normal data via UART every 1s (20 * 50ms)
	count_uart_send = (count_uart_send + 1) % 20;
	if(count_uart_send == 0){
		float voltage = sensor_GetVoltage();
		float current = sensor_GetCurrent();
		float power = voltage * current;
		uint16_t light = sensor_GetLight();
		float temperature = sensor_GetTemperature();
		uint16_t potentiometer = sensor_GetPotentiometer();
		uint8_t humidity = (potentiometer * 100) / 4095;
		char* light_status = (light > 2000) ? "Strong" : "Weak";
		
		uart_Rs232SendString("\r\n========== ENVIRONMENTAL DATA ==========\r\n");
		uart_Rs232SendString("Time: ");
		uart_Rs232SendNum(ds3231_hours);
		uart_Rs232SendString(":");
		if(ds3231_min < 10) uart_Rs232SendString("0");
		uart_Rs232SendNum(ds3231_min);
		uart_Rs232SendString(":");
		if(ds3231_sec < 10) uart_Rs232SendString("0");
		uart_Rs232SendNum(ds3231_sec);
		uart_Rs232SendString("\r\n");
		
		uart_Rs232SendString("Power: ");
		uart_Rs232SendNumPercent((uint32_t)(power * 100));
		uart_Rs232SendString(" mW\r\n");
		
		uart_Rs232SendString("Light: ");
		uart_Rs232SendString(light_status);
		uart_Rs232SendString("\r\n");
		
		uart_Rs232SendString("Temperature: ");
		uart_Rs232SendNumPercent((uint32_t)(temperature * 100));
		uart_Rs232SendString(" C\r\n");
		
		uart_Rs232SendString("Humidity: ");
		uart_Rs232SendNum(humidity);
		uart_Rs232SendString(" %\r\n");
		
		if(alarm_state){
			uart_Rs232SendString("*** ALARM: HUMIDITY EXCEEDS 70% ***\r\n");
		}
		uart_Rs232SendString("========================================\r\n");
	}
	
	// Send alarm notification continuously every 1s when in alarm state
	// This runs independently from normal UART send
	count_alarm_uart_send = (count_alarm_uart_send + 1) % 20;
	if(alarm_state && count_alarm_uart_send == 0){
		uint16_t potentiometer = sensor_GetPotentiometer();
		uint8_t humidity = (potentiometer * 100) / 4095;
		
		uart_Rs232SendString("\r\n!!! ALARM ALERT !!!\r\n");
		uart_Rs232SendString("Time: ");
		uart_Rs232SendNum(ds3231_hours);
		uart_Rs232SendString(":");
		if(ds3231_min < 10) uart_Rs232SendString("0");
		uart_Rs232SendNum(ds3231_min);
		uart_Rs232SendString(":");
		if(ds3231_sec < 10) uart_Rs232SendString("0");
		uart_Rs232SendNum(ds3231_sec);
		uart_Rs232SendString("\r\n");
		uart_Rs232SendString("HUMIDITY: ");
		uart_Rs232SendNum(humidity);
		uart_Rs232SendString("% (> 70%)\r\n");
		uart_Rs232SendString("!!!!!!!!!!!!!!!!!!!!!\r\n");
	}
	
	// Buzzer alarm every 1s when in alarm state and buzzer is enabled
	if(alarm_state && buzzer_enabled){
		count_buzzer_beep = (count_buzzer_beep + 1) % 20;
		if(count_buzzer_beep == 0){
			buzzer_beep_state = !buzzer_beep_state;
			if(buzzer_beep_state){
				buzzer_SetVolume(50);  // Turn on buzzer
			} else {
				buzzer_SetVolume(0);   // Turn off buzzer
			}
		}
	} else if(!buzzer_enabled){
		buzzer_SetVolume(0);  // Ensure buzzer is off when disabled
	}
	
	// Update 7-segment LED display with time
	count_led7seg = (count_led7seg + 1) % 2;
	if(count_led7seg == 0){
		led7_Scan();
	}
	
	// Display time on 7-segment LED
	led7_SetDigit(ds3231_hours / 10, 0, 0);
	led7_SetDigit(ds3231_hours % 10, 1, 0);
	led7_SetDigit(ds3231_min / 10, 2, 0);
	led7_SetDigit(ds3231_min % 10, 3, 0);
	led7_SetColon(1);  // Show colon
}

// Exercise 2: Power Consumption Chart
#define MAX_CHART_POINTS 16
float power_history[MAX_CHART_POINTS];
uint8_t chart_index = 0;
uint8_t chart_count = 0;
uint8_t count_chart_sample = 0;
uint8_t count_chart_display = 0;

void exercise2_PowerChart(){
	// Button Down - Clear chart data
	if(isButtonDown()){
		for(uint8_t i = 0; i < MAX_CHART_POINTS; i++){
			power_history[i] = 0;
		}
		chart_index = 0;
		chart_count = 0;
		lcd_Clear(BLACK);
	}
	
	// Read sensors every 1s (20 * 50ms)
	count_sensor_read = (count_sensor_read + 1) % 20;
	if(count_sensor_read == 0){
		sensor_Read();
		ds3231_ReadTime();
	}
	
	// Sample power every 15s (300 * 50ms = 15000ms)
	uint8_t chart_updated = 0;
	count_chart_sample = (count_chart_sample + 1) % 300;
	if(count_chart_sample == 0){
		float voltage = sensor_GetVoltage();
		float current = sensor_GetCurrent();
		float power = voltage * current;  // Power in mW
		
		// Store in history
		power_history[chart_index] = power;
		chart_index = (chart_index + 1) % MAX_CHART_POINTS;
		if(chart_count < MAX_CHART_POINTS){
			chart_count++;
		}
		chart_updated = 1;  // Mark that chart needs redrawing
	}
	
	// Update display info every 1s (20 * 50ms)
	count_chart_display = (count_chart_display + 1) % 20;
	if(count_chart_display == 0 || chart_updated){
		float voltage = sensor_GetVoltage();
		float current = sensor_GetCurrent();
		float power = voltage * current;
		
		// Title
		lcd_ShowStr(10, 10, "=== MODE 2: CHART ===", YELLOW, BLACK, 16, 0);
		lcd_ShowStr(10, 30, "[L]Menu [D]Clear", CYAN, BLACK, 16, 0);
		
		// Current power value (update every second)
		lcd_ShowStr(10, 55, "Now: ", GREEN, BLACK, 16, 0);
		lcd_ShowFloatNum(60, 55, power, 4, WHITE, BLACK, 16);
		lcd_ShowStr(120, 55, "mW   ", WHITE, BLACK, 16, 0);
		
		// Chart info
		lcd_ShowStr(10, 75, "Interval: 15s", CYAN, BLACK, 16, 0);
		lcd_ShowStr(10, 95, "Points: ", CYAN, BLACK, 16, 0);
		lcd_ShowIntNum(80, 95, chart_count, 2, WHITE, BLACK, 16);
		lcd_ShowStr(110, 95, "/", WHITE, BLACK, 16, 0);
		lcd_ShowIntNum(125, 95, MAX_CHART_POINTS, 2, WHITE, BLACK, 16);
		
		// Only redraw chart when new data arrives or first time
		if(chart_updated){
			// Clear chart area completely
			lcd_Fill(15, 115, 225, 265, BLACK);
			
			// Draw chart if we have data
			if(chart_count >= 1){
				// Find min and max for scaling
				float min_power = power_history[0];
				float max_power = power_history[0];
				
				for(uint8_t i = 0; i < chart_count; i++){
					if(power_history[i] < min_power) min_power = power_history[i];
					if(power_history[i] > max_power) max_power = power_history[i];
				}
				
				// Add some margin
				float range = max_power - min_power;
				if(range < 10.0) range = 10.0;  // Minimum range of 10mW
				min_power -= range * 0.15;
				max_power += range * 0.15;
				if(min_power < 0) min_power = 0;
				
				// Display scale on the left (using size 16 to avoid rendering issues)
				lcd_ShowIntNum(15, 120, (uint16_t)max_power, 3, YELLOW, BLACK, 16);
				lcd_ShowIntNum(15, 165, (uint16_t)((max_power + min_power) / 2), 3, YELLOW, BLACK, 16);
				lcd_ShowIntNum(15, 210, (uint16_t)min_power, 3, YELLOW, BLACK, 16);
				
				// Chart background and axes (shifted right for scale)
				lcd_DrawRectangle(60, 120, 220, 220, WHITE);
				lcd_DrawLine(60, 170, 220, 170, GRAY); // Middle line
				
				// Draw lines connecting points
				uint16_t x_spacing = 160 / (MAX_CHART_POINTS - 1);
				if(chart_count == 1) x_spacing = 160;
				
				if(chart_count > 1){
					for(uint8_t i = 0; i < chart_count - 1; i++){
						// Calculate positions
						uint16_t x1 = 60 + (i * x_spacing);
						uint16_t x2 = 60 + ((i + 1) * x_spacing);
						
						// Scale y position (inverted because screen y increases downward)
						uint16_t y1 = 220 - (uint16_t)((power_history[i] - min_power) / (max_power - min_power) * 95);
						uint16_t y2 = 220 - (uint16_t)((power_history[i + 1] - min_power) / (max_power - min_power) * 95);
						
						// Clamp y values to chart area
						if(y1 < 125) y1 = 125;
						if(y1 > 215) y1 = 215;
						if(y2 < 125) y2 = 125;
						if(y2 > 215) y2 = 215;
						
						// Draw line
						lcd_DrawLine(x1, y1, x2, y2, CYAN);
					}
				}
				
				// Draw points only (no text labels on points)
				for(uint8_t i = 0; i < chart_count; i++){
					uint16_t x = 60 + (i * x_spacing);
					uint16_t y = 220 - (uint16_t)((power_history[i] - min_power) / (max_power - min_power) * 95);
					if(y < 125) y = 125;
					if(y > 215) y = 215;
					
					// Draw point
					lcd_DrawCircle(x, y, RED, 3, 1);
				}
				
				// Display current and last values below chart with proper font size
				lcd_ShowStr(15, 230, "Cur:", CYAN, BLACK, 16, 0);
				lcd_ShowIntNum(55, 230, (uint16_t)power_history[chart_count - 1], 4, WHITE, BLACK, 16);
				lcd_ShowStr(100, 230, "mW", WHITE, BLACK, 16, 0);
				
				lcd_ShowStr(130, 230, "Avg:", CYAN, BLACK, 16, 0);
				float avg = 0;
				for(uint8_t i = 0; i < chart_count; i++){
					avg += power_history[i];
				}
				avg /= chart_count;
				lcd_ShowIntNum(170, 230, (uint16_t)avg, 3, WHITE, BLACK, 16);
				lcd_ShowStr(205, 230, "mW", WHITE, BLACK, 16, 0);
				
			} else {
				// No data yet
				lcd_ShowStr(40, 160, "Waiting for data...", GRAY, BLACK, 16, 0);
				lcd_ShowStr(40, 180, "Sample in 15s", GRAY, BLACK, 16, 0);
			}
		}
	}
	
	// Update 7-segment LED display with time
	count_led7seg = (count_led7seg + 1) % 2;
	if(count_led7seg == 0){
		led7_Scan();
	}
	
	// Display time on 7-segment LED
	led7_SetDigit(ds3231_hours / 10, 0, 0);
	led7_SetDigit(ds3231_hours % 10, 1, 0);
	led7_SetDigit(ds3231_min / 10, 2, 0);
	led7_SetDigit(ds3231_min % 10, 3, 0);
	led7_SetColon(1);  // Show colon
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
