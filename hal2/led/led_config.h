#pragma once

#include <cstddef>

#include "hal2/devices/device.h"
#include "hal2/devices/device_registry.h"
#include "hal2/gpio/gpio.h"

namespace tvsc::hal2::led {

template <typename DeviceRegistry, typename AccumulatedDevices, size_t INDEX,
          gpio::PinRef PIN>
class LedAccessor;

template <typename DeviceRegistry, typename AccumulatedDevices, gpio::PinRef PIN>
class LedAccessor<DeviceRegistry, AccumulatedDevices, 0, PIN> {
 private:
  static constexpr devices::DeviceId gpio_id{devices::Facility::GPIO_FACILITY, PIN.port};

  gpio::PinDevice led_{
      devices::get_device<DeviceRegistry, AccumulatedDevices, gpio_id>(*this), PIN.pin};

 public:
  [[nodiscard]] auto& get() noexcept { return led_; }
  [[nodiscard]] auto& led0() noexcept { return get(); }
  [[nodiscard]] auto& debug_led() noexcept { return get(); }
};

template <typename DeviceRegistry, typename AccumulatedDevices, gpio::PinRef PIN>
class LedAccessor<DeviceRegistry, AccumulatedDevices, 1, PIN> {
 private:
  static constexpr devices::DeviceId gpio_id{devices::Facility::GPIO_FACILITY, PIN.port};

  gpio::PinDevice led_{
      devices::get_device<DeviceRegistry, AccumulatedDevices, gpio_id>(*this), PIN.pin};

 public:
  [[nodiscard]] auto& get() noexcept { return led_; }
  [[nodiscard]] auto& led1() noexcept { return get(); }
};

template <typename DeviceRegistry, typename AccumulatedDevices, gpio::PinRef PIN>
class LedAccessor<DeviceRegistry, AccumulatedDevices, 2, PIN> {
 private:
  static constexpr devices::DeviceId gpio_id{devices::Facility::GPIO_FACILITY, PIN.port};

  gpio::PinDevice led_{
      devices::get_device<DeviceRegistry, AccumulatedDevices, gpio_id>(*this), PIN.pin};

 public:
  [[nodiscard]] auto& get() noexcept { return led_; }
  [[nodiscard]] auto& led2() noexcept { return get(); }
};

template <typename DeviceRegistry, typename AccumulatedDevices, gpio::PinRef PIN>
class LedAccessor<DeviceRegistry, AccumulatedDevices, 3, PIN> {
 private:
  static constexpr devices::DeviceId gpio_id{devices::Facility::GPIO_FACILITY, PIN.port};

  gpio::PinDevice led_{
      devices::get_device<DeviceRegistry, AccumulatedDevices, gpio_id>(*this), PIN.pin};

 public:
  [[nodiscard]] auto& get() noexcept { return led_; }
  [[nodiscard]] auto& led3() noexcept { return get(); }
};

}  // namespace tvsc::hal2::led
