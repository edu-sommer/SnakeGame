/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "i2c.h"
#include "spi.h"
#include "usart.h"
#include "gpio.h"
#include "stm32f4xx_hal.h"
#include "mpu6500.h"
#include "nokia5110.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <time.h>

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

// --- Configurações do Jogo ---
#define SCREEN_WIDTH    PCD8544_WIDTH   // 84 pixels
#define SCREEN_HEIGHT   PCD8544_HEIGHT  // 48 pixels
#define PIXEL_SIZE      2                 // Tamanho de cada "bloco" do jogo (cobra, comida)
#define BORDER_WIDTH    2                 // Largura da borda em pixels
#define INITIAL_SNAKE_LENGTH 4			  // Tamanho inicial
#define SNAKE_SPEED_MS  200              // Velocidade
#define ACCEL_THRESHOLD 5000              // Sensibilidade da inclinação para mudar direção (ajustar experimentalmente)
#define GAME_AREA_WIDTH (SCREEN_WIDTH / PIXEL_SIZE)		// largura da area do jogo
#define GAME_AREA_HEIGHT (SCREEN_HEIGHT / PIXEL_SIZE)	// altura da area do jogo
#define MAX_SNAKE_LENGTH (GAME_AREA_WIDTH * GAME_AREA_HEIGHT)	// Tamanho maximo da cobra até cobrir toda tela

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct {
    int x;
    int y;
} Point;

typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT
} Direction;

Point snake[MAX_SNAKE_LENGTH];
int snake_length;
Point food;
Direction current_direction;
bool game_over;
int score;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c2;

SPI_HandleTypeDef hspi2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI2_Init(void);
static void MX_I2C2_Init(void);
/* USER CODE BEGIN PFP */

void Game_Init(void);
void Game_PlaceFood(void);
void Game_HandleInput(void);
void Game_Update(void);
void Game_DrawPixel(int x, int y);
void Game_Draw(void);
void Show_GameOver_Screen(void);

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
  MX_USART2_UART_Init();
  MX_SPI2_Init();
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */


      // Inicializa o Display
      PCD8544_Init(PCD8544_LCD_CONTRAST);
      PCD8544_Clear();
      PCD8544_GotoXY(12, 12);
      PCD8544_Puts("Verificando", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
      PCD8544_Refresh();
      PCD8544_GotoXY(33, 22);
      PCD8544_Puts("MPU", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
      PCD8544_Refresh();
      HAL_Delay(500); // Pequena pausa
      HAL_Delay(500); // Pequena pausa


      // Inicializa o MPU6500
      if (MPU6500_Init(&hi2c2) != HAL_OK) {
          PCD8544_Clear();
          PCD8544_GotoXY(0, 0);
          PCD8544_Puts("Erro MPU!", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
          PCD8544_Refresh();
          Error_Handler(); // Trava se o MPU não inicializar
      }
      else{
    	  PCD8544_Clear();
    	  PCD8544_GotoXY(5, 12);
    	  PCD8544_Puts("Jogo Iniciando", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
    	  PCD8544_Refresh();
    	  HAL_Delay(500); // Pequena pausa
    	  PCD8544_GotoXY(34, 19);
    	  PCD8544_Puts(".", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
    	  PCD8544_Refresh();
    	  HAL_Delay(500); // Pequena pausa
    	  PCD8544_GotoXY(40, 19);
    	  PCD8544_Puts(".", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
    	  PCD8544_Refresh();
    	  HAL_Delay(500); // Pequena pausa
    	  PCD8544_GotoXY(46, 19);
    	  PCD8544_Puts(".", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
    	  PCD8544_Refresh();
    	  HAL_Delay(500); // Pequena pausa

      }

      // *** Aleatoriza o local de nasciento da comida ***
          int16_t accelSeedData[3];
          unsigned int seed = HAL_GetTick(); // Começa com o Tick
          if (MPU6500_Read_Accel(&hi2c2, accelSeedData) == HAL_OK) {
              seed ^= (unsigned int)accelSeedData[0];
              seed ^= (unsigned int)accelSeedData[1];
              seed ^= (unsigned int)accelSeedData[2];
          }
          srand(seed);

      // Inicializa o Jogo (após MPU OK)
      Game_Init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
	  if (!game_over) {
	      Game_HandleInput();
	      Game_Update();
	      Game_Draw();
	      HAL_Delay(SNAKE_SPEED_MS);
	  } else {
	   // Exibe tela de Game Over e para aqui
	   Show_GameOver_Screen();

	   	   while(1) {
	   	   }
	  }
    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

// --- Implementação das Funções do Jogo ---

void Game_Init(void) {
    game_over = false;
    score = 0;
    snake_length = INITIAL_SNAKE_LENGTH;
    current_direction = RIGHT;
    // Ajusta posição inicial para dentro da borda de 2px
    int start_x = GAME_AREA_WIDTH / 2;
    int start_y = GAME_AREA_HEIGHT / 2;
    // Garante que comece pelo menos na coordenada 1 (dentro da borda interna)
    if (start_x <= 1) start_x = 2;
    if (start_y <= 1) start_y = 2;

    for (int i = 0; i < snake_length; ++i) {
        int current_x = start_x - i;
        if (current_x <= 0) current_x = 1; // Ajusta cauda inicial para não começar na borda externa
        snake[i].x = current_x;
        snake[i].y = start_y;
    }
    Game_PlaceFood();
    PCD8544_Clear();
    PCD8544_Refresh();
}

void Game_PlaceFood(void) {
    bool placed_on_snake_or_wall;
    // *** Calcula limites internos, permitindo a borda interna (coord 1 e MAX-2) ***
    int min_coord = 1; // Primeira coordenada válida é 1 (0 é borda externa)
    int max_x_coord = GAME_AREA_WIDTH - 2; // Última coordenada X válida é MAX-2
    int max_y_coord = GAME_AREA_HEIGHT - 2; // Última coordenada Y válida é MAX-2

    do {
        placed_on_snake_or_wall = false;
        // Gera coordenadas X e Y DENTRO das bordas externas (incluindo a borda interna)
        if (max_x_coord < min_coord || max_y_coord < min_coord) {
             food.x = GAME_AREA_WIDTH / 2;
             food.y = GAME_AREA_HEIGHT / 2;
             break;
        }
        food.x = min_coord + (rand() % (max_x_coord - min_coord + 1));
        food.y = min_coord + (rand() % (max_y_coord - min_coord + 1));

        for (int i = 0; i < snake_length; ++i) {
            if (snake[i].x == food.x && snake[i].y == food.y) {
                placed_on_snake_or_wall = true;
                break;
            }
        }
    } while (placed_on_snake_or_wall);
}

void Game_HandleInput(void) {
    int16_t accelData[3];
    if (MPU6500_Read_Accel(&hi2c2, accelData) == HAL_OK) {
        int16_t accel_x = accelData[0];
        int16_t accel_y = accelData[1];
        if (abs(accel_x) > abs(accel_y) && abs(accel_x) > ACCEL_THRESHOLD) {
            if (accel_x < -ACCEL_THRESHOLD && current_direction != DOWN) { current_direction = UP; }
            else if (accel_x > ACCEL_THRESHOLD && current_direction != UP) { current_direction = DOWN; }
        } else if (abs(accel_y) > abs(accel_x) && abs(accel_y) > ACCEL_THRESHOLD) {
            if (accel_y < -ACCEL_THRESHOLD && current_direction != RIGHT) { current_direction = LEFT; }
            else if (accel_y > ACCEL_THRESHOLD && current_direction != LEFT) { current_direction = RIGHT; }
        }
    }
}

void Game_Update(void) {
    Point next_head = snake[0];
    switch (current_direction) {
        case UP:    next_head.y--; break;
        case DOWN:  next_head.y++; break;
        case LEFT:  next_head.x--; break;
        case RIGHT: next_head.x++; break;
    }

    // *** Verifica colisão com a borda EXTERNA (coordenadas 0 e MAX-1) ***
    if (next_head.x <= 0 || next_head.x >= GAME_AREA_WIDTH - 1 ||
        next_head.y <= 0 || next_head.y >= GAME_AREA_HEIGHT - 1 ) {
        game_over = true; return;
    }

    for (int i = 1; i < snake_length; ++i) {
        if (snake[i].x == next_head.x && snake[i].y == next_head.y) {
            game_over = true; return;
        }
    }
    bool ate_food = (next_head.x == food.x && next_head.y == food.y);
    for (int i = snake_length - 1; i > 0; --i) { snake[i] = snake[i - 1]; }
    snake[0] = next_head;
    if (ate_food) {
        score++;
        if (snake_length < MAX_SNAKE_LENGTH) { snake_length++; }
        Game_PlaceFood();
    }
}

void Game_DrawPixel(int x, int y) {
    int screen_x = x * PIXEL_SIZE;
    int screen_y = y * PIXEL_SIZE;
    for (int i = 0; i < PIXEL_SIZE; ++i) {
        for (int j = 0; j < PIXEL_SIZE; ++j) {
            // Pequena verificação extra para garantir que não desenhe fora da tela física
            if ((screen_x + i >= 0 && screen_x + i < SCREEN_WIDTH) && (screen_y + j >= 0 && screen_y + j < SCREEN_HEIGHT)) {
                 PCD8544_DrawPixel(screen_x + i, screen_y + j, PCD8544_Pixel_Set);
            }
        }
    }
}

void Game_Draw(void) {
    PCD8544_Clear();
    // Desenha borda de 2 pixels
    PCD8544_DrawRectangle(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1, PCD8544_Pixel_Set);
    PCD8544_DrawRectangle(1, 1, SCREEN_WIDTH - 2, SCREEN_HEIGHT - 2, PCD8544_Pixel_Set);

    // Desenha comida e cobra (coordenadas lógicas já estão corretas)
    Game_DrawPixel(food.x, food.y);
    for (int i = 0; i < snake_length; ++i) { Game_DrawPixel(snake[i].x, snake[i].y); }
    PCD8544_Refresh();
}

void Show_GameOver_Screen(void) {
    PCD8544_Clear();
    PCD8544_GotoXY(10, 1 * PCD8544_CHAR5x7_HEIGHT);
    PCD8544_Puts("Game Over!", PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
    char score_str[15];
    sprintf(score_str, "Score: %d", score);
    PCD8544_GotoXY(10, 3 * PCD8544_CHAR5x7_HEIGHT);
    PCD8544_Puts(score_str, PCD8544_Pixel_Set, PCD8544_FontSize_5x7);
    PCD8544_Refresh();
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C2_Init(void)
{

  /* USER CODE BEGIN I2C2_Init 0 */

  /* USER CODE END I2C2_Init 0 */

  /* USER CODE BEGIN I2C2_Init 1 */

  /* USER CODE END I2C2_Init 1 */
  hi2c2.Instance = I2C2;
  hi2c2.Init.ClockSpeed = 100000;
  hi2c2.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c2.Init.OwnAddress1 = 0;
  hi2c2.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c2.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c2.Init.OwnAddress2 = 0;
  hi2c2.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c2.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C2_Init 2 */

  /* USER CODE END I2C2_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, SPI2_DC_Pin|SPI2_CE_Pin|SPI2_RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : SPI2_DC_Pin SPI2_CS_Pin SPI2_RST_Pin */
  GPIO_InitStruct.Pin = SPI2_DC_Pin|SPI2_CE_Pin|SPI2_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
