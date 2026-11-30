/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2021 STMicroelectronics.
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
#include "usb_device.h"
#include "adc.h"
#include "dma.h"
#include "iwdg.h"
#include "rtc.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

// C header go here
extern "C"{
#include "display.h"
#include "ILI9341_Driver.h"
#include "usb_vcp.h"
#include "usbd_cdc_if.h"
}

#include "PIDControl.hpp"
#include "digital_read_out.hpp"
#include "encoder.hpp"
#include "bts7960.hpp"
#include "axis_mpc.hpp"
#include "pushbutton.hpp"
#include "menu.hpp"


/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define BRIDGE_R_IS_OHM		1000u		// BTS7960 IS resistor
#define BRIDGE_ADC_VREF		3.3f
#define BRIDGE_COMMON_ENABLE	1u		// both half bridges of a motor share one enable pin
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint32_t capturemotorleft = 0;
uint32_t capturemotorright = 0;
int16_t countleft = 0;
int16_t countright = 0;

uint16_t adc_buffer[6 * 16]; // 16 half words for 3 ADC Channels
uint8_t usbtx[100];
uint8_t usbrx[100];

PID_Control pid_m1();
PID_Control pid_m2();
PID_Control pid_m3();

// calipers X, Y, Z: data and clock through LM324, 24 bit protocol
DigitalReadOut readout1(DRO_1_D_GPIO_Port, DRO_1_D_Pin, DRO_1_CL_GPIO_Port, DRO_1_CL_Pin);
DigitalReadOut readout2(DRO_2_D_GPIO_Port, DRO_2_D_Pin, DRO_2_CL_GPIO_Port, DRO_2_CL_Pin);
DigitalReadOut readout3(DRO_3_D_GPIO_Port, DRO_3_D_Pin, DRO_3_CL_GPIO_Port, DRO_3_CL_Pin);

Roatry_Encoder encoder;

// BTS7960 half bridges: PWM pin, IS pin, enable pin, IS resistor, ADC, timer channel
static const BTS7960_Init_Typedef m1_left  = { {InL_M1_GPIO_Port, InL_M1_Pin}, {SenseM1_2_GPIO_Port, SenseM1_2_Pin},
	{Enable_M1_GPIO_Port, Enable_M1_Pin}, BRIDGE_R_IS_OHM, 0, 0, &htim8, TIM_CHANNEL_2, BRIDGE_ADC_VREF };
static const BTS7960_Init_Typedef m1_right = { {InR_M1_GPIO_Port, InR_M1_Pin}, {SenseM1_1_GPIO_Port, SenseM1_1_Pin},
	{Enable_M1_GPIO_Port, Enable_M1_Pin}, BRIDGE_R_IS_OHM, 0, 0, &htim8, TIM_CHANNEL_1, BRIDGE_ADC_VREF };
static const BTS7960_Init_Typedef m2_left  = { {InL_M2_GPIO_Port, InL_M2_Pin}, {SenseM2_2_GPIO_Port, SenseM2_2_Pin},
	{Enable_M2_GPIO_Port, Enable_M2_Pin}, BRIDGE_R_IS_OHM, 0, 0, &htim8, TIM_CHANNEL_4, BRIDGE_ADC_VREF };
static const BTS7960_Init_Typedef m2_right = { {InR_M2_GPIO_Port, InR_M2_Pin}, {SenseM2_1_GPIO_Port, SenseM2_1_Pin},
	{Enable_M2_GPIO_Port, Enable_M2_Pin}, BRIDGE_R_IS_OHM, 0, 0, &htim8, TIM_CHANNEL_3, BRIDGE_ADC_VREF };
static const BTS7960_Init_Typedef m3_left  = { {InL_M3_GPIO_Port, InL_M3_Pin}, {SenseM3_2_GPIO_Port, SenseM3_2_Pin},
	{Enable_M3_GPIO_Port, Enable_M3_Pin}, BRIDGE_R_IS_OHM, 0, 0, &htim1, TIM_CHANNEL_2, BRIDGE_ADC_VREF };
static const BTS7960_Init_Typedef m3_right = { {InR_M3_GPIO_Port, InR_M3_Pin}, {SenseM3_1_GPIO_Port, SenseM3_1_Pin},
	{Enable_M3_GPIO_Port, Enable_M3_Pin}, BRIDGE_R_IS_OHM, 0, 0, &htim1, TIM_CHANNEL_1, BRIDGE_ADC_VREF };

