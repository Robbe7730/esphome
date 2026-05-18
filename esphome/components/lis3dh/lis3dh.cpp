#include "lis3dh.h"
#include "esphome/core/log.h"

namespace esphome {
namespace lis3dh {

static const char *TAG = "lis3dh.component";

static const uint8_t LIS3DH_WHOAMI_EXPECTED = 0x33;  // TODO: make this an argument?

/** LIS3DH Registers */
enum {
  LIS3DH_REGISTER_WHO_AM_I = 0x0F,
  LIS3DH_REGISTER_CTRL_REG1 = 0x20,
  // LIS3DH_REGISTER_CTRL_REG2 = 0x21,
  LIS3DH_REGISTER_CTRL_REG3 = 0x22,
  LIS3DH_REGISTER_CTRL_REG4 = 0x23,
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

  LIS3DH_CTRL_REG1_LPEN_DISABLED = 0x00,
  LIS3DH_CTRL_REG1_LPEN_ENABLED = 0x08,

  LIS3DH_CTRL_REG1_Z_AXIS_ENABLED = 0x04,
  LIS3DH_CTRL_REG1_Z_AXIS_DISABLED = 0x00,

  LIS3DH_CTRL_REG1_Y_AXIS_ENABLED = 0x02,
  LIS3DH_CTRL_REG1_Y_AXIS_DISABLED = 0x00,

  LIS3DH_CTRL_REG1_X_AXIS_ENABLED = 0x01,
  LIS3DH_CTRL_REG1_X_AXIS_DISABLED = 0x00,
};

/** LIS3DH CTRL_REG3 values */
enum {
  LIS3DH_CTRL_REG3_I1_CLICK_ENABLE = 0x80,
  LIS3DH_CTRL_REG3_I1_CLICK_DISABLE = 0x00,

  LIS3DH_CTRL_REG3_I1_IA1_ENABLE = 0x40,
  LIS3DH_CTRL_REG3_I1_IA1_DISABLE = 0x00,

  LIS3DH_CTRL_REG3_I1_IA2_ENABLE = 0x20,
  LIS3DH_CTRL_REG3_I1_IA2_DISABLE = 0x00,

  LIS3DH_CTRL_REG3_I1_ZYXDA_ENABLE = 0x10,
  LIS3DH_CTRL_REG3_I1_ZYXDA_DISABLE = 0x00,

  LIS3DH_CTRL_REG3_I1_321DA_ENABLE = 0x08,
  LIS3DH_CTRL_REG3_I1_321DA_DISABLE = 0x00,

  LIS3DH_CTRL_REG3_I1_WTM_ENABLE = 0x04,
  LIS3DH_CTRL_REG3_I1_WTM_DISABLE = 0x00,

  LIS3DH_CTRL_REG3_I1_OVERRUN_ENABLE = 0x02,
  LIS3DH_CTRL_REG3_I1_OVERRUN_DISABLE = 0x00,
};

/** LIS3DH CTRL_REG4 values */
enum {
  // Block data Update
  // Continuous update
  LIS3DH_CTRL_REG4_BDU_CONTINUOUS = 0x00,
  // output registers not updated until MSB and LSB are read
  LIS3DH_CTRL_REG4_BDU_ENABLED = 0x80,

  // Big/Little Endian selection
  LIS3DH_CTRL_REG4_BLE_LITTLE_ENDIAN = 0x00,
  LIS3DH_CTRL_REG4_BLE_BIG_ENDIAN = 0x40,  // Only available in HR mode

  // Full-scale selection
  LIS3DH_CTRL_REG4_FS_2G = 0x00,
  LIS3DH_CTRL_REG4_FS_4G = 0x10,
  LIS3DH_CTRL_REG4_FS_8G = 0x20,
  LIS3DH_CTRL_REG4_FS_16G = 0x30,

  // High-resolution output mode
  LIS3DH_CTRL_REG4_HR_DISABLED = 0x00,
  LIS3DH_CTRL_REG4_HR_ENABLED = 0x08,

  // Self-test enable
  LIS3DH_CTRL_REG4_ST_NORMAL = 0x00,
  LIS3DH_CTRL_REG4_ST_SELF_TEST_0 = 0x02,
  LIS3DH_CTRL_REG4_ST_SELF_TEST_1 = 0x04,

  // SPI-mode
  LIS3DH_CTRL_REG4_SIM_4_WIRE = 0x00,
  LIS3DH_CTRL_REG4_SIM_3_WIRE = 0x01,
};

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

  uint8_t reg1_flags = (LIS3DH_CTRL_REG1_ODR_1HZ | LIS3DH_CTRL_REG1_LPEN_ENABLED | LIS3DH_CTRL_REG1_Z_AXIS_ENABLED |
                        LIS3DH_CTRL_REG1_Y_AXIS_ENABLED | LIS3DH_CTRL_REG1_X_AXIS_ENABLED);

  uint8_t reg3_flags =
      (LIS3DH_CTRL_REG3_I1_CLICK_DISABLE | LIS3DH_CTRL_REG3_I1_IA1_DISABLE | LIS3DH_CTRL_REG3_I1_IA2_DISABLE |
       LIS3DH_CTRL_REG3_I1_ZYXDA_ENABLE | LIS3DH_CTRL_REG3_I1_321DA_DISABLE | LIS3DH_CTRL_REG3_I1_WTM_DISABLE |
       LIS3DH_CTRL_REG3_I1_OVERRUN_DISABLE);

  uint8_t reg4_flags = (LIS3DH_CTRL_REG4_BDU_ENABLED | LIS3DH_CTRL_REG4_BLE_LITTLE_ENDIAN | LIS3DH_CTRL_REG4_FS_2G |
                        LIS3DH_CTRL_REG4_HR_DISABLED | LIS3DH_CTRL_REG4_ST_NORMAL | LIS3DH_CTRL_REG4_SIM_4_WIRE);

  err = this->write_register(LIS3DH_REGISTER_CTRL_REG1, &reg1_flags, 1);
  if (err != i2c::ERROR_OK) {
    ESP_LOGD(TAG, "I2C Error: %d", err);
    this->mark_failed(LOG_STR("I2C Error writing reg1"));
    return;
  }

  err = this->write_register(LIS3DH_REGISTER_CTRL_REG3, &reg3_flags, 1);
  if (err != i2c::ERROR_OK) {
    ESP_LOGD(TAG, "I2C Error: %d", err);
    this->mark_failed(LOG_STR("I2C Error writing reg3"));
    return;
  }

  err = this->write_register(LIS3DH_REGISTER_CTRL_REG4, &reg4_flags, 1);
  if (err != i2c::ERROR_OK) {
    ESP_LOGD(TAG, "I2C Error: %d", err);
    this->mark_failed(LOG_STR("I2C Error writing reg4"));
    return;
  }
}

void LIS3DHComponent::loop() {}

void LIS3DHComponent::dump_config() { ESP_LOGCONFIG(TAG, "LIS3DH Component"); }

}  // namespace lis3dh
}  // namespace esphome
