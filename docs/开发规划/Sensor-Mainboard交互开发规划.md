# 光栅板 ↔ Sensor ↔ Mainboard 数据链路开发规划

- **版本**: v2.1
- **日期**: 2026-12-16
- **范围**: 从光栅板数据采集到 Mainboard 实时显示的完整数据链路
- **数据流**: `光栅板(Raster) → Sensor → Mainboard`（控制反向：`Mainboard → Sensor → Raster`）
- **进度**: 连接/开始指令已完成 | 停止/复位指令、控制链联动、数据采集→显示→成绩 待打通
- **v2.1 变更**: 原任务1（Raster↔Sensor 链路验证）与任务2（开始/停止联动）合并为任务1——两者同属一条端到端控制链，必须先打通 Mainboard↔Sensor 通信，Sensor 才能接收并转发开始/停止指令到 Raster

---

## 一、完整数据链路现状

```
光栅板(Raster)              Sensor 板                    Mainboard 板
STM32F103C6T6               STM32F103RC                  STM32F103ZE
───────────                 ───────────                  ───────────
A/B相中断计数                UART2 接收解析                NRF24L01 接收
    │                           │                            │
    │ 8字节脉冲帧(每100ms)       │                            │
    ├──── UART1 ──────────────►│                            │
    │  0xAA 0x04 TYPE CNT DIR   │ 累加脉冲→计算深度            │
    │  CHK 0x55                 │ 计算频率/事件检测            │
    │                           │ 计算成绩(RasterReport)      │
    │                           │                            │
    │ 开始/停止/模式切换指令       │                            │
    │◄──── UART1 ───────────────┤                            │
    │  0xAA 0x02 CMD DATA       │                            │
    │  CHK 0x55                 │                            │
    │                           │                            │
    │                           │ 实时数据帧(CMD=0x10)         │
    │                           ├──── NRF24L01 ────────────►│
    │                           │  深度/频率/位置/次数          │ 数码管/光条显示
    │                           │                            │
    │                           │ 成绩帧(CMD=0x66)            │
    │                           ├──── NRF24L01 ────────────►│
    │                           │  RasterReport_t(64B)       │ Flash存储+打印
    │                           │                            │
    │                           │◄──── NRF24L01 ─────────────┤
    │                           │  停止(CMD=0x07)/复位(0x08)  │
    │                           │  眼灯(0x04)/电机(0x05)      │
```

---

## 二、光栅板 ↔ Sensor 通信（UART2）

### 2.1 帧协议现状

| 方向           | 帧类型            | 格式                                        | Sensor 端    | Raster 端       | 状态 |
| -------------- | ----------------- | ------------------------------------------- | ------------ | --------------- | ---- |
| Raster→Sensor | 脉冲增量帧(100ms) | `0xAA 0x04 TYPE CNT_H CNT_L DIR CHK 0x55` | ✅ 解析+累加 | ✅ 发送         | ✅   |
| Sensor→Raster | 开始采集          | `0xAA 0x02 0x01 0xFF CHK 0x55`            | ✅ 发送      | ✅ 接收→ACTIVE | ✅   |
| Sensor→Raster | 停止采集          | `0xAA 0x02 0x03 0xFF CHK 0x55`            | ✅ 发送      | ✅ 接收→IDLE   | ✅   |
| Sensor→Raster | 模式切换(按压)    | `0xAA 0x02 0x11 0x01 CHK 0x55`            | ✅ 发送      | ✅ 切按压模式   | ✅   |
| Sensor→Raster | 模式切换(空闲)    | `0xAA 0x02 0x11 0x02 CHK 0x55`            | ✅ 发送      | ✅ 切空闲模式   | ✅   |
| Sensor→Raster | 模式切换(吹气)    | `0xAA 0x02 0x11 0x03 CHK 0x55`            | ✅ 发送      | ✅ 切吹气模式   | ✅   |

### 2.2 数据字段语义

**脉冲增量帧**（Raster→Sensor，每 100ms）:

```
TYPE:  0x01=按压数据, 0x02=吹气数据
CNT:   int16_t, 自上次发送以来的脉冲增量（正=正向, 负=反向）
DIR:   int8_t, -1=回弹/泄气, 0=静止, 1=下压/充气
CHK:   Byte[0]~[5] 累加和
```

**Sensor 端处理**（`uart2_protocol.c`）:

```
按压: g_raster_press_cumulative += pulse_count
      g_raster_press_depth_01mm = cumulative × 5  (每脉冲 0.5mm)
吹气: g_raster_blow_cumulative += pulse_count
      g_raster_blow_depth_01mm = cumulative × 5
```

### 2.3 待完善项

