#ifndef DHT11_H
#define DHT11_H

#include <rcl/rcl.h>
#include <std_msgs/msg/float32.h>

void dht11_init(rcl_node_t* node);
void dht11_publish();
void dht11_cleanup();

// Getters for current values (used by soil moisture module)
float dht11_get_temperature();
float dht11_get_humidity();

#endif
