# FieldTrack 阶段二 硬件开发 TODO

> 目标：用 ESP32 + GPS 模块采集数据 → 写入 SD 卡 → 拷贝到 PC → 浏览器上传到后端 → 比较精度
> 仓库：独立 Git 仓库 `fieldtrack-hardware/`（与 `fieldtrack/` 同级）
> 配套后端：`fieldtrack/backend/`（`POST /api/v1/gps/upload` 阶段一已实现）
> 框架：ESP-IDF（VSCode 插件）+ Arduino-ESP32 组件（保留 Arduino API，代码简单）

**标记说明：**
- `[x]` ✅ 已完成
- `[~]` ⏳ 进行中
- `[ ]` ⬜ 待完成

---

## 1. 开发环境搭建

- [x] ✅ 装 VS Code
- [x] ✅ 装 ESP-IDF 插件（已能跑）
- [x] ✅ 装 USB 驱动（确认设备管理器出现 COM 口）
- [~] ⏳ 烧录第一个程序：Blink（板载 LED 闪烁），验证工具链

**当前卡点**：烧录 Blink。在 VSCode 状态栏确认：
- 端口选择正确（如 `COM5`）
- 目标芯片是 `esp32s3`
- 用 ESP-IDF: Build, Flash, Monitor 三个按钮各点一次
- 看到板载 LED 闪烁就 OK

**设备清单：**
- 主控：ESP32-S3-WROOM-1（DevKitC-1）
- GPS：NEO-M8N-0-10（淘宝买的，验证是 AT6558R 还是真 M8N 串口 NMEA 输出即可知道）
- IMU：MPU6050（GY-521 模块）
- 其他：面包板、若干杜邦线、电阻

**Blink 接线**（参考 `assets/blink_wiring.svg`）：
- **Blink 不需要任何外部接线** —— 板载 LED 在 GPIO48，USB-C 供电 + 烧录即可
- 图中虚线框是 MPU6050 和 NEO-M8N 的预留位置，**Step 2/3 才用**，先不要插

> **代码框架选择**：保留 Arduino API 写法（`setup() / loop() / Serial.print()`），通过 IDF Component Manager 添加 `espressif/arduino-esp32` 组件。代码简单，资料多。

---

## 2. IMU 模块接入

> **为什么先做 IMU**：IMU 在桌面就能调试（不用等去室外），I2C 总线只 4 根线接线简单，先跑通能给 GPS 步骤做参考。

- [ ] 读 IMU 资料（MPU6050 或 BMI270），确认接线：I2C 四线（VCC/GND/SDA/SCL）
- [ ] 选型建议：MPU6050（便宜、库成熟、5-15 元）→ 入门首选；BMI270（精度高、需手动写寄存器、30-50 元）→ 进阶
- [ ] I2C 地址：默认 `0x68`；若 AD0 接 VCC 则为 `0x69`
- [ ] 添加库：MPU6050 用 `Adafruit MPU6050`，BMI270 用 SparkFun 库或原生 Wire
- [ ] 写固件：初始化 IMU，配置量程（加速度 ±8g、陀螺仪 ±2000°/s）
- [ ] 设置采样率 50Hz（`setRate` 或对应寄存器）
- [ ] 串口监视器每 200ms 打印 `ax,ay,az,gx,gy,gz`
- [ ] 验证：静止时 `az ≈ 1.0g`，`ax/ay ≈ 0g`；用力晃动数值大幅变化 → 接线正确
- [ ] 计算合加速度：`|a| = sqrt(ax² + ay² + az²)`，用于后续窗口聚合

> **为什么加 IMU**：GPS 1Hz 太稀疏，捕捉不到急停/启动/冲击等瞬时动作；IMU 50Hz 才能精细化"身体负荷""加速度爆发"等指标。

**派生指标（5 秒滑动窗口，每 50Hz×5s=250 个采样算一次）：**
```cpp
max_acc    = max(|a|)               // 窗口内峰值加速度
avg_acc    = mean(|a|)              // 窗口内平均加速度
player_load = Σ sqrt(Δax² + Δay² + Δaz²) / 100  // 身体负荷（Catapult 算法）
```

> 阶段一验证 GPS 精度时 IMU 数据可不写 SD 卡（避免无谓的数据量），等验证完再决定是否落盘。

