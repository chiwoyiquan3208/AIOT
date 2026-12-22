# 基于多模态数据融合的野生保护动物识别与定位系统

面向野外动物监测的物联网原型，涵盖图像采集、实时预览、远程云台控制和识别消息展示。设备端使用 ESP32-CAM 采集图像，通过 HTTP 提供视频流，并通过 MQTT 接收云台转向指令。配套的 Monitor 微信小程序提供监控、识别消息和动物科普页面。

本仓库归档设备固件与联调示例。Monitor 微信小程序单独维护。

## 系统架构

```mermaid
flowchart LR
    Cam["ESP32-CAM 摄像头"] -->|"HTTP / MJPEG"| View["浏览器预览"]
    Cam -->|"配置画面地址"| App["Monitor 微信小程序"]
    App -->|"MQTT 云台方向指令"| Broker["MQTT Broker"]
    Broker -->|"订阅设备控制主题"| Servo["ESP32 双轴舵机"]
    Result["外部识别端"] -.->|"识别结果消息"| Broker
    Broker -->|"结果主题"| App
    Cloud["微信云数据库"] -->|"动物与保护区资料"| App
```

实线对应代码中可查到的采集、控制、订阅和资料读取路径。浏览器可预览摄像头的 MJPEG 画面，小程序端的实际展示取决于流格式和设备地址配置。虚线表示需要自行提供的识别结果发布端。

## 功能与实现范围

| 功能 | 当前实现 |
| --- | --- |
| 图像采集与实时画面 | ESP32-CAM 获取 JPEG 帧，HTTP 服务按 MJPEG 格式推送。Flask 示例可独立采集本机摄像头并提供浏览器预览。 |
| 远程云台控制 | MQTT 固件解析 JSON 中的 `direction`，调整两个舵机的角度。Monitor 监控页提供四个方向的控制入口。 |
| 图像识别与结果展示 | ESP_MASTER 参考工程接入百度通用图像识别和 OCR。Monitor 可订阅识别结果消息，具体物种判定取决于接入的识别服务。 |
| 音频能力 | ESP_MASTER 参考工程包含 I2S 音频、语音指令与 FFT 频谱示例。当前目录尚未找到动物声音分类或音视频融合推理代码。 |
| 定位能力 | 现有实现可远程调整摄像头观察方向。动物地理坐标解算、标定参数和定位误差评估待补充。 |
| 科普与保护区 | Monitor 提供动物浏览、搜索、科普详情和保护区列表，数据来自小程序云环境及其所接入的服务。 |

## 目录与入口

| 目录 | 入口与作用 |
| --- | --- |
| `mqtt_servo/` | ESP32-CAM 视频流与双轴舵机控制。 [mqtt_servo.ino](mqtt_servo/mqtt_servo.ino) |
| `camera/`、`driver/` | ESP32-CAM 摄像头与 HTTP 视频流示例。 [camera.ino](camera/camera.ino) · [driver.ino](driver/driver.ino) |
| `sketch_mar23b/` | Arduino 摄像头和 MQTT 联调草稿，图像发布代码保留为注释。 [sketch_mar23b.ino](sketch_mar23b/sketch_mar23b.ino) |
| `camera-live-streaming-master/` | Flask / OpenCV 浏览器视频流示例。 [app.py](camera-live-streaming-master/app.py) |
| `ESP32CAM-MQTT-Android-APP-main/` | ESP32-CAM 发布图片和文本，Android 客户端通过 Paho MQTT 接收并显示。 [示例说明](ESP32CAM-MQTT-Android-APP-main/README.md) |
| `ESP32-CAM_TFT_JPEG/` | ESP32-CAM 与 STM32 TFT 显示联调示例。 [Arduino 入口](ESP32-CAM_TFT_JPEG/Arduino/esp32_cam/esp32_cam.ino) |
| `ESP_MASTER/` | ESP-IDF / LVGL 参考工程，含摄像头、百度识别、语音和 FFT 示例。 [上游说明](ESP_MASTER/README.md) |
| `net-camera_device/`、`net-camera_terminal/` | RT-Thread 网络照相机及 Qt 上位机。使用独立的 MQTT 协议做设备发现、拍照和定时任务。 [设备端](net-camera_device/README.md) · [上位机](net-camera_terminal/README.md) |

## 本地联调

1. 在 Arduino IDE 或 Arduino CLI 中打开 `mqtt_servo/mqtt_servo.ino`，选择与实物匹配的 ESP32-CAM 板卡和引脚配置，安装 ESP32 Arduino 核心、ESP32Servo、PubSubClient 和 ArduinoJson。
2. 在本地副本中配置 Wi‑Fi、MQTT 地址和最小权限账号。启动自己的 Broker。`mqtt_servo` 通过 MQTT TCP 连接，微信小程序需要 Broker 提供安全 WebSocket 端点，并在微信后台配置合法域名。
3. 烧录后从串口获取设备地址，先在局域网验证该固件的 `/stream3` 画面，再验证云台方向控制。联调 Monitor 时，将设备端订阅主题与小程序对应的摄像头主题对齐，当前示例为 `/images/camera3`。
4. 在微信开发者工具中单独导入 Monitor，配置 AppID、云环境、摄像头地址及 MQTT 地址。识别结果需由外部服务发布到小程序订阅的结果主题。

若只验证 Python 视频流，可在 `camera-live-streaming-master/` 中安装 `requirements.txt` 后执行 `python app.py`，在本机访问 `http://127.0.0.1:5000`。示例默认读取编号为 `0` 的摄像头，OpenCV 依赖版本较旧，需选择有对应安装包的 Python 环境。

Android 示例需在 Android Studio 中打开 `testMqtt/` 并配置自己的 Broker。若使用私有 CA，需按该 Broker 替换示例 CA 证书。ESP_MASTER 使用 ESP-IDF 4.4，RT-Thread 设备工程可通过 Keil 或 SCons 构建，后者通过 `RTT_EXEC_PATH` 指定本机工具链路径。Qt 上位机依赖 Qt 5 与 Qt MQTT。

## 第三方来源与许可

- ESP_MASTER 保留原项目说明及软硬件许可声明。[项目说明](ESP_MASTER/README.md) · [根目录许可](ESP_MASTER/LICENSE) · [软件许可](ESP_MASTER/Software/LICENSE)
- RT-Thread 网络照相机及 Qt 上位机保留原项目说明。[设备端](net-camera_device/README.md) · [上位机](net-camera_terminal/README.md)
