# RT-Thread 经验文档（scons 脱离 RT-Thread Studio 构建）

> 建立：2026-12-22。依据 cpr-sensor-board 由 RT-Thread Studio 迁移到 WSL scons 的实证过程。
> 适用：本仓库所有 RT-Thread 板（sensor 已迁移；display/remote 迁移时直接复用本清单）。

## 1. 背景：Studio 工程的隐藏依赖

RT-Thread Studio（Eclipse CDT）工程看似自带 SConstruct/SConscript，但**实际编译集合与参数都在 `.cproject` 里**，scons 链可能残缺。迁移前先核对三件事：

| 检查项 | Studio 侧位置 | scons 侧对应 |
|---|---|---|
| 源文件集合 | `.cproject` sourceEntries 的 `excluding=` 排除表（没排除=要编译） | 各目录 SConscript 的 Glob |
| 预处理宏 | `.cproject` preprocessor list（如 `STM32F103xE`、`USE_HAL_DRIVER`、`SOC_FAMILY_STM32`） | SConstruct `env.AppendUnique(CPPDEFINES=...)` |
| 编译/链接参数 | Eclipse managed-build 选项（-O0、-mcpu、-ffunction-sections…） | `rtconfig.py` 的 `DEVICE/CFLAGS/AFLAGS/LFLAGS` |

cpr-sensor-board 迁移时三者**全部缺失**：`applications/ drivers/ libraries/` 三个目录没有 SConscript（根本没参与 scons）、设备宏只在 `.cproject`、`rtconfig.py` 的 CFLAGS/AFLAGS 为空串。

## 2. 必打的两个 Ubuntu 兼容补丁（gcc13 + scons4 + py3 环境）

对**每个**从源码库拷出的 RT-Thread 4.1.x 内核副本打（各留 `.bak` 备份；cpr-sensor-board 已打好）：

1. `rt-thread/tools/building.py`（约 827-828 行）

   ```python
   # 原（scons4 的 CPPDEFINES 是 deque，deque+list 直接 TypeError）：
   CPPPATH = Env.get('CPPPATH', ['']) + group.get('LOCAL_CPPPATH', [''])
   CPPDEFINES = Env.get('CPPDEFINES', ['']) + group.get('LOCAL_CPPDEFINES', [''])
   # 改：
   CPPPATH = list(Env.get('CPPPATH', [''])) + list(group.get('LOCAL_CPPPATH', ['']))
   CPPDEFINES = list(Env.get('CPPDEFINES', [''])) + list(group.get('LOCAL_CPPDEFINES', ['']))
   ```

   报错特征：`TypeError: can only concatenate deque (not "list") to deque`

2. `rt-thread/components/libc/posix/io/stdio/libc.c`（第 93 行）

   ```c
   #if !defined(__NEWLIB__) || (__NEWLIB__ < 4)
           _GLOBAL_REENT->__sdidinit = 1;
   #endif
   ```

   报错特征：`'struct _reent' has no member named '__sdidinit'`（newlib4 移除了该字段）

## 3. SConscript 补齐模式

根 SConscript 自动收录**含 SConscript 的子目录**，因此只需在缺失目录各放一个文件：

```python
# applications/SConscript / drivers/SConscript / libraries/SConscript 统一模式
from building import *
cwd = GetCurrentDir()
src = Glob('*.c')            # 按实际布局：'/Src/*.c'、'/Scr/*.c' 等
path = [cwd, cwd + '/Inc']   # 头文件目录
group = DefineGroup('<name>', src, depend=[''], CPPPATH=path)
Return('group')
```

**关键机制**：`DefineGroup` 的 `CPPPATH` 是**全局追加**（`Env.AppendUnique(CPPPATH=...)`），任一组声明即可全局生效；`LOCAL_CPPPATH` 才是组内生效。

## 4. 与 Studio 排除表保持一致（防重复符号）

`.cproject` 的 `excluding=` 是"已验证可跑"的文件集合，scons 迁移必须镜像：

- `cubemx/Src/stm32f1xx_it.c` **不编译**——其 `SysTick_Handler` 与 `drivers/drv_common.c` 的实现重复（Studio 靠排除避免 duplicate symbol）
- `cubemx/Src/system_stm32f1xx.c` **不编译**——用 `libraries/CMSIS/.../Templates/system_stm32f1xx.c`
- GCC 启动文件用 `libraries/CMSIS/.../Templates/gcc/startup_stm32f103xe.S`，且**已被改为 `bl entry`**（非 ST 原版 `bl main`）——`entry()` 在 `rt-thread/src/components.c`，经 `rtthread_startup` 拉起内核；main 线程才进 `main()`
- `cubemx/Src/main.c` 的 `main()` 是 `__WEAK`，被 `applications/sensor_main.c` 的 `main()` 覆盖——**两个 main 并存是设计，不是重复定义**

## 5. 链接产物自检清单（每次构建后）

```bash
arm-none-eabi-size rt-thread.elf          # text/data/bss 合理性
arm-none-eabi-nm rt-thread.elf | grep -c " T SysTick_Handler"   # 必须 =1
arm-none-eabi-objdump -s -j .text rt-thread.elf | head -5       # 向量表在 0x08000000
```

向量表校验：`.text` 首字 = `_estack`（RAM 栈顶），次字 = `Reset_Handler|1`（thumb 位）。本 lds 用 `KEEP(*(.isr_vector))` 把向量表并入 `.text` 输出段，readelf 里**看不到独立 `.isr_vector` 节属正常**。ELF `Entry point` 字段 Cortex-M 启动不用（硬件取向量表），以向量表为准。

## 6. 常用命令速记

```bash
source ~/.env/env.sh          # Env 激活；禁止 source ... | pipe（子 shell 丢 PATH）
cd <板目录> && scons -j$(nproc)   # 编译 → rt-thread.elf + rt-thread.bin
scons -c                      # 清理
menuconfig                    # 改配置（生成 rtconfig.h，勿手改）
```
