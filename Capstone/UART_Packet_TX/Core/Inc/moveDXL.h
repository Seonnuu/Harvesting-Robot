#include "main.h"
#include "selfmade_func.h"


#define _USE_MATH_DEFINES
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h> 



// Header
#define DXL_HEADER               0xFF

// ID
#define DXL1_ID                  0x01
#define DXL2_ID                  0x02
#define DXL3_ID                  0x03
#define DXL4_ID                  0x04
#define DXL5_ID                  0x05

// Default setting
#define DXL1_HOME_POS                        512                   // Dynamixel#1 ID: 1
#define DXL2_HOME_POS                        360                   // Dynamixel#2 ID: 2
#define DXL3_HOME_POS                        880                   // Dynamixel#1 ID: 3
#define DXL4_HOME_POS                        580                   // Dynamixel#2 ID: 4
#define DXL5_HOME_POS                        512                   // Dynamixel#1 ID: 5

// Default setting
#define DXL1_BOX_POS                         188                  // Dynamixel#1 ID: 1
#define DXL2_BOX_POS                         470                   // Dynamixel#2 ID: 2
#define DXL3_BOX_POS                         840                   // Dynamixel#1 ID: 3
#define DXL4_BOX_POS                         600                   // Dynamixel#2 ID: 4
#define DXL5_BOX_POS                         512                // Dynamixel#1 ID: 5

#define DXL_NUM                        5
#define DXL_NUM_CHAR                  '5'

#define SYNC_ID                           0xFE

// Instruction
#define INS_WRITE                  0x03
#define INS_READ                  0x02
#define INS_SYNC_WRITE               0x83


#define TORQUE_ENABLE              0x01
#define TORQUE_DISABLE            0x00

#define BAUDRATE                  57600

#define ADDR_TORQUE_ENABLE      24
#define ADDR_GOAL_POSITION      30
#define ADDR_PRESENT_POSITION   36
#define ADDR_MOVING_SPEED         32   

#define LENGTH_1                  1
#define LENGTH_2                  2
#define LENGTH_4                  4

#define DXL_ENCODER 0.29296875

#define ARRAY_THRESHOLD         0.001

#define M_PI        3.1415926535897932384626433832795

//??? ??
#define   L1      0.14   //?? -> ??? ?
#define   L2      0.15   //??? ? -> ??? ?
#define   L3      0.13   //??? ? -> ??? ?
#define   L4      0.09   //???? -> goal position

typedef struct {
    float theta_rad[4];
    float theta_deg[4];
    float theta_DXL[4];
    float theta_fk_result[4];
    int theta_DXL_ENCODER[5];
    int status;
    float add_coordinate[3];
    int home[5];
    int box[5];
    float current_pos[5];
} IKResult;
UART_HandleTypeDef huart3; // UART


void uart_transmit_byte(uint8_t byte) {
    HAL_UART_Transmit(&huart3, &byte, 1, HAL_MAX_DELAY); // ???? UART? ??
}


typedef struct {
    uint8_t header;
    uint8_t id;
    uint8_t length;
      uint8_t total_length;
    uint8_t instruction;
    uint8_t address;
    uint8_t data[2]; // Assuming max length 2 for data
    uint8_t checksum;
} Packet;

void conver_dec2hex(uint8_t goal_position_bytes[2], int goal_position)
{
     goal_position_bytes[0] = (goal_position >> 8) & 0xFF;
    goal_position_bytes[1] = goal_position & 0xFF;
}

void transmit_packet(Packet *packet) {
    uart_transmit_byte(packet->header);
      uart_transmit_byte(packet->header);
    uart_transmit_byte(packet->id);
    uart_transmit_byte(packet->length);
    uart_transmit_byte(packet->instruction);
    uart_transmit_byte(packet->address);
    for (int i = 0; i < packet->length - 3; i++) {
        uart_transmit_byte(packet->data[i]);
    }
    uart_transmit_byte(packet->checksum);
}

//send packet for sync instruction
void transmit_packet_sync(Packet *packet)
{
    uart_transmit_byte(packet->header);
      uart_transmit_byte(packet->header);
    uart_transmit_byte(packet->id);
    uart_transmit_byte(packet->total_length);
    uart_transmit_byte(packet->instruction);
    uart_transmit_byte(packet->address);
      uart_transmit_byte(packet->length);
}

