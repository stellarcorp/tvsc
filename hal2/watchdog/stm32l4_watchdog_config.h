#pragma once

#include "hal2/devices/device.h"
#include "hal2/devices/device_registry.h"
#include "hal2/watchdog/stm32l4_watchdog.h"
#include "hal2/watchdog/watchdog.h"

namespace tvsc::hal2::watchdog {

// The index part of the device id for the LSI oscillator.
// TODO(james): Figure out a better pattern for dependencies. It's nice that we know how to pick up
// an oscillator by its devices::Facility value, but we need a better way to designate specific
// indices of a devices::Facility for specific tasks.
template <typename DeviceRegistry, typename AccumulatedDevices, auto CONFIG>
class Stm32L4WatchdogAccessor {
 private:
  static constexpr size_t LSI_OSCILLATOR_INDEX{1};
  static constexpr devices::DeviceId LSI_OSCILLATOR_ID{devices::Facility::OSCILLATOR_FACILITY,
                                                       LSI_OSCILLATOR_INDEX};
  Stm32L4Watchdog watchdog_{
      devices::get_device<DeviceRegistry, AccumulatedDevices, LSI_OSCILLATOR_ID>(*this)};

 public:
  [[nodiscard]] WatchdogDevice& get() noexcept { return watchdog_; }
  [[nodiscard]] auto& watchdog0() noexcept { return get(); }
};

}  // namespace tvsc::hal2::watchdog
