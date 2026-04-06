#include "battery.h"
#include "config.h"
#include <Arduino.h>

static rcl_publisher_t pub_battery;
static std_msgs__msg__Float32 msg_battery;
static float last_voltage = 0.0;

void battery_init(rcl_node_t* node) {
  rcl_publisher_options_t pub_options = rcl_publisher_get_default_options();
  
  rcl_publisher_init(
    &pub_battery, node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32),
    "/robot1/battery_voltage",
    &pub_options
  );
  
  pinMode(BATTERY_PIN, INPUT);
  Serial.println("[BATTERY] Initialized");
}

void battery_publish() {
  int raw = analogRead(BATTERY_PIN);
  
  // For laptop testing: Simulate 3.7V Li-ion battery
  // ESP32 ADC: 0-4095 for 0-3.3V
  // Simulate voltage divider (2:1) reading ~1.85V (50% of 3.7V)
  float voltage = (raw / 4095.0) * 3.3 * 2.0;
  
  // Only publish if change > threshold (prevents spam)
  if (abs(voltage - last_voltage) >= BATTERY_THRESHOLD) {
    msg_battery.data = voltage;
    rcl_publish(&pub_battery, &msg_battery, NULL);
    
    last_voltage = voltage;
    Serial.print("[BATTERY] Voltage: ");
    Serial.print(voltage, 2);
    Serial.println("V");
  }
}

void battery_cleanup() {
  rcl_publisher_fini(&pub_battery, NULL);
}
