#include "mqtt.h"
#include "esp_camera.h"
#include "base64.h"
#include <WiFi.h>
#include <Arduino.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "cJSON.h"


WiFiClient tcpClient;
PubSubClient mqttClient;

// WiFi相关配置信息
const char *wifi_ssid = "YOUR_WIFI_SSID";
const char *wifi_password = "YOUR_WIFI_PASSWORD";

// MQTT相关配置信息
const char *mqtt_broker_addr = "broker.example.com"; // 服务器地址
const int mqtt_broker_port = 1883; // 服务端口号            
const char *mqtt_username = "YOUR_MQTT_USERNAME"; // 账号
const char *mqtt_password = "YOUR_MQTT_PASSWORD"; // 密码
const int mqtt_client_buff_size = 4096; // 客户端缓存大小
String mqtt_client_id = "monitor-camera-"; // 客户端ID
const char *mqtt_topic_pub = "images"; // 需要发布到的主题
const char *mqtt_topic_sub = "images"; // 需要订阅的主题
const char *message = "sdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjaaaaaaaaaaaaaaaaaavajdvjavdjavsdvasjsdvajsvdajsvdajvdjavsdjavsdasdadadaasvfasdadasdjavdjasvdhavsdjvashdvahdvjdasdadadaddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddgnddddddddddddddddddddddddddddgnddddddddddddddddddddddddddddgnddddddddddddddddddddddddddddgnddddddddddddddddddddddddddddgn";

// MQTT消息回调函数，该函数会在PubSubClient对象的loop方法中被调用
void mqtt_callback(char *topic, byte *payload, unsigned int length)
{
    Serial.print("Message arrived [");
    Serial.print(topic);
    Serial.print("] ");

    // Convert payload to string
    String payloadStr;
    for (int i = 0; i < length; i++) {
      payloadStr += (char)payload[i];
    }
    Serial.println(payloadStr);

    // Parse JSON
    StaticJsonDocument<200> doc;
    deserializeJson(doc, payloadStr);

    // Extract data from JSON
    const char* sensorName = doc["msg"];
    int value = doc["abc"];

    // Print data
    Serial.print("Sensor: ");
    Serial.println(sensorName);
    Serial.print("Value: ");
    Serial.println(value);
}

void setup()
{
    Serial.begin(115200);
    Serial.println();
    
    // set camera parameters
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = 5;
    config.pin_d1 = 18;
    config.pin_d2 = 19;
    config.pin_d3 = 21;
    config.pin_d4 = 36;
    config.pin_d5 = 39;
    config.pin_d6 = 34;
    config.pin_d7 = 35;
    config.pin_xclk = 0;
    config.pin_pclk = 22;
    config.pin_vsync = 25;
    config.pin_href = 23;
    config.pin_sscb_sda = 26;
    config.pin_sscb_scl = 27;
    config.pin_pwdn = 32;
    config.pin_reset = -1;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 10;
    config.fb_count = 1;

    // 连接网络
    Serial.printf("\nConnecting to %s", wifi_ssid);
    WiFi.begin(wifi_ssid, wifi_password);
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }
    Serial.println("ok.");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    // initialize camera
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
      Serial.printf("Camera init failed with error 0x%x", err);
      return;
    }

    // 设置MQTT客户端
    mqttClient.setClient(tcpClient);
    mqttClient.setServer(mqtt_broker_addr, mqtt_broker_port);
    mqttClient.setBufferSize(mqtt_client_buff_size);
    mqttClient.setCallback(mqtt_callback);
}

unsigned long previousConnectMillis = 0; // 毫秒时间记录
const long intervalConnectMillis = 5000; // 时间间隔
unsigned long previousPublishMillis = 0; // 毫秒时间记录
const long intervalPublishMillis = 100; // 时间间隔

void loop()
{
    unsigned long currentMillis = millis(); // 读取当前时间
    // Serial.println(millis());
    // 连接MQTT服务器
    if (!mqttClient.connected()) // 如果未连接
    {
        if (currentMillis - previousConnectMillis > intervalConnectMillis)
        {
            previousConnectMillis = currentMillis;
            mqtt_client_id += String(WiFi.macAddress()); // 每个客户端需要有唯一的ID，不然上线时会把其他相同ID的客户端踢下线
            // if (mqttClient.connect(mqtt_client_id.c_str())) // 尝试连接服务器
            if (mqttClient.connect(mqtt_client_id.c_str(), mqtt_username, mqtt_password))
            {
                Serial.println("connect success");
                mqttClient.publish(mqtt_topic_pub, "hello mqtt!"); // 连接成功后可以发送消息
                mqttClient.subscribe(mqtt_topic_sub); // 连接成功后可以订阅主题
            }
        }
    }

    // 定期发送消息
    if (mqttClient.connected())
    {
        if (currentMillis - previousPublishMillis >= intervalPublishMillis) // 如果和前次时间大于等于时间间隔
        {
            previousPublishMillis = currentMillis;
            // get image
            camera_fb_t * fb = NULL;
            fb = esp_camera_fb_get();
            // Serial.printf("width:%d, height:%d\n", fb->width, fb->height);
            // uint8_t*fbBuf = fb->buf;
            // size_t fbLen = fb->len;
            // char *base64_buf = base64_encode(fbBuf, fbLen);

            if (!fb) {
              Serial.println("Camera capture failed");
              return;
            }

            // mqttClient.publish(mqtt_topic_pub, base64_buf);
            // Convert images to byte stream and publish
            // if(mqttClient.publish(mqtt_topic_pub, (uint8_t*)fb->buf, fb->len))
            // {
            //   Serial.println("Publish img");
            // }
            // else
            // {
            //   Serial.print("Publish Failed, possible reasons are: ");
            //   if(!mqttClient.connected())
            //     Serial.println("Connection Lost");
            //   else if(mqttClient.state() != MQTT_CONNECTED)
            //     Serial.println("Not Connected To Broker");
            //   else if(!mqttClient.loop())
            //     Serial.println("Client Loop Failed, Network Error");
            //   else if(length + length > MQTT_MAX_PACKET_SIZE)
            //     Serial.println("Payload > MQTT_MAX_PACKET_SIZE");
            // }

            // // Convert numbers to text and publish
            // char sendNumBuf[10];
            // sprintf(sendNumBuf, "%d", sendNum);
            // publish("text", sendNumBuf);
            // sendNum += 1;
            
            // Release camera image resources
            // free(base64_buf);
            esp_camera_fb_return(fb);

            // mqttClient.publish(mqtt_topic_pub, "naisu 233~~~");
        }
    }

    // 处理MQTT事务
    mqttClient.loop();
}
