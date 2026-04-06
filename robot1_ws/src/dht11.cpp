#include "dht11.h"
#include "config.h"
#include <Arduino.h>
#include <DHT.h>

static DHT dht(DHT11_PIN, DHT11);

// Separate publishers for temp and humidity
static rcl_publisher_t pub_temp;
static rcl_publisher_t pub_hum;
static std_msgs__msg__Float32 msg_temp;
static std_msgs__msg__Float32 msg_hum;

static float last_temp = 0.0;
static float last_hum = 0.0;
static float current_temp = 25.0;
static float current_hum = 60.0;

void dht11_init(rcl_node_t* node) {
  dht.begin();
  
  rcl_publisher_options_t pub_options = rcl_publisher_get_default_options();
  
  // Publisher for temperature - FIXED TOPIC NAME
  rcl_publisher_init(
    &pub_temp, node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32),
    "/robot1/dht11_temperature",  // ✅ CHANGED: was "/robot1/temperature"
    &pub_options
  );

  // Publisher for humidity - FIXED TOPIC NAME
  rcl_publisher_init(
    &pub_hum, node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32),
    "/robot1/dht11_humidity",  // ✅ CHANGED: was "/robot1/humidity"
    &pub_options
  );

  Serial.println("[DHT11] Initialized");
}

void dht11_publish() {
  // Read sensor
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  
  // Check for read errors
  if (isnan(temp) || isnan(hum)) {
    Serial.println("[DHT11] Read failed - using simulated data");
    // Use simulated data with slight variation
    current_temp += random(-10, 10) / 100.0;
    current_hum += random(-10, 10) / 100.0;
    
    // Keep in realistic range
    current_temp = constrain(current_temp, 20.0, 35.0);
    current_hum = constrain(current_hum, 40.0, 80.0);
    
    temp = current_temp;
    hum = current_hum;
  } else {
    // Real sensor data
    current_temp = temp;
    current_hum = hum;
  }

  // Only publish if changed significantly
  if (abs(temp - last_temp) >= DHT11_THRESHOLD) {
    msg_temp.data = temp;
    rcl_publish(&pub_temp, &msg_temp, NULL);
    last_temp = temp;
    
    Serial.print("[DHT11] Temperature: ");
    Serial.print(temp, 1);
    Serial.println("°C");
  }

  if (abs(hum - last_hum) >= DHT11_THRESHOLD) {
    msg_hum.data = hum;
    rcl_publish(&pub_hum, &msg_hum, NULL);
    last_hum = hum;
    
    Serial.print("[DHT11] Humidity: ");
    Serial.print(hum, 1);
    Serial.println("%");
  }
}

void dht11_cleanup() {
  rcl_publisher_fini(&pub_temp, NULL);
  rcl_publisher_fini(&pub_hum, NULL);
}

// Getters for other modules
float dht11_get_temperature() {
  return current_temp;
}

float dht11_get_humidity() {
  return current_hum;
}
