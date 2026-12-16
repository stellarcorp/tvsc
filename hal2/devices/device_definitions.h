#pragma once

#include <cstddef>

#include "hal2/devices/device.h"
#include "hal2/devices/device_accessors.h"
#include "hal2/devices/vector_table.h"

namespace tvsc::hal2::devices {

/**
 * Basic device setup when the device does not have any configuration parameters. Note that
 * the methods below can be overridden in child types.
 */
struct UnconfigurableDevice {
  struct Unconfigurable final {};
  using configuration = Unconfigurable;

  template <configuration CONFIG>
  static constexpr bool is_valid() noexcept {
    return true;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    // Almost every device requires baseline RCC functionality. The most important exception is
    // the RCC device itself.
    return std::array{DeviceId{Facility::RCC_FACILITY, 0}};
  }

  template <size_t NUM_ISRS>
  static constexpr void update_vector_table(VectorTable<NUM_ISRS>&, const configuration&) noexcept {
    // No ISRs required by default.
  }
};

}  // namespace tvsc::hal2::devices
