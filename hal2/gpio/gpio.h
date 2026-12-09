#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

#include "hal2/devices/device.h"

namespace tvsc::hal2::gpio {

/**
 * Type used to identify a GPIO port (specific device) on an processor.
 */
using PortNumber = uint8_t;

/**
 * Type used to identify a Pin on a GPIO port.
 */
using PinNumber = uint8_t;

/**
 * Reference to a specific pin on a specific GPIO port.
 */
struct PinRef final {
  PortNumber port{};
  PinNumber pin{};
};

/**
 * Union across all relevant platforms of all possible modes for a pin. Some modes will not be
 * supported on some platforms.
 */
enum class PinMode : uint8_t {
  // Pin is unused and should be put in the state that uses the least amount of power. For most
  // pins (typically any pin not involved in debug), this is likely to be the reset state.
  UNUSED,

  // Analog input or output. Pull-up and pull-down resistors and MOSFETs controlled through
  // functions managing analog resolution, voltage reference, etc.
  ANALOG,

  // Digital input with pull-up and pull-down resistors disabled.
  INPUT_FLOATING,

  // Digital input with pull-up resistor enabled and pull-down resistor disabled.
  INPUT_WITH_PULL_UP,

  // Digital input with pull-up resistor disabled and pull-down resistor enabled.
  INPUT_WITH_PULL_DOWN,

  // Digital output with MOSFETs in a push-pull configuration. Pull-up and pull-down resistors
  // disabled.
  OUTPUT_PUSH_PULL,

  // Digital output with MOSFETs in a push-pull configuration. Pull-up resistor enabled. Pull-down
  // resistor disabled.
  OUTPUT_PUSH_PULL_WITH_PULL_UP,

  // Digital output with MOSFETs in a push-pull configuration. Pull-up resistor disabled. Pull-down
  // resistor enabled.
  OUTPUT_PUSH_PULL_WITH_PULL_DOWN,

  // Digital output with MOSFETs in an open drain configuration. Pull-up and pull-down resistors
  // disabled.
  OUTPUT_OPEN_DRAIN,

  // Digital output with MOSFETs in an open drain configuration. Pull-up resistor enabled. Pull-down
  // resistor disabled.
  OUTPUT_OPEN_DRAIN_WITH_PULL_UP,

  // Digital output with MOSFETs in an open drain configuration. Pull-up resistor disabled.
  // Pull-down resistor enabled.
  OUTPUT_OPEN_DRAIN_WITH_PULL_DOWN,

  // Alternate functions. Using these modes allows the pin to be used by another device and not
  // as a general purpose IO pin.

  // Pin set to alternate function with MOSFETs in a push-pull configuration. Pull-up and pull-down
  // resistors disabled.
  ALTERNATE_FUNCTION_PUSH_PULL,

  // Pin set to alternate function with MOSFETs in a push-pull configuration. Pull-up resistor
  // enabled. Pull-down resistor disabled.
  ALTERNATE_FUNCTION_PUSH_PULL_WITH_PULL_UP,

  // Pin set to alternate function with MOSFETs in a push-pull configuration. Pull-up resistor
  // disabled. Pull-down resistor enabled.
  ALTERNATE_FUNCTION_PUSH_PULL_WITH_PULL_DOWN,

  // Pin set to alternate function with MOSFETs in an open drain configuration. Pull-up and
  // pull-down resistors disabled.
  ALTERNATE_FUNCTION_OPEN_DRAIN,

  // Pin set to alternate function with MOSFETs in an open drain configuration. Pull-up resistor
  // enabled. Pull-down resistor disabled.
  ALTERNATE_FUNCTION_OPEN_DRAIN_WITH_PULL_UP,

  // Pin set to alternate function with MOSFETs in an open drain configuration. Pull-up resistor
  // disabled. Pull-down resistor enabled.
  ALTERNATE_FUNCTION_OPEN_DRAIN_WITH_PULL_DOWN,
};

enum class PinSpeed : uint8_t {
  LOW,
  MEDIUM,
  HIGH,
  VERY_HIGH,
};

class Gpio;

class GpioDevice : public devices::Device<GpioDevice, Gpio> {
 private:
  virtual void enable() noexcept = 0;
  virtual void disable() noexcept = 0;

  virtual void set_pin_mode(PinNumber pin, PinMode mode, PinSpeed speed,
                            uint8_t alternate_function_mapping) noexcept = 0;

  [[nodiscard]] virtual bool read_pin(PinNumber pin) noexcept = 0;
  virtual void write_pin(PinNumber pin, bool on) noexcept = 0;
  virtual void toggle_pin(PinNumber pin) noexcept = 0;

  friend class Gpio;

