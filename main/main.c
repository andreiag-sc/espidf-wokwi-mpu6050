#include <stdio.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/i2c.h"

#include "esp_err.h"
#include "esp_log.h"
#include "esp_check.h"

#define I2C_MASTER_PORT          I2C_NUM_0
#define I2C_MASTER_SDA_IO        8
#define I2C_MASTER_SCL_IO        9
#define I2C_MASTER_FREQ_HZ       100000
#define I2C_MASTER_TIMEOUT_MS    1000

#define MPU6050_ADDR             0x68
#define MPU6050_REG_PWR_MGMT_1   0x6B
#define MPU6050_REG_ACCEL_XOUT_H 0x3B
#define MPU6050_REG_WHO_AM_I     0x75

static const char *TAG = "MPU6050_APP";

static esp_err_t i2c_master_init(void)
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ,
        .clk_flags = 0,
    };

    ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_PORT, &conf));

    return i2c_driver_install(
        I2C_MASTER_PORT,
        conf.mode,
        0,
        0,
        0
    );
}

static esp_err_t mpu6050_write_byte(uint8_t reg_addr, uint8_t data)
{
    uint8_t write_buf[2] = {reg_addr, data};

    return i2c_master_write_to_device(
        I2C_MASTER_PORT,
        MPU6050_ADDR,
        write_buf,
        sizeof(write_buf),
        pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS)
    );
}

static esp_err_t mpu6050_read_bytes(uint8_t reg_addr, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(
        I2C_MASTER_PORT,
        MPU6050_ADDR,
        &reg_addr,
        1,
        data,
        len,
        pdMS_TO_TICKS(I2C_MASTER_TIMEOUT_MS)
    );
}

static int16_t combine_bytes(uint8_t high, uint8_t low)
{
    return (int16_t)((high << 8) | low);
}

static esp_err_t mpu6050_init(void)
{
    uint8_t who_am_i = 0;

    ESP_LOGI(TAG, "Verificando comunicacao com MPU6050...");

    esp_err_t ret = mpu6050_read_bytes(MPU6050_REG_WHO_AM_I, &who_am_i, 1);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao ler WHO_AM_I: %s", esp_err_to_name(ret));
        printf("ERRO: Falha ao comunicar com o MPU6050 via I2C.\n");
        printf("Verifique SDA=GPIO8, SCL=GPIO9, VCC=3V3 e GND.\n");
        fflush(stdout);
        return ret;
    }

    if (who_am_i != 0x68) {
        ESP_LOGE(TAG, "MPU6050 nao encontrado. WHO_AM_I esperado: 0x68, lido: 0x%02X", who_am_i);
        printf("ERRO: MPU6050 nao encontrado. WHO_AM_I lido: 0x%02X\n", who_am_i);
        fflush(stdout);
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "MPU6050 encontrado no endereco I2C 0x%02X", MPU6050_ADDR);
    printf("MPU6050 encontrado no endereco I2C 0x%02X\n", MPU6050_ADDR);

    ret = mpu6050_write_byte(MPU6050_REG_PWR_MGMT_1, 0x00);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao inicializar MPU6050: %s", esp_err_to_name(ret));
        printf("ERRO: Falha ao tirar o MPU6050 do modo sleep.\n");
        fflush(stdout);
        return ret;
    }

    vTaskDelay(pdMS_TO_TICKS(100));

    ESP_LOGI(TAG, "MPU6050 inicializado com sucesso");
    printf("MPU6050 inicializado com sucesso\n");
    fflush(stdout);

    return ESP_OK;
}

static esp_err_t mpu6050_read_sensor(void)
{
    uint8_t raw_data[14];

    esp_err_t ret = mpu6050_read_bytes(
        MPU6050_REG_ACCEL_XOUT_H,
        raw_data,
        sizeof(raw_data)
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Falha na leitura dos dados: %s", esp_err_to_name(ret));
        printf("ERRO: Falha na leitura dos dados do MPU6050.\n");
        fflush(stdout);
        return ret;
    }

    int16_t accel_x_raw = combine_bytes(raw_data[0], raw_data[1]);
    int16_t accel_y_raw = combine_bytes(raw_data[2], raw_data[3]);
    int16_t accel_z_raw = combine_bytes(raw_data[4], raw_data[5]);

    int16_t temp_raw = combine_bytes(raw_data[6], raw_data[7]);

    int16_t gyro_x_raw = combine_bytes(raw_data[8], raw_data[9]);
    int16_t gyro_y_raw = combine_bytes(raw_data[10], raw_data[11]);
    int16_t gyro_z_raw = combine_bytes(raw_data[12], raw_data[13]);

    float accel_x_g = accel_x_raw / 16384.0f;
    float accel_y_g = accel_y_raw / 16384.0f;
    float accel_z_g = accel_z_raw / 16384.0f;

    float temp_c = (temp_raw / 340.0f) + 36.53f;

    float gyro_x_dps = gyro_x_raw / 131.0f;
    float gyro_y_dps = gyro_y_raw / 131.0f;
    float gyro_z_dps = gyro_z_raw / 131.0f;

    printf("\n--- Leitura MPU6050 ---\n");
    printf("Aceleracao: X = %.2f g | Y = %.2f g | Z = %.2f g\n", accel_x_g, accel_y_g, accel_z_g);
    printf("Giroscopio: X = %.2f graus/s | Y = %.2f graus/s | Z = %.2f graus/s\n", gyro_x_dps, gyro_y_dps, gyro_z_dps);
    printf("Temperatura: %.2f C\n", temp_c);
    fflush(stdout);

    return ESP_OK;
}

void app_main(void)
{
    printf("\n========================================\n");
    printf("BOOT OK - Aplicacao iniciou no Wokwi\n");
    printf("Projeto: ESP-IDF + ESP32-S3 + MPU6050\n");
    printf("Sensor: MPU6050 via I2C\n");
    printf("SDA: GPIO8 | SCL: GPIO9\n");
    printf("========================================\n\n");
    fflush(stdout);

    ESP_LOGI(TAG, "Iniciando aplicacao ESP-IDF + Wokwi + MPU6050");

    esp_err_t ret = i2c_master_init();

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao inicializar I2C: %s", esp_err_to_name(ret));
        printf("ERRO: Nao foi possivel inicializar o barramento I2C.\n");
        fflush(stdout);
        return;
    }

    printf("Barramento I2C inicializado com sucesso.\n");
    fflush(stdout);

    ret = mpu6050_init();

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao inicializar sensor: %s", esp_err_to_name(ret));
        printf("ERRO: Sensor MPU6050 nao inicializado corretamente.\n");
        printf("A simulacao iniciou, mas a comunicacao com o sensor falhou.\n");
        fflush(stdout);
        return;
    }

    while (1) {
        ret = mpu6050_read_sensor();

        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Erro ao ler sensor: %s", esp_err_to_name(ret));
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}