#pragma once
#include "door_sensor.hpp"
#include "stm32f103xb.h"


class Exti {
public:
  void init(DoorSensor *door_sensor);
};