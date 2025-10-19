/**
  ******************************************************************************
  * @file    network_data.h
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

#ifndef NETWORK_DATA_H
#define NETWORK_DATA_H

#include "network_config.h"
#include "network_data_params.h"

AI_DEPRECATED
#define AI_NETWORK_DATA_ACTIVATIONS(ptr_)  \
  ai_network_data_activations_buffer_get(AI_HANDLE_PTR(ptr_))

AI_DEPRECATED
#define AI_NETWORK_DATA_WEIGHTS(ptr_)  \
  ai_network_data_weights_buffer_get(AI_HANDLE_PTR(ptr_))


AI_API_DECLARE_BEGIN


extern const ai_u64 s_network_conv2d_1_weights_array_u64[54];
extern const ai_u64 s_network_conv2d_1_bias_array_u64[8];
extern const ai_u64 s_network_conv2d_4_weights_array_u64[576];
extern const ai_u64 s_network_conv2d_4_bias_array_u64[16];
extern const ai_u64 s_network_conv2d_7_weights_array_u64[2304];
extern const ai_u64 s_network_conv2d_7_bias_array_u64[32];
extern const ai_u64 s_network_conv2d_10_weights_array_u64[9216];
extern const ai_u64 s_network_conv2d_10_bias_array_u64[64];
extern const ai_u64 s_network_conv2d_13_weights_array_u64[36864];
extern const ai_u64 s_network_conv2d_13_bias_array_u64[128];
extern const ai_u64 s_network_conv2d_16_weights_array_u64[147456];
extern const ai_u64 s_network_conv2d_16_bias_array_u64[256];
extern const ai_u64 s_network_conv2d_19_weights_array_u64[589824];
extern const ai_u64 s_network_conv2d_19_bias_array_u64[512];
extern const ai_u64 s_network_conv2d_21_weights_array_u64[589824];
extern const ai_u64 s_network_conv2d_21_bias_array_u64[256];
extern const ai_u64 s_network_conv2d_23_weights_array_u64[1920];
extern const ai_u64 s_network_conv2d_23_bias_array_u64[15];



/*!
 * @brief Get network activations buffer initialized struct.
 * @ingroup network_data
 * @param[in] ptr a pointer to the activations array storage area
 * @return an ai_buffer initialized struct
 */
AI_DEPRECATED
AI_API_ENTRY
ai_buffer ai_network_data_activations_buffer_get(const ai_handle ptr);

/*!
 * @brief Get network weights buffer initialized struct.
 * @ingroup network_data
 * @param[in] ptr a pointer to the weights array storage area
 * @return an ai_buffer initialized struct
 */
AI_DEPRECATED
AI_API_ENTRY
ai_buffer ai_network_data_weights_buffer_get(const ai_handle ptr);

/*!
 * @brief Get network weights array pointer as a handle ptr.
 * @ingroup network_data
 * @return a ai_handle pointer to the weights array
 */
AI_DEPRECATED
AI_API_ENTRY
ai_handle ai_network_data_weights_get(void);


/*!
 * @brief Get network params configuration data structure.
 * @ingroup network_data
 * @return true if a valid configuration is present, false otherwise
 */
AI_API_ENTRY
ai_bool ai_network_data_params_get(ai_network_params* params);


AI_API_DECLARE_END

#endif /* NETWORK_DATA_H */

