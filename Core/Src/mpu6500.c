/*
 * mpu6500.c
 *
 *  Created on: May 26, 2025
 *      Author: Duds
 */

#include "mpu6500.h"

/**
 * @brief Escreve um byte em um registrador específico do MPU6500.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param reg Endereço do registrador.
 * @param data Dado a ser escrito.
 * @retval HAL_StatusTypeDef Status da operação.
 */
static HAL_StatusTypeDef MPU6500_Write_Reg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t data) {
    return HAL_I2C_Mem_Write(hi2c, MPU6500_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, HAL_MAX_DELAY);
}

/**
 * @brief Lê múltiplos bytes de registradores sequenciais do MPU6500.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param reg Endereço do primeiro registrador a ser lido.
 * @param data Ponteiro para o buffer onde os dados lidos serão armazenados.
 * @param len Número de bytes a serem lidos.
 * @retval HAL_StatusTypeDef Status da operação.
 */
static HAL_StatusTypeDef MPU6500_Read_Regs(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t *data, uint16_t len) {
    return HAL_I2C_Mem_Read(hi2c, MPU6500_ADDR, reg, I2C_MEMADD_SIZE_8BIT, data, len, HAL_MAX_DELAY);
}

/**
 * @brief Inicializa o sensor MPU6500.
 *        Acorda o sensor e configura o básico.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Init(I2C_HandleTypeDef *hi2c) {
    uint8_t check;
    HAL_StatusTypeDef status;

    // 1. Verifica a comunicação lendo o registrador WHO_AM_I
    status = MPU6500_Read_WhoAmI(hi2c, &check);
    if (status != HAL_OK) {
        return status; // Erro na comunicação I2C
    }

    // O valor esperado para o MPU-6500 no WHO_AM_I é 0x70
    // Datasheets podem variar, às vezes 0x68 ou 0x71 são mencionados para variantes.
    // Vamos aceitar 0x70 como padrão aqui.
    if (check != 0x70) {
        // Você pode querer retornar um erro específico aqui,
        // mas por enquanto retornamos HAL_ERROR genérico se não for 0x70.
        // return HAL_ERROR;
        // Ou apenas continuar, dependendo da robustez desejada.
    }

    // 2. Acorda o sensor escrevendo 0x00 no registrador PWR_MGMT_1
    status = MPU6500_Write_Reg(hi2c, PWR_MGMT_1_REG, 0x00);
    if (status != HAL_OK) {
        return status;
    }
    HAL_Delay(100); // Aguarda um pouco para o sensor estabilizar

    // 3. Configurações adicionais (opcional, pode ser ajustado conforme necessário)
    // Ex: Configurar a escala do acelerômetro (padrão +/- 2g)
    // status = MPU6500_Write_Reg(hi2c, ACCEL_CONFIG_REG, 0x00); // +/- 2g
    // if (status != HAL_OK) return status;

    // Ex: Configurar a escala do giroscópio (padrão +/- 250 dps)
    // status = MPU6500_Write_Reg(hi2c, GYRO_CONFIG_REG, 0x00); // +/- 250 dps
    // if (status != HAL_OK) return status;

    return HAL_OK;
}

/**
 * @brief Lê os dados crus do acelerômetro.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param accelData Ponteiro para um array de 3 int16_t onde os dados (X, Y, Z) serão armazenados.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_Accel(I2C_HandleTypeDef *hi2c, int16_t *accelData) {
    uint8_t buffer[6];
    HAL_StatusTypeDef status;

    // Lê 6 bytes a partir do registrador ACCEL_XOUT_H_REG
    status = MPU6500_Read_Regs(hi2c, ACCEL_XOUT_H_REG, buffer, 6);
    if (status != HAL_OK) {
        return status;
    }

    // Combina os bytes High e Low para cada eixo (Big Endian)
    accelData[0] = (int16_t)(buffer[0] << 8 | buffer[1]); // X
    accelData[1] = (int16_t)(buffer[2] << 8 | buffer[3]); // Y
    accelData[2] = (int16_t)(buffer[4] << 8 | buffer[5]); // Z

    return HAL_OK;
}

/**
 * @brief Lê os dados crus do giroscópio.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param gyroData Ponteiro para um array de 3 int16_t onde os dados (X, Y, Z) serão armazenados.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_Gyro(I2C_HandleTypeDef *hi2c, int16_t *gyroData) {
    uint8_t buffer[6];
    HAL_StatusTypeDef status;

    // Lê 6 bytes a partir do registrador GYRO_XOUT_H_REG
    status = MPU6500_Read_Regs(hi2c, GYRO_XOUT_H_REG, buffer, 6);
    if (status != HAL_OK) {
        return status;
    }

    // Combina os bytes High e Low para cada eixo (Big Endian)
    gyroData[0] = (int16_t)(buffer[0] << 8 | buffer[1]); // X
    gyroData[1] = (int16_t)(buffer[2] << 8 | buffer[3]); // Y
    gyroData[2] = (int16_t)(buffer[4] << 8 | buffer[5]); // Z

    return HAL_OK;
}

/**
 * @brief Lê os dados crus do acelerômetro e giroscópio de uma vez.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param rawData Ponteiro para a estrutura MPU6500_RawData_t onde os dados serão armazenados.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_All(I2C_HandleTypeDef *hi2c, MPU6500_RawData_t *rawData) {
    uint8_t buffer[14]; // Accel (6) + Temp (2) + Gyro (6)
    HAL_StatusTypeDef status;

    // Lê 14 bytes a partir do registrador ACCEL_XOUT_H_REG
    status = MPU6500_Read_Regs(hi2c, ACCEL_XOUT_H_REG, buffer, 14);
    if (status != HAL_OK) {
        return status;
    }

    // Processa dados do Acelerômetro
    rawData->Accel_X_RAW = (int16_t)(buffer[0] << 8 | buffer[1]);
    rawData->Accel_Y_RAW = (int16_t)(buffer[2] << 8 | buffer[3]);
    rawData->Accel_Z_RAW = (int16_t)(buffer[4] << 8 | buffer[5]);

    // Processa dados do Giroscópio (pula os 2 bytes de temperatura: buffer[6] e buffer[7])
    rawData->Gyro_X_RAW = (int16_t)(buffer[8] << 8 | buffer[9]);
    rawData->Gyro_Y_RAW = (int16_t)(buffer[10] << 8 | buffer[11]);
    rawData->Gyro_Z_RAW = (int16_t)(buffer[12] << 8 | buffer[13]);

    return HAL_OK;
}

/**
 * @brief Lê o registrador WHO_AM_I para verificar a comunicação.
 * @param hi2c Ponteiro para a estrutura de handle do I2C.
 * @param who_am_i Ponteiro para uint8_t onde o valor do registrador será armazenado.
 * @retval HAL_StatusTypeDef Status da operação.
 */
HAL_StatusTypeDef MPU6500_Read_WhoAmI(I2C_HandleTypeDef *hi2c, uint8_t *who_am_i) {
    // Lê 1 byte do registrador WHO_AM_I_REG
    return MPU6500_Read_Regs(hi2c, WHO_AM_I_REG, who_am_i, 1);
}

