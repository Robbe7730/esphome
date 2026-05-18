#include "lis3dh.h"
#include "esphome/core/log.h"

namespace esphome {
namespace lis3dh {

static const char *TAG = "lis3dh.component";

static const uint8_t LIS3DH_REGISTER_WHOAMI = 0x0F;
static const uint8_t LIS3DH_WHOAMI_EXPECTED = 0x33;  // TODO: make this an argument?

void LIS3DHComponent::setup() {
  uint8_t whoami = 0xff;

  auto err = this->read_register(LIS3DH_REGISTER_WHOAMI, &whoami, 1);
  if (err != i2c::ERROR_OK) {
    ESP_LOGD(TAG, "I2C Error: %d", err);
    this->mark_failed(LOG_STR("I2C Error reading whoami"));
    return;
  }

  if (whoami != LIS3DH_WHOAMI_EXPECTED) {
    ESP_LOGD(TAG, "Invalid Whoami: 0x%02x (expected 0x%02x)", err, LIS3DH_WHOAMI_EXPECTED);
    this->mark_failed(LOG_STR("Invalid whoami (incorrect i2c address?)"));
    return;
  }

  ESP_LOGD(TAG, "Whoami response: %d", whoami);
}

void LIS3DHComponent::loop() {}

void LIS3DHComponent::dump_config() { ESP_LOGCONFIG(TAG, "LIS3DH Component"); }

}  // namespace lis3dh
}  // namespace esphome
