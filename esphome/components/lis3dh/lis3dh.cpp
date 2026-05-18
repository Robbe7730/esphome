#include "lis3dh.h"
#include "esphome/core/log.h"

namespace esphome {
namespace lis3dh {

static const char *TAG = "lis3dh.component";

static const uint8_t LIS3DH_WHOAMI_EXPECTED = 0x33;  // TODO: make this an argument?

// TODO: use i2c::I2CRegister
/** LIS3DH Registers */
enum {
  LIS3DH_REGISTER_WHO_AM_I = 0x0f,
  LIS3DH_REGISTER_TEMP_CFG_REG = 0x1f,
  LIS3DH_REGISTER_CTRL_REG1 = 0x20,
  // LIS3DH_REGISTER_CTRL_REG2 = 0x21,
  LIS3DH_REGISTER_CTRL_REG3 = 0x22,
  LIS3DH_REGISTER_CTRL_REG4 = 0x23,
  LIS3DH_REGISTER_CTRL_REG5 = 0x24,
  LIS3DH_REGISTER_OUT_XYZ_START = 0x28,
  LIS3DH_REGISTER_OUT_X_L = 0x28,
  LIS3DH_REGISTER_OUT_X_H = 0x29,
  LIS3DH_REGISTER_OUT_Y_L = 0x2a,
  LIS3DH_REGISTER_OUT_Y_H = 0x2b,
  LIS3DH_REGISTER_OUT_Z_L = 0x2c,
  LIS3DH_REGISTER_OUT_Z_H = 0x2d,
  LIS3DH_REGISTER_INT1_SRC = 0x31,
  LIS3DH_REGISTER_CLICK_CFG = 0x38,
  LIS3DH_REGISTER_CLICK_THS = 0x3a,
  LIS3DH_REGISTER_TIME_LIMIT = 0x3b,
  LIS3DH_REGISTER_TIME_LATENCY = 0x3c,
  LIS3DH_REGISTER_TIME_WINDOW = 0x3d,
};

/** LIS3DH TEMP_CFG_REG values */
enum {
  LIS3DH_TEMP_CFG_REG_ADC_ENABLED = 0x80,
  LIS3DH_TEMP_CFG_REG_TEMP_ENABLED = 0x40,
};

/** LIS3DH CTRL_REG1 values */
enum {
  LIS3DH_CTRL_REG1_ODR_OFF = 0x00,
  LIS3DH_CTRL_REG1_ODR_1HZ = 0x10,
  LIS3DH_CTRL_REG1_ODR_10HZ = 0x20,
  LIS3DH_CTRL_REG1_ODR_25HZ = 0x30,
  LIS3DH_CTRL_REG1_ODR_50HZ = 0x40,
  LIS3DH_CTRL_REG1_ODR_100HZ = 0x50,
  LIS3DH_CTRL_REG1_ODR_200HZ = 0x60,
  LIS3DH_CTRL_REG1_ODR_400HZ = 0x70,
  LIS3DH_CTRL_REG1_ODR_1600HZ = 0x80,
  LIS3DH_CTRL_REG1_ODR_1344HZ_5376HZ = 0x90,

  LIS3DH_CTRL_REG1_LPEN_ENABLED = 0x08,
  LIS3DH_CTRL_REG1_Z_AXIS_ENABLED = 0x04,
  LIS3DH_CTRL_REG1_Y_AXIS_ENABLED = 0x02,
  LIS3DH_CTRL_REG1_X_AXIS_ENABLED = 0x01,
};

/** LIS3DH CTRL_REG3 values */
enum {
  LIS3DH_CTRL_REG3_I1_CLICK_ENABLED = 0x80,
  LIS3DH_CTRL_REG3_I1_IA1_ENABLED = 0x40,
  LIS3DH_CTRL_REG3_I1_IA2_ENABLED = 0x20,
  LIS3DH_CTRL_REG3_I1_ZYXDA_ENABLED = 0x10,
  LIS3DH_CTRL_REG3_I1_321DA_ENABLED = 0x08,
  LIS3DH_CTRL_REG3_I1_WTM_ENABLED = 0x04,
  LIS3DH_CTRL_REG3_I1_OVERRUN_ENABLED = 0x02,
};

/** LIS3DH CTRL_REG4 values */
enum {
  // Block data Update
  LIS3DH_CTRL_REG4_BDU_ENABLED = 0x80,

  // Big/Little Endian selection
  LIS3DH_CTRL_REG4_BLE_BIG_ENDIAN = 0x40,  // Only available in HR mode

  // Full-scale selection
  LIS3DH_CTRL_REG4_FS_2G = 0x00,
  LIS3DH_CTRL_REG4_FS_4G = 0x10,
  LIS3DH_CTRL_REG4_FS_8G = 0x20,
  LIS3DH_CTRL_REG4_FS_16G = 0x30,

  // High-resolution output mode
  LIS3DH_CTRL_REG4_HR_ENABLED = 0x08,

  // Self-test enable
  LIS3DH_CTRL_REG4_ST_SELF_TEST_0 = 0x02,
  LIS3DH_CTRL_REG4_ST_SELF_TEST_1 = 0x04,

