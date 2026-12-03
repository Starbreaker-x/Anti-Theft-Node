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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */


// Security states. The FSM task owns the state and hardware outputs.

typedef enum{
	ARMED, // Door Locked: Default state
	WARNING, // Door Touch sensor sent a high signal, waiting on Key touch sensor
	DISARMED, // Door unlocked
	ALARM // Intruder detected, sound alarm
}State;


typedef enum{
	KEY,   // Key touch sensor input
	DOOR,  // Door touch sensor input
	MOTION, // PIR Motion sensor input
}Event;


// Queue data for FSM
typedef struct{
	Event event;
}Event_Data;

//Queue data for the OLED
typedef struct{
	State state;
	uint8_t countdown; // 10 = warning message, 7 = motion message, 0 = normal status
	uint8_t Motion;
}OLED_Data;





/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/

/* USER CODE BEGIN PM */

//Warning state timer
#define W_TIME_MS 10000

//Alarm state buzzer and LED blinking period in MS
#define ALARM_TOGGLE 250

// Intended warning blink interval; the FSM currently uses ALARM_TOGGLE.
#define WARNING_TOGGLE 200

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;

/* Definitions for FSMTask */
osThreadId_t FSMTaskHandle;
const osThreadAttr_t FSMTask_attributes = {
  .name = "FSMTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for InputTask */
osThreadId_t InputTaskHandle;
const osThreadAttr_t InputTask_attributes = {
  .name = "InputTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for OLEDTask */
osThreadId_t OLEDTaskHandle;
const osThreadAttr_t OLEDTask_attributes = {
  .name = "OLEDTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for xOLEDQueue */
osMessageQueueId_t xOLEDQueueHandle;
const osMessageQueueAttr_t xOLEDQueue_attributes = {
  .name = "xOLEDQueue"
};
/* Definitions for xFSMQueue */
osMessageQueueId_t xFSMQueueHandle;
const osMessageQueueAttr_t xFSMQueue_attributes = {
  .name = "xFSMQueue"
};
/* USER CODE BEGIN PV */

//Alarm toggle tick
uint32_t alarm_tt = 0;

//Warning toggle tick
uint32_t warning_tt = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
void FSM_Task(void *argument);
void Input_Task(void *argument);
void OLED_Task(void *argument);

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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */



  //OLED Test
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_SetCursor(10,20);
    ssd1306_WriteString("LOCKED IN", Font_11x18, White);
    ssd1306_UpdateScreen();



  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* TODO: Use sizeof(OLED_Data) here and update the CubeMX queue settings. */
  /* creation of xOLEDQueue */
  xOLEDQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &xOLEDQueue_attributes);

  /* TODO: Use sizeof(Event_Data); uint16_t does not hold the full event struct. */
  /* creation of xFSMQueue */
  xFSMQueueHandle = osMessageQueueNew (16, sizeof(uint16_t), &xFSMQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of FSMTask */
  FSMTaskHandle = osThreadNew(FSM_Task, NULL, &FSMTask_attributes);

  /* creation of InputTask */
  InputTaskHandle = osThreadNew(Input_Task, NULL, &InputTask_attributes);

  /* creation of OLEDTask */
  OLEDTaskHandle = osThreadNew(OLED_Task, NULL, &OLEDTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Initialize leds */
  BSP_LED_Init(LED2);

  /* Initialize USER push-button, will be used to trigger an interrupt each time it's pressed.*/
  BSP_PB_Init(BUTTON_USER, BUTTON_MODE_EXTI);

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {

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
  hi2c1.Init.ClockSpeed = 400000;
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
  HAL_GPIO_WritePin(WARNING_LED_INPUT_GPIO_Port, WARNING_LED_INPUT_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(CAR_DOOR_GPIO_Port, CAR_DOOR_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(BUZZER_INPUT_GPIO_Port, BUZZER_INPUT_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(ALARM_LED_INPUT_GPIO_Port, ALARM_LED_INPUT_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : WARNING_LED_INPUT_Pin */
  GPIO_InitStruct.Pin = WARNING_LED_INPUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(WARNING_LED_INPUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : MOTION_OUTPUT_Pin */
  GPIO_InitStruct.Pin = MOTION_OUTPUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(MOTION_OUTPUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : TOUCH_OUTPUT_Pin KEY_OUTPUT_Pin */
  GPIO_InitStruct.Pin = TOUCH_OUTPUT_Pin|KEY_OUTPUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : USART_TX_Pin USART_RX_Pin */
  GPIO_InitStruct.Pin = USART_TX_Pin|USART_RX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : CAR_DOOR_Pin */
  GPIO_InitStruct.Pin = CAR_DOOR_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CAR_DOOR_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : BUZZER_INPUT_Pin */
  GPIO_InitStruct.Pin = BUZZER_INPUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(BUZZER_INPUT_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : ALARM_LED_INPUT_Pin */
  GPIO_InitStruct.Pin = ALARM_LED_INPUT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(ALARM_LED_INPUT_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/* USER CODE BEGIN Header_FSM_Task */
/**
  * @brief  Function implementing the FSMTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_FSM_Task */
void FSM_Task(void *argument)
{
  /* USER CODE BEGIN 5 */

	//current state of FSM
	State currentstate = ARMED;

	//Event data received from input task
	Event_Data Received;


	uint32_t WTIME_START = 0;

  while(1){

	  // Do not block here: the timer and blinking still need to run without events.
	  	osStatus_t Qstatus = osMessageQueueGet(xFSMQueueHandle, &Received, NULL, 0);
        OLED_Data OD;


		  //FSM logic
		  switch(currentstate){


		  case ARMED:

//


			  if(Qstatus == osOK){
				  if(Received.event == DOOR){
					  currentstate = WARNING; // Start the timer, turn on warning LEDs , probably yellow saving red for alarm
                      WTIME_START = osKernelGetTickCount(); // starts the count for the warning timer

    				  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET); //setting the 5v rail green LED low, its active low
    				  HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_SET);// setting the warning LED high

    				  //OLED Data
                      OD.countdown = 10;
                      OD.state = WARNING;
    				  OD.Motion = 0;
                      osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
				  }
			  }

			  //Motion detected


			  			  if(Qstatus == osOK && Received.event == MOTION){
			  				  //OLED Data
			  				  OD.countdown = 7;
			  				  OD.state = ARMED;
			  				  OD.Motion = 1;
			  				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  			  }





			  break;



		  case WARNING:


			  //toggling LED logic

			  //Alarm current ticks
			  uint32_t warning_ct = osKernelGetTickCount();


			  if((warning_ct - warning_tt) >= ALARM_TOGGLE){
				  HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_0);//WARNING LED
				  warning_tt = warning_ct;
			  }


			  if(Qstatus == osOK && Received.event == KEY){
				  //Turn of warning LEDs and stop the count-down, turn on the green LED on the Relay
				  currentstate = DISARMED;
				  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET); //setting the 5v rail green LED high
                  HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET); //setting the warning LED low
				  //OLED Data
                  OD.countdown = 0;
				  OD.state = DISARMED;
				  OD.Motion = 0;
				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  } else if((osKernelGetTickCount() - WTIME_START) >= W_TIME_MS){
				  //Times up
				  currentstate = ALARM;
				  HAL_GPIO_WritePin(GPIOB,GPIO_PIN_0,GPIO_PIN_RESET); //setting the Buzzer HIGH, it active low
                  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_9,GPIO_PIN_SET);// setting the alarm LED high
                  HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET); //setting the Warning LED low
				  //OLED Data
				  OD.countdown = 0;
				  OD.state = ALARM;
				  OD.Motion = 0;
				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  }



			  //Motion detected


			  if(Qstatus == osOK && Received.event == MOTION){
				  //OLED Data
				  OD.countdown = 7;
				  OD.state = WARNING;
				  OD.Motion = 1;
				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  }




			  break;



		  case ALARM:


			  //toggling LED logic

			  //Alarm current ticks
			  uint32_t alarm_ct = osKernelGetTickCount();


			  if((alarm_ct - alarm_tt) >= ALARM_TOGGLE){
				  HAL_GPIO_TogglePin(GPIOA,GPIO_PIN_9);//ALARM LED
				  HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_0);//BUZZER input pin


				  alarm_tt = alarm_ct;
			  }



			  if(Qstatus == osOK && Received.event == KEY){
				  currentstate = DISARMED;
				  //Turn off ALARM LEDs and buzzer
				  HAL_GPIO_WritePin(GPIOB,GPIO_PIN_0,GPIO_PIN_SET); //setting the Buzzer LOW
                  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_9,GPIO_PIN_RESET);// setting the alarm LED LOW
				  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_RESET); //setting the 5v rail green LED high
				  //OLED Data
				  OD.countdown = 0;
				  OD.state = DISARMED;
				  OD.Motion = 0;
				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  }

			  //Motion detected


				  if(Qstatus == osOK && Received.event == MOTION){
					  //OLED Data
					  OD.countdown = 7;
					  OD.state = ALARM;
					  OD.Motion = 1;
					  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
				  }






			  break;



		  case DISARMED:


			  if(Qstatus == osOK && Received.event == KEY){
				  currentstate = ARMED;
				  HAL_GPIO_WritePin(GPIOA,GPIO_PIN_4,GPIO_PIN_SET); //setting the 5v rail green LED low

				  //OLED Data
				  OD.countdown = 0;
				  OD.state = ARMED;
				  OD.Motion = 0;
				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  }

			  //Motion detected


			  if(Qstatus == osOK && Received.event == MOTION){
				  //OLED Data
				  OD.countdown = 7;
				  OD.state = DISARMED;
				  OD.Motion = 1;
				  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  }



			  break;

		  default:
			  currentstate = ARMED;
			  OD.countdown = 0;
			  OD.state = ARMED;
			  OD.Motion = 0;
			  osMessageQueuePut(xOLEDQueueHandle,&OD,0,0);
			  break;
		  }


	  osDelay(1); // Let lower-priority tasks run between checks.
  }



  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_Input_Task */
/**
* @brief Function implementing the InputTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Input_Task */
void Input_Task(void *argument)
{
  /* USER CODE BEGIN Input_Task */

	// Keep one event per touch. A new event needs a release and another rising edge.
	GPIO_PinState KEYprev = GPIO_PIN_RESET;
	GPIO_PinState DOORprev = GPIO_PIN_RESET;
    GPIO_PinState PIRprev = GPIO_PIN_RESET;



  while(1){

	  // Key touch sensor pin : PA1
	  // Door touch sensor pin: PA0
      // PIR motion sensor pin : PC1

	  //Pin Debouncing time!

	    //Event Data struct
		Event_Data Data;







	  //Door sensor current input
      GPIO_PinState DOORcur = HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0);


      // Rising edge of DOOR touch sensor
	  if(DOORcur == GPIO_PIN_SET && DOORprev == GPIO_PIN_RESET){

		  osDelay(20); //20ms wait

		  if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0) == GPIO_PIN_SET){
			  Data.event = DOOR;
			  osMessageQueuePut(xFSMQueueHandle, &Data, 0, 0);
			  DOORprev = GPIO_PIN_SET;
		  }


	  }else if (DOORcur == GPIO_PIN_RESET){
		  DOORprev = GPIO_PIN_RESET;
	  }



	  // KEY touch sensor current input
	  GPIO_PinState KEYcur = HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_1);

	 // Rising edge of KEY touch sensor


	  if(KEYcur == GPIO_PIN_SET && KEYprev == GPIO_PIN_RESET){

	  		  osDelay(20); //20ms wait

	  		  if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_1) == GPIO_PIN_SET){
	  			  Data.event = KEY;
	  			  osMessageQueuePut(xFSMQueueHandle, &Data, 0, 0);
	  			  KEYprev = GPIO_PIN_SET;
	  		  }


	  	  }else if (KEYcur == GPIO_PIN_RESET){
	  		  KEYprev = GPIO_PIN_RESET;
	  	  }


	  // PIR Motion sensor current input
	  GPIO_PinState PIRcur = HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_1);



	  if(PIRcur == GPIO_PIN_SET && PIRprev == GPIO_PIN_RESET){

	  		  osDelay(20); //20ms wait

	  		  if(HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_1) == GPIO_PIN_SET){
	  			   Data.event = MOTION;
		  		   osMessageQueuePut(xFSMQueueHandle, &Data, 0, 0);
	  			  PIRprev = GPIO_PIN_SET;
	  		  }


	  	  }else if (PIRcur == GPIO_PIN_RESET){
	  		  PIRprev = GPIO_PIN_RESET;
	  	  }


	  osDelay(1); // Let lower-priority tasks run between checks.
  }






  /* USER CODE END Input_Task */
}