void write_moving_speed(int dxl_id, int moving_speed)
{
    uint8_t moving_speed_bytes[2];
   
      conver_dec2hex(moving_speed_bytes, moving_speed);
      
    Packet packet;
    packet.header = DXL_HEADER;
    packet.id = dxl_id;
    packet.length = LENGTH_2+3;
    packet.instruction = INS_WRITE;
    packet.address = ADDR_MOVING_SPEED;
    packet.data[0] = moving_speed_bytes[1];
    packet.data[1] = moving_speed_bytes[0];
    packet.checksum = ~(packet.id + packet.length + packet.instruction +
    packet.address + packet.data[0] + packet.data[1]);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 1);
    transmit_packet(&packet);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 0);
}

void write_goal_position(int dxl_id, int goal_position, int moving_speed)
{
      write_moving_speed(dxl_id, moving_speed);
      HAL_Delay(10);
   
    uint8_t goal_position_bytes[2];
      conver_dec2hex(goal_position_bytes, goal_position);
      
    Packet packet;
    packet.header = DXL_HEADER;
    packet.id = dxl_id;
    packet.length = LENGTH_2+3;
    packet.instruction = INS_WRITE;
    packet.address = ADDR_GOAL_POSITION;
    packet.data[0] = goal_position_bytes[1];
    packet.data[1] = goal_position_bytes[0];
    packet.checksum = ~(packet.id + packet.length + packet.instruction +
    packet.address + packet.data[0] + packet.data[1]);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 1);
    transmit_packet(&packet);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 0);
}

//sync instruction to write_goal_position
void sync_write_goal_position(int DXL_ID[DXL_NUM], int* DXL_goal, int moving_speed)
{
    uint8_t moving_speed_bytes[2];
   conver_dec2hex(moving_speed_bytes, moving_speed);
   Packet packet;
   packet.header = DXL_HEADER;
   packet.id = SYNC_ID;
   packet.total_length = (((LENGTH_4 + 1)*(DXL_NUM-1))+4);
   packet.instruction = INS_SYNC_WRITE;
   packet.address = ADDR_GOAL_POSITION;
   packet.length = LENGTH_4;
   packet.checksum = (packet.id + packet.total_length+ packet.instruction +
   packet.address + packet.length);
   // Always send the fixed part first
   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 1);
   transmit_packet_sync(&packet);
      for(int i =0 ; i< DXL_NUM-1; i++)
   {
      // Send param according to the number of DXL
      uint8_t goal_position_bytes[2];
      conver_dec2hex(goal_position_bytes, DXL_goal[i]);
      uart_transmit_byte(DXL_ID[i]);
      uart_transmit_byte(goal_position_bytes[1]);
      uart_transmit_byte(goal_position_bytes[0]);
        uart_transmit_byte(moving_speed_bytes[1]);
      uart_transmit_byte(moving_speed_bytes[0]);

      packet.checksum += (DXL_ID[i] + goal_position_bytes[1] + goal_position_bytes[0]+moving_speed_bytes[1]+moving_speed_bytes[0]);
   }
      packet.checksum = ~packet.checksum;
      uart_transmit_byte(packet.checksum);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 0);
}

// sync_wirte_speed


void write_torque_enable(int dxl_id, int torqu)
{
    Packet packet;
    packet.header = DXL_HEADER;
    packet.id = dxl_id;
    packet.length = LENGTH_1+3;
    packet.instruction = INS_WRITE;
    packet.address = ADDR_TORQUE_ENABLE;
    packet.data[0] = torqu;
    packet.checksum = ~(packet.id + packet.length + packet.instruction +
    packet.address + packet.data[0]);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 1);
    transmit_packet(&packet);
      HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, 0);
}

void read_cuurent_position(int dxl_id)
{
    Packet packet;
    packet.header = DXL_HEADER;
    packet.id = dxl_id;
    packet.length = LENGTH_1;
    packet.instruction = INS_READ;
    packet.address = ADDR_PRESENT_POSITION;
    // No data to send for read

    packet.checksum = ~(packet.id + packet.length + packet.instruction + packet.address);
      // GPIO ??? ?? ???? ?.
    // Transmit packet using HAL_UART_Transmit
}