  // SPI-mode
  LIS3DH_CTRL_REG4_SIM_SPI_ENABLED = 0x01,
};

/** LIS3DH CTRL_REG5 values */
enum {
  LIS3DH_CTRL_REG5_BOOT_REBOOT_MEMORY_CONTENT = 0x80,
  LIS3DH_CTRL_REG5_FIFO_ENABLED = 0x40,
  LIS3DH_CTRL_REG5_LIR_INT1_ENABLED = 0x08,
  LIS3DH_CTRL_REG5_D4D_INT1_ENABLED = 0x04,
  LIS3DH_CTRL_REG5_LIR_INT2_ENABLED = 0x02,
  LIS3DH_CTRL_REG5_D4D_INT2_ENABLED = 0x01,
};

/** LIS3DH CLICK_CFG values */
enum {
  LIS3DH_CLICK_CFG_Z_DOUBLE_ENABLED = 0x20,
  LIS3DH_CLICK_CFG_Z_SINGLE_ENABLED = 0x10,
  LIS3DH_CLICK_CFG_Y_DOUBLE_ENABLED = 0x08,
  LIS3DH_CLICK_CFG_Y_SINGLE_ENABLED = 0x04,
  LIS3DH_CLICK_CFG_X_DOUBLE_ENABLED = 0x02,
  LIS3DH_CLICK_CFG_X_SINGLE_ENABLED = 0x01,
};

/** LIS3DH CLICK_THS values */
enum {
  LIS3DH_CLICK_THS_LATCH_ENABLE = 0x80,
};

#define I2C_WRITE(reg_name, reg_value) \
  do { \
    uint8_t value = (reg_value); \
    ESP_LOGD(TAG, "Writing 0x%02x to register 0x%02x (" #reg_name ")", value, LIS3DH_REGISTER_##reg_name); \
    auto err = this->write_register(LIS3DH_REGISTER_##reg_name, &value, 1); \
    if (err != i2c::ERROR_OK) { \
      ESP_LOGD(TAG, "I2C Error: %d", err); \
      this->mark_failed(LOG_STR("I2C Error writing " #reg_name)); \
      return; \
    } \
  } while (0)

#define I2C_READ(reg_name) \
  do { \
    uint8_t value = (reg_value); \
    ESP_LOGD(TAG, "Writing 0x%02x to register 0x%02x (" #reg_name ")", value, LIS3DH_REGISTER_##reg_name); \
    auto err = this->write_register(LIS3DH_REGISTER_##reg_name, &value, 1); \
    if (err != i2c::ERROR_OK) { \
      ESP_LOGD(TAG, "I2C Error: %d", err); \
      this->mark_failed(LOG_STR("I2C Error writing " #reg_name)); \
      return; \
    } \
  } while (0)

void LIS3DHComponent::interrupt_received(LIS3DHComponent *arg) {
  arg->got_interrupt = true;
  uint8_t interrupt = 0;
  arg->read_register(LIS3DH_REGISTER_INT1_SRC, &interrupt, 1);
  ESP_LOGD(TAG, "PONG %x", interrupt);
}

void LIS3DHComponent::setup() {
  uint8_t whoami = 0xff;

  auto err = this->read_register(LIS3DH_REGISTER_WHO_AM_I, &whoami, 1);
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

  this->interrupt_pin_->pin_mode(gpio::FLAG_INPUT);
  this->interrupt_pin_->setup();
  this->interrupt_pin_->attach_interrupt(LIS3DHComponent::interrupt_received, this, gpio::INTERRUPT_ANY_EDGE);

  // Setup
  I2C_WRITE(CTRL_REG1, LIS3DH_CTRL_REG1_ODR_400HZ | LIS3DH_CTRL_REG1_Z_AXIS_ENABLED | LIS3DH_CTRL_REG1_Y_AXIS_ENABLED |
                           LIS3DH_CTRL_REG1_X_AXIS_ENABLED);
  delay(10);
  I2C_WRITE(CTRL_REG4, LIS3DH_CTRL_REG4_BDU_ENABLED | LIS3DH_CTRL_REG4_FS_2G | LIS3DH_CTRL_REG4_HR_ENABLED);
  I2C_WRITE(CTRL_REG3, LIS3DH_CTRL_REG3_I1_ZYXDA_ENABLED);
  I2C_WRITE(TEMP_CFG_REG, LIS3DH_TEMP_CFG_REG_ADC_ENABLED);
}

void LIS3DHComponent::loop() {
  if (this->got_interrupt) {
    ESP_LOGD(TAG, "PING");
    this->got_interrupt = false;
  }

  uint8_t data[6];

  for (int i = 0; i < 6; i++) {
    auto err = this->read_register(LIS3DH_REGISTER_OUT_XYZ_START + i, &(data[i]), 1);
    if (err != i2c::ERROR_OK) {
      ESP_LOGD(TAG, "I2C Error: %d", err);
      this->mark_failed(LOG_STR("I2C Error reading"));
      return;
    }
  }

  ESP_LOGD(TAG, "%d %d %d", (data[1] << 8) + data[0], (data[3] << 8) + data[2], (data[5] << 8) + data[4]);

  // This is temporary, just for debugging now
  delay(100);  // NOLINT
}

void LIS3DHComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "LIS3DH:");
  LOG_I2C_DEVICE(this);
  LOG_PIN("  Interrupt Pin: ", this->interrupt_pin_);
}

}  // namespace lis3dh
}  // namespace esphome
