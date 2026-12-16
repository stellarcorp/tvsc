#pragma once

#include "hal2/devices/device.h"
#include "hal2/devices/device_registry.h"
#include "hal2/timer/stm32l4_lptim_timer.h"
#include "hal2/timer/timer.h"

namespace tvsc::hal2::timer {

// The index part of the device id for the LSI oscillator.
// TODO(james): Figure out a better pattern for dependencies. It's nice that we know how to pick up
// an oscillator by its devices::Facility value, but we need a better way to designate specific
// indices of a devices::Facility for specific tasks.
// TODO(james): Determine what value this should have if both LP timers are in use.
static constexpr size_t LSI_OSCILLATOR_INDEX{1};

template <typename DeviceRegistry, typename AccumulatedDevices, size_t INDEX>
class Stm32L4LowPowerTimerAccessor;

template <typename DeviceRegistry, typename AccumulatedDevices>
class Stm32L4LowPowerTimerAccessor<DeviceRegistry, AccumulatedDevices, 0> {
 private:
  static constexpr devices::DeviceId lsi_id{devices::Facility::OSCILLATOR_FACILITY,
                                            LSI_OSCILLATOR_INDEX};

  Stm32L4Lptim timer_{
      0, devices::get_device<DeviceRegistry, AccumulatedDevices, lsi_id>(*this)};

 public:
  [[nodiscard]] TimerDevice& get() noexcept { return timer_; }
  [[nodiscard]] TimerDevice& lp_timer() noexcept { return get(); }
  [[nodiscard]] TimerDevice& timer0() noexcept { return get(); }
  [[nodiscard]] TimerDevice& lp_timer0() noexcept { return get(); }
};

template <typename DeviceRegistry, typename AccumulatedDevices>
class Stm32L4LowPowerTimerAccessor<DeviceRegistry, AccumulatedDevices, 1> {
 private:
  static constexpr devices::DeviceId lsi_id{devices::Facility::OSCILLATOR_FACILITY,
                                            LSI_OSCILLATOR_INDEX};

  Stm32L4Lptim timer_{
      1, devices::get_device<DeviceRegistry, AccumulatedDevices, lsi_id>(*this)};

 public:
  [[nodiscard]] TimerDevice& get() noexcept { return timer_; }
  [[nodiscard]] TimerDevice& timer1() noexcept { return get(); }
  [[nodiscard]] TimerDevice& lp_timer1() noexcept { return get(); }
};

}  // namespace tvsc::hal2::timer
