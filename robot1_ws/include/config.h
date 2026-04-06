#ifndef CONFIG_H
#define CONFIG_H

// ============================================================
// WIFI & MICRO-ROS CONFIGURATION
// ============================================================
#define WIFI_SSID "Chandan"
#define WIFI_PASSWORD "password"
#define AGENT_IP {10, 151, 194, 166}//10.151.194.166
#define AGENT_PORT 8888


#define DHT11_PIN 4
#define SOIL_SENSOR_PIN 34
#define BATTERY_PIN 35


#define BATTERY_THRESHOLD 0.2      
#define DHT11_THRESHOLD 1.0        
#define SOIL_THRESHOLD 5.0        

#endif
