#pragma once

#include <concepts>
#include <cstddef>

#include "hal2/devices/device.h"
#include "hal2/devices/device_accessors.h"
#include "hal2/devices/type_accumulator.h"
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

template <typename Definition>
concept ValidDeviceDefinition =
    requires(const typename Definition::configuration& config, VectorTable<8>& vector_table) {
      typename Definition::configuration;

      //{ Definition::name() } -> std::convertible_to<const char*>;
      { Definition::id() } -> std::same_as<DeviceId>;

      // Static dependency list for a given configuration.
      { Definition::dependencies(config) };

      // Compile-time configuration validation using default configuration.
      {
        Definition::template is_valid<typename Definition::configuration{}>()
      } -> std::convertible_to<bool>;

      // Accessor alias template parameterized by configuration, an arbitrary registry type, and
      // accumulated device types.
      typename Definition::template accessor<typename Definition::configuration{},
                                             struct SomeRegistry, TypeAccumulator<>>;

      // Vector table update template method.
      Definition::template update_vector_table<8>(vector_table, config);
    } and  //
    true;

}  // namespace tvsc::hal2::devices
