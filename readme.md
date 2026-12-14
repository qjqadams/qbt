# qbt

> 一个 Q 版的 BLE 协议栈：代码少、易移植。

## 简介

qbt 是为了更深入地学习蓝牙协议栈而开发——与其只读规范，不如亲手把核心链路实现一遍。它用尽量少的代码实现了 L2CAP、SM、GATT，并已在真实手机上跑通配对加密和 GATT 读写/通知。全栈不到 5 千行 C，配合 AI 读代码效率奇高。

支持 Windows、Linux 和 Termux 三个平台。能跑在 Termux 上是有意为之：既然手机都能跑，那大家就可以随时随地掏出手机开发蓝牙协议栈，然后……直接拿这台手机去连它自己测试——开发、编译、调试、联调，一机全包。Termux 开发环境搭建很复杂，建议不要轻易尝试。

如果这个项目对你有帮助，欢迎点个 ⭐ **Star** 支持一下，这是对个人项目最大的鼓励。

## 特性

### 已实现

| 层 | 实现内容 |
| --- | --- |
| L2CAP | 固定通道（ATT `0x0004` / SM `0x0006`）；PDU 的**分片与重组**，仅处理 Basic Frame（B-frame） |
| SM | **Responder** 角色；Legacy Pairing 与 LE Secure Connections 两种密钥生成路径；密钥分发（LTK / IRK / CSRK） |
| GATT | Server + Client 双角色；Server 提供服务 / 特征 / 描述符定义；Client 在链路加密完成后主动执行**服务发现**并缓存对端属性数据库；MTU 交换、读 / 写 / 通知 / 指示 |
| GAP | **Peripheral** 角色；可连接广播、接受连接 |

### 当前限制

- **L2CAP**：LE Signaling Channel（`0x0005`）未实现，因此不支持基于信令的通道建立与参数协商；不支持 LE Credit-Based Flow Control（C-frame）。
- **SM**：仅 Responder 角色，无法主动发起配对；未实现 OOB 与 Passkey 相关流程。
- **GAP**：仅 Peripheral 角色，无 Central / Observer / Broadcaster。
- **GATT Server**：未接入 GATT 内置服务（Generic Access / Generic Attribute、Service Changed、Database Hash、Client Supported Features），只支持自定义服务定义。
- **GATT Client**：服务发现策略为「加密后一次性主动发现并缓存」，不支持按需发现或属性缓存失效后重发现。

## 架构

### 分层
<p align="center">
  <img src="doc/images/分层.png" alt="分层" width="500">
</p>


### 层间接口约定

所有层统一遵守三条约定：

1. **对外 API 一律放在 `*_ui.h`**。跨层引用只允许包含对方的 `*_ui.h`，内部结构定义放在 `*_common.h` / `*_internal.h`，仅本层可见。例如 `gatt_internal.h` 只引用 `att_ui.h` 和 `sm_ui.h`。
2. **控制面走事件**。每层维护一条 handler 链表，上层用 `xxx_evt_handler_register()` 注册回调；下层产生事件后遍历链表分发，层与层之间不直接调用。
3. **数据面走请求 + 回调**。上层通过 `xxx_req()` 提交请求节点，异步结果由节点里携带的 `cb` + `param` 回调返回；数据收发同样通过 `transport_send` / `transport_receive` 的回调完成，没有阻塞式接口。

### 线程模型

**单线程事件循环**。`main()` → `platform_loop_init()` → `host_main()`（栈初始化 + 业务）→ `platform_loop_execute()`（`select` 主循环）。

- 所有协议状态机、定时器、事件分发都跑在这个循环里，因此**栈内部无锁**。
- 需要从其他上下文切回主循环时，用 `port_async_call_func()` 把待执行函数投进 pipe，主循环被唤醒后执行。
- 唯一的额外线程是 libusb 的轮询线程，它只把 USB 收到的数据写进 pipe，不触碰任何协议栈状态——把并发收窄到"一个 pipe"这一处。

### 移植成本

栈本身不直接调用任何 OS API，只依赖 `port_ui_t`（定义在 `port.h`）里的 7 个成员；栈内通过 `port_ui.h` 里的 `port_*` 转发函数间接调用它们：

