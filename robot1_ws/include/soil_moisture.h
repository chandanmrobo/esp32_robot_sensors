#ifndef SOIL_MOISTURE_H
#define SOIL_MOISTURE_H

#include <rcl/rcl.h>
#include <std_msgs/msg/float32.h>

void soil_init(rcl_node_t* node);
void soil_publish();
void soil_cleanup();

#endif
