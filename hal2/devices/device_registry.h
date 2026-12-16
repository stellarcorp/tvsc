/**
 * Compile-time device registration and configuration, dependency merging, validation, and registry
 * layout.
 *
 * Board and Available Device Definitions:
 * A Board type defines the catalog of hardware devices available on the target system through
 * its nested devices<FACILITY, INDEX> template. Each device definition provides the configuration
 * type, DeviceId, dependencies, as well as the type of the accessor for that device, and a method
 * update_vector_table() to enroll ISRs into the interrupt vector table. Board definitions serve
 * as the static set of candidate device definitions. Devices are then configured and added to the
 * active system via a DeviceRegistryBuilder.
 *
 * Adding Devices and Configurations via DeviceRegistryBuilder:
 * DeviceRegistryBuilder<Board, Accumulator> accumulates ConfiguredDevice<Definition, CONFIG>
 * types at compile time using TypeAccumulator. Each ConfiguredDevice pairs a device definition type
 * with a concrete configuration value.
 *
 *   Calling add<DEVICE_ID, CONFIG>():
 *     1. Resolves the device definition.
 *     2. Checks that no device with that DEVICE_ID is already present in the Builder. Each DeviceId
 *        (Facility, index pair) device definition must be unique in the system. If a conflicting
 *        device was already added (explicitly or as a dependency), adding that conflicting device
 *        earlier in the builder chain is required.
 *     3. Add the dependencies of that device as specified in its DeviceDefinition, if they were not
 *        previously added.
 *     4. Each add() returns a new DeviceRegistryBuilder<Board, NextAccumulator> containing the
 *        devices as an accumulated list of types.
 *
 * Before finalizing the DeviceRegistry, each device and its configuration are checked for
 * validity. The Builder also calls the update_vector_table() method on each device definition in
 * order to populate the interrupt vector table across configured devices at compile-time.
 *
 * Inheritance for Storage and Access in DeviceRegistry:
 *   DeviceRegistry<Board, ConfiguredDevices...> inherits publicly from each configured device's
 *   accessor base class:
 *     ConfiguredDevices::template accessor<DeviceRegistry<Board, ConfiguredDevices...>, Board>...
 *
 * The device accessors are folded directly into the DeviceRegistry object layout via inheritance.
 * Each base subobject carries the state / interface that the device's accessor defines. In some
 * circumstances, empty accessors can provide an interface without requiring any space in the
 * DeviceRegistry object layout.
 *
 * To retrieve a device or its accessor:
 *     - accessor_type<DEVICE_ID> resolves the accessor type based on the DEVICE_ID.
 *     - as_accessor<DEVICE_ID>() casts the DeviceRegistry instance to the accessor type for that
 *         device.
 *     - get_device<DEVICE_ID>() accesses the actual device through the accessor.
 */
#pragma once

#include <algorithm>
#include <concepts>
#include <ranges>
#include <type_traits>

#include "hal2/devices/device.h"
#include "hal2/devices/device_definitions.h"
#include "hal2/devices/type_accumulator.h"
#include "hal2/devices/vector_table.h"

namespace tvsc::hal2::devices {

/**
 * ConfiguredDevice combines a device definition with a specific configuration instance.
 */
template <typename Definition, auto CONFIG = typename Definition::configuration{}>
struct ConfiguredDevice final {
  using definition = Definition;
  static constexpr auto config{CONFIG};

  template <typename DeviceRegistry, typename AccumulatedDevices>
  using accessor =
      typename definition::template accessor<CONFIG, DeviceRegistry, AccumulatedDevices>;

  static constexpr DeviceId id() noexcept { return definition::id(); }

  /**
   * Function to check validity of this device as it will be configured.
   */
  // TODO(james): Return something besides just a bool to provide a more informative message to the
  // user. Include the DeviceId and perhaps an actual error message from the validation function.
  [[nodiscard]] static constexpr bool is_valid() noexcept {
    return definition::template is_valid<CONFIG>();
  }

