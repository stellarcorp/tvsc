#pragma once

#include <cstddef>
#include <cstdint>

#include "hal2/devices/device.h"
#include "hal2/rcc/oscillator.h"
#include "hal2/rcc/rcc.h"

extern "C" {

/**
 * These symbols are usually required by the ARM CMSIS code. They are typically defined in a file
 * named system_<device>.c. We declare them here so that they can be used in our code as well; if
 * we're paying for them, we're using them.
 *
 * It's not clear what is required of these symbols or why they are left to user code to implement
 * and manage. I suspect they were originally intended to be hooks to allow for configurability,
 * like the main() function, but instead, they became requirements of the interface. With that
 * mindset, these functions should be assumed to be the most minimal implementation that makes the
 * CPU work, and all other functionality should be available via other abstractions.
 *
 * The best documentation I can find about these symbols is
 * https://arm-software.github.io/CMSIS_6/latest/Core/group__system__init__gr.html
 *
 * Currently, the implementation being used is from ST Micro.
 */

/*
 * SystemCoreClock is a global variable required by the ARM CMSIS and STM32 HAL. It contains the
 * core clock value in ticks per second.
 *
 * For more information, see
 * https://arm-software.github.io/CMSIS_5/Core/html/group__system__init__gr.html#gaa3cd3e43291e81e795d642b79b6088e6
 */
extern uint32_t SystemCoreClock;
}

namespace tvsc::hal2::rcc {

struct Stm32L4ClockConfiguration final {
  bool valid{true};
};
constexpr bool validate_clock_configuration(const Stm32L4ClockConfiguration& config) noexcept {
  return config.valid;
}

static constexpr Stm32L4ClockConfiguration MAX_SPEED_CONFIGURATION{};
static constexpr Stm32L4ClockConfiguration MIN_SPEED_CONFIGURATION{};
static constexpr Stm32L4ClockConfiguration ENERGY_EFFICIENT_CONFIGURATION{};

/**
 * Class to manage the reset and clock circuitry (RCC) on the Nucleo L452RE board and other boards
 * based on the STM32L4xx series of CPUs.
 */
class Stm32L4Rcc final : public Rcc {
 private:
  Stm32L4ClockConfiguration clock_configuration_;

  void sync_registers() noexcept;

 public:
  explicit Stm32L4Rcc(const Stm32L4ClockConfiguration& clock_configuration) noexcept
      : clock_configuration_(clock_configuration) {
    sync_registers();
  }
  Stm32L4Rcc() noexcept /*: Stm32L4Rcc(ENERGY_EFFICIENT_CONFIGURATION)*/ {
    set_core_clock_to_energy_efficient_speed();
  }

  void set_core_clock_to_max_speed() noexcept override;
  void set_core_clock_to_min_speed() noexcept override;
  void set_core_clock_to_energy_efficient_speed() noexcept override;

  /**
   * Before entering sleep or stop mode, be sure to configure appropriate interrupts. Otherwise, you
   * may need to halt the processor via a debugging tool or perform a reset to regain control.
   */
  void enter_sleep_mode() noexcept override;
  void enter_stop_mode() noexcept override;

  uint32_t clock_speed(ClockDomain domain) const noexcept override;
};

class Stm32L4LsiOscillator final : public Oscillator {
 private:
  void enable() noexcept override;
  void disable() noexcept override;
  void connect(devices::Facility facility, size_t index) noexcept override;
};

/**
 * Manage the oscillator for USB, RNG, and other functions that require a precise, (relatively) high
 * speed oscillator.
 *
 * In the STM32L4xx series, this oscillator can only be used as the clock for USB and RNG. It cannot
 * be used as a generic SYSCLK or drive any other devices. This limitation makes it ideal for
 * clocking those two devices. We do not need to disturb the SYSCLK or the clocks of other
 * devices.
 *
 * This oscillator is likely specific to STM32 processors, but it's unclear how this functionality
 * could be abstracted better at this time. Somehow, we would need to include the notion of multiple
 * oscillators, model which oscillators can provide clock signals for which sets of devices, and
 * manage routing those oscillators dynamically. Rather than tackle this problem, we have punted on
 * it completely and simply named this oscillator as it is named in the STM32 MCU documentation.
 */
class Stm32L4Hsi48Oscillator final : public Oscillator {
 private:
  void enable() noexcept override;
  void disable() noexcept override;
  void connect(devices::Facility facility, size_t index) noexcept override;
};

}  // namespace tvsc::hal2::rcc