- [ ] **端到端控制链**: Mainboard 开始/停止/复位 → Sensor 转发 → Raster 响应（见任务1，含硬件验证）
- [ ] **停止/复位指令**: CMD=0x07/0x08 双端实现（任务1 阶段A）
- [ ] **Sensor 命令接入**: NRF 命令处理流程调用 `USART2_Send_Start/Stop_To_Raster()`（任务1 阶段B）
- [ ] **模式切换集成**: 三路联合判别结果驱动 Raster 模式切换（已在 `uart2_protocol.c` 实现）

---

## 三、Sensor ↔ Mainboard 通信（NRF24L01）

### 3.1 命令矩阵（✅/❌）

| 命令               | CMD            | 方向       | Sensor 端 | Mainboard 端 | 状态         |
| ------------------ | -------------- | ---------- | --------- | ------------ | ------------ |
| 连接请求           | 0x01           | Sensor→MB | ✅        | ✅           | ✅           |
| 开始指令           | 0x02           | MB→Sensor | ✅        | ✅           | ✅           |
| 震动上报           | 0x03           | Sensor→MB | ✅        | ✅           | ✅           |
| 眼灯状态           | 0x04           | MB→Sensor | ✅        | ✅           | ✅           |
| 电机状态           | 0x05           | MB→Sensor | ✅        | ✅           | ✅           |
| 异物上报           | 0x06           | Sensor→MB | ✅        | ✅           | ✅           |
| **实时数据** | **0x10** | Sensor→MB | ❌        | ❌           | **❌** |
| **停止指令** | **0x07** | MB→Sensor | ✅        | ✅           | **✅** |
| **复位指令** | **0x08** | MB→Sensor | ✅        | ✅           | **✅** |
| **成绩上报** | **0x66** | Sensor→MB | ❌        | ❌           | **❌** |

### 3.2 待完善项（同 v1.0）

- [ ] 实时数据帧(CMD=0x10)上报与解析
- [ ] Mainboard 定时回调+数码管/光条显示
- [ ] 停止/复位指令(CMD=0x07/0x08)
- [ ] 成绩数据上报(CMD=0x66)
- [ ] 按压位置实时上报

---

## 四、开发任务（按依赖顺序）

### 任务 1: Mainboard → Sensor → Raster 控制链打通与验证 ⭐前提

> **临床意义**: 施救者在 Mainboard 按"开始"→ Sensor 启动采集 → Raster 开始计数；按"停止"→ 全链路停止。这是所有临床数据采集的**生命周期开关**，也是后续实时显示/成绩上报的基础。
>
> **合并说明**（v2.1）: 原"任务1 Raster↔Sensor 链路验证"与"任务2 开始/停止联动"合并。二者不可割裂——Raster 的开始/停止帧由 Sensor 转发，而 Sensor 只有在 Mainboard↔Sensor NRF24 通信就绪、且命令处理流程接入后才能下发；验证也必须沿 `Mainboard → Sensor → Raster → Sensor → Mainboard` 整条链路做，单独测 Raster↔Sensor 直连无法覆盖真实业务路径。

**依赖前提**:

1. Mainboard ↔ Sensor NRF24 连接建立（CMD=0x01 连接请求，✅ 已完成）
2. Mainboard → Sensor 开始指令通路（CMD=0x02，✅ 已完成）
3. Mainboard → Sensor 停止/复位指令（CMD=0x07/0x08，❌ 待实现——见任务矩阵）

**当前状态**:

| 环节                                              | 状态                                            |
| ------------------------------------------------- | ----------------------------------------------- |
| Raster 发送脉冲帧 + Sensor 解析累加               | 代码 ✅，待硬件验证                             |
| Sensor → Raster 开始/停止/模式切换帧             | 代码 ✅（`USART2_Send_Start_To_Raster()` 等） |
| Sensor 收到 NRF 开始/停止 → 调用上述发送函数     | ❌ **未接入 NRF 命令处理流程**（阶段B）   |
| Mainboard → Sensor 停止(CMD=0x07)/复位(CMD=0x08) | ✅ 双端已实现（2026-12-16）                     |

**实施步骤**（按序推进，每步验证通过后再进下一步）:

**阶段 A — 补齐 Mainboard ↔ Sensor 停止/复位指令**

1. ✅ Sensor 端：实现 CMD=0x07 停止、CMD=0x08 复位的接收处理
2. ✅ Mainboard 端：实现 CMD=0x07/0x08 的发送

3. [ ] 验证：Mainboard 发停止/复位 → Sensor 正确响应（待硬件）

**阶段 B — Sensor 命令处理接入 Raster 转发**
4. Sensor 收到 Mainboard `START_CMD(0x02)` → 调用 `USART2_Send_Start_To_Raster()`
5. Sensor 收到 Mainboard `STOP_CMD(0x07)` → 调用 `USART2_Send_Stop_To_Raster()`
6. Sensor 收到 Mainboard `RESET_CMD(0x08)` → 发送停止帧 + 清零累计数据
7. 代码自审 + 编译通过