void calculate_theta_rad_from_encoder(float theta_DXL_ENCODER[], float theta_rad[]) {

    // theta_DXL_ENCODER[0] -> theta_rad[0]
    float theta_DXL_0 = theta_DXL_ENCODER[0] * DXL_ENCODER;
    float theta_deg_0 = theta_DXL_0 - 150;
    theta_rad[0] = theta_deg_0 * M_PI / 180;

    // theta_DXL_ENCODER[2] -> theta_rad[2]
    float theta_DXL_2 = theta_DXL_ENCODER[2] * DXL_ENCODER;
    float theta_deg_2 = 150 - theta_DXL_2;
    theta_rad[2] = theta_deg_2 * M_PI / 180;

    // theta_DXL_ENCODER[1] -> theta_rad[1]
    float theta_DXL_1 = theta_DXL_ENCODER[1] * DXL_ENCODER;
    float theta_deg_1 = 240 - theta_DXL_1;
    theta_rad[1] = theta_deg_1 * M_PI / 180;

    // theta_DXL_ENCODER[3] -> theta_rad[3]
    float theta_DXL_3 = theta_DXL_ENCODER[3] * DXL_ENCODER;
    float theta_deg_3 = 150 - theta_DXL_3;
    theta_rad[3] = theta_deg_3 * M_PI / 180;
}

void fk(float theta_rad[], IKResult* result) 
{
   float x_0 = 0, y_0 = 0, z_0 = 0;

   float x_1 = x_0;
   float y_1 = y_0;
   float z_1 = z_0 + L1;

   float x_2 = x_1 + L2 * cos(theta_rad[1]) * cos(theta_rad[0]);
   float y_2 = y_1 + L2 * cos(theta_rad[1]) * sin(theta_rad[0]);
   float z_2 = z_1 + L2 * sin(theta_rad[1]);

   float x_3 = x_2 + L3 * cos(theta_rad[1] + theta_rad[2]) * cos(theta_rad[0]);
   float y_3 = y_2 + L3 * cos(theta_rad[1] + theta_rad[2]) * sin(theta_rad[0]);
   float z_3 = z_2 + L3 * sin(theta_rad[1] + theta_rad[2]);

   result->theta_fk_result[0] = x_3 + L4 * cos(theta_rad[1] + theta_rad[2] + theta_rad[3]) * cos(theta_rad[0]);
   result->theta_fk_result[1] = y_3 + L4 * cos(theta_rad[1] + theta_rad[2] + theta_rad[3]) * sin(theta_rad[0]);
   result->theta_fk_result[2] = z_3 + L4 * sin(theta_rad[1] + theta_rad[2] + theta_rad[3]);

   result->theta_fk_result[3] = theta_rad[1] + theta_rad[2] + theta_rad[3];

}

// STEP 1: Calculate theta 1
// STEP 1-1: Handle DXL 1 angle limits
// STEP 2: Calculate x3, y3, z3 (P3 coordinates)
// STEP 3: Calculate theta 3
// STEP 3-1: Handle DXL 3 angle limits
// STEP 4: Calculate theta 2
// STEP 4-1: Handle DXL 2 angle limits
// STEP 5: Calculate theta 4
// STEP 5-1: Handle DXL 4 angle limits


//inverse kinematics
void ik_nan(float x, float y, float z, float pitch, int below, IKResult* result) {
    float DXL_2_TH = 254.8828125;
    result->status = 1;
    pitch = pitch * M_PI / 180;

    // STEP 1: Calculate theta 1
    if (x == 0) {
        if (y > 0) {
            result->theta_rad[0] = 90 * M_PI / 180;
        }
        else if (y <= 0) {
            result->theta_rad[0] = -90 * M_PI / 180;
        }
        else {
            result->theta_rad[0] = 0;
        }
    } else {
        result->theta_rad[0] = atan2(y, x);
    }
		    if (isnan(result->theta_rad[0])) {
        result->status = 0;
        return;
    }

    // STEP 1-1: Handle DXL 1 angle limits
    result->theta_deg[0] = result->theta_rad[0] / M_PI * 180;
    result->theta_DXL[0] = result->theta_deg[0] + 150;
    result->theta_DXL_ENCODER[0] = result->theta_DXL[0] / DXL_ENCODER;

    if (result->theta_DXL[0] < 0 || result->theta_DXL[0] > 300) {
        result->status = 0;
        return;
    }

    // STEP 2: Calculate x3, y3, z3 (P3 coordinates)
    float x_3 = x - L4 * cos(pitch) * cos(result->theta_rad[0]);
    float y_3 = y - L4 * cos(pitch) * sin(result->theta_rad[0]);
    float z_3 = z - L4 * sin(pitch);

    // STEP 3: Calculate theta 3
    float r = sqrt(pow(x_3, 2) + pow(y_3, 2));
    if (isnan(r)) {
        result->status = 0;
        return;
    }

    float h = z_3 - L1;
    float r_squared = pow(r, 2);
    float h_squared = pow(h, 2);
    float L2_squared = pow(L2, 2);
    float L3_squared = pow(L3, 2);

    float cos_theta_3 = (r_squared + h_squared - L2_squared - L3_squared) / (2 * L2 * L3);
    if (cos_theta_3 < -1 || cos_theta_3 > 1 || isnan(cos_theta_3)) {
        result->status = 0;
        return;
    }

    result->theta_rad[2] = acos(cos_theta_3);

    if (below == 0) {
        result->theta_rad[2] = -result->theta_rad[2];
    }

    // STEP 3-1: Handle DXL 3 angle limits
    result->theta_deg[2] = result->theta_rad[2] / M_PI * 180;
    result->theta_DXL[2] = 150 - result->theta_deg[2];
    result->theta_DXL_ENCODER[2] = result->theta_DXL[2] / DXL_ENCODER;

    if (result->theta_DXL[2] > 263.671875 || result->theta_DXL[2] < 58.59375) {
        result->status = 0;
        return;
    } else {
        if (249.0234375 < result->theta_DXL[2] && result->theta_DXL[2] < 263.671875) {
            DXL_2_TH = DXL_ENCODER * (760 + ((900 - result->theta_DXL_ENCODER[2]) * 6 / 5));
        }
    }

    // STEP 4: Calculate theta 2
    result->theta_rad[1] = atan(h / r) - atan(L3 * sin(result->theta_rad[2]) / (L2 + L3 * cos(result->theta_rad[2])));
    if (isnan(result->theta_rad[1])) {
        result->status = 0;
        return;
    }

    // STEP 4-1: Handle DXL 2 angle limits
    result->theta_deg[1] = result->theta_rad[1] / M_PI * 180;
    result->theta_DXL[1] = 240 - result->theta_deg[1];
    result->theta_DXL_ENCODER[1] = result->theta_DXL[1] / DXL_ENCODER;

    if (result->theta_DXL[1] < 43.9453125 || result->theta_DXL[1] > DXL_2_TH) {
        result->status = 0;
        return;
    }

    // STEP 5: Calculate theta 4
    result->theta_rad[3] = pitch - result->theta_rad[1] - result->theta_rad[2];
    if (isnan(result->theta_rad[3])) {
        result->status = 0;
        return;
    }

    // STEP 5-1: Handle DXL 4 angle limits
    result->theta_deg[3] = result->theta_rad[3] / M_PI * 180;
    result->theta_DXL[3] = 150 - result->theta_deg[3];
    result->theta_DXL_ENCODER[3] = result->theta_DXL[3] / DXL_ENCODER;

    if (result->theta_DXL[3] < 58.59375 || result->theta_DXL[3] > 263.671875) {
        result->status = 0;
        return;
    }

    result->theta_DXL_ENCODER[4] = 300;
    result->status = 1;
}


int compare_arrays(float x, float y, float z, float pitch, float arr2[4]) {
   int calculation_error = 0; // Assume arrays are equal initially
   float arr1[4];

   arr1[0] = x;
   arr1[1] = y;
   arr1[2] = z;
   arr1[3] = pitch;

    for (int i = 0; i < 4; ++i) {
        float diff = fabs(arr1[i] - arr2[i]);
        if (diff > ARRAY_THRESHOLD) {
                  calculation_error = 1; // Arrays are not equal
        }
    }

    return calculation_error;
}

// Function to calculate new coordinates
void calculate_new_coordinates(float x, float y, float z, float distance, IKResult* result) {

   int division = 10;
   float step_distance = distance / division;

   // Calculate the magnitude of a vector in the xy-plane
   float magnitude = sqrt(x * x + y * y);

   // Calculate unit vector components in the xy-plane
   float ux = (x / magnitude) * step_distance;
   float uy = (y / magnitude) * step_distance;

   // Calculate new coordinates
   result->add_coordinate[0] = ux;
   result->add_coordinate[1] = uy;
   result->add_coordinate[2] = 0; //z does not change   

}

void grap()
{

   write_goal_position(5, 1023, 0);

}

void put()
{

   write_goal_position(5, 512, 0);

}