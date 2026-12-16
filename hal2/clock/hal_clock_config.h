#pragma once

#include "hal2/clock/clock.h"
#include "hal2/clock/hal_clock.h"
#include "hal2/devices/device.h"
#include "hal2/devices/device_registry.h"

namespace tvsc::hal2::clock {

struct HalClockConfiguration final {
  SleepStrategy sleep_strategy{SleepStrategy::SLEEP};
};

template <typename DeviceRegistry, typename AccumulatedDevices, size_t INDEX,
          HalClockConfiguration CONFIG>
  requires(INDEX == 0)
class HalClockAccessor {
 private:
  static constexpr size_t LPTIM_INDEX{1};

  HalClock<CONFIG.sleep_strategy> clock_{
      devices::get_device<DeviceRegistry, AccumulatedDevices,
                          {devices::Facility::SYSTICK_FACILITY, 0}>(*this),
      devices::get_device<DeviceRegistry, AccumulatedDevices, {devices::Facility::RCC_FACILITY, 0}>(
          *this),
      devices::get_device<DeviceRegistry, AccumulatedDevices,
                          {devices::Facility::TIMER_FACILITY, LPTIM_INDEX}>(*this)};

 public:
  [[nodiscard]] Clock& get() noexcept { return clock_; }
  [[nodiscard]] auto& clock0() noexcept { return get(); }
  [[nodiscard]] auto& steady_clock() noexcept { return get(); }
};

}  // namespace tvsc::hal2::clock
