#pragma once
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace ld2410_simple {

// 常量定义（LD2410极简帧规范）
static const uint8_t FRAME_HEADER = 0x6E;
static const uint8_t FRAME_LENGTH = 5;
static const size_t RX_BUFFER_SIZE = 16;

class LD2410SimpleComponent : public Component, public uart::UARTDevice {
 public:
  // 构造函数（绑定UART）
  explicit LD2410SimpleComponent(uart::UARTComponent *parent) : UARTDevice(parent) {}

  // 设置传感器实体（供Python代码调用）
  void set_distance_sensor(sensor::Sensor *sensor) { distance_sensor_ = sensor; }
  void set_energy_sensor(sensor::Sensor *sensor) { energy_sensor_ = sensor; }
  void set_presence_sensor(binary_sensor::BinarySensor *sensor) { presence_sensor_ = sensor; }
  void set_static_sensor(binary_sensor::BinarySensor *sensor) { static_sensor_ = sensor; }
  void set_dynamic_sensor(binary_sensor::BinarySensor *sensor) { dynamic_sensor_ = sensor; }

  // 组件初始化（ESPHome标准接口）
  void setup() override {
    this->rx_buffer_.resize(RX_BUFFER_SIZE);
    ESP_LOGD(TAG, "LD2410 init finished.");
  }

  // 主循环（持续解析串口数据）
  void loop() override {
    this->read_and_parse_data_();
  }

  // 日志标签（ESPHome规范）
  static const char *const TAG;

 protected:
  // 串口数据读取与解析
  void read_and_parse_data_() {
    while (this->available() > 0) {
      uint8_t byte;
      if (!this->read_byte(&byte)) return;

      // 缓冲区写入与溢出保护
      this->rx_buffer_[this->buffer_idx_++] = byte;
      if (this->buffer_idx_ >= RX_BUFFER_SIZE) this->buffer_idx_ = 0;

      // 检测完整帧：5字节 + 首字节为帧头0x6E
      if (this->buffer_idx_ == FRAME_LENGTH && this->rx_buffer_[0] == FRAME_HEADER) {
        this->parse_frame_();
        this->buffer_idx_ = 0; // 解析完成重置缓冲区
      }
    }
  }

  // 核心帧解析（6E开头5字节极简帧）
  void parse_frame_() {
    const uint8_t target_status = this->rx_buffer_[1];
    const uint16_t target_distance = (this->rx_buffer_[3] << 8) | this->rx_buffer_[2]; // 小端序
    const uint8_t target_energy = this->rx_buffer_[4];

    // 解析目标状态
    const bool has_presence = (target_status != 0x00);
    const bool has_static = (target_status == 0x02 || target_status == 0x03);
    const bool has_dynamic = (target_status == 0x01 || target_status == 0x03);

    // 发布传感器状态（仅实体存在时发布，避免空指针）
    if (this->presence_sensor_) this->presence_sensor_->publish_state(has_presence);
    if (this->static_sensor_) this->static_sensor_->publish_state(has_static);
    if (this->dynamic_sensor_) this->dynamic_sensor_->publish_state(has_dynamic);
    if (this->distance_sensor_ && has_presence) this->distance_sensor_->publish_state(target_distance);
    if (this->energy_sensor_ && has_presence) this->energy_sensor_->publish_state(target_energy);

    // 调试日志（十六进制帧+解析结果）
    std::string frame_hex = format_hex(this->rx_buffer_.data(), FRAME_LENGTH);
    ESP_LOGD(TAG, "parse_frame：%s | distance：%dcm | energy：%d | status：0x%02X",
             frame_hex.c_str(), target_distance, target_energy, target_status);
  }

 private:
  // 成员变量（ESPHome命名规范：小写+下划线+结尾_）
  sensor::Sensor *distance_sensor_{nullptr};
  sensor::Sensor *energy_sensor_{nullptr};
  binary_sensor::BinarySensor *presence_sensor_{nullptr};
  binary_sensor::BinarySensor *static_sensor_{nullptr};
  binary_sensor::BinarySensor *dynamic_sensor_{nullptr};

  std::vector<uint8_t> rx_buffer_; // 串口接收缓冲区
  size_t buffer_idx_{0};           // 缓冲区索引
};

// 日志标签初始化
const char *const LD2410SimpleComponent::TAG = "ld2410_simple";

}  // namespace ld2410_simple
}  // namespace esphome