/*
 * bme680_user.c
 *
 *  Created on: Jul 28, 2025
 *      Author: omery
 */


#include "bme68x.h"
#include "bme68x_defs.h"
#include <stdio.h>
#include "stm32f4xx_hal.h"
#include <stdbool.h>
extern I2C_HandleTypeDef hi2c1 ;

int8_t user_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t length, void *intf_ptr) {
    return (HAL_I2C_Mem_Read((I2C_HandleTypeDef *)intf_ptr, 0x76 << 1, reg_addr, I2C_MEMADD_SIZE_8BIT, reg_data, length, HAL_MAX_DELAY) == HAL_OK) ? 0 : -1;
}

int8_t user_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t length, void *intf_ptr) {
    return (HAL_I2C_Mem_Write((I2C_HandleTypeDef *)intf_ptr, 0x76 << 1, reg_addr, I2C_MEMADD_SIZE_8BIT, (uint8_t *)reg_data, length, HAL_MAX_DELAY) == HAL_OK) ? 0 : -1;
}

void user_delay_us(uint32_t period, void *intf_ptr) {
    HAL_Delay((period + 999) / 1000);  // us → ms
}



struct bme68x_dev bme;
struct bme68x_conf conf;
struct bme68x_heatr_conf heatr_conf;
struct bme68x_data data[1];
uint8_t n_fields;
int8_t rslt;

void BME680_Init(void)
{
    // 1. I2C BUSY kontrolü – hatalı durum sonrası gerekli olabilir
    if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
        HAL_I2C_DeInit(&hi2c1);
        HAL_I2C_Init(&hi2c1);
    }
    bme.intf = BME68X_I2C_INTF;
    bme.read = user_i2c_read;
    bme.write = user_i2c_write;
    bme.delay_us = user_delay_us;
    bme.intf_ptr = &hi2c1;
    bme.chip_id = 0x61 ;

    rslt = bme68x_init(&bme);

    if(rslt != BME68X_OK){
    	//Haberleşme Başarısız
    }

    conf.os_temp = BME68X_OS_2X;
    conf.os_pres = BME68X_OS_4X;
    conf.os_hum = BME68X_OS_2X;
    conf.filter = BME68X_FILTER_SIZE_3;
    conf.odr = BME68X_ODR_NONE;
    bme68x_set_conf(&conf, &bme);

    heatr_conf.enable = BME68X_ENABLE;
    heatr_conf.heatr_temp = 300;
    heatr_conf.heatr_dur = 100;
    bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heatr_conf, &bme);
}

void BME680_Read(void)
{
    bme68x_set_op_mode(BME68X_FORCED_MODE, &bme);
    bme.delay_us(200000, bme.intf_ptr);  // 200 ms ölçüm için yeterli
    rslt = bme68x_get_data(BME68X_FORCED_MODE, data, &n_fields, &bme);

    if (rslt == BME68X_OK && n_fields > 0)
    {
        printf("Temp: %.2f °C | Hum: %.2f %% | Pres: %.2f hPa | Gas: %.0f Ohm\r\n",
            data[0].temperature,
            data[0].humidity,
            data[0].pressure / 100.0f,
            data[0].gas_resistance);
    }
}

int8_t BME680_Read_WithIAQ(void)
{
    // Ölçüm başlat
    bme68x_set_op_mode(BME68X_FORCED_MODE, &bme);
    bme.delay_us(200000, bme.intf_ptr);  // 200 ms delay
    rslt = bme68x_get_data(BME68X_FORCED_MODE, data, &n_fields, &bme);

    if (rslt == BME68X_OK && n_fields > 0)
    {
        float temp = data[0].temperature;
        float hum  = data[0].humidity;
        float pres = data[0].pressure / 100.0f;  // hPa
        float gas  = data[0].gas_resistance / 1000.0f;  // kOhm

        // Basit IAQ hesaplama (temiz hava referansı = 10 kOhm)
        float iaq = (10.0f / gas) * 100.0f;
        if (iaq > 500.0f) iaq = 500.0f;

        // IAQ seviyesini sınıflandır
        const char* air_quality;
        if (iaq <= 50)
            air_quality = "Excellent";
        else if (iaq <= 100)
            air_quality = "Good";
        else if (iaq <= 150)
            air_quality = "Moderate";
        else if (iaq <= 200)
            air_quality = "Poor";
        else if (iaq <= 300)
            air_quality = "Unhealthy";
        else
            air_quality = "Hazardous";

        // Bilgileri yazdır
        printf("Temp: %.2f °C | Hum: %.2f %% | Pres: %.2f hPa | Gas: %.2f kOhm\r\n", temp, hum, pres, gas);
        printf("IAQ Score: %.1f | Air Quality: %s\r\n", iaq, air_quality);
    }
    else
    {
        printf("BME680 read error or no data.\r\n");
        return BME68X_E_COM_FAIL;
    }
    return BME68X_OK;
}

bool Sensor_Fault_Recovery(void)
{
    for (int attempt = 0; attempt < 5; attempt++)
    {
        // 1. I2C hattını kontrol et
        if (__HAL_I2C_GET_FLAG(&hi2c1, I2C_FLAG_BUSY)) {
            HAL_I2C_DeInit(&hi2c1);
            HAL_I2C_Init(&hi2c1);
        }

        // 2. Sensör uyanık mı kontrol et
        uint8_t chip_id = 0;
        if (bme.read(BME68X_REG_CHIP_ID, &chip_id, 1, bme.intf_ptr) == 0 && chip_id == BME68X_CHIP_ID)
        {
            printf("Sensor is back! Reinitializing...\r\n");
            BME680_Init();  // senin kendi init fonksiyonun
            return true;
        }

        // 3. Uyanık değilse reset dene
        if (bme68x_soft_reset(&bme) == BME68X_OK) {
            HAL_Delay(10);
            BME680_Init();
            return true;
        }

        HAL_Delay(200);  // Biraz bekle, sonra tekrar dene
    }

    printf("Sensor connection lost.\r\n");
    return false;
}

