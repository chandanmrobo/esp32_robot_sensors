#include <Arduino.h>
#include <WiFi.h>
#include <micro_ros_platformio.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rmw_microros/rmw_microros.h>

#include "config.h"
#include "battery.h"
#include "dht11.h"
#include "soil_moisture.h"

// ============================================================
// MICRO-ROS ENTITIES
// ============================================================
rcl_node_t node;
rclc_support_t support;
rcl_allocator_t allocator;

// ============================================================
// CONNECTION STATE MACHINE
// ============================================================
enum states {
  WAITING_AGENT,
  AGENT_AVAILABLE,
  AGENT_CONNECTED,
  AGENT_DISCONNECTED
} state;

bool micro_ros_init_successful = false;
unsigned long last_ping_time = 0;
unsigned long last_sensor_publish_time = 0;
const unsigned long PING_INTERVAL = 5000;            // Ping agent every 5s
const unsigned long SENSOR_PUBLISH_INTERVAL = 5000;  // Publish sensors every 5s (was 2s)
int connection_failures = 0;

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║   ROBOT 1 - SENSORS ONLY (NO SERVOS)  ║");
  Serial.println("╚════════════════════════════════════════╝");
  
  // --------------------------------------------------------
  // WIFI CONNECTION
  // --------------------------------------------------------
  Serial.print("\n[WiFi] Connecting to: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (++attempts > 40) {
      Serial.println("\n[WiFi]  Connection FAILED!");
      Serial.println("[WiFi] Check SSID/password and restart");
      while(1) {
        delay(1000);  // Halt
      }
    }
  }
  
  Serial.println("\n[WiFi]  Connected!");
  Serial.print("[WiFi] IP Address: ");
  Serial.println(WiFi.localIP());

  // --------------------------------------------------------
  // MICRO-ROS TRANSPORT
  // --------------------------------------------------------
  IPAddress agent_ip AGENT_IP;
  Serial.print("\n[micro-ROS] Agent IP: ");
  Serial.println(agent_ip);
  Serial.print("[micro-ROS] Agent Port: ");
  Serial.println(AGENT_PORT);
  
  set_microros_wifi_transports(WIFI_SSID, WIFI_PASSWORD, agent_ip, AGENT_PORT);
  delay(2000);

  Serial.println("\n[micro-ROS] Waiting for agent...");
  state = WAITING_AGENT;
}

// ============================================================
// CREATE MICRO-ROS ENTITIES
// ============================================================
void create_entities() {
  allocator = rcl_get_default_allocator();
  
  // Initialize options
  rcl_init_options_t init_options = rcl_get_zero_initialized_init_options();
  rcl_ret_t ret = rcl_init_options_init(&init_options, allocator);
  if (ret != RCL_RET_OK) {
    Serial.println("[micro-ROS]  Init options failed!");
    return;
  }
  
  // Initialize support
  ret = rclc_support_init_with_options(&support, 0, NULL, &init_options, &allocator);
  if (ret != RCL_RET_OK) {
    Serial.println("[micro-ROS]  Support init failed!");
    rcl_init_options_fini(&init_options);
    return;
  }
  
  rcl_init_options_fini(&init_options);
  
  // Create node
  ret = rclc_node_init_default(&node, "robot1_sensors_node", "", &support);
  if (ret != RCL_RET_OK) {
    Serial.println("[micro-ROS]  Node creation failed!");
    return;
  }
  
  // --------------------------------------------------------
  // Initialize sensor modules
  // --------------------------------------------------------
  Serial.println("\n[INIT] Initializing sensor modules...");
  
  battery_init(&node);
  dht11_init(&node);
  soil_init(&node);
  
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║     ✅ MICRO-ROS READY - ROBOT 1      ║");
  Serial.println("║        (Sensors Only Mode)            ║");
  Serial.println("╚════════════════════════════════════════╝\n");
  
  micro_ros_init_successful = true;
  connection_failures = 0;
}

// ============================================================
// DESTROY MICRO-ROS ENTITIES
// ============================================================
void destroy_entities() {
  Serial.println("\n[CLEANUP] Destroying entities...");
  micro_ros_init_successful = false;
  
  battery_cleanup();
  dht11_cleanup();
  soil_cleanup();
  
  rcl_node_fini(&node);
  rclc_support_fini(&support);
  
  Serial.println("[CLEANUP] ✅ Cleanup complete");
}

// ============================================================
// MAIN LOOP
// ============================================================
void loop() {
  switch (state) {
    // --------------------------------------------------------
    // STATE: WAITING FOR AGENT
    // --------------------------------------------------------
    case WAITING_AGENT:
      Serial.println("[State] Pinging agent...");
      if (rmw_uros_ping_agent(1000, 3) == RMW_RET_OK) {
        Serial.println("[State] ✅ Agent found!");
        delay(1000);
        state = AGENT_AVAILABLE;
      } else {
        Serial.println("[State] ⏳ No agent response");
        delay(2000);
      }
      break;
      
    // --------------------------------------------------------
    // STATE: AGENT AVAILABLE - INITIALIZE
    // --------------------------------------------------------
    case AGENT_AVAILABLE:
      create_entities();
      
      if (micro_ros_init_successful) {
        state = AGENT_CONNECTED;
        last_ping_time = millis();
        last_sensor_publish_time = millis();
      } else {
        Serial.println("[State] ❌ Init failed, retrying...");
        delay(2000);
        state = WAITING_AGENT;
      }
      break;
      
    // --------------------------------------------------------
    // STATE: AGENT CONNECTED - NORMAL OPERATION
    // --------------------------------------------------------
    case AGENT_CONNECTED: {
      unsigned long current_time = millis();
      bool agent_ok = true;
      
      // Periodic agent health check
      if (current_time - last_ping_time >= PING_INTERVAL) {
        if (rmw_uros_ping_agent(200, 1) != RMW_RET_OK) {
          connection_failures++;
          Serial.print("[State] ⚠️  Agent ping failed (");
          Serial.print(connection_failures);
          Serial.println("/3)");
          
          if (connection_failures >= 3) {
            Serial.println("[State] ❌ Agent lost!");
            destroy_entities();
            state = AGENT_DISCONNECTED;
            agent_ok = false;
          }
        } else {
          connection_failures = 0;
        }
        last_ping_time = current_time;
      }
      
      if (agent_ok) {
        // Publish sensors periodically
        if (current_time - last_sensor_publish_time >= SENSOR_PUBLISH_INTERVAL) {
          battery_publish();
          dht11_publish();
          soil_publish();
          last_sensor_publish_time = current_time;
        }
      }
      
      delay(100);  // Main loop delay
      break;
    }
      
    // --------------------------------------------------------
    // STATE: AGENT DISCONNECTED - RECONNECT
    // --------------------------------------------------------
    case AGENT_DISCONNECTED:
      Serial.println("[State] 🔄 Attempting reconnection...");
      state = WAITING_AGENT;
      delay(3000);
      break;
  }
}