  template <size_t NUM_ISRS>
  static constexpr void update_vector_table(VectorTable<NUM_ISRS>& table) noexcept {
    definition::template update_vector_table<NUM_ISRS>(table, CONFIG);
  }
};

template <DeviceId DEVICE_ID>
struct MatchesDeviceId {
  template <typename CandidateConfiguredDevice>
  struct Predicate : std::bool_constant<CandidateConfiguredDevice::id() == DEVICE_ID> {};
};

template <typename CurrentAccumulator, typename CandidateConfiguredDevice>
struct DeviceIdNotInAccumulator {
  static constexpr bool value = not CurrentAccumulator::template has_match<
      MatchesDeviceId<CandidateConfiguredDevice::id()>::template Predicate>;
};

template <typename DeviceRegistry, typename AccumulatedDevices, DeviceId DEVICE>
using device_accessor_type =
    typename AccumulatedDevices::template Match<MatchesDeviceId<DEVICE>::template Predicate>::
        template accessor<DeviceRegistry, AccumulatedDevices>;

template <typename DeviceRegistry, typename AccumulatedDevices, DeviceId DEVICE>
[[nodiscard]] static constexpr auto& get_device(auto& registry) noexcept {
  using accessor = device_accessor_type<DeviceRegistry, AccumulatedDevices, DEVICE>;
  return static_cast<accessor&>(static_cast<DeviceRegistry&>(registry)).get();
}

template <typename Definition>
struct ConstructDefaultConfiguredDeviceType final {
  using type = ConfiguredDevice<Definition>;
};

template <typename Board>
struct FromBoard final {
  template <auto ID>
  struct GetDeviceDefinition final {
    using type = typename Board::template devices<ID>;
  };
};

template <typename AccumulatedDevices>
class DeviceRegistry;

template <typename... ConfiguredDevices>
class DeviceRegistry<TypeAccumulator<ConfiguredDevices...>> final
    : public ConfiguredDevices::template accessor<
          DeviceRegistry<TypeAccumulator<ConfiguredDevices...>>,
          TypeAccumulator<ConfiguredDevices...>>... {
 public:
  using AccumulatedDevices = TypeAccumulator<ConfiguredDevices...>;

 private:
  template <typename, typename>
  friend class DeviceRegistryBuilder;

  constexpr DeviceRegistry() noexcept = default;

 public:
  // Note: attempting to use these in the construction of the parent accessors will NOT work. When
  // those parent classes are being instantiated, this class is incomplete and attempting to
  // reference even static members like the accessor_type is ill-defined. When referring to a
  // sibling accessor type, these parent accessors should use device_accessor_type directly. See the
  // tests for examples.
  template <DeviceId DEVICE>
  using accessor_type = device_accessor_type<DeviceRegistry, AccumulatedDevices, DEVICE>;

  template <DeviceId DEVICE>
  [[nodiscard]] constexpr auto& as_accessor() noexcept {
    return static_cast<accessor_type<DEVICE>&>(*this);
  }

  template <DeviceId DEVICE>
  [[nodiscard]] constexpr auto& get_device() noexcept {
    return as_accessor<DEVICE>().get();
  }
};

// TODO(james): Extract Board as a concept and rephrase the first type parameter below to
// "Board Board".
template <typename Board, typename Accumulator = TypeAccumulator<>>
class DeviceRegistryBuilder final {
 private:
  using AccumulatedDevices = Accumulator;

  static constexpr size_t MAX_TRANSITIVE_DEPENDENCIES{1024};
  template <size_t CAPACITY = MAX_TRANSITIVE_DEPENDENCIES>
  struct DependencyBuffer final {
    std::array<DeviceId, CAPACITY> identifiers{};
    size_t count{0};

    constexpr bool contains(DeviceId identifier) const noexcept {
      for (size_t index = 0; index < count; ++index) {
        if (identifiers[index] == identifier) {
          return true;
        }
      }
      return false;
    }

    constexpr void append_unique(DeviceId identifier) noexcept {
      if (not contains(identifier)) {
        identifiers[count++] = identifier;
      }
    }
  };
  template <auto DIRECT_DEPENDENCIES, size_t INDEX, size_t CAPACITY>
  static consteval void collect_dependency_list(DependencyBuffer<CAPACITY>& buffer) noexcept {
    if constexpr (INDEX < std::tuple_size_v<decltype(DIRECT_DEPENDENCIES)>) {
      constexpr DeviceId dependency_identifier = std::get<INDEX>(DIRECT_DEPENDENCIES);
      using DependencyDefinition = typename Board::template devices<dependency_identifier.facility,
                                                                    dependency_identifier.index>;
      constexpr typename DependencyDefinition::configuration default_configuration{};

      collect_transitive_dependencies<DependencyDefinition, default_configuration>(buffer);
      buffer.append_unique(dependency_identifier);
      collect_dependency_list<DIRECT_DEPENDENCIES, INDEX + 1>(buffer);
    }
  }

  template <typename TargetDefinition, auto CONFIGURATION, size_t CAPACITY>
  static consteval void collect_transitive_dependencies(
      DependencyBuffer<CAPACITY>& buffer) noexcept {
    constexpr auto direct_dependencies = TargetDefinition::dependencies(CONFIGURATION);
    collect_dependency_list<direct_dependencies, 0>(buffer);
  }

