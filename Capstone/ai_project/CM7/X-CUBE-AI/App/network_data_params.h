/**
  ******************************************************************************
  * @file    network_data_params.h
  * @author  AST Embedded Analytics Research Platform
  * @date    Tue Jul 16 16:16:20 2024
  * @brief   AI Tool Automatic Code Generator for Embedded NN computing
  ******************************************************************************
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  ******************************************************************************
  */

#ifndef NETWORK_DATA_PARAMS_H
#define NETWORK_DATA_PARAMS_H

#include "ai_platform.h"

/*
#define AI_NETWORK_DATA_WEIGHTS_PARAMS \
  (AI_HANDLE_PTR(&ai_network_data_weights_params[1]))
*/

#define AI_NETWORK_DATA_CONFIG               (NULL)


#define AI_NETWORK_DATA_ACTIVATIONS_SIZES \
  { 786432, }
#define AI_NETWORK_DATA_ACTIVATIONS_SIZE     (786432)
#define AI_NETWORK_DATA_ACTIVATIONS_COUNT    (1)
#define AI_NETWORK_DATA_ACTIVATION_1_SIZE    (786432)



#define AI_NETWORK_DATA_WEIGHTS_SIZES \
  { 432, 64, 4608, 128, 18432, 256, 73728, 512, 294912, 1024, 1179648, 2048, 4718592, 4096, 4718592, 2048, 15360, 120, }
#define AI_NETWORK_DATA_WEIGHTS_SIZE         (11034600)
#define AI_NETWORK_DATA_WEIGHTS_COUNT        (18)
#define AI_NETWORK_DATA_WEIGHT_1_SIZE        (432)
#define AI_NETWORK_DATA_WEIGHT_2_SIZE        (64)
#define AI_NETWORK_DATA_WEIGHT_3_SIZE        (4608)
#define AI_NETWORK_DATA_WEIGHT_4_SIZE        (128)
#define AI_NETWORK_DATA_WEIGHT_5_SIZE        (18432)
#define AI_NETWORK_DATA_WEIGHT_6_SIZE        (256)
#define AI_NETWORK_DATA_WEIGHT_7_SIZE        (73728)
#define AI_NETWORK_DATA_WEIGHT_8_SIZE        (512)
#define AI_NETWORK_DATA_WEIGHT_9_SIZE        (294912)
#define AI_NETWORK_DATA_WEIGHT_10_SIZE        (1024)
#define AI_NETWORK_DATA_WEIGHT_11_SIZE        (1179648)
#define AI_NETWORK_DATA_WEIGHT_12_SIZE        (2048)
#define AI_NETWORK_DATA_WEIGHT_13_SIZE        (4718592)
#define AI_NETWORK_DATA_WEIGHT_14_SIZE        (4096)
#define AI_NETWORK_DATA_WEIGHT_15_SIZE        (4718592)
#define AI_NETWORK_DATA_WEIGHT_16_SIZE        (2048)
#define AI_NETWORK_DATA_WEIGHT_17_SIZE        (15360)
#define AI_NETWORK_DATA_WEIGHT_18_SIZE        (120)



#define AI_NETWORK_DATA_ACTIVATIONS_TABLE_GET() \
  (&g_network_activations_table[1])

extern ai_handle g_network_activations_table[1 + 2];



#define AI_NETWORK_DATA_WEIGHTS_TABLE_GET() \
  (&g_network_weights_table[1])

extern ai_handle g_network_weights_table[18 + 2];


#endif    /* NETWORK_DATA_PARAMS_H */
