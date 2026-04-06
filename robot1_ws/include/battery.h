#ifndef BATTERY_H
#define BATTERY_H

#include <rcl/rcl.h>
#include <std_msgs/msg/float32.h>

void battery_init(rcl_node_t* node);
void battery_publish();
void battery_cleanup();

#endif