  template <typename ClockType>
  friend class GpioInterceptor;

 public:
  virtual ~GpioDevice() = default;

  [[nodiscard]] virtual PortNumber port() const noexcept = 0;
};

class Gpio final : public devices::Driver<GpioDevice, Gpio> {
 protected:
  explicit Gpio(GpioDevice& device) : devices::Driver<GpioDevice, Gpio>(device) {}

  friend class devices::Device<GpioDevice, Gpio>;

 public:
  constexpr Gpio() noexcept = default;

  void set_pin_mode(PinNumber pin, PinMode mode, PinSpeed speed = PinSpeed::LOW,
                    uint8_t alternate_function_mapping = 0) noexcept {
    device_->set_pin_mode(pin, mode, speed, alternate_function_mapping);
  }

  [[nodiscard]] bool read_pin(PinNumber pin) noexcept { return device_->read_pin(pin); }
  void write_pin(PinNumber pin, bool on) noexcept { device_->write_pin(pin, on); }
  void toggle_pin(PinNumber pin) noexcept { device_->toggle_pin(pin); }

  [[nodiscard]] PortNumber port() const noexcept { return device_->port(); }
};

class Pin;

class PinDevice final : public devices::Device<PinDevice, Pin> {
 private:
  GpioDevice* gpio_device_;
  const PinNumber pin_number_;
  Gpio gpio_{};

  void enable() noexcept override { gpio_.ensure_valid(*gpio_device_); }

  void disable() noexcept override { gpio_.invalidate(); }

  void set_pin_mode(PinMode mode, PinSpeed speed, uint8_t alternate_function_mapping) noexcept {
    gpio_.set_pin_mode(pin_number_, mode, speed, alternate_function_mapping);
  }

  [[nodiscard]] bool read_pin() noexcept { return gpio_.read_pin(pin_number_); }
  void write_pin(bool on) noexcept { gpio_.write_pin(pin_number_, on); }
  void toggle_pin() noexcept { gpio_.toggle_pin(pin_number_); }

  friend class Pin;

 public:
  constexpr PinDevice(GpioDevice& gpio_device, PinNumber pin_number) noexcept
      : gpio_device_(&gpio_device), pin_number_(pin_number) {}

  constexpr PinDevice(GpioDevice& gpio_device, PinRef pin) noexcept
      : gpio_device_(&gpio_device), pin_number_(pin.pin) {}

  // constexpr PinDevice(const PinDevice&) noexcept = default;
  constexpr PinDevice(PinDevice&&) noexcept = default;
  // constexpr PinDevice& operator=(const PinDevice&) noexcept = default;
  constexpr PinDevice& operator=(PinDevice&&) noexcept = default;

  [[nodiscard]] constexpr PortNumber port() const noexcept { return gpio_device_->port(); }
  [[nodiscard]] constexpr PinNumber pin() const noexcept { return pin_number_; }
  [[nodiscard]] constexpr PinRef ref() const noexcept {
    return {gpio_device_->port(), pin_number_};
  }
};

class Pin final : public devices::Driver<PinDevice, Pin> {
 private:
  friend class devices::Device<PinDevice, Pin>;

  explicit Pin(PinDevice& device) noexcept : devices::Driver<PinDevice, Pin>(device) {}

 public:
  Pin() noexcept = default;

  void set_pin_mode(PinMode mode, PinSpeed speed = PinSpeed::LOW,
                    uint8_t alternate_function_mapping = 0) noexcept {
    device_->set_pin_mode(mode, speed, alternate_function_mapping);
  }

  [[nodiscard]] bool read_pin() noexcept { return device_->read_pin(); }
  void write_pin(bool on) noexcept { device_->write_pin(on); }
  void on() noexcept { write_pin(true); }
  void off() noexcept { write_pin(false); }
  void toggle_pin() noexcept { device_->toggle_pin(); }

  [[nodiscard]] PortNumber port() const noexcept { return device_->port(); }
  [[nodiscard]] PinNumber pin() const noexcept { return device_->pin(); }
  [[nodiscard]] PinRef ref() const noexcept { return device_->ref(); }
};

template <PinRef PIN>
static constexpr devices::DeviceId gpio_bank_id() noexcept {
  return {devices::Facility::GPIO_FACILITY, PIN.port};
}

template <PinRef PIN, typename DeviceRegistry>
PinDevice get_pin_device(DeviceRegistry& device_registry) noexcept {
  static constexpr auto gpio_bank_device_id{gpio_bank_id<PIN>()};
  auto& gpio_device{device_registry.template get_device<gpio_bank_device_id>()};
  return PinDevice{gpio_device, PIN};
}

}  // namespace tvsc::hal2::gpio