  template <typename TargetDefinition, auto CONFIGURATION>
  [[nodiscard]] static consteval size_t count_transitive_dependencies() noexcept {
    DependencyBuffer<> buffer{};
    collect_transitive_dependencies<TargetDefinition, CONFIGURATION>(buffer);
    return buffer.count;
  }

  template <typename TargetDefinition, auto CONFIGURATION, size_t RESULT_SIZE>
  [[nodiscard]] static consteval std::array<DeviceId, RESULT_SIZE>
  build_transitive_dependencies_array() noexcept {
    DependencyBuffer<> full_buffer{};
    collect_transitive_dependencies<TargetDefinition, CONFIGURATION>(full_buffer);

    std::array<DeviceId, RESULT_SIZE> result{};
    for (size_t index = 0; index < RESULT_SIZE; ++index) {
      result[index] = full_buffer.identifiers[index];
    }
    return result;
  }

  template <typename TargetDefinition, auto CONFIGURATION>
  [[nodiscard]] static consteval auto compute_transitive_dependencies() noexcept {
    constexpr size_t unique_count =
        count_transitive_dependencies<TargetDefinition, CONFIGURATION>();
    return build_transitive_dependencies_array<TargetDefinition, CONFIGURATION, unique_count>();
  }

 public:
  constexpr DeviceRegistryBuilder() noexcept = default;

  template <Facility FACILITY, size_t INDEX,
            typename Board::template devices<FACILITY, INDEX>::configuration CONFIG = {}>
  [[nodiscard]] consteval auto add() noexcept {
    using CurrentDeviceDefinition = typename Board::template devices<FACILITY, INDEX>;
    /*
    static_assert(ValidDeviceDefinition<CurrentDeviceDefinition, Board>,
                  "Invalid device definition");
    */

    static_assert(
        not Accumulator::template has_match<
            MatchesDeviceId<CurrentDeviceDefinition::id()>::template Predicate>,
        "This device definition has already been added to the system. Each device definition "
        "(Facility and index pair) must be unique in the system. Either this device was "
        "explicitly "
        "added previously, or it was brought in earlier as a dependency by another device. If "
        "the "
        "latter, adding this device definition earlier in the system builder calls will resolve "
        "this issue, but you should double-check the configuration of this device.");

    constexpr auto deps{compute_transitive_dependencies<CurrentDeviceDefinition, CONFIG>()};

    using AccumulatedDependencies = typename decltype(  //
        [&deps]<size_t... INDICES>(std::index_sequence<INDICES...>) consteval {
          return std::type_identity<
              TypeAccumulator<ConfiguredDevice<typename Board::template devices<
                  std::get<INDICES>(deps).facility, std::get<INDICES>(deps).index>>...>>{};
        }(std::make_index_sequence<std::tuple_size_v<decltype(deps)>>{})  //
        )::type;

    using AccumulatorWithDependencies =
        typename Accumulator::template JoinIf<DeviceIdNotInAccumulator, AccumulatedDependencies>;

    using CurrentConfiguredDevice = ConfiguredDevice<CurrentDeviceDefinition, CONFIG>;
    using NextAccumulator =
        typename AccumulatorWithDependencies::template Append<CurrentConfiguredDevice>;

    return DeviceRegistryBuilder<Board, NextAccumulator>{};
  }

  /**
   * Helper method to allow the addition of devices directly by DeviceId, rather the Facility and
   * index components.
   */
  template <DeviceId DEVICE_ID, typename Board::template devices<
                                    DEVICE_ID.facility, DEVICE_ID.index>::configuration CONFIG = {}>
  [[nodiscard]] consteval auto add() noexcept {
    return add<DEVICE_ID.facility, DEVICE_ID.index, CONFIG>();
  }

  template <size_t NUM_ISRS = 127>
  [[nodiscard]] consteval auto create_vector_table() const noexcept {
    VectorTable<NUM_ISRS> vector_table{};
    Accumulator::for_each([&vector_table]<typename ConfiguredDevice>() constexpr noexcept {
      ConfiguredDevice::template update_vector_table<NUM_ISRS>(vector_table);
      // TypeAccumulator::for_each() requires a return value as it builds a tuple of the return
      // values. We don't care about the return value, so we just return some innocuous value.
      return 0;
    });
    return vector_table;
  }

  [[nodiscard]] static constexpr bool is_valid() noexcept {
    constexpr auto validity{Accumulator::for_each([]<typename Device>() constexpr noexcept {  //
      return Device::is_valid();
    })};
    return std::apply([](auto... valid) constexpr noexcept { return (valid and ...); }, validity);
  }

  constexpr auto registry() const noexcept {
    static_assert(is_valid(), "Invalid device configuration parameters.");
    return DeviceRegistry<Accumulator>{};
  }
};

}  // namespace tvsc::hal2::devices
