/* USER CODE BEGIN Header */
/**
  **************************
  * @file           : main.c
  * @brief          : Main program body
  **************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ***************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "fatfs.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "fatfs_sd.h"
#include "string.h"
#include "stdio.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
SPI_HandleTypeDef hspi1;
FATFS fs;
FATFS *pfs;
FIL fil;
FRESULT fres;
DWORD fre_clust;
uint32_t totalSpace, freeSpace;

char buffer[100];
char LedTiempo[20];
//-------SPI---------
#define SPI_BUFFER_SIZE 6
//--------------------
//-------I2C---------
#define deviceAddress 0x55
#define WriteSlaveAddress (deviceAddress <<1)|0x00
#define ReadSlaveAddress (deviceAddress <<1)|0x01
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
uint8_t bufferr[1];
uint8_t estado=0;

volatile uint8_t uart_flag = 0;
volatile char uart_char = 0;
volatile uint8_t esperando_comando = 0;
//-------SPI---------
uint8_t spi_TX_buf[SPI_BUFFER_SIZE];
uint8_t spi_RX_buf[SPI_BUFFER_SIZE];
char uart_msg[100];
uint8_t led_num = 0;
int32_t time_ms = 0;
//-------------------
//-------I2C---------
uint8_t TX_Buffer[]="E";
uint8_t RX_Buffer[1];
uint8_t bufferi2c;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI1_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void transmit_uart(char *string){
	uint8_t len=strlen(string);
	HAL_UART_Transmit(&huart2,(uint8_t*)string,len,200);
}
void menuprincipal(){
	transmit_uart("Bienvenido al proyecto 2 - Comunicación Serial:\r\n");
	transmit_uart("1. Controlar Dispositivo\r\n");
	transmit_uart("2. Obtener medición de Sensor I2C\r\n");
	char opcion = 0;
		__HAL_UART_FLUSH_DRREGISTER(&huart2);
	    HAL_UART_Receive(&huart2, (uint8_t*)&opcion, 1, HAL_MAX_DELAY); //Espera hasta recibir
	    if (opcion == '1') {
	        estado = 1;
	    } else if (opcion == '2') {
	        estado = 2;
	    } else {
	        transmit_uart("Opción no válida.\r\n");
	        estado = 0; // Regresa al menú
	    }
}
//Funcion que va a dejar lo que se escribe en el monitor como una cadena limpia
void leercadena(char* buffer, uint16_t max_len) {
	uint16_t index = 0;
	uint8_t received_char;
	memset(buffer, 0, max_len);

	while (index < (max_len - 1)) {
		if (HAL_UART_Receive(&huart2, &received_char, 1, HAL_MAX_DELAY) != HAL_OK) {
			return;
		}
		//Está recibiendo siempre char uno a uno siempre que no pase la longitud máxima
		if (received_char == '\r' || received_char == '\n') {
			if (index > 0) {
				break;//Va a salir del ciclo cuando detecte un enter
			}
			else {
				continue;
			}

		}
		else if (received_char >= ' ' && received_char <= '~') {//Ignora si no hay nada,
			buffer[index++] = received_char;
		}

	}

	buffer[index] = '\0';//Esto hace que se forme una cadena
}
void submenu1(){
	transmit_uart("--------------------------------\r\n");
	transmit_uart("SubMenú de Controlar Dispositivo\r\n");
	transmit_uart("Instrucciones: Debe seleccionar una LED y un tiempo en ms de encendido\r\n");
	transmit_uart("Ejemplo: (1,500)\r\n");
	transmit_uart("LED Roja=1, LED Amarilla=2, LED Verde=3\r\n");
	transmit_uart("Ingrese el comando (LED,Tiempo en ms): Ejemplo -> 1,500\r\n");
	transmit_uart("Recordatorio:Tiempo máximo de 9999 ms \r\n");

	    char input_buffer[20];//Aqui se almacena lo que el usuario vaya a escribir
		int led_num_temp = 0;//Variable temporal

		leercadena(input_buffer, 20);//Para poder manejar la cadena limpia a continuación

		int cadena=sscanf(input_buffer, "%d,%ld", &led_num_temp, &time_ms);
		//sscanf es el encargado de extraer los números del texto
		if (cadena != 2) {
			transmit_uart("Error en el fomato. Solo led y tiempo por favor \r\n");
			estado=3; //Lo regresa al menú principal pero con transición
		}

		led_num = (uint8_t)led_num_temp;
		if (led_num < 1 || led_num > 3) {//Por si el usuario ingresa un número no correspondiente
			 transmit_uart("Solo puede ser 1,2 o 3\r\n");
			 estado=3;//Lo regresa al menú principal pero con transición
		}
		if (time_ms < 0 || time_ms > 9999) {//Por si ingresa un tiempo de mas de 10s
			 transmit_uart("Timepo max excedido\r\n");
			 estado=3;//Lo regresa al menú principal pero con transición
		}

		memset(spi_TX_buf, 0, SPI_BUFFER_SIZE);
		spi_TX_buf[0] = 1;//Sirve para el momento de encender leds en visual
		spi_TX_buf[1] = led_num;//Para saber que LED se va a prender
		//Números muy grandes para ser enviados
		spi_TX_buf[2] = (uint8_t)(time_ms >> 24);//Tiempo se divide en 4 bytes se tiene que descomponer
		spi_TX_buf[3] = (uint8_t)(time_ms >> 16);//Corrimientos hacia la derecha y el num es la cantidad
		spi_TX_buf[4] = (uint8_t)(time_ms >> 8);
		spi_TX_buf[5] = (uint8_t)(time_ms & 0xFF);//Los 8 bits mas bajos

		sprintf(uart_msg, "LEDNumero=%d, Tiempo ms=%ldms...\r\n", led_num, time_ms);
		transmit_uart(uart_msg);

		HAL_GPIO_WritePin(ESP32CS_GPIO_Port, ESP32CS_Pin, GPIO_PIN_RESET);//Modo 0 entonces se habilita
		//Lógica inversa
		HAL_SPI_TransmitReceive(&hspi1, spi_TX_buf, spi_RX_buf, SPI_BUFFER_SIZE, HAL_MAX_DELAY);
		HAL_GPIO_WritePin(ESP32CS_GPIO_Port, ESP32CS_Pin, GPIO_PIN_SET);//Se vuelve a poner en uno para acabar

		HAL_Delay(time_ms);//Hasta que se apague la LED regresa

	    estado = 3;//Lo regresa al menú principal pero con transición
	}
void submenu2(){
	TX_Buffer[0]='E';//Envia la letra E, en Visual se podría hacer alguna condición con esto
	HAL_I2C_Master_Transmit(&hi2c1, (deviceAddress<<1)|0x00,TX_Buffer,1,HAL_MAX_DELAY);
	HAL_Delay(100);

	HAL_I2C_Master_Receive(&hi2c1, (deviceAddress<<1)|0x01,(uint8_t*) RX_Buffer,1,HAL_MAX_DELAY);
	HAL_Delay(50);

	transmit_uart("--------------------------------\r\n");
	transmit_uart("SubMenú de medición de Sensor\r\n");
	transmit_uart("El valor de sensor en V:\r\n");

	char msg[20];
	sprintf(msg, "%d\r\n", RX_Buffer[0]);  //Estaba llegando en un formato raro y esto lo pasa texto
	//sprintf lo que hace es guardar en tipo char por eso se creó msg
	//%d Imprime el valor e RX
	HAL_UART_Transmit(&huart2, (uint8_t*)msg, strlen(msg), 200);//Lo enseña en el monitor serial
	estado = 3;//Lo regresa al menú principal pero con transición
}
void transi(){
	transmit_uart("--------------------------------\r\n");
	transmit_uart("Regresando a Menú Principal\r\n");
	transmit_uart("--------------------------------\r\n");
	HAL_Delay(300);
	estado=0;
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
  MX_SPI1_Init();
  MX_FATFS_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	HAL_I2C_Master_Receive(&hi2c1, (deviceAddress<<1)|0x01,(uint8_t*) RX_Buffer,1,100);
	switch (estado) {
	        case 0:
	            menuprincipal();
	            break;
	        case 1:
	            submenu1();
	            break;
	        case 2:
	            submenu2();
	            break;
	        case 3:
	            transi();
	            break;
	        default:
	            estado = 0;
	            break;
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
  hi2c1.Init.OwnAddress1 = 0;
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
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_128;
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
  HAL_GPIO_WritePin(ESP32CS_GPIO_Port, ESP32CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : ESP32CS_Pin */
  GPIO_InitStruct.Pin = ESP32CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(ESP32CS_GPIO_Port, &GPIO_InitStruct);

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
