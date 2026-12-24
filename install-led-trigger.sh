#!/bin/bash

# LED Trigger 定时任务 - 一键安装脚本
# 功能：每晚10点执行 echo 'none' > /sys/class/leds/bat1/trigger

set -e

echo "================================"
echo "LED Trigger 自动化安装脚本"
echo "================================"
echo ""

# 检查是否为 root
if [[ $EUID -ne 0 ]]; then
   echo "❌ 错误：此脚本需要 root 权限"
   echo "请使用 sudo 运行："
   echo "  sudo bash install-led-trigger.sh"
   exit 1
fi

echo "✓ 检测到 root 权限"
echo ""

# 1. 创建脚本文件
echo "📝 步骤 1/4: 创建脚本文件..."
mkdir -p /usr/local/bin

cat > /usr/local/bin/led-trigger.sh << 'EOF'
#!/bin/bash
# LED Trigger 控制脚本
echo 'none' > /sys/class/leds/bat1/trigger
EOF

chmod +x /usr/local/bin/led-trigger.sh
echo "✓ 脚本已创建：/usr/local/bin/led-trigger.sh"
echo ""

# 2. 创建 systemd service
echo "📝 步骤 2/4: 创建 systemd service..."
cat > /etc/systemd/system/led-trigger.service << 'EOF'
[Unit]
Description=LED Trigger Control
After=network.target

[Service]
Type=oneshot
ExecStart=/usr/local/bin/led-trigger.sh
User=root
EOF

echo "✓ Service 已创建：/etc/systemd/system/led-trigger.service"
echo ""

# 3. 创建 systemd timer
echo "📝 步骤 3/4: 创建 systemd timer..."
cat > /etc/systemd/system/led-trigger.timer << 'EOF'
[Unit]
Description=Run LED Trigger at 10 PM

[Timer]
OnCalendar=*-*-* 22:00:00
Persistent=true

[Install]
WantedBy=timers.target
EOF

echo "✓ Timer 已创建：/etc/systemd/system/led-trigger.timer"
echo ""

# 4. 刷新 systemd 并启用服务
echo "📝 步骤 4/4: 启用并启动服务..."
systemctl daemon-reload
systemctl enable led-trigger.timer
systemctl start led-trigger.timer

echo "✓ 服务已启用并启动"
echo ""

# 显示状态
echo "================================"
echo "✅ 安装完成！"
echo "================================"
echo ""
echo "📋 服务状态："
systemctl status led-trigger.timer --no-pager
echo ""
echo "⏰ 下一次执行时间："
systemctl list-timers led-trigger.timer --no-pager
echo ""
echo "📌 常用命令："
echo "  查看状态：     sudo systemctl status led-trigger.timer"
echo "  查看日志：     sudo journalctl -u led-trigger.service -n 20 -f"
echo "  手动执行：     sudo systemctl start led-trigger.service"
echo "  停止服务：     sudo systemctl stop led-trigger.timer"
echo "  卸载服务：     sudo bash /usr/local/bin/uninstall-led-trigger.sh"
echo ""
