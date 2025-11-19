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
#include "touch.h"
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
// Game states
#define MENU 0
#define PLAYING 1
#define GAME_OVER 2

// Direction defines
#define UP 0
#define DOWN 1
#define LEFT 2
#define RIGHT 3

// Game configuration
#define GRID_SIZE 10
#define GRID_WIDTH 20
#define GRID_HEIGHT 24
#define GRID_OFFSET_X 20
#define GRID_OFFSET_Y 80

#define MAX_SNAKE_LENGTH 100

// Snake structure
typedef struct {
    uint8_t x;
    uint8_t y;
} Point;

Point snake[MAX_SNAKE_LENGTH];
uint8_t snake_length = 3;
uint8_t direction = RIGHT;
uint8_t next_direction = RIGHT;
Point food;
uint8_t game_state = MENU;
uint16_t score = 0;
uint8_t game_speed = 10; // Timer ticks (lower = faster)
uint8_t speed_counter = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void system_init();
void test_LedDebug();

// Snake game functions
void snake_init();
void draw_menu();
void draw_game();
void draw_game_over();
void generate_food();
void move_snake();
uint8_t check_collision();
uint8_t check_food();
void process_touch();
uint8_t is_touch_in_area(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void draw_grid();
void draw_snake();
void draw_food();
void draw_button(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, const char* text, uint16_t bg_color);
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
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
  system_init();
  // touch_Adjust(); // Comment out calibration - only needed on first use
  snake_init();
  draw_menu();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  // Scan touch screen continuously for better responsiveness
	  touch_Scan();
	  
	  // Process touch input
	  process_touch();
	  
	  // 50ms task
	  if(flag_timer2 == 1){
		  flag_timer2 = 0;
		  
		  if(game_state == PLAYING){
			  speed_counter++;
			  if(speed_counter >= game_speed){
				  speed_counter = 0;
				  move_snake();
				  
				  if(check_collision()){
					  game_state = GAME_OVER;
					  draw_game_over();
				  } else if(check_food()){
					  snake_length++;
					  score += 10;
					  generate_food();
					  // Increase speed every 50 points
					  if(score % 50 == 0 && game_speed > 3){
						  game_speed--;
					  }
					  draw_game();
				  } else {
					  draw_snake();
				  }
			  }
		  }
		  
		  test_LedDebug();
	  }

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
	button_init();
	lcd_init();
	touch_init();
	setTimer2(50);
}

uint8_t count_led_debug = 0;

void test_LedDebug(){
	count_led_debug = (count_led_debug + 1)%20;
	if(count_led_debug == 0){
		HAL_GPIO_TogglePin(DEBUG_LED_GPIO_Port, DEBUG_LED_Pin);
	}
}

// Initialize snake game
void snake_init(){
	snake_length = 3;
	direction = RIGHT;
	next_direction = RIGHT;
	score = 0;
	game_speed = 10;
	speed_counter = 0;
	
	// Initialize snake position (center-left)
	snake[0].x = 5;
	snake[0].y = 12;
	snake[1].x = 4;
	snake[1].y = 12;
	snake[2].x = 3;
	snake[2].y = 12;
	
	// Generate first food
	generate_food();
}

// Draw menu screen
void draw_menu(){
	lcd_Clear(BLACK);
	lcd_ShowStr(40, 60, "SNAKE GAME", WHITE, BLACK, 24, 0);
	lcd_ShowStr(60, 100, "Classic", CYAN, BLACK, 16, 0);
	
	// Draw START button
	draw_button(60, 150, 180, 200, "START", GREEN);
	
	// Instructions
	lcd_ShowStr(20, 230, "Touch buttons to", WHITE, BLACK, 16, 0);
	lcd_ShowStr(30, 250, "control snake", WHITE, BLACK, 16, 0);
}

// Draw game screen
void draw_game(){
	lcd_Clear(BLACK);
	
	// Draw title
	lcd_ShowStr(50, 10, "SNAKE GAME", WHITE, BLACK, 16, 0);
	
	// Draw score
	char score_str[20];
	sprintf(score_str, "Score: %d", score);
	lcd_ShowStr(10, 35, score_str, YELLOW, BLACK, 16, 0);
	
	// Draw grid border
	lcd_DrawRectangle(GRID_OFFSET_X - 2, GRID_OFFSET_Y - 2, 
	                  GRID_OFFSET_X + GRID_WIDTH * GRID_SIZE + 2, 
	                  GRID_OFFSET_Y + GRID_HEIGHT * GRID_SIZE + 2, WHITE);
	
	// Draw control buttons (all in one row at top)
	draw_button(15, 55, 60, 75, "LT", BLUE);
	draw_button(70, 55, 115, 75, "UP", BLUE);
	draw_button(125, 55, 170, 75, "DN", BLUE);
	draw_button(180, 55, 225, 75, "RT", BLUE);
	
	// Draw snake and food
	draw_snake();
	draw_food();
}

// Draw game over screen
void draw_game_over(){
	lcd_Fill(0, 100, 240, 220, BLACK);
	lcd_ShowStr(50, 110, "GAME OVER!", RED, BLACK, 24, 0);
	
	char score_str[30];
	sprintf(score_str, "Final Score: %d", score);
	lcd_ShowStr(40, 150, score_str, YELLOW, BLACK, 16, 0);
	
	// Draw RESTART button
	draw_button(60, 190, 180, 230, "RESTART", GREEN);
}

// Generate random food position
void generate_food(){
	uint8_t valid = 0;
	while(!valid){
		food.x = rand() % GRID_WIDTH;
		food.y = rand() % GRID_HEIGHT;
		
		// Check if food is not on snake
		valid = 1;
		for(uint8_t i = 0; i < snake_length; i++){
			if(snake[i].x == food.x && snake[i].y == food.y){
				valid = 0;
				break;
			}
		}
	}
}

// Move snake
void move_snake(){
	// Update direction (can't reverse)
	if((direction == UP && next_direction != DOWN) ||
	   (direction == DOWN && next_direction != UP) ||
	   (direction == LEFT && next_direction != RIGHT) ||
	   (direction == RIGHT && next_direction != LEFT)){
		direction = next_direction;
	}
	
	// Move body
	for(int i = snake_length - 1; i > 0; i--){
		snake[i] = snake[i-1];
	}
	
	// Move head
	switch(direction){
		case UP:
			snake[0].y--;
			break;
		case DOWN:
			snake[0].y++;
			break;
		case LEFT:
			snake[0].x--;
			break;
		case RIGHT:
			snake[0].x++;
			break;
	}
}

// Check collision with walls or self
uint8_t check_collision(){
	// Check wall collision
	if(snake[0].x >= GRID_WIDTH || snake[0].y >= GRID_HEIGHT){
		return 1;
	}
	
	// Check self collision
	for(uint8_t i = 1; i < snake_length; i++){
		if(snake[0].x == snake[i].x && snake[0].y == snake[i].y){
			return 1;
		}
	}
	
	return 0;
}

// Check if snake ate food
uint8_t check_food(){
	if(snake[0].x == food.x && snake[0].y == food.y){
		return 1;
	}
	return 0;
}

// Draw grid (optional)
void draw_grid(){
	for(uint8_t i = 0; i <= GRID_WIDTH; i++){
		for(uint8_t j = 0; j <= GRID_HEIGHT; j++){
			lcd_DrawPoint(GRID_OFFSET_X + i * GRID_SIZE, 
			              GRID_OFFSET_Y + j * GRID_SIZE, DARKBLUE);
		}
	}
}

// Draw snake
void draw_snake(){
	// Clear old tail position if not growing
	static Point old_tail = {0, 0};
	if(game_state == PLAYING){
		lcd_Fill(GRID_OFFSET_X + old_tail.x * GRID_SIZE, 
		         GRID_OFFSET_Y + old_tail.y * GRID_SIZE,
		         GRID_OFFSET_X + old_tail.x * GRID_SIZE + GRID_SIZE - 1,
		         GRID_OFFSET_Y + old_tail.y * GRID_SIZE + GRID_SIZE - 1, BLACK);
	}
	
	// Draw head (different color)
	lcd_Fill(GRID_OFFSET_X + snake[0].x * GRID_SIZE, 
	         GRID_OFFSET_Y + snake[0].y * GRID_SIZE,
	         GRID_OFFSET_X + snake[0].x * GRID_SIZE + GRID_SIZE - 1,
	         GRID_OFFSET_Y + snake[0].y * GRID_SIZE + GRID_SIZE - 1, YELLOW);
	
	// Draw body
	for(uint8_t i = 1; i < snake_length; i++){
		lcd_Fill(GRID_OFFSET_X + snake[i].x * GRID_SIZE, 
		         GRID_OFFSET_Y + snake[i].y * GRID_SIZE,
		         GRID_OFFSET_X + snake[i].x * GRID_SIZE + GRID_SIZE - 1,
		         GRID_OFFSET_Y + snake[i].y * GRID_SIZE + GRID_SIZE - 1, GREEN);
	}
	
	old_tail = snake[snake_length - 1];
}

// Draw food
void draw_food(){
	lcd_Fill(GRID_OFFSET_X + food.x * GRID_SIZE, 
	         GRID_OFFSET_Y + food.y * GRID_SIZE,
	         GRID_OFFSET_X + food.x * GRID_SIZE + GRID_SIZE - 1,
	         GRID_OFFSET_Y + food.y * GRID_SIZE + GRID_SIZE - 1, RED);
}

// Draw button helper
void draw_button(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, const char* text, uint16_t bg_color){
	lcd_Fill(x1, y1, x2, y2, bg_color);
	lcd_DrawRectangle(x1, y1, x2, y2, WHITE);
	
	uint16_t text_x = x1 + (x2 - x1) / 2 - strlen(text) * 4;
	uint16_t text_y = y1 + (y2 - y1) / 2 - 8;
	lcd_ShowStr(text_x, text_y, (char*)text, WHITE, bg_color, 16, 0);
}

// Check if touch is in area
uint8_t is_touch_in_area(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2){
	if(!touch_IsTouched()) return 0;
	uint16_t x = touch_GetX();
	uint16_t y = touch_GetY();
	return (x >= x1 && x <= x2 && y >= y1 && y <= y2);
}

// Process touch input
void process_touch(){
	static uint8_t touch_released = 1;
	
	if(!touch_IsTouched()){
		touch_released = 1;
		return;
	}
	
	if(!touch_released) return;
	
	switch(game_state){
		case MENU:
			// Check START button
			if(is_touch_in_area(60, 150, 180, 200)){
				touch_released = 0;
				game_state = PLAYING;
				snake_init();
				draw_game();
			}
			break;
			
		case PLAYING:
			// Check direction buttons (all in one row)
			if(is_touch_in_area(15, 55, 60, 75)){ // LEFT
				touch_released = 0;
				next_direction = LEFT;
			}
			else if(is_touch_in_area(70, 55, 115, 75)){ // UP
				touch_released = 0;
				next_direction = UP;
			}
			else if(is_touch_in_area(125, 55, 170, 75)){ // DOWN
				touch_released = 0;
				next_direction = DOWN;
			}
			else if(is_touch_in_area(180, 55, 225, 75)){ // RIGHT
				touch_released = 0;
				next_direction = RIGHT;
			}
			break;
			
		case GAME_OVER:
			// Check RESTART button
			if(is_touch_in_area(60, 190, 180, 230)){
				touch_released = 0;
				game_state = PLAYING;
				snake_init();
				draw_game();
			}
			break;
	}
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
