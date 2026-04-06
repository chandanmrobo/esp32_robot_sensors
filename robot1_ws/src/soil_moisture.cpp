#include "soil_moisture.h"
#include "config.h"
#include "dht11.h"
#include <Arduino.h>

// Publisher for soil moisture reading
static rcl_publisher_t pub_soil;
static std_msgs__msg__Float32 msg_soil;

static float last_moisture = 0.0;
static float current_moisture = 45.0;

void soil_init(rcl_node_t* node) {
  rcl_publisher_options_t pub_options = rcl_publisher_get_default_options();
  
  rcl_publisher_init(
    &pub_soil, node,
    ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Float32),
    "/robot1/soil_moisture",
    &pub_options
  );

  pinMode(SOIL_SENSOR_PIN, INPUT);
  Serial.println("[SOIL] Initialized");
}

void soil_publish() {
  // Read sensor
  int raw = analogRead(SOIL_SENSOR_PIN);
  
  // DEBUG: Always print raw reading
  Serial.print("[SOIL-DEBUG] Raw ADC: ");
  Serial.print(raw);
  
  // Convert to moisture % (calibrate based on your sensor)
  // Typical capacitive sensor: wet=1.2V (~1500 ADC), dry=2.8V (~3400 ADC)
  float moisture = map(raw, 1500, 3400, 100, 0);
  moisture = constrain(moisture, 0, 100);
  
  // If sensor not connected (reading ~0 or max 4095), use simulated data
  if (raw < 100 || raw > 4090) {
    Serial.print(" (sensor disconnected, using simulated data)");
    current_moisture += random(-10, 10) / 10.0;
    current_moisture = constrain(current_moisture, 20.0, 70.0);
    moisture = current_moisture;
  }
  
  Serial.print(", Moisture: ");
  Serial.print(moisture, 1);
  Serial.print("%, Last: ");
  Serial.print(last_moisture, 1);
  Serial.print("%, Change: ");
  Serial.print(abs(moisture - last_moisture), 1);
  Serial.print(" (threshold: ");
  Serial.print(SOIL_THRESHOLD, 1);
  Serial.print(")");

  // Only publish if changed significantly
  if (abs(moisture - last_moisture) >= SOIL_THRESHOLD) {
    msg_soil.data = moisture;
    rcl_publish(&pub_soil, &msg_soil, NULL);
    Serial.println("  PUBLISHED");
    last_moisture = moisture;
  } else {
    Serial.println("  SKIPPED (change too small)");
  }
}

void soil_cleanup() {
  rcl_publisher_fini(&pub_soil, NULL);
}