// DC motors X, Y, Z on the H bridges, disabled until enable(true)
Full_Bridge motor1(&m1_left, &m1_right, BRIDGE_COMMON_ENABLE);
Full_Bridge motor2(&m2_left, &m2_right, BRIDGE_COMMON_ENABLE);
Full_Bridge motor3(&m3_left, &m3_right, BRIDGE_COMMON_ENABLE);

// position controllers / observers of X, Y, Z (stopped until start(): the menu shows them)
AxisMpc controller_x(readout1, motor1);
AxisMpc controller_y(readout2, motor2);
AxisMpc controller_z(readout3, motor3);

// SW1: leave the menu submenus (active low, external pull-up like SW6)
PushButton button_back(SW1_GPIO_Port, SW1_Pin);

// status display: positions, axis details, observer states
Menu menu(encoder, button_back, readout1, readout2, readout3,
		  controller_x, controller_y, controller_z);

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_NVIC_Init(void);
/* USER CODE BEGIN PFP */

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
  usb_pre_init();        // D+ low for 50 ms: the host enumerates again after any reset
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  MX_SPI1_Init();
  MX_ADC1_Init();
  MX_RTC_Init();
  MX_DMA_Init();
  MX_USB_DEVICE_Init();

  MX_TIM3_Init();
  MX_TIM4_Init();
  MX_TIM2_Init();
  MX_TIM6_Init();
  MX_TIM1_Init();

  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */
  encoder.begin();       // ChanA / ChanB are polled from SysTick from now on
  readout1.begin();      // caliper clock EXTI + TIM5 sample timing
  readout2.begin();
  readout3.begin();

  ILI9341_Init();
  menu.begin();          // landscape, starts with the positions screen


  BTS7960::initTimers();  // 20 kHz PWM on TIM1 / TIM8 for M1 ... M3, all 0 %, bridges disabled

  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2);
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_3);
  HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_4);

  HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);


  while (!usb_is_init());	// wait for the USB enumeration (creates the VCP buffers)

#ifndef DEBUG
  // watchdog only in release builds (a debugger halt must not reset the board), started
  // after the initialisation; refreshed only in the main loop below
  MX_IWDG_Init();
#endif

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

   //HAL_ADC_Start_DMA(hadc, pData, Length)
  memset(usbtx,0,100);
  strcpy((char*)usbtx,"Hallo Welt \n\r");
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#ifndef DEBUG
	  HAL_IWDG_Refresh(&hiwdg);	// only here: a hanging main loop must reset the board
#endif


	  CDC_Transmit_FS(usbtx,sizeof(usbtx));

	  encoder.service();		// SW6 events
	  button_back.service();	// SW1 events
	  menu.update();			// keys, draws at most one row


      countright = TIM3->CNT;
	  countleft = TIM4->CNT;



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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI|RCC_OSCILLATORTYPE_HSE
                              |RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.LSIState = RCC_LSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  RCC_OscInitStruct.PLL.PLLR = 2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Activate the Over-Drive mode
  */
  if (HAL_PWREx_EnableOverDrive() != HAL_OK)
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
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}


/**
  * @brief NVIC Configuration.
  * @retval None
  */
static void MX_NVIC_Init(void)
{
  /* ADC_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(ADC_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(ADC_IRQn);
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
  /* EXTI9_5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(EXTI9_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
  /* OTG_FS_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(OTG_FS_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(OTG_FS_IRQn);
  /* EXTI15_10_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO){

	switch(GPIO){
		case DRO_1_CL_Pin:
			readout1.isrHandler();
			break;
		case DRO_2_CL_Pin:
			readout2.isrHandler();
			break;
		case DRO_3_CL_Pin:
			readout3.isrHandler();
			break;

		default:
			//todo errormessage in usb buffer
			break;
	}

}
//----------------------------------------------------------------------------------
/// @brief called every 1 ms from SysTick_Handler via HAL_SYSTICK_IRQHandler()
extern "C" void HAL_SYSTICK_Callback(void){
	encoder.tick();		// debounce and decode ChanA / ChanB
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

