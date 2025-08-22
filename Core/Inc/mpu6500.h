/*
 * mpu6500.h
 *
 *  Created on: May 26, 2025
 *      Author: Duds
 */

#ifndef INC_MPU6500_H_
#define INC_MPU6500_H_

#include "stm32f4xx_hal.h" // Inclui a biblioteca HAL principal do STM32F4

extern I2C_HandleTypeDef hi2c2;
#define MPU6500_I2C			hi2c

// Endereço I2C do MPU6500 (AD0 = LOW)
#define MPU6500_ADDR 0x68 << 1 // Shift left por 1 bit pois a HAL espera o endereço de 7 bits com R/W bit como 0

// Registradores importantes do MPU6500
#define WHO_AM_I_REG       0x75 // Registrador de identificação do dispositivo
#define PWR_MGMT_1_REG     0x6B // Registrador de gerenciamento de energia 1
#define ACCEL_CONFIG_REG   0x1C // Registrador de configuração do acelerômetro
#define GYRO_CONFIG_REG    0x1B // Registrador de configuração do giroscópio
#define ACCEL_XOUT_H_REG   0x3B // Registrador de leitura do eixo X do acelerômetro (High byte)
#define ACCEL_XOUT_L_REG   0x3C // Registrador de leitura do eixo X do acelerômetro (Low byte)
#define ACCEL_YOUT_H_REG   0x3D // Registrador de leitura do eixo Y do acelerômetro (High byte)
#define ACCEL_YOUT_L_REG   0x3E // Registrador de leitura do eixo Y do acelerômetro (Low byte)
#define ACCEL_ZOUT_H_REG   0x3F // Registrador de leitura do eixo Z do acelerômetro (High byte)
#define ACCEL_ZOUT_L_REG   0x40 // Registrador de leitura do eixo Z do acelerômetro (Low byte)
#define GYRO_XOUT_H_REG    0x43 // Registrador de leitura do eixo X do giroscópio (High byte)
#define GYRO_XOUT_L_REG    0x44 // Registrador de leitura do eixo X do giroscópio (Low byte)
#define GYRO_YOUT_H_REG    0x45 // Registrador de leitura do eixo Y do giroscópio (High byte)
#define GYRO_YOUT_L_REG    0x46 // Registrador de leitura do eixo Y do giroscópio (Low byte)
#define GYRO_ZOUT_H_REG    0x47 // Registrador de leitura do eixo Z do giroscópio (High byte)
#define GYRO_ZOUT_L_REG    0x48 // Registrador de leitura do eixo Z do giroscópio (Low byte)

// Estrutura para armazenar os dados crus do acelerômetro e giroscópio
typedef struct {
    int16_t Accel_X_RAW;
    int16_t Accel_Y_RAW;
    int16_t Accel_Z_RAW;
    int16_t Gyro_X_RAW;
    int16_t Gyro_Y_RAW;
    int16_t Gyro_Z_RAW;
} MPU6500_RawData_t;

// Protótipos das funções

/**
 * @brief Inicializa o sensor MPU6500.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @retval HAL_StatusTypeDef Status da operação (HAL_OK, HAL_ERROR, etc.).
 */
HAL_StatusTypeDef MPU6500_Init(I2C_HandleTypeDef *hi2c);

/**
 * @brief Lê os dados crus do acelerômetro.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param accelData Ponteiro para um array de 3 int16_t onde os dados (X, Y, Z) serão armazenados.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_Accel(I2C_HandleTypeDef *hi2c, int16_t *accelData);

/**
 * @brief Lê os dados crus do giroscópio.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param gyroData Ponteiro para um array de 3 int16_t onde os dados (X, Y, Z) serão armazenados.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_Gyro(I2C_HandleTypeDef *hi2c, int16_t *gyroData);

/**
 * @brief Lê os dados crus do acelerômetro e giroscópio de uma vez.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param rawData Ponteiro para a estrutura MPU6500_RawData_t onde os dados serão armazenados.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_All(I2C_HandleTypeDef *hi2c, MPU6500_RawData_t *rawData);

/**
 * @brief Lê o registrador WHO_AM_I para verificar a comunicação.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param who_am_i Ponteiro para uint8_t onde o valor do registrador será armazenado.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_WhoAmI(I2C_HandleTypeDef *hi2c, uint8_t *who_am_i);


#endif /* INC_MPU6500_H_ */
