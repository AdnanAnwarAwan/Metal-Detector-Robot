#pragma once
#include <stdbool.h>
typedef struct { float latitude, longitude, speed_knots; bool valid; } GPS_Data_t;
void       GPS_Init(void);
GPS_Data_t GPS_GetLatest(void);
