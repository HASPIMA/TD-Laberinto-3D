#include "state.h"

static SemaphoreHandle_t stateMutex = nullptr;

bool stateBegin() {
  stateMutex = xSemaphoreCreateRecursiveMutex();
  return stateMutex != nullptr;
}

StateGuard::StateGuard() {
  xSemaphoreTakeRecursive(stateMutex, portMAX_DELAY);
}

StateGuard::~StateGuard() {
  xSemaphoreGiveRecursive(stateMutex);
}
