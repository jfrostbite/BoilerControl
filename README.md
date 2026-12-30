# 壁挂炉温控系统

这是一个基于 Linux 的壁挂炉温控系统，使用 AHT10 传感器监测温度和湿度，通过 MQTT 控制 ESP-01S（ESP8266）继电器模块来操作壁挂炉。系统提供适配桌面端与移动端的 Web 界面进行监控和控制。

## 功能特点

- 实时温度和湿度监测（AHT10 校准校验、多点中值滤波与突变毛刺保护）
- 白天/夜间温度与切换时段自动调节，支持 Web 端一键 ±0.5°C 微调
- Web 界面实时监控（支持移动端与深浅色自适应、ESP8266 在线状态显示）
- 温度与加热状态曲线图表显示、每日均温/极值/采暖时长精确统计
- 历史数据查看（30 天自动清理）
- 系统日志记录（最新置顶）
- LED 状态指示（白天加热闪烁，夜间自动熄灭）

## 系统要求

### 硬件要求
- Linux 主机（已在 `mfx32` 高通 410 随身 WiFi 刷机 Debian Linux 上运行测试，ARM64 架构）
- AHT10 温湿度传感器（I2C 接口）
- ESP-01S（ESP8266 模组，1MB Flash）+ 继电器模块（GPIO0 控制壁挂炉温控接口）
- I2C 接口支持

### 软件依赖
```bash
# Debian/Ubuntu 系统依赖安装
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    gcc-aarch64-linux-gnu \
    libmosquitto-dev \
    libmicrohttpd-dev \
    libjson-c-dev \
    libsqlite3-dev \
    mosquitto \
    mosquitto-clients
```

## 编译安装

1. 克隆代码：
```bash
git clone [repository_url]
cd BoilerController
```

2. 编译：
```bash
cd linux
make
```
> 也可以使用项目内置的 GitHub Actions（`.github/workflows/build.yml`）自动交叉编译 ARM64 可执行文件并下载 `temp_control-arm64` 构建产物。

   ESP-01S 固件位于项目根目录 `src/`，使用 PlatformIO（环境 `esp01_1m`）编译烧录。

3. 安装：
```bash
# 复制可执行文件
sudo cp temp_control /usr/local/bin/

# 创建配置和数据目录（如以 root 服务运行，则对应 /root/.config/temp_control/data）
mkdir -p ~/.config/temp_control/data
```

4. 配置 MQTT：
```bash
# 编辑 MQTT 配置文件
sudo nano /etc/mosquitto/mosquitto.conf

# 添加以下内容
listener 1883
allow_anonymous true

# 重启 MQTT 服务
sudo systemctl restart mosquitto
```

5. 创建系统服务：
```bash
sudo nano /etc/systemd/system/boiler-control.service
```

添加以下内容：
```ini
[Unit]
Description=Boiler Control System
After=network.target mosquitto.service

[Service]
ExecStart=/usr/local/bin/temp_control
Restart=always
User=root
Group=root

[Install]
WantedBy=multi-user.target
```

6. 启动服务：
```bash
sudo systemctl daemon-reload
sudo systemctl enable boiler-control
sudo systemctl start boiler-control
```

## 使用说明

1. Web 界面访问：
   - 打开浏览器访问 `http://[设备IP]:8080`

2. 温度设置：
   - 白天温度（默认 6:00-22:00，可在 Web 端自定义切换小时）
   - 夜间温度（默认 22:00-6:00）
   - 温度滞后值（0.1°C ~ 5.0°C）

3. 数据存储：
   - 温度数据保存在 `~/.config/temp_control/data/temp_data.db`（以 `root` 运行时为 `/root/.config/temp_control/data/temp_data.db`）
   - 配置文件保存在 `~/.config/temp_control/config.json`（以 `root` 运行时为 `/root/.config/temp_control/config.json`）
   - 系统日志保存在 `/var/log/syslog`

4. LED 指示：
   - 白天：加热时 LED 闪烁
   - 夜间（含跨过 22:00 后仍在加热的情况）：LED 自动熄灭
   - 关闭状态：LED 不亮

## 故障排除

1. MQTT 连接问题：
```bash
# 检查 MQTT 服务状态
sudo systemctl status mosquitto

# 检查 MQTT 日志
sudo tail -f /var/log/mosquitto/mosquitto.log
```

2. 传感器问题：
```bash
# 检查 I2C 设备
i2cdetect -y 0
```

3. 系统日志查看：
```bash
# 查看服务日志
sudo journalctl -u boiler-control -f
```

## 开发说明

- 主程序源码在 `linux/src` 目录
- Web 界面代码在 `linux/src/index_html.h`
- 使用 SQLite 数据库存储温度数据
- 使用 libmicrohttpd 提供 Web 服务
- 使用 Mosquitto 进行 MQTT 通信

## 注意事项

1. 安全考虑：
   - Web 服务没有身份验证，建议只在内网使用
   - MQTT 服务建议设置用户名和密码

2. 数据备份：
   - 建议定期备份 `~/.config/temp_control/data` 目录（以 `root` 运行时为 `/root/.config/temp_control/data`）
   - 可以使用 cron 任务自动备份

3. 性能优化：
   - 数据库会自动清理30天前的数据
   - Web 界面使用数据采样优化显示效果

## 许可证

本项目采用 MIT 许可证。详见 [LICENSE](LICENSE) 文件。

## 版权

Copyright (c) 2023 Kevin. All rights reserved.