/* USER CODE BEGIN Header_OLED_Task */
/**
* @brief Function implementing the OLEDTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_OLED_Task */
void OLED_Task(void *argument)
{
  /* USER CODE BEGIN OLED_Task */





	//Starting message
	ssd1306_Init();
	ssd1306_Fill(Black);
	ssd1306_SetCursor(0,0);
	ssd1306_WriteString("LOADING...", Font_7x10, White);
	ssd1306_UpdateScreen();


	while(1){
		//Received OLED data: Display Data(DD)
		OLED_Data DD;




    // The screen keeps its contents, so sleep until there is something new to draw.
    if(osMessageQueueGet(xOLEDQueueHandle, &DD , NULL , osWaitForever) == osOK){



    	//Set whole screen to black
    	ssd1306_Fill(Black);

    	// Header
    	ssd1306_SetCursor(0,0);
    	ssd1306_WriteString("SYSTEM STATUS", Font_7x10, White);


    	//Current state
    	ssd1306_SetCursor(0,18);


    	switch(DD.state){


    	case WARNING:
    		ssd1306_WriteString("WARNING", Font_7x10, White);
        break;

    	case ARMED:
    		ssd1306_WriteString("ARMED", Font_7x10, White);
		break;

    	case DISARMED:
    		ssd1306_WriteString("DISARMED", Font_7x10, White);
		break;

    	case ALARM:
    		ssd1306_WriteString("ALARM", Font_7x10, White);
		break;


    	default:
    		/*In the case of an unexpected value display ERROR, we already defined
    		 * that a default state would be ARMED in the FSM task so this shouldn't happen
    		*/
    		ssd1306_WriteString("ERROR", Font_7x10, White);
    	break;
    	}

        // These values select messages; this is not a live countdown.
    	if(DD.countdown > 0){


    		if(DD.countdown == 10){
			 char message[20];
				 sprintf(message,"KEY? U HAVE %2ds :)",DD.countdown);
				 ssd1306_SetCursor(0,33);
				 ssd1306_WriteString(message,Font_7x10, White);
    		}


		// Motion uses this marker as a workaround for the received Motion field.
    		if(DD.countdown == 7){
    			 ssd1306_SetCursor(0,33);
//    			 ssd1306_WriteString("Intruder Alert",Font_7x10, White);



    			switch(DD.state){


    			    	case WARNING:
    			    		ssd1306_WriteString("COOKED?", Font_7x10, White);
    			        break;

    			    	case ARMED:
    			    		ssd1306_WriteString("WHO ARE YOU? :/", Font_7x10, White);
    					break;

    			    	case DISARMED:
    			    		ssd1306_WriteString("ENTER", Font_7x10, White);
    					break;

    			    	case ALARM:
    			    		ssd1306_WriteString("IT'S OVER -_-", Font_7x10, White);
    					break;



    			    	}




















    		}


    	}

    	if(DD.countdown == 0){

       	 ssd1306_SetCursor(0,33);

       	switch(DD.state){





       	    	case ARMED:
       	    		ssd1306_WriteString("LOCKED IN", Font_7x10, White);
       			break;

       	    	case DISARMED:
       	    		ssd1306_WriteString("DRIVE SAFELY", Font_7x10, White);
       			break;

       	    	case ALARM:
       	    		ssd1306_WriteString("CAUGHT IN 4K", Font_7x10, White);
       			break;


       	    	default:
       	    		/*In the case of an unexpected value display ERROR, we already defined
       	    		 * that a default state would be ARMED in the FSM task so this shouldn't happen
       	    		*/


       	    		ssd1306_WriteString("HOW?", Font_7x10, White);
       	    	break;

    	}

    }

      	 ssd1306_SetCursor(0,48);

    	if( DD.countdown == 10){
        	ssd1306_WriteString("Its a ghost:)", Font_7x10, White);
    	}

    	if(DD.countdown == 7){
        	ssd1306_WriteString("Motion Detected", Font_7x10, White);

    	}


        ssd1306_UpdateScreen();

	}


	}



  /* USER CODE END OLED_Task */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
