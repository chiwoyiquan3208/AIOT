#ifndef _MQTT_H_
#define _MQTT_H_

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
// #include <WiFiClientSecure.h>
#include "esp_camera.h"


class MqttManager {
public:
  MqttManager();

  // esp32cam subscribe topic callback function
  static void callback(char* topic, byte* payload, unsigned int length);

  // initialization
  void setup();

  void reconnect();

  // send text and pictrue data
  void publish(char* topic, char* message);
  void publish(char* topic, uint8_t* payload, unsigned int length);

  // repeat doing pub and sub
  void loop();

  WiFiClient tcpClient;
  PubSubClient mqttclient;
  // WiFiClientSecure espClient;

private:
  // WiFi
  const char *ssid = "YOUR_WIFI_SSID";           
  const char *password = "YOUR_WIFI_PASSWORD"; 

  // MQTT Broker
  const char *mqtt_broker_addr = "broker.example.com";
  const char *topic = "images";
  const char *mqtt_username = "YOUR_MQTT_USERNAME"; 
  const char *mqtt_password = "YOUR_MQTT_PASSWORD"; 
  const int mqtt_broker_port = 1883;
  const int mqtt_client_buff_size = 4096;                             

  // load DigiCert Global Root CA ca_cert
//   const char *ca_cert =
//     "-----BEGIN CERTIFICATE-----\n"
//     "MIIGDzCCBPegAwIBAgIQB5apuOfZf4WAAaNnTu47LjANBgkqhkiG9w0BAQsFADBu\n"
//     "MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n"
//     "d3cuZGlnaWNlcnQuY29tMS0wKwYDVQQDEyRFbmNyeXB0aW9uIEV2ZXJ5d2hlcmUg\n"
//     "RFYgVExTIENBIC0gRzIwHhcNMjQwMzE5MDAwMDAwWhcNMjQwNjE4MjM1OTU5WjAb\n"
//     "MRkwFwYDVQQDExBpb3Qtc2VydmVyMTIzLmNuMIIBIjANBgkqhkiG9w0BAQEFAAOC\n"
//     "AQ8AMIIBCgKCAQEAt32B6hmrVztBs5VPZkx5ToccurJhtjQhH4lYeFVKpm4pRpqr\n"
//     "XBzdQ/aHBG6gkJ23Pij39qFa6XVPCuqHQlnSORLN815Olwh3tu9cyEW5WWdsdEOC\n"
//     "4zA2+qWaZcA8HZtqRgpLxofMNfj9HzRgMYnehOvAJkvme6GuJmkoj6DRHMkhpRyh\n"
//     "YJnIOCU//TXz6j584UfOUBixM+lDY5uoWTX6bGqkS5n+C9mFS8EEM4Nh+0zl6tih\n"
//     "Hz90JizJPlMhe0edSbrRytd4f+ER499EHC/u2KOYxTNDoT836ShP3dh7YJkdgce+\n"
//     "KuNhJPKADFFKq7z6DGYvKwRmu3MyF700wSyHDwIDAQABo4IC+jCCAvYwHwYDVR0j\n"
//     "BBgwFoAUeN+RkF/u3qz2xXXr1UxVU+8kSrYwHQYDVR0OBBYEFK9XZkdtUqIeZWYQ\n"
//     "rG1ySAHYjd5EMDEGA1UdEQQqMCiCEGlvdC1zZXJ2ZXIxMjMuY26CFHd3dy5pb3Qt\n"
//     "c2VydmVyMTIzLmNuMD4GA1UdIAQ3MDUwMwYGZ4EMAQIBMCkwJwYIKwYBBQUHAgEW\n"
//     "G2h0dHA6Ly93d3cuZGlnaWNlcnQuY29tL0NQUzAOBgNVHQ8BAf8EBAMCBaAwHQYD\n"
//     "VR0lBBYwFAYIKwYBBQUHAwEGCCsGAQUFBwMCMIGABggrBgEFBQcBAQR0MHIwJAYI\n"
//     "KwYBBQUHMAGGGGh0dHA6Ly9vY3NwLmRpZ2ljZXJ0LmNvbTBKBggrBgEFBQcwAoY+\n"
//     "aHR0cDovL2NhY2VydHMuZGlnaWNlcnQuY29tL0VuY3J5cHRpb25FdmVyeXdoZXJl\n"
//     "RFZUTFNDQS1HMi5jcnQwDAYDVR0TAQH/BAIwADCCAX8GCisGAQQB1nkCBAIEggFv\n"
//     "BIIBawFpAHYAdv+IPwq2+5VRwmHM9Ye6NLSkzbsp3GhCCp/mZ0xaOnQAAAGOVh5v\n"
//     "gAAABAMARzBFAiEAxqzVZAspfHdTGX2t93U9A0TB2/jKcYZBx/3qjzzxQz0CIGGX\n"
//     "YyP1YgtV8rRcSaM2f6X3a3pR03MisULrQ7u4kxywAHcASLDja9qmRzQP5WoC+p0w\n"
//     "6xxSActW3SyB2bu/qznYhHMAAAGOVh5vOgAABAMASDBGAiEApCXvLZ1KFbuoDLdW\n"
//     "9hhUnE31rc2PyuWHecZqA2jQxCcCIQDk5Giz56LwjV7+MUt1ysr+6YL0az53RRH3\n"
//     "Zdpd6MUjTQB2ANq2v2s/tbYin5vCu1xr6HCRcWy7UYSFNL2kPTBI1/urAAABjlYe\n"
//     "by4AAAQDAEcwRQIhAL2+GZ68x8dVTlCUFUC76wbEY6t5KuxeBIMV+X5+xvxlAiAp\n"
//     "+IzntaIht7MN7kzDkNTW8wBGmVLgqScEZvxgQ5T8gDANBgkqhkiG9w0BAQsFAAOC\n"
//     "AQEAG8a0+ICsMZDffIj7kY4u8ZILjnWXIgtXThJ/kJFwl9CSsuE/ekcnoJinmJfT\n"
//     "-----END CERTIFICATE-----\n";
// };

#endif
