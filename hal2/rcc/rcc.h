#pragma once

#include <cstdint>

namespace tvsc::hal2::rcc {

using ClockDomain = uint8_t;

/**
 * Interface to manage the reset and clock circuitry (RCC) as well as run/sleep/stop modes.
 */
class Rcc {
 public:
  virtual ~Rcc() = default;

  virtual void set_core_clock_to_min_speed() noexcept = 0;
  virtual void set_core_clock_to_max_speed() noexcept = 0;
  virtual void set_core_clock_to_energy_efficient_speed() noexcept = 0;

  // Note: be sure to configure an interrupt mechanism before calling these methods. They do not
  // return until an interrupt fires.
  virtual void enter_sleep_mode() noexcept = 0;
  virtual void enter_stop_mode() noexcept = 0;

  // Lookup or compute the clock speed for the supported ClockDomains of this system. The meaning of
  // the ClockDomain parameter is platform-specific.
  virtual uint32_t clock_speed(ClockDomain domain) const noexcept = 0;
};

}  // namespace tvsc::hal2::rcc
