#include "esp_http_client.h"
#include "esp_camera.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <WiFiClient.h>
#include <WiFiAP.h>
#include <JPEGDecoder.h>
 
// CAMERA_MODEL_AI_THINKER
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define KEY  2         //按键引脚定义
#define LED  4         //LED引脚定义 

const char *ssid = "YOUR_WIFI_SSID";            //WIFI名字
const char *password = "YOUR_WIFI_PASSWORD";  //WIFI密码
char incomingByte = 0;
char c;                              //用于存放串口接收到的数据

WiFiServer server(80);

void setup()
{
  Serial.begin(460800);
  pinMode(KEY,INPUT);       //初始化按键
  pinMode(LED,OUTPUT);      //初始化LED

  if (strcmp(password, "YOUR_WIFI_PASSWORD") == 0) {
    Serial.println("Configure the Wi-Fi access point password before use.");
    return;
  }
  WiFi.softAP(ssid, password);
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(myIP);
  server.begin();
  Serial.println("Server started");
  
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;   //输出JPEG格式
  config.frame_size = FRAMESIZE_QVGA;     //320x240
  config.jpeg_quality = 10;
  config.fb_count = 1;

  // camera init
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
  else {Serial.printf("ok",2);}
}

void loop()
{
  unsigned int num;
  unsigned int  dat=0;
  camera_fb_t * fb = NULL;
  esp_err_t res = ESP_OK;
  
  WiFiClient client = server.available();
  if (client)                             // if you get a client,
  { 
    Serial.println("New Client.");        // print a message out the serial port
    String currentLine = "";              // make a String to hold incoming data from the client
    while (client.connected())            // loop while the client's connected
    {    
        //串口接收到数据 
        if (Serial.available())//串口读取到的转发到wifi，因为串口是一位一位的发送所以在这里缓存完再发送
        {
         delay(50);                           //加50ms延迟 保证串口字符接收完毕
         size_t counti = Serial.available();  //串口缓冲器 返回的是缓冲区准确的可读字节数
         uint8_t sbuf[counti];
         Serial.readBytes(sbuf, counti);      //从串口读取指定长度counti的字符到缓存数组sbuf。
         delay(50);                           //加50ms延迟 保证缓存完毕
         Serial.write(sbuf,counti);
         client.write(sbuf, counti);
        }     
        //WIFI接收到数据 
        if (client.available())              // if there's bytes to read from the client,
        {
         char c = client.read();             // read a byte, then
         Serial.write(c);                    // print it out the serial monitor          
        }
        //按键按下
        if(!digitalRead(KEY))
        {
          //digitalWrite(4,1);               //拍照时开灯，按需求选择
          fb = esp_camera_fb_get();
          //digitalWrite(4,0); 
                  
          if (!fb) { Serial.println("Camera capture failed"); }

          JpegDec.decodeArray(fb->buf,fb->len);
          // Create a buffer for the packet
          char dataBuff[5120];
          // Pointer to the current pixel
          uint16_t *pImg;
          // Color of the current pixel
          uint16_t color;
          uint16_t i = 0;
          // Repeat for all MCUs in the image
          while(JpegDec.read())
          {
            // Save pointer the current pixel
            pImg = JpegDec.pImage;

            // Get the coordinates of the MCU we are currently processing
            int mcuXCoord = JpegDec.MCUx;
            int mcuYCoord = JpegDec.MCUy;
            // Get the number of pixels in the current MCU
            uint32_t mcuPixels = JpegDec.MCUWidth * JpegDec.MCUHeight;
            // Repeat for all pixels in the current MCU
            while(mcuPixels--) 
            {
              // Read the color of the pixel as 16-bit integer
              color = *pImg++;       
              // Split it into two 8-bit integers
              dataBuff[i] = color >> 8;
              dataBuff[i+1] = color;
              i += 2;
              // If the packet is full, send it
              if(i == 5120)                            
              {
                i=0;
                client.write(dataBuff,5120);
                while(1)
                {
                  if (client.available())   // if there's bytes to read from the client,
                  {
                    c = client.read();      // read a byte, then
                    Serial.write(c);        // print it out the serial monitor          
                    if(c=='o')  {break;}    //串口接收到接收完成标志位，则退出死循环
                  }           
                }  
              }   
            }
          }                      
         esp_camera_fb_return(fb);          
         // take_send_photo();
         while(!digitalRead(KEY));                           
        }        
    }
    // close the connection:
    client.stop();
    Serial.println("Client Disconnected.");
  }   
}
