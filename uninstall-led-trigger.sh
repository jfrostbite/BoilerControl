#!/bin/bash

# LED Trigger 定时任务 - 一键卸载脚本

set -e

echo "================================"
echo "LED Trigger 自动化卸载脚本"
echo "================================"
echo ""

# 检查是否为 root
if [[ $EUID -ne 0 ]]; then
   echo "❌ 错误：此脚本需要 root 权限"
   echo "请使用 sudo 运行："
   echo "  sudo bash uninstall-led-trigger.sh"
   exit 1
fi

echo "✓ 检测到 root 权限"
echo ""

# 1. 停止并禁用服务
echo "📝 步骤 1/3: 停止并禁用服务..."
systemctl stop led-trigger.timer 2>/dev/null || true
systemctl disable led-trigger.timer 2>/dev/null || true
echo "✓ 服务已停止并禁用"
echo ""

# 2. 删除 systemd 配置
echo "📝 步骤 2/3: 删除 systemd 配置..."
rm -f /etc/systemd/system/led-trigger.service
rm -f /etc/systemd/system/led-trigger.timer
systemctl daemon-reload
echo "✓ Systemd 配置已删除"
echo ""

# 3. 删除脚本文件
echo "📝 步骤 3/3: 删除脚本文件..."
rm -f /usr/local/bin/led-trigger.sh
echo "✓ 脚本文件已删除"
echo ""

echo "================================"
echo "✅ 卸载完成！"
echo "================================"
