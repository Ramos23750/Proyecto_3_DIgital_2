/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2024 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ili9341.h"
#include "bitmaps.h"
#include "libneopixel.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
// ==========================================================//
//						ARQUITECTURA DE PARQUEOS			 //
// ==========================================================//
typedef struct{
	uint8_t state;				// OCUPADO: state == 1, LIBRE: state == 0
	uint16_t umbral;				// 0-255 (valor del ADC)
	// LCD parameters
	uint8_t pos_x;
	uint8_t pos_y;
} parqueos;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define umbral_sensor 2000
#define COLOR_LIBRE   0, 255, 0   // VERDE
#define COLOR_OCUPADO 255, 0, 0   // ROJO
#define COLOR_SEG_ON  0x03FF
#define COLOR_SEG_OFF 0x0000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim1;
DMA_HandleTypeDef hdma_tim1_ch1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
extern const uint16_t fondo_parqueo[];
extern const uint16_t f1_car[];
float brilloled = 75.0f;
volatile uint16_t adc_buffer[4]; // DATO DE 4 SENSORES LOCALES

uint8_t aTxBuffer[1] = {0}; // Estado a enviar: 0=Libre, 1=Ocupado
uint8_t aRxBuffer[2] = {0};          // Recibir: [0]=Comando, [1]=Libres del vecino
volatile uint8_t vecino_libres = 0;  // Parqueos libres de la otra STM32
volatile uint8_t flag_cambio_vecinos = 0;
uint8_t libres_locales;
// ==========================================================//
//						DEFINIR LOS 8 PARQUEOS				 //
// ==========================================================//
parqueos parqueos_s1[] = {
    {0, umbral_sensor, 0, 0},  // PARQUEO 1
    {0, umbral_sensor, 59, 0}, // PARQUEO 2
    {0, umbral_sensor, 120, 0}, // PARQUEO 3
    {0, umbral_sensor, 180, 0}, // PARQUEO 4
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM1_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
void actualizar_parqueos(void);
void funcion_7seg(uint8_t parqueos_disponibles);
void actualizar_parqueos_anexo(uint8_t numero);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//======================================================================//
//						ACTUALIZAR INFO PARQUEOS						//
//======================================================================//
void actualizar_parqueos(void)
{
	uint8_t parqueos_disponibles = 8;
	for (uint8_t i = 0; i < 4; ++i) {
		if (parqueos_s1[i].state) {
			setPixelColor(i,COLOR_OCUPADO);
			parqueos_disponibles--;
		}
		else {
			setPixelColor(i,COLOR_LIBRE);
		}
	}
	pixelShow();
}

void funcion_7seg(uint8_t parqueos_disponibles)
{
    // COORDENADAS 7 SEGMENTOS
    uint16_t x0 = 254;
    uint16_t y0 = 81;

    // DIMENSIONES
    uint16_t largo_h = 40; // (A, G, D)
    uint16_t largo_v = 38; // (F, B, E, C)
    uint16_t grosor = 7;

    // ESTADO 7 SEG
    uint8_t a=0, b=0, c=0, d=0, e=0, f=0, g=0;

    switch(parqueos_disponibles) {
        case 0: a=1; b=1; c=1; d=1; e=1; f=1; g=0; break;
        case 1: a=0; b=1; c=1; d=0; e=0; f=0; g=0; break;
        case 2: a=1; b=1; c=0; d=1; e=1; f=0; g=1; break;
        case 3: a=1; b=1; c=1; d=1; e=0; f=0; g=1; break;
        case 4: a=0; b=1; c=1; d=0; e=0; f=1; g=1; break;
        case 5: a=1; b=0; c=1; d=1; e=0; f=1; g=1; break;
        case 6: a=1; b=0; c=1; d=1; e=1; f=1; g=1; break;
        case 7: a=1; b=1; c=1; d=0; e=0; f=0; g=0; break;
        case 8: a=1; b=1; c=1; d=1; e=1; f=1; g=1; break;
        default: break;
    }
    // --- DIBUJADO DE SEGMENTOS ---
    // A
    FillRect(x0 + grosor, y0, largo_h, grosor, a ? COLOR_SEG_ON : COLOR_SEG_OFF);
    // B
    FillRect(x0 + grosor + largo_h, y0 + grosor, grosor, largo_v, b ? COLOR_SEG_ON : COLOR_SEG_OFF);
    // C
    FillRect(x0 + grosor + largo_h, y0 + grosor + largo_v + grosor, grosor, largo_v, c ? COLOR_SEG_ON : COLOR_SEG_OFF);
    // D
    FillRect(x0 + grosor, y0 + (grosor*2) + (largo_v*2), largo_h, grosor, d ? COLOR_SEG_ON : COLOR_SEG_OFF);
    // E
    FillRect(x0, y0 + grosor + largo_v + grosor, grosor, largo_v, e ? COLOR_SEG_ON : COLOR_SEG_OFF);
    // F
    FillRect(x0, y0 + grosor, grosor, largo_v, f ? COLOR_SEG_ON : COLOR_SEG_OFF);
    // G
    FillRect(x0 + grosor, y0 + grosor + largo_v, largo_h, grosor, g ? COLOR_SEG_ON : COLOR_SEG_OFF);
}
void actualizar_parqueos_anexo(uint8_t numero)
{
	if (numero == 0) {
		LCD_Bitmap(0, 120, 55, 115, f1_car);
		LCD_Bitmap(59, 120, 55, 115, f1_car);
		LCD_Bitmap(120, 120, 55, 115, f1_car);
		LCD_Bitmap(180, 120, 55, 115, f1_car);
	}
	else if (numero == 1) {
		LCD_Bitmap(0, 120, 55, 115, f1_car);
		LCD_Bitmap(59, 120, 55, 115, f1_car);
		LCD_Bitmap(120, 120, 55, 115, f1_car);
		FillRect(180, 120, 55, 115, 0xAD75);
	}
	else if (numero == 2){
		LCD_Bitmap(0, 120, 55, 115, f1_car);
		LCD_Bitmap(59, 120, 55, 115, f1_car);
		FillRect(120, 120, 55, 115, 0xAD75);
		FillRect(180, 120, 55, 115, 0xAD75);
	}
	else if (numero == 3) {
		LCD_Bitmap(0, 120, 55, 115, f1_car);
		FillRect(59, 120, 55, 115, 0xAD75);
		FillRect(120, 120, 55, 115, 0xAD75);
		FillRect(180, 120, 55, 115, 0xAD75);
	}
	else if (numero == 4) {
		FillRect(0, 120, 55, 115, 0xAD75);
		FillRect(59, 120, 55, 115, 0xAD75);
		FillRect(120, 120, 55, 115, 0xAD75);
		FillRect(180, 120, 55, 115, 0xAD75);
	}
}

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
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_SPI1_Init();
  MX_TIM1_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
   //HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_buffer, 4);
   LCD_Init();
   HAL_I2C_EnableListen_IT(&hi2c1);
   LCD_Clear(0x0000);
   LCD_Bitmap(0, 0, 320, 240, fondo_parqueo);
   pixelClear();
   setPixelColor(0, 0, 255, brilloled);
   setPixelColor(1, 0, 255, brilloled);
   setPixelColor(2, 0, 255, brilloled);
   setPixelColor(3, 0, 255, brilloled);
   pixelShow();
   //HAL_I2C_EnableListen_IT(&hi2c1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1) {
		HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_buffer, 4);
		HAL_Delay(20);
		HAL_ADC_Stop_DMA(&hadc1);
		libres_locales = 0;
		uint8_t hubo_cambio = 0;
		if (flag_cambio_vecinos) {
			actualizar_parqueos_anexo(vecino_libres);
		}
		// 2. LECTURA DE SENSORES Y PANTALLA
		for (int i = 0; i < 4; i++) {
			uint8_t estado_actual = parqueos_s1[i].state;
			uint8_t nuevo_estado = estado_actual;

			// BANDA PARA EVITAR OSCILACION ENTRE ESTADOS
			if (estado_actual == 0 && adc_buffer[i] > 1800) {
				nuevo_estado = 1;
			} else if (estado_actual == 1 && adc_buffer[i] < 2200) {
				nuevo_estado = 0;
			}
			// CONTAR PARQUEOS LIBRES
			if (nuevo_estado == 0) libres_locales++;

			// DETECTAR CAMBIO DE ESTADO
			if (nuevo_estado != estado_actual) {
				parqueos_s1[i].state = nuevo_estado;
				hubo_cambio = 1;

				// Actualizamos el buffer I2C para que el ESP32 lo lea
				if (nuevo_estado) {
					aTxBuffer[0] |= (1 << i);
				}
				else{
					aTxBuffer[0] &= ~(1 << i);
				}
				// Actualizar LCD
				if (nuevo_estado == 1) {
					LCD_Bitmap(parqueos_s1[i].pos_x, parqueos_s1[i].pos_y, 55, 115, f1_car);
				} else {
					FillRect(parqueos_s1[i].pos_x, parqueos_s1[i].pos_y, 55, 115, 0xAD75);
				}
			}
		}

		// 3. ACTUALIZAR NEOPIXELS
		if (hubo_cambio) {
			actualizar_parqueos();
			// LOCALES + VECINOS
			uint8_t total_libres = libres_locales + vecino_libres; ///////////////////////////
			// LIMITE DE PARQUEOS DISPO
			if(total_libres > 8) total_libres = 8;
			// DIBUJAR 7SEG LCD
			funcion_7seg(total_libres);
		}

		HAL_Delay(30); // Pequeño respiro para el ciclo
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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 4;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_112CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_9;
  sConfig.Rank = 3;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_10;
  sConfig.Rank = 4;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 96;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 0;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 105-1;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;
  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;
  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */
  HAL_TIM_MspPostInit(&htim1);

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
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
  /* DMA2_Stream1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream1_IRQn);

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
  HAL_GPIO_WritePin(LCD_RESET_GPIO_Port, LCD_RESET_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LCD_CS_Pin|SD_CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LCD_RESET_Pin */
  GPIO_InitStruct.Pin = LCD_RESET_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(LCD_RESET_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : LCD_DC_Pin */
  GPIO_InitStruct.Pin = LCD_DC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(LCD_DC_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : LCD_CS_Pin SD_CS_Pin */
  GPIO_InitStruct.Pin = LCD_CS_Pin|SD_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */
  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_I2C_ListenCpltCallback(I2C_HandleTypeDef *hi2c){
    // Reactivar la escucha cuando termina una comunicación
    HAL_I2C_EnableListen_IT(hi2c);
}

void HAL_I2C_AddrCallback(I2C_HandleTypeDef *hi2c, uint8_t TransferDirection, uint16_t AddrMatchCode){
    if(TransferDirection == I2C_DIRECTION_TRANSMIT){
        // El Maestro (ESP32) quiere transmitirnos, la STM32 debe RECIBIR
        HAL_I2C_Slave_Seq_Receive_IT(hi2c, (uint8_t *) aRxBuffer, 2, I2C_FIRST_AND_LAST_FRAME);
    } else if (TransferDirection == I2C_DIRECTION_RECEIVE){
        // El Maestro (ESP32) nos pide datos, la STM32 debe TRANSMITIR el estado de sus 4 parqueos
        HAL_I2C_Slave_Seq_Transmit_IT(hi2c, (uint8_t *) aTxBuffer, 1, I2C_FIRST_AND_LAST_FRAME);
    }
}

void HAL_I2C_SlaveRxCpltCallback(I2C_HandleTypeDef *hi2c){
    // Si recibimos datos del ESP32 (ej. la cantidad de parqueos libres de la otra placa)
    if (aRxBuffer[0] == 'N') {
        if (aRxBuffer[1] <= 8){
        	if (vecino_libres != aRxBuffer[1]) {
        		vecino_libres = aRxBuffer[1] - libres_locales;
        		flag_cambio_vecinos = 1;
			}
        }
    }
    aRxBuffer[0] = 0x00; // Limpiar buffer
}

void HAL_I2C_ErrorCallback(I2C_HandleTypeDef *hi2c){
    // Si hay un fallo de comunicación, simplemente reactiva la escucha para no trabar el programa
    HAL_I2C_EnableListen_IT(hi2c);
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
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
