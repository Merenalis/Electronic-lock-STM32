#include "exti.hpp"
#include "door_sensor.hpp"

DoorSensor *g_door_sensor = nullptr;

void Exti::init(DoorSensor *door_sensor) {
  g_door_sensor = door_sensor;

  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_AFIOEN;

  AFIO->EXTICR[0] &= ~AFIO_EXTICR1_EXTI0;
  AFIO->EXTICR[0] |= AFIO_EXTICR1_EXTI0_PA;

  EXTI->RTSR |= EXTI_RTSR_TR0;
  EXTI->FTSR |= EXTI_FTSR_TR0;

  EXTI->PR = EXTI_PR_PR0;
  EXTI->IMR |= EXTI_IMR_MR0;

  NVIC_EnableIRQ(EXTI0_IRQn);
}

extern "C" void EXTI0_IRQHandler() {
  if (EXTI->PR & EXTI_PR_PR0) {
    EXTI->PR = EXTI_PR_PR0;

    if (g_door_sensor != nullptr) {
      g_door_sensor->on_interrupt();
    }
  }
}