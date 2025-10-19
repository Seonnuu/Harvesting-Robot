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
#include "moveDXL.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
uint8_t rx_data;

char input_buffer[4];
uint8_t input_index = 0;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
//flag
int start_flag = 1;
// check DXL torque enable flag
int torque_enable_flag[DXL_NUM] = {0};

//flag
int torque_change_mode_flag = 0;
int goal_position_mode_flag =0;
int set_goal_position_mode_flag =0;
int quit_program_flag = 0;
int homming_flag =1;
int rectify_xangle_flag =0;
int rectify_yangle_flag =0;
int straight_flag = 0;
int grap_flag = 0;
int ultrasonic_sensor_flag = 0;
int move_box_flag = 0;

//y angle loof
float initial_z;

//grap loof
float current_pitch;
int grap_loof_counter;

int selected_DXL;

int home_positions[5] = {DXL1_HOME_POS, DXL2_HOME_POS, DXL3_HOME_POS, DXL4_HOME_POS, DXL5_HOME_POS};
int box_positions[5] = {DXL1_BOX_POS, DXL2_BOX_POS, DXL3_BOX_POS, DXL4_BOX_POS, DXL5_BOX_POS};
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart3;

/* USER CODE BEGIN PV */
#define TRIG_PIN GPIO_PIN_7
#define TRIG_PORT GPIOA
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART3_UART_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_TIM2_Init(void);
static void MX_NVIC_Init(void);
/* USER CODE BEGIN PFP */
uint32_t IC_Val1 = 0;
uint32_t IC_Val2 = 0;
uint32_t Difference = 0;
uint8_t Is_First_Captured = 0;  // is the first value captured ?
uint8_t Distance  = 100;
uint8_t data;
uint8_t stop = 's';
uint8_t x_signal = 'x';
uint8_t y_signal = 'y';
uint8_t state = 0;
uint8_t home = 'h';
uint8_t finish = 'f';
uint8_t end = 'e';
uint8_t err = 'd';
int index = 0;
int x_angle_counter = 0;
int y_angle_counter = 0;

uint8_t x_angle[8];
double X;
uint8_t y_angle[8];
double Y;

uint8_t x_move_flag = 0;
uint8_t y_move_flag = 0;
uint8_t move_finish_flag = 0;
uint8_t python_picture_flag = 0;
uint8_t error_flag = 0;

int dxl4_pos = 0;
float current_x = 0; //x
float current_y = 0; //y
float current_z = 0; //z
float current_pitch =0; //pitch

float next_x = 0;
float next_y = 0;
float next_z = 0;  // Z value remains fixed



float magnitude = 0;
float direction_x = 0;
float direction_y = 0;
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void delay (uint16_t time)
{
   __HAL_TIM_SET_COUNTER(&htim2, 0);
   while (__HAL_TIM_GET_COUNTER (&htim2) < time);
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
   if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)  // if the interrupt source is channel1
   {
      if (Is_First_Captured==0) // if the first value is not captured
      {
         IC_Val1 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1); // read the first value
         Is_First_Captured = 1;  // set the first captured as true
         // Now change the polarity to falling edge
         __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
      }

      else if (Is_First_Captured==1)   // if the first is already captured
      {
         IC_Val2 = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);  // read second value
         __HAL_TIM_SET_COUNTER(htim, 0);  // reset the counter

         if (IC_Val2 > IC_Val1)
         {
            Difference = IC_Val2-IC_Val1;
         }

         else if (IC_Val1 > IC_Val2)
         {
            Difference = (0xffff - IC_Val1) + IC_Val2;
         }

         Distance = Difference * .034/2;
         Is_First_Captured = 0; // set it back to false

         // set polarity to rising edge
         __HAL_TIM_SET_CAPTUREPOLARITY(htim, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
         __HAL_TIM_DISABLE_IT(&htim2, TIM_IT_CC1);
         HAL_UART_Transmit(&huart3, &Distance, 1, 10);
      }
   }
}

void HCSR04_Read (void)
{
   HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);  // pull the TRIG pin HIGH
   delay(10);  // wait for 10 us
   HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);  // pull the TRIG pin low

   __HAL_TIM_ENABLE_IT(&htim2, TIM_IT_CC1);
}

void reset(void)
{
   torque_change_mode_flag = 0;
   goal_position_mode_flag =0;
   set_goal_position_mode_flag =0;
   homming_flag =1;
   rectify_xangle_flag =0;
   rectify_yangle_flag =0;
   straight_flag = 0;
   grap_flag = 0;
   ultrasonic_sensor_flag = 0;
   move_box_flag = 0;
   x_move_flag = 0;
   y_move_flag = 0;
   state = 0;
   error_flag = 1;
   X = 0;
   Y = 0;
   data = 0;
   Distance = 100;
   //HAL_UART_Transmit(&huart1, &err, 1, 10);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
   int DXL_ID[DXL_NUM] = {DXL1_ID, DXL2_ID, DXL3_ID, DXL4_ID, DXL5_ID};
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
   IKResult result;
   
   for (int i = 0; i < 5; i++) {
         result.home[i] = home_positions[i];
         result.box[i] = box_positions[i];
   }
   for( int i =0 ; i< 4; i++)
   {
      write_torque_enable(i+1, TORQUE_ENABLE);
   }

   for( int i =0 ; i< 4; i++)
   {
      write_moving_speed(i+1, 40);
   }

   //counter
   
   //parameter
   float calculation_error = 0;
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  MX_USART1_UART_Init();
  MX_TIM2_Init();

  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */
   HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
   HAL_UART_Receive_IT(&huart3, &data, 1);
   HAL_UART_Receive_IT(&huart1, &data, 1);
  /* USER CODE END 2 */
	
	float vector_x;
	float vector_y;
	float fixed_z;

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while(1)
   {
			//HCSR04_Read();
			//HAL_Delay(600);
      if (homming_flag == 1)
      {
         sync_write_goal_position(DXL_ID, result.home, 80);      //??/ 5? ??
             
         for (int i = 0; i < 5; i++) {
        result.current_pos[i] = result.home[i];
         }
         put();
				 //HAL_UART_Transmit(&huart1,&home,1,10); 
         homming_flag = 0;
         rectify_xangle_flag = 1;            //??? ?????? homing? ???? ??? ?? ?? ???? ?? ??? ?? ????? ??
      }
      else if (state == 3 &&  rectify_xangle_flag == 1 && python_picture_flag == 1 )
      {
             //HAL_UART_Transmit(&huart1, &finish,1,10);
         python_picture_flag =0;
         //input x angle
         if(X>3.7)
         {
           int dxl_x_angle = result.current_pos[0];
           dxl_x_angle -= X;
           write_goal_position(DXL1_ID, dxl_x_angle, 10);      //??/ 5? ??
           result.current_pos[0] = dxl_x_angle;
           HAL_Delay(500);
           
         }
         else if (X < -3.7)
         {
                
           int dxl_x_angle = result.current_pos[0];
           dxl_x_angle -= X;
           write_goal_position(DXL1_ID, dxl_x_angle, 10);      //??/ 5? ??
           result.current_pos[0] = dxl_x_angle;
           HAL_Delay(500);    
           
         }
                        
         else
         {
               x_angle_counter++;
               HAL_Delay(200);
         }
          
         if(x_angle_counter == 2)
         {
               
            calculate_theta_rad_from_encoder(result.current_pos, result.theta_rad);
            fk(result.theta_rad, &result);      
                        
            initial_z = result.theta_fk_result[2];
            x_angle_counter=0;
            rectify_xangle_flag = 0;
            rectify_yangle_flag =1;                
            HAL_Delay(100);

         }
       }             
       else if (rectify_yangle_flag == 1 &&  state == 3 && python_picture_flag == 1 )
       {
                  //HAL_UART_Transmit(&huart1, &finish,1,10);
            python_picture_flag = 0;
                  current_x = result.theta_fk_result[0]; //x
                  current_y = result.theta_fk_result[1]; //y
                  current_z = result.theta_fk_result[2]+0.005; //z
                  current_pitch =result.theta_fk_result[3]+5; //pitch

         if(Y > 3.245)
         {

                current_z += 0.001; 
                ik_nan(current_x, current_y, current_z, current_pitch, 0, &result);   
                fk(result.theta_rad, &result);
                calculation_error = compare_arrays(current_x, current_y, current_z, current_pitch, result.theta_fk_result);
                        if (result.status == 0)
                {
                    reset();
                              continue;
                }
                else if(result.status == 1)
                {
                             
                    sync_write_goal_position(DXL_ID, result.theta_DXL_ENCODER,30);
                    HAL_Delay(500);
                }
              
         }
         else if(Y < -3.245)
         {
                current_z -= 0.001; 
                ik_nan(current_x, current_y, current_z, current_pitch, 0, &result);
                fk(result.theta_rad, &result);
                calculation_error = compare_arrays(current_x, current_y, current_z, current_pitch, result.theta_fk_result);
                if (result.status == 0)
                {
                              
                              reset();
                              continue;
                }
                else if(result.status == 1)
                {
                             
                    sync_write_goal_position(DXL_ID, result.theta_DXL_ENCODER, 30);
                    HAL_Delay(500);
                }
         }
         else
         {
               y_angle_counter++;
               HAL_Delay(200);
         }

         if(y_angle_counter == 2)
         {
              
            fk(result.theta_rad, &result);    
            y_angle_counter=0;
            straight_flag =1;
                
            vector_x = result.theta_fk_result[0];   
            vector_y = result.theta_fk_result[1];  
            fixed_z = result.theta_fk_result[2];
            current_pitch =result.theta_fk_result[3]; //pitch 
						rectify_yangle_flag = 0;					 
                
          HAL_Delay(200);
                
         }

        
    }
     //////////////////////////////////////////////////////////////////////////////////////////////////////
      //////////////////////////////////////////////////////////////////////////////////////////////////////
      //////////////////////////////////////////////////////////////////////////////////////////////////////
      //////////////////////////////////////////////////////////////////////////////////////////////////////
      //
      //sensor + go straight
      else if ( state == 4)
      {
				if(rectify_yangle_flag == 1)
				{
					
				 fk(result.theta_rad, &result);    
         y_angle_counter=0;
         rectify_yangle_flag = 0;
         straight_flag =1;
         
         vector_x = result.theta_fk_result[0];  
         vector_y = result.theta_fk_result[1];  
         fixed_z = result.theta_fk_result[2];
         current_pitch =result.theta_fk_result[3]; //pitch 
					HAL_Delay(200);
					
				}
				
         grap_flag = 0;
         grap_loof_counter++;
         // Calculate the magnitude of the vector (to normalize later)
         magnitude = sqrt(vector_x * vector_x + vector_y * vector_y);

         // Normalize the vector's direction
          direction_x = vector_x / magnitude;
          direction_y = vector_y / magnitude;

         // Calculate the target coordinates after moving forward
         next_x = result.theta_fk_result[0]+ direction_x * 0.01;
         next_y = result.theta_fk_result[1] + direction_y * 0.01;
         next_z = fixed_z+0.015;  // Z value remains fixed
            current_pitch += 2;
         ik_nan(next_x, next_y, next_z, current_pitch,0, &result);
            fk(result.theta_rad, &result);
            calculation_error = compare_arrays(next_x, next_y, next_z, current_pitch, result.theta_fk_result);
            if (result.status == 0)
            {
                        reset();
                        error_flag = 0;
                        HAL_UART_Transmit(&huart1,&err,1,10);
                        continue;
            }
            else if(result.status == 1)
            {
                  sync_write_goal_position(DXL_ID, result.theta_DXL_ENCODER,20);
                  HAL_Delay(500);
            }  
       ultrasonic_sensor_flag = 1;
         
      }
         
      if(ultrasonic_sensor_flag ==1)
      {
               HCSR04_Read();
               HAL_Delay(100);
         if(Distance <= 6)
         {
                // Calculate the target coordinates after moving forward
         next_x = result.theta_fk_result[0]+ direction_x * 0.07;
         next_y = result.theta_fk_result[1] + direction_y * 0.07;
         next_z = fixed_z + 0.005;  // Z value remains fixed
            
         current_pitch += 3;
         ik_nan(next_x, next_y, next_z, current_pitch,0, &result);
            fk(result.theta_rad, &result);
            calculation_error = compare_arrays(next_x, next_y, next_z, current_pitch, result.theta_fk_result);
            if (result.status == 0)
            {
                        reset();
                        error_flag = 0;
                        HAL_UART_Transmit(&huart1,&err,1,10);
                        continue;
            }
            else if(result.status == 1)
            {
                  sync_write_goal_position(DXL_ID, result.theta_DXL_ENCODER,20);
                  HAL_Delay(2000);
            }  
            ultrasonic_sensor_flag = 0;
            grap_flag = 1;
                 state = 5;
                 dxl4_pos = result.theta_DXL_ENCODER[3];
            // straight_flag = 0;
         }
      }
      else if(grap_flag == 1)
      {
             
         grap_flag = 0;
				
         grap();
            HAL_Delay(2500);
             write_goal_position(DXL4_ID, dxl4_pos + 100, 150);      //??/ 5? ??
         move_box_flag = 1;
         HAL_Delay(2500);
      }
      else if(move_box_flag == 1)
      {
         move_box_flag = 0;
            
            reset();
            error_flag = 0;
              
         sync_write_goal_position(DXL_ID, result.box, 40);
         HAL_Delay(6000);
         put();
            
         HAL_Delay(2000);
            HAL_UART_Transmit(&huart1,&end,1,10); 
				HAL_Delay(500); 				
            //homming_flag = 1;
         //state = 0;
         
      }
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }//while end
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
  RCC_OscInitStruct.PLL.PLLN = 180;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  /* USART1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
  /* USART3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(USART3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
  /* TIM2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(TIM2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(TIM2_IRQn);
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
  TIM_IC_InitTypeDef sConfigIC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 90-1;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 0xffff-1;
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
  if (HAL_TIM_IC_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
  sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
  sConfigIC.ICFilter = 0;
  if (HAL_TIM_IC_ConfigChannel(&htim2, &sConfigIC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 57600;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);

  /*Configure GPIO pin : PA7 */
  GPIO_InitStruct.Pin = GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{

  if(huart->Instance == USART1)
   {
		 if (data == 'F') HAL_UART_Receive_IT(&huart1, &data, 1);
         if(error_flag == 1){
             HAL_UART_Transmit(&huart1, &err, 1, 10);
                  HAL_UART_Receive_IT(&huart1, &data, 1);
                error_flag = 0;
               return;
            // HAL_UART_Transmit(&huart1, &err, 1, 10);
         }
      if(homming_flag == 0) HAL_UART_Receive_IT(&huart1, &data, 1);
      if (data == 'S') {
            HAL_UART_Transmit(&huart1, &stop, 1, 10);
            state = 1;
            index = 0;
                  x_move_flag = 1;
         }
       else if (state == 1)        //state = 1 , X axis send
        {
            x_angle[index++] = data; 
            if (index < 6) 
            {
                HAL_UART_Receive_IT(&huart1, &data, 1);
            }
            else 
            {
                x_angle[6] = '\0'; 
                X = atof((char*)x_angle); 

                 HAL_UART_Transmit(&huart1, &x_signal, 1, 10);      
                        index = 0;
                        state = 2;
                        HAL_UART_Receive_IT(&huart1, &data, 1);
            }
               }
            else if (state == 2){         //state = 2, Y axis send
                  y_angle[index++] = data; 
            if (index < 6) 
            {
                HAL_UART_Receive_IT(&huart1, &data, 1);
            }
            else 
            {
                y_angle[6] = '\0'; 
                Y = atof((char*)y_angle); 

                HAL_UART_Transmit(&huart1, &y_signal, 1, 10);
                        index = 0;
                        state = 3;
                        HAL_UART_Receive_IT(&huart1, &data, 1);
            }
            }
            else if (state == 3){
               //HAL_Delay(1000);
               //HAL_UART_Transmit(&huart1, &finish,1,10);
                                
               if(rectify_xangle_flag == 1)   python_picture_flag = 1;
                       else if(rectify_yangle_flag == 1)   python_picture_flag = 1;
                     
               if(data == 'C') {
                  state = 4;
                         
               }
               else if( data == 'A'){
                  state = 1;
                         
                  // rectify_xangle_flag = 1;   
                   HAL_UART_Transmit(&huart1, &finish,1,10);
               }
               HAL_UART_Receive_IT(&huart1, &data, 1);
               
            }
						 // HAL_UART_Receive_IT(&huart1, &data, 1);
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
