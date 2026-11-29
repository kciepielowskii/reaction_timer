/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include <stdio.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef enum { IDLE, WAITING, GO } Stan;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DEBOUNCE_MS  20   // czas na uspokojenie drgan stykow
#define TIMEOUT_US   2000000   // 2 s na reakcje po zapaleniu diody
#define LICZBA_PROB  5         // ile prob w jednej serii
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
// Zmienne wspoldzielone z przerwaniem -> globalne i volatile
volatile uint32_t czas_wcisniecia = 0;   // stan TIM2 (w us) w chwili wcisniecia
volatile int flaga_wcisniecia = 0;       // 1 = przerwanie zlapalo wcisniecie
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_TIM2_Init(void);
/* USER CODE BEGIN PFP */
static int odbierz_wcisniecie(uint32_t *czas_us);
static const char *ocena(uint32_t czas_us);
static void podsumowanie(uint32_t *wyniki, int n);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
int __io_putchar(int ch)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

// Wspolna obsluga przerwania od przycisku
static void przycisk_przerwanie(void)
{
    if (!flaga_wcisniecia)                   // zapisz tylko PIERWSZE zbocze
    {
        czas_wcisniecia = __HAL_TIM_GET_COUNTER(&htim2);
        flaga_wcisniecia = 1;
    }
}

// Wersja 1: gdy w stm32f4xx_it.c jest BSP_PB_IRQHandler(BUTTON_USER)
void BSP_PB_Callback(Button_TypeDef Button)
{
    if (Button == BUTTON_USER)
        przycisk_przerwanie();
}

// Wersja 2: gdy w stm32f4xx_it.c jest HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13)
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_13)
        przycisk_przerwanie();
}

// Zwraca 1, jesli bylo prawdziwe wcisniecie (nie drganie stykow).
// W *czas_us zapisuje stan timera z chwili wcisniecia.
static int odbierz_wcisniecie(uint32_t *czas_us)
{
    if (!flaga_wcisniecia)
        return 0;

    uint32_t t = czas_wcisniecia;
    HAL_Delay(DEBOUNCE_MS);                  // poczekaj, az styki sie uspokoja
    // Przycisk USER na Nucleo (PC13) jest aktywny stanem niskim
    int wcisniety = (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13) == GPIO_PIN_RESET);
    flaga_wcisniecia = 0;                    // gotowe na kolejne wcisniecie

    if (czas_us)
        *czas_us = t;
    return wcisniety;                        // 0 = drganie przy puszczaniu -> ignoruj
}

// Slowna ocena wyniku
static const char *ocena(uint32_t czas_us)
{
    if (czas_us < 180000) return "Blyskawica!";
    if (czas_us < 250000) return "Bardzo dobrze!";
    if (czas_us < 350000) return "Niezle.";
    return "Obudz sie! :)";
}

// Wypisuje statystyki serii: srednia, najlepszy, najgorszy
static void podsumowanie(uint32_t *wyniki, int n)
{
    uint32_t suma = 0;
    uint32_t min = wyniki[0];
    uint32_t max = wyniki[0];

    printf("\r\n===== PODSUMOWANIE SERII =====\r\n");
    for (int i = 0; i < n; i++)
    {
        printf("  Proba %d: %lu.%lu ms\r\n", i + 1, wyniki[i] / 1000, (wyniki[i] % 1000) / 100);
        suma += wyniki[i];
        if (wyniki[i] < min) min = wyniki[i];
        if (wyniki[i] > max) max = wyniki[i];
    }
    uint32_t srednia = suma / n;

    printf("  Srednia:   %lu.%lu ms  -> %s\r\n", srednia / 1000, (srednia % 1000) / 100, ocena(srednia));
    printf("  Najlepszy: %lu.%lu ms\r\n", min / 1000, (min % 1000) / 100);
    printf("  Najgorszy: %lu.%lu ms\r\n", max / 1000, (max % 1000) / 100);
    printf("==============================\r\n\r\n");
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
  MX_USART2_UART_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  Stan stan = IDLE;
  uint32_t start_czekania = 0;
  uint32_t losowy_czas = 0;
  uint32_t rekord_us = 0;          // 0 = jeszcze brak rekordu
  int pierwsza_gra = 1;
  uint32_t t_us = 0;
  uint32_t falstarty = 0;          // licznik falstartow
  uint32_t wyniki[LICZBA_PROB];    // wyniki biezacej serii (w us)
  int nr_proby = 0;                // ile prob juz zrobiono w serii

  HAL_TIM_Base_Start(&htim2);      // TIM2 tyka co 1 us
  printf("\r\n=== TESTER REFLEKSU ===\r\n");
  printf("Wcisnij przycisk, aby zaczac\r\n");
  /* USER CODE END 2 */

  /* Initialize leds */
  BSP_LED_Init(LED2);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    switch (stan)
    {
    case IDLE:
        if (odbierz_wcisniecie(NULL))
        {
            if (pierwsza_gra)
            {
                srand(__HAL_TIM_GET_COUNTER(&htim2));
                pierwsza_gra = 0;
            }
            losowy_czas = rand() % 3001 + 1000;   // 1000-4000 ms
            start_czekania = HAL_GetTick();
            printf("Przygotuj sie...\r\n");
            stan = WAITING;
        }
        break;

    case WAITING:
        if (odbierz_wcisniecie(NULL))
        {
        	falstarty++;
        	printf("FALSTART! Za wczesnie. (falstartow: %lu)\r\n", falstarty);
            printf("Wcisnij przycisk, aby sprobowac ponownie\r\n\r\n");
            stan = IDLE;
        }
        else if (HAL_GetTick() - start_czekania >= losowy_czas)
        {
            __HAL_TIM_SET_COUNTER(&htim2, 0);     // najpierw zeruj timer...
            BSP_LED_On(LED2);                     // ...potem zapal diode
            stan = GO;
        }
        break;

    case GO:
        if (odbierz_wcisniecie(&t_us))          // t_us zapisany w przerwaniu
        {
            BSP_LED_Off(LED2);
            printf("Twoj czas: %lu.%lu ms  -> %s\r\n",
                               t_us / 1000, (t_us % 1000) / 100, ocena(t_us));   // NOWE: ocena

            if (rekord_us == 0 || t_us < rekord_us)
            {
                rekord_us = t_us;
                printf("Nowy rekord!\r\n");
            }
            printf("Rekord: %lu.%lu ms\r\n", rekord_us / 1000, (rekord_us % 1000) / 100);
            printf("Falstarty: %lu\r\n", falstarty);
            wyniki[nr_proby] = t_us;                 // zapisz wynik do tablicy
            nr_proby++;
            printf("Proba %d/%d\r\n", nr_proby, LICZBA_PROB);

            if (nr_proby == LICZBA_PROB)             // seria zakonczona
            {
                podsumowanie(wyniki, LICZBA_PROB);
                nr_proby = 0;                        // nowa seria
            }
            printf("Wcisnij przycisk, aby zagrac ponownie\r\n\r\n");
            stan = IDLE;
        }
        else if (__HAL_TIM_GET_COUNTER(&htim2) >= TIMEOUT_US)       // NOWE: timeout
        {
            BSP_LED_Off(LED2);
            printf("Za wolno! Minely 2 sekundy.\r\n");
            printf("Wcisnij przycisk, aby zagrac ponownie\r\n\r\n");
            stan = IDLE;
        }
        break;
    }
    /* Opoznienie nie psuje juz pomiaru - czas lapie przerwanie */
    HAL_Delay(1);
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
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 83;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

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
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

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