**阶段 C — 端到端硬件联调验证**
8. 光栅板上电 → IDLE；Mainboard↔Sensor 连接建立
9. Mainboard 发开始 → Sensor 转发开始帧 → Raster 进 ACTIVE，每 100ms 发脉冲帧
10. 手动移动栅格条 → Sensor `g_raster_press_cumulative` 正确累加
11. 模式切换（按压/吹气/空闲）→ Raster 正确响应 CMD=0x11
12. Mainboard 发停止 → Sensor 转发停止帧 → Raster 回 IDLE，脉冲帧停发
13. Mainboard 发复位 → Sensor 清零累计值，链路回到初始态

**验证标准**: TC-START-003/006/009 + TC-RASTER-006~013 + TC-RASTER-010 + TC-PRESS-004~008 + TC-BLOW-004~005

**完成标志**: Mainboard 按开始/停止/复位，全链路（含 Raster 状态与 Sensor 累计值）行为与预期一致。

---

### 任务 2: Sensor 实时数据上报→Mainboard

> **临床意义**: 按压深度/频率实时传到 Mainboard 数码管/光条，施救者看到"操作→反馈"闭环。

**Sensor 端**:

- 新增 `CMD_SENSOR_DATA(0x10)` 帧构建
- Payload: 深度/频率/位置/次数（见 §5.1）
- 触发时机: 每 200ms 或按压事件后

**Mainboard 端**:

- 新增 `CMD_SENSOR_DATA(0x10)` 解析
- 更新 `MySysCfg.params[]` 显示字段

---

### 任务 3: Mainboard 定时回调+显示

> **临床意义**: 数码管显示按压频率、光条显示按压深度、倒计时显示剩余时间。

**`rtt_system_work.c`**:

- `Timing_1ms()`: LED 扫描
- `Timing_500ms()`: 心跳检测
- `Timing_1s()`: 倒计时递减

**显示**: `nixietube_task.c` + `lightbar_task.c` 已有函数待调用

---

### 任务 4: 成绩数据上报

> **临床意义**: 训练结束→成绩单→临床能力评定。

**流程**: Mainboard 发停止 → Sensor 停止采集 → `Calculator_Finalize()` → 成绩 NRF 上报 → Mainboard Flash 存储 → 打印

---

## 五、Payload 格式定义

### 5.1 实时数据帧 (CMD=0x10, Sensor→Mainboard)

```
字节    字段                类型     说明
[0-1]   press_depth         uint16   当前按压深度 (0.1mm)
[2-3]   press_freq          uint16   当前按压频率 (次/分)
[4-5]   blow_depth          uint16   当前吹气深度 (0.1mm)
[6]     body_led_type       uint8    按压位置 (0=无, 1~7=方位)
[7-8]   press_total         uint16   按压总次数
[9-10]  press_correct       uint16   按压正确次数
[11-12] blow_total          uint16   吹气总次数
[13-14] blow_correct        uint16   吹气正确次数
[15]    cycle_count          uint8    已完成循环数
[16-17] reserved             uint16   预留
```

### 5.2 成绩上报帧 (CMD=0x66)

- Payload = `RasterReport_t`（64 字节，见 `app_calculator.h`）
- 触发: 收到停止指令后

---

## 六、开发顺序

```
任务1 (控制链打通: MB→Sensor→Raster)
  阶段A 补齐停止/复位指令 (MB↔Sensor)
  阶段B Sensor 命令处理接入 Raster 转发
  阶段C 端到端硬件联调验证        ←── 前提，采集生命周期可控
     │
任务2 (实时数据上报)              ←── 数据流入 Mainboard
     │
任务3 (Mainboard 显示)            ←── 施救者看到反馈
     │
任务4 (成绩上报)                  ←── 训练结束输出成绩单
```

> 任务1 内部阶段 A→B→C 严格串行：未打通 Mainboard↔Sensor 停止/复位前，不接入 Raster 转发；未完成代码接入前，不做端到端联调。

---

## 七、测试用例映射

| 任务                        | 测试用例                                                                      |
| --------------------------- | ----------------------------------------------------------------------------- |
| 任务1 控制链（含原任务1+2） | TC-START-003/006/009 + TC-RASTER-001~015 + TC-PRESS-004~008 + TC-BLOW-004~005 |
| 任务2 实时数据              | TC-PRESS-003 (位置上报)                                                       |
| 任务3 显示                  | TC-MAIN-PER-008~009                                                           |
| 任务4 成绩                  | TC-CALC-001~019 + TC-MAIN-PER-013~014                                         |
