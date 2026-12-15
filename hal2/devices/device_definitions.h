#pragma once

#include <cstddef>

#include "hal2/devices/device.h"
#include "hal2/devices/device_accessors.h"
#include "hal2/devices/vector_table.h"

namespace tvsc::hal2::devices {

// TODO(james): Add constraint to restrict the DeviceRegistry type parameter to the DeviceRegistry
// type from a DeviceRegistryBuilder.
template <typename DeviceRegistry, typename Board, DeviceId Id>
using accessor_type = typename Board::template devices<Id.facility, Id.index>::template accessor<
    DeviceRegistry, Board,
    typename Board::template devices<Id.facility, Id.index>::configuration{}>;

// TODO(james): Add constraint to restrict the DeviceRegistry type parameter to the DeviceRegistry
// type from a DeviceRegistryBuilder.
template <DeviceId ID, typename DeviceRegistry>
[[nodiscard]] constexpr auto& get_device(auto& system) noexcept {
  return static_cast<DeviceRegistry&>(system).template get_device<ID>();
}

// TODO(james): Add constraint to restrict the DeviceRegistry type parameter to the DeviceRegistry
// type from a DeviceRegistryBuilder.
template <DeviceId ID, typename DeviceRegistry>
[[nodiscard]] constexpr auto& get_accessor(auto& system) noexcept {
  return static_cast<DeviceRegistry&>(system).template as_accessor<ID>();
}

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

template <typename Definition, typename Board>
concept ValidDeviceDefinition =
    requires(const typename Definition::configuration& configuration, VectorTable<8>& table) {
      typename Definition::configuration;
      requires std::is_default_constructible_v<typename Definition::configuration>;

      { Definition::id() } -> std::convertible_to<DeviceId>;
      { Definition::dependencies(configuration) };

      requires requires {
        {
          Definition::template is_valid<typename Definition::configuration{}>()
        } -> std::convertible_to<bool>;
      };

      requires requires {
        typename Definition::template accessor<typename Definition::configuration{}, Board>;
      };

      Definition::template update_vector_table<8>(table, configuration);
    };

}  // namespace tvsc::hal2::devices