| 结构体成员 | 作用 |
| --- | --- |
| `transport_send` / `transport_receive` | 异步收发 H4 数据 |
| `async_call_func` | 跨上下文投递函数到主循环 |
| `add_timer` | 单次定时器（协议超时） |
| `debug_out` / `btsnoop_out` | 日志输出 / btsnoop 抓包落盘 |
| `time_get` | 单调毫秒时间戳 |

**换一个平台 = 实现这 7 个平台函数并填进 `port_ui_t` 注册**，协议栈代码一行不用改。加密算法（AES-128 / ECC）使用纯 C 第三方库 tinycrypt，同样不依赖平台。

## 目录结构

```
qbt/
├── CMakeLists.txt           顶层 CMake 构建入口
├── build.sh                 一键 CMake 构建脚本
│
├── host/                    ★ host 协议栈本体
│   ├── include/             栈级公共头文件
│   │   ├── port.h/port_ui.h/port_common.h   移植接口
│   │   └── debug_log.h      分级日志
│   ├── src/
│   │   ├── host_main.c      栈初始化入口（被 platform 调用）
│   │   ├── port.c           移植函数表的注册与转发
│   │   └── debug_log.c
│   │
│   ├── common/              通用组件（与蓝牙协议无关）
│   │   ├── include/ src/    list / ring_buffer / fsm / ltv / byte_order / uuid / bt_crypto
│   │   └── tinycrypt/       AES / CMAC / HMAC / SHA-256 / ECC（第三方）
│   │
│   ├── hci/                 HCI：Command / ACL / Event 封解包，H4 传输，btsnoop 落盘
│   ├── l2cap/               L2CAP：固定通道与 PDU 分片重组
│   ├── att/                 ATT：PDU 编解码与属性数据库
│   ├── gatt/                GATT：Server / Client
│   ├── sm/                  SM：配对与密钥分发
│   ├── gap/                 GAP：广播与连接管理
│   └── test/                各层示例（att/gap/gatt/hci/l2cap/sm）
│
├── platform/                平台适配层（唯一与 OS 相关的代码）
│   ├── include/platform.h   主循环接口
│   └── src/
│       ├── main.c           程序入口：loop 初始化 → host_main → 主循环
│       ├── termux.c         Termux：libusb
│       ├── linux.c          Linux：libusb
│       └── windows.c        Windows：libusb
│
├── bin/                     最终可执行文件（构建生成）
└── build/                   CMake 构建目录（构建生成）
```

`bin/` 与 `build/` 由构建过程自动创建，不纳入版本管理。

### 每层的文件命名约定

每个协议层目录都遵循同一套后缀规则，看文件名就能判断它的可见性：

| 后缀 | 含义 | 可见范围 |
| --- | --- | --- |
| `*_ui.h` | 对外 API | **跨层唯一允许包含的头文件** |
| `*_common.h` | 常量、枚举、公共数据结构 | 本层 |
| `*_internal.h` | 内部上下文与内部函数声明 | 本层 |
| `*_req.h` | 请求节点定义（配合 `xxx_req()` 使用） | 本层 + 上层构造请求时 |
| `*_events.h` | 向上层上报的事件定义 | 本层 + 上层注册回调时 |
| `*_packet.h` / `*_pdu.h` / `*_cmd.h` | 协议报文的内存布局与操作码 | 本层 |

以 `hci/` 为例：`hci_ui.h` 对外，`hci_cmd_opcode.h`/`hci_event_packet.h`/`hci_acl_packet.h` 是三类报文的布局，`hci_h4_packet.h` + `hci_transport_h4.c` 负责 H4 传输封解包，`btsnoop.c` 则把收发的 HCI 数据按 btsnoop 格式落盘，便于用 Wireshark 直接分析。

## 快速开始

本项目依赖以下工具与库：

| 依赖 | 说明 |
| --- | --- |
| GCC | C 编译器 |
| CMake | 构建系统 |
| Ninja | 构建工具（`build.sh` 用 `-G Ninja` 指定） |
| pkg-config | 让 CMake 找到 libusb |
| libusb | USB 设备访问库（开发包） |

支持在 **Windows**、**Linux**、**Termux (Android)** 上编译运行。

### 硬件准备

qbt 是 host-only 协议栈，需要外接一颗充当 Controller 的 BLE dongle，通过 USB 以 H4 传输 HCI。下图是蓝牙官方 PTS Dongle，可通过关键词 *451-00004* 在线上购物平台购买。

<p align="center">
  <img src="doc/images/dongle.jpg" alt="BLE dongle" width="150">
</p>

| 器材 | 说明 |
| --- | --- |
| BLE dongle | 需支持 HCI H4 传输。目前代码硬编码为 **Nordic nRF52840 Dongle**（`VID:PID = 0x1915:0x521F`，CDC-ACM，1 Mbaud） |
| OTG 转接头 | **仅 Android / Termux 需要**，用于把 dongle 接到手机的 USB 口 |

> 换用其他 dongle 时，需要修改代码中的 `VENDOR_ID` / `PRODUCT_ID`、端点地址（`EP_IN_ADDR` / `EP_OUT_ADDR`）以及线路速率。

### Linux

**1. 安装编译依赖**

```bash
sudo apt install gcc libc6-dev cmake ninja-build pkg-config libusb-1.0-0-dev
```

**2. 下载源码并编译软件**

```bash
git clone https://github.com/qjqadams/qbt.git qbt
cd qbt
PLATFORM=linux ./build.sh
```

**3. 运行程序**

将 dongle 插入电脑，使用下面命令运行程序：

```bash
# 只有 root 权限才能访问 USB
sudo ./bin/QJQ
```

### Windows

**1. 安装 MSYS2**

- MSYS2：https://www.msys2.org/

**2. 安装编译依赖**

使用 MSYS2 的 CLANG64 工具链：

```bash
pacman -S mingw-w64-clang-x86_64-clang
pacman -S mingw-w64-clang-x86_64-cmake
pacman -S mingw-w64-clang-x86_64-libusb
pacman -S mingw-w64-clang-x86_64-pkgconf
pacman -S mingw-w64-clang-x86_64-ninja
```
**3. 下载源码并编译软件**

```bash
git clone https://github.com/qjqadams/qbt.git qbt
cd qbt
PLATFORM=windows ./build.sh
```

**4. 更换 dongle 驱动**

下载并安装 **Zadig** ，将 dongle 插入电脑，如下图步骤更换 dongle 驱动为 libusbK 。注：设备一定不要选错，若想恢复原驱动可再次使用 Zadig 更换为原驱动。

- Zadig：https://zadig.akeo.ie/

<p align="center">
  <img src="doc/images/更换dongle驱动.png" alt="更换dongle驱动" width="600">
</p>

**4. 运行程序**

将 dongle 插入电脑，使用下面命令运行程序：

```bash
./bin/QJQ
```

### Termux (Android)

需要 OTG 转接头，这样才能将 dongle 通过 USB 连接到手机。

<p align="center">
  <img src="doc/images/otg-adapter.jpg" alt="OTG 转接头" width="200">
</p>

**1. 安装 Termux 与 Termux:API 应用**

从 F-Droid 下载并安装 **Termux** 和 **Termux:API** 两个 APK。或直接在链接页面底部下载 APK 安装即可。安装后，Termux:API 开启，Termux 的省电模式设置为无限制。

- Termux：https://f-droid.org/packages/com.termux/
- Termux:API：https://f-droid.org/packages/com.termux.api/

**2. 安装编译依赖**

```bash
pkg update -y
pkg upgrade -y
pkg install -y clang cmake ninja pkg-config libusb termux-api
```

**3. 下载源码并编译软件**

```bash
git clone https://github.com/qjqadams/qbt.git qbt
cd qbt
./build.sh
```

**4. 连接 dongle 并运行**

Android 不允许普通应用直接访问 USB 设备，需要通过 `termux-usb` 申请权限并把设备文件描述符交给程序：

```bash
# ① 查看设备路径（只需一次，确认后可以跳过这一步）
termux-usb -l

# ② 申请权限并启动 qbt（首次会弹出系统授权对话框，之后不再弹）
termux-usb -r -e ./bin/QJQ /dev/bus/usb/002/002
```

把 `/dev/bus/usb/002/002` 替换为第 ① 步列出的实际路径。

### 与手机连接

**1. 手机安装 nRF Connect APP**

- Android-nRF-Connect
：https://github.com/nordicsemi/Android-nRF-Connect/releases

**2. 使用 nRF Connect APP 连接dongle**

<p align="center">
  <img src="doc/images/connect_dongle.png" alt="connect dongle" width="600">
</p>