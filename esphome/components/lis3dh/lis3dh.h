#pragma once

#include "esphome/core/component.h"
#include "esphome/components/i2c/i2c.h"

namespace esphome {
namespace lis3dh {

class LIS3DHComponent : public i2c::I2CDevice, public Component {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;

  void set_interrupt_pin(InternalGPIOPin *pin) { this->interrupt_pin_ = pin; }

 private:
  InternalGPIOPin *interrupt_pin_;
  static void interrupt_received(LIS3DHComponent *arg);
  bool got_interrupt = false;
};

}  // namespace lis3dh
}  // namespace esphome