---

## 3. GPS 模块联通

- [ ] 读 u-blox NEO-M8N 资料，确认接线：VCC/GND + TX/RX → ESP32 任意 GPIO
- [ ] 添加 TinyGPSPlus 库（IDF Component Manager 或 Arduino 库管理器）
- [ ] 写固件：读串口 NMEA → 解析 `$GPRMC`（经纬度/速度/时间）
- [ ] 串口监视器打印解析结果，拿到窗外定位，确认有数据

**关键：GPS 冷启动首次定位需要 1-3 分钟，空旷室外**

---

## 4. 数据采集 + SD 卡写入

- [ ] SD 卡接线：MOSI/MISO/SCK/CS → ESP32 对应 GPIO（SD 模块库走 SPI）
- [ ] 固件启动时检查 SD 卡挂载，失败 LED 快闪报警
- [ ] 创建两个 CSV 文件（按需）：
  - `gps_data.csv`：GPS 轨迹（1Hz）
  - `imu_data.csv`：IMU 原始数据 或 5s 窗口聚合值
- [ ] 采集循环：定时读 GPS 追加到 gps_data.csv，定时读 IMU 追加到 imu_data.csv
- [ ] 按钮控制：GPIO 接按键，按一下开始/停止采集（LED 状态指示）
- [ ] 停止采集时安全关闭文件、LED 切换状态

**GPS CSV 格式：**
```csv
timestamp_ms,lat,lng,accuracy,satellites
1713168000000,39.904200,116.407400,2.5,12
1713168001000,39.904210,116.407410,2.3,12
```

**IMU CSV 格式（原始 50Hz，或窗口聚合后存）：**
```csv
timestamp_ms,ax,ay,az,gx,gy,gz
1713168000000,0.01,-0.02,0.99,0.1,0.2,0.0
```

> **为什么不直接 WiFi POST**：操场没有 WiFi，SD 卡中转更稳，断网也不丢数据。

---

## 5. 浏览器上传工具（PC 端）

硬件采完后，拔 SD 卡 → 插读卡器 → 拷出 CSV → 浏览器上传到后端：

- [ ] 在 `fieldtrack-hardware/gps-upload/` 写一个 `index.html`（纯 HTML+JS）
- [ ] 加 `<input type="file" accept=".csv">` 文件选择器
- [ ] JS 解析 CSV → 转成 `[{lat, lng, accuracy, timestamp}, ...]`
- [ ] POST 到 `http://localhost:8080/api/v1/gps/upload`（直接复用阶段一后端接口）
- [ ] 显示后端返回的摘要（距离/最高速度/平均速度/冲刺次数）

**请求体格式（与现有后端接口一致）：**
```json
{
  "points": [
    {"lat": 39.9042, "lng": 116.4074, "accuracy": 2.5, "timestamp": 1713168000000}
  ]
}
```

---

## 6. 操场实测验证

- [ ] 场景 A：走一圈（已知距离，如 400m 跑道），看误差
- [ ] 场景 B：慢跑一圈，看速度和距离
- [ ] 场景 C：变速跑（慢跑 + 冲刺），看冲刺检测
- [ ] 同场景用 H5 页面也跑一次，**对比硬件 vs 手机精度**

**验收标准：距离误差 < 5-8%，速度变化捕捉应比手机更精细**

---

## 7. 验证结论与后续

| 结果 | 下一步 |
|------|--------|
| 硬件精度明显优于手机 | 值得往下做：买更多设备、引入 BLE Bridge、实时监控 |
| 硬件精度和手机差不多 | 重心放教练管理系统 + IMU 增值功能（身体负荷等），硬件锦上添花 |
| 硬件精度反而更差 | 排查问题（天线/采样率/算法），再决定是否继续硬件路线 |

---

## 8. 后续可选

- [ ] 配 10Hz GPS 采样（发 UBX-CFG-RATE 指令）
- [ ] BLE 蓝牙对接（手机做中继，替代 SD 卡中转）
- [ ] 低功耗优化（Deep Sleep，延长电池续航）
- [ ] IMU 数据落盘 + 后端 PlayerLoad 分析

---

> **不着急做的事**：外壳 / 焊接固定 / OTA 固件升级 — 先用面包板 + 杜邦线跑通逻辑再说
