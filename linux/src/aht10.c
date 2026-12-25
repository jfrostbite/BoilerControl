#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include "aht10.h"

static int aht10_send_init(int fd) {
    // 先发送软复位命令
    uint8_t reset_cmd = AHT10_RESET;
    if (write(fd, &reset_cmd, 1) != 1) {
        fprintf(stderr, "Failed to reset AHT10: %s\n", strerror(errno));
        return -1;
    }
    usleep(20000); // 等待20ms

    // 发送初始化命令（部分新版 AHT10 会对 0xE1 返回 NACK/EIO，规格书注明该命令可忽略）
    uint8_t cmd[] = {AHT10_INIT, 0x08, 0x00};
    if (write(fd, cmd, 3) != 3) {
        fprintf(stderr, "AHT10 init command (0xE1) ignored/NACKed: %s\n", strerror(errno));
    }

    usleep(100000); // 等待100ms
    return 0;
}

static float median3(float a, float b, float c) {
    if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
    if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
    return c;
}

int aht10_init(int i2c_bus) {
    char filename[20];
    snprintf(filename, 19, "/dev/i2c-%d", i2c_bus);
    
    printf("Opening I2C device: %s\n", filename);
    int fd = open(filename, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "Failed to open i2c bus: %s\n", strerror(errno));
        return -1;
    }
    printf("I2C device opened successfully, fd=%d\n", fd);

    printf("Setting I2C slave address to 0x%02X\n", AHT10_ADDRESS);
    if (ioctl(fd, I2C_SLAVE, AHT10_ADDRESS) < 0) {
        fprintf(stderr, "Failed to acquire bus access: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    printf("I2C slave address set successfully\n");

    if (aht10_send_init(fd) != 0) {
        close(fd);
        return -1;
    }

    printf("Init sequence completed\n");
    return fd;
}

int aht10_reinit(int fd) {
    if (fd < 0) {
        return -1;
    }
    return aht10_send_init(fd);
}

int aht10_read_sensor(int fd, float *temperature, float *humidity) {
    uint8_t cmd[] = {AHT10_MEASURE, 0x33, 0x00};
    uint8_t data[6];

    // 发送测量命令
    if (write(fd, cmd, 3) != 3) {
        return -1;
    }

    usleep(80000); // 等待80ms完成测量（规格书要求 >75ms）

    // 读取数据，若设备忙则短时重试
    int retry = 0;
    while (1) {
        if (read(fd, data, 6) != 6) {
            return -1;
        }
        if (!(data[0] & AHT10_STATUS_BUSY)) {
            break;
        }
        if (++retry >= 5) {
            return -2; // 设备忙超时
        }
        usleep(20000);
    }

    // 检查校准使能位 Bit[3] (CAL Enable)
    if (!(data[0] & AHT10_STATUS_CAL_ENABLE)) {
        fprintf(stderr, "AHT10 uncalibrated (status=0x%02X), re-initializing\n", data[0]);
        aht10_send_init(fd);
        return -3;
    }

    // 计算湿度和温度
    uint32_t humidity_raw = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | (data[3] >> 4);
    uint32_t temp_raw = ((uint32_t)(data[3] & 0x0F) << 16) | ((uint32_t)data[4] << 8) | data[5];

    float hum = (float)humidity_raw * 100.0f / 0x100000;
    float temp = (float)temp_raw * 200.0f / 0x100000 - 50.0f;

    // 物理量程合理性校验（规格书工作范围：-40~85°C, 0~100%RH）
    if (temp < -40.0f || temp > 85.0f || hum < 0.0f || hum > 100.0f) {
        return -4;
    }

    *humidity = hum;
    *temperature = temp;

    return 0;
}

int aht10_read_filtered(int fd, float *temperature, float *humidity) {
    float temps[3];
    float hums[3];
    int valid = 0;

    for (int attempt = 0; attempt < 5 && valid < 3; attempt++) {
        float t = 0.0f;
        float h = 0.0f;
        if (aht10_read_sensor(fd, &t, &h) == 0) {
            temps[valid] = t;
            hums[valid] = h;
            valid++;
        }
        if (valid < 3) {
            usleep(150000); // 150ms 间隔，避免连续测量自发热
        }
    }

    if (valid == 3) {
        *temperature = median3(temps[0], temps[1], temps[2]);
        *humidity = median3(hums[0], hums[1], hums[2]);
        return 0;
    }
    if (valid == 2) {
        *temperature = (temps[0] + temps[1]) / 2.0f;
        *humidity = (hums[0] + hums[1]) / 2.0f;
        return 0;
    }
    if (valid == 1) {
        *temperature = temps[0];
        *humidity = hums[0];
        return 0;
    }

    return -1;
}

void aht10_close(int fd) {
    if (fd >= 0) {
        close(fd);
    }
} 