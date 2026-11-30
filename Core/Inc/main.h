/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
void SystemClock_Config(void);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define Button_Blue_Pin GPIO_PIN_13
#define Button_Blue_GPIO_Port GPIOC
#define SenseM1_1_Pin GPIO_PIN_0
#define SenseM1_1_GPIO_Port GPIOC
#define SenseM1_2_Pin GPIO_PIN_1
#define SenseM1_2_GPIO_Port GPIOC
#define SenseM2_1_Pin GPIO_PIN_2
#define SenseM2_1_GPIO_Port GPIOC
#define SenseM2_2_Pin GPIO_PIN_3
#define SenseM2_2_GPIO_Port GPIOC
#define RESET_Pin GPIO_PIN_0
#define RESET_GPIO_Port GPIOA
#define DC_Pin GPIO_PIN_1
#define DC_GPIO_Port GPIOA
#define USART_TX_Pin GPIO_PIN_2
#define USART_TX_GPIO_Port GPIOA
#define USART_RX_Pin GPIO_PIN_3
#define USART_RX_GPIO_Port GPIOA
#define SCK_Pin GPIO_PIN_5
#define SCK_GPIO_Port GPIOA
#define MISO_Pin GPIO_PIN_6
#define MISO_GPIO_Port GPIOA
#define MOSI_Pin GPIO_PIN_7
#define MOSI_GPIO_Port GPIOA
#define SenseM3_1_Pin GPIO_PIN_4
#define SenseM3_1_GPIO_Port GPIOC
#define SenseM3_2_Pin GPIO_PIN_5
#define SenseM3_2_GPIO_Port GPIOC
#define SW1_Pin GPIO_PIN_10
#define SW1_GPIO_Port GPIOB
#define SW3_Pin GPIO_PIN_12
#define SW3_GPIO_Port GPIOB
#define SW4_Pin GPIO_PIN_13
#define SW4_GPIO_Port GPIOB
#define SW5_Pin GPIO_PIN_14
#define SW5_GPIO_Port GPIOB
#define SW6_Pin GPIO_PIN_15
#define SW6_GPIO_Port GPIOB
#define InR_M1_Pin GPIO_PIN_6
#define InR_M1_GPIO_Port GPIOC
#define InL_M1_Pin GPIO_PIN_7
#define InL_M1_GPIO_Port GPIOC
#define InR_M2_Pin GPIO_PIN_8
#define InR_M2_GPIO_Port GPIOC
#define InL_M2_Pin GPIO_PIN_9
#define InL_M2_GPIO_Port GPIOC
#define InR_M3_Pin GPIO_PIN_8
#define InR_M3_GPIO_Port GPIOA
#define InL_M3_Pin GPIO_PIN_9
#define InL_M3_GPIO_Port GPIOA
#define ChanA_Pin GPIO_PIN_10
#define ChanA_GPIO_Port GPIOA
#define ChanA_EXTI_IRQn EXTI15_10_IRQn
#define TCK_Pin GPIO_PIN_14
#define TCK_GPIO_Port GPIOA
#define ChanB_Pin GPIO_PIN_15
#define ChanB_GPIO_Port GPIOA
#define Enable_M1_Pin GPIO_PIN_10
#define Enable_M1_GPIO_Port GPIOC
#define Enable_M2_Pin GPIO_PIN_11
#define Enable_M2_GPIO_Port GPIOC
#define Enable_M3_Pin GPIO_PIN_12
#define Enable_M3_GPIO_Port GPIOC
#define SW2_Pin GPIO_PIN_2
#define SW2_GPIO_Port GPIOD
#define DRO_1_D_Pin GPIO_PIN_4
#define DRO_1_D_GPIO_Port GPIOB
#define DRO_1_CL_Pin GPIO_PIN_5
#define DRO_1_CL_GPIO_Port GPIOB
#define DRO_1_CL_EXTI_IRQn EXTI9_5_IRQn
#define DRO_2_D_Pin GPIO_PIN_6
#define DRO_2_D_GPIO_Port GPIOB
#define DRO_2_CL_Pin GPIO_PIN_7
#define DRO_2_CL_GPIO_Port GPIOB
#define DRO_2_CL_EXTI_IRQn EXTI9_5_IRQn
#define DRO_3_D_Pin GPIO_PIN_8
#define DRO_3_D_GPIO_Port GPIOB
#define DRO_3_CL_Pin GPIO_PIN_9
#define DRO_3_CL_GPIO_Port GPIOB
#define DRO_3_CL_EXTI_IRQn EXTI9_5_IRQn
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
