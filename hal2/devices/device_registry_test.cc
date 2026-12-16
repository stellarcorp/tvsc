#include "hal2/devices/device_registry.h"

#include "gtest/gtest.h"
#include "hal2/devices/device.h"
#include "hal2/devices/device_definitions.h"
#include "hal2/devices/vector_table.h"

extern "C" {
// These are required by vector_table.h. They are automatically defined in embedded systems via the
// linker script and the startup assembly.
void Reset_Handler() {
  // Do nothing.
}

char _estack[] = "End of stack.";
}

namespace tvsc::hal2::devices {

// Simple non-templated hardware devices for testing.
struct CoreClockController final {
  int frequency_megahertz{80};
};

struct SecondaryClockController final {
  CoreClockController* core_clock{};
  int frequency_megahertz{80};
};

struct SerialPort final {
  int baud_rate{115200};
  int last_byte{0};
};

struct WatchdogTimer final {
  int timeout_milliseconds{1000};
};

struct RfReceiver final {
  SerialPort* bus{};
  SecondaryClockController* bus_clock{};
  size_t queue_size{1};
};

// Two distinct configuration types for two devices, plus an empty
// configuration type for the third device.
struct ClockConfiguration final {
  int frequency_megahertz{80};
  bool enable_external_oscillator{true};

  constexpr bool operator==(const ClockConfiguration&) const = default;
};

struct SerialConfiguration final {
  int baud_rate{115200};
  int parity_mode{0};

  constexpr bool operator==(const SerialConfiguration&) const = default;
};

struct EmptyConfiguration final {
  constexpr bool operator==(const EmptyConfiguration&) const = default;
};

static constexpr DeviceId CORE_CLOCK_ID{Facility::RCC_FACILITY, 0};
static constexpr DeviceId SECONDARY_CLOCK_ID{Facility::RCC_FACILITY, 1};
static constexpr DeviceId TIMER_ID{Facility::TIMER_FACILITY, 0};
static constexpr DeviceId USART0_ID{Facility::USART_FACILITY, 0};
static constexpr DeviceId USART1_ID{Facility::USART_FACILITY, 1};
static constexpr DeviceId RF_RECEIVER_ID{Facility::RF_RECEIVER_FACILITY, 0};

// Three accessor templates taking non-type configuration and registry type.
// WatchdogTimer ignores its configuration value.
template <size_t INDEX, ClockConfiguration CONFIGURATION, typename DeviceRegistry,
          typename AccumulatedConfiguredDevices>
class ClockControllerAccessor;

template <typename DeviceRegistry, typename AccumulatedConfiguredDevices>
class ClockControllerAccessor<0, ClockConfiguration{}, DeviceRegistry,
                              AccumulatedConfiguredDevices> {
 public:
  constexpr ClockControllerAccessor() noexcept : controller_{} {}

  [[nodiscard]] constexpr auto& get() noexcept { return controller_; }
  [[nodiscard]] constexpr const auto& get() const noexcept { return controller_; }

 private:
  CoreClockController controller_;
};

template <ClockConfiguration CONFIGURATION, typename DeviceRegistry,
          typename AccumulatedConfiguredDevices>
class ClockControllerAccessor<1, CONFIGURATION, DeviceRegistry, AccumulatedConfiguredDevices> {
 private:
  using CoreClockAccessorType =
      device_accessor_type<DeviceRegistry, AccumulatedConfiguredDevices, CORE_CLOCK_ID>;

 public:
  constexpr ClockControllerAccessor() noexcept
      : controller_{&static_cast<CoreClockAccessorType&>(static_cast<DeviceRegistry&>(*this)).get(),
                    CONFIGURATION.frequency_megahertz} {}

  [[nodiscard]] constexpr auto& get() noexcept { return controller_; }
  [[nodiscard]] constexpr const auto& get() const noexcept { return controller_; }

 private:
  SecondaryClockController controller_;
};

template <size_t INDEX, SerialConfiguration CONFIGURATION, typename DeviceRegistry,
          typename AccumulatedConfiguredDevices>
class SerialPortAccessor {
 public:
  constexpr SerialPortAccessor() noexcept
      : serial_port_{CONFIGURATION.baud_rate, CONFIGURATION.parity_mode} {}

  [[nodiscard]] constexpr auto& get() noexcept { return serial_port_; }
  [[nodiscard]] constexpr const auto& get() const noexcept { return serial_port_; }

 private:
  SerialPort serial_port_;
};

template <auto IGNORED_CONFIGURATION, typename DeviceRegistry,
          typename AccumulatedConfiguredDevices>
class WatchdogTimerAccessor {
 public:
  constexpr WatchdogTimerAccessor() noexcept = default;

  [[nodiscard]] constexpr auto& get() noexcept { return watchdog_timer_; }
  [[nodiscard]] constexpr const auto& get() const noexcept { return watchdog_timer_; }

 private:
  WatchdogTimer watchdog_timer_;
};

template <auto IGNORED_CONFIGURATION, typename DeviceRegistry,
          typename AccumulatedConfiguredDevices>
class RfReceiverAccessor {
 private:
  using SerialBusAccessor =
      device_accessor_type<DeviceRegistry, AccumulatedConfiguredDevices, USART1_ID>;

  using BusClockAccessor =
      device_accessor_type<DeviceRegistry, AccumulatedConfiguredDevices, SECONDARY_CLOCK_ID>;
  /**
   * Note that attempting to use DeviceRegistry::accessor_type as below will not work. The
   * DeviceRegistry type is incomplete at the point BusClockAccessor is evaluated.
   *
   * using BusClockAccessor = typename DeviceRegistry::template accessor_type<SECONDARY_CLOCK_ID>;
   */

 public:
  constexpr RfReceiverAccessor() noexcept
      : transceiver_(&static_cast<SerialBusAccessor&>(static_cast<DeviceRegistry&>(*this)).get(),
                     &static_cast<BusClockAccessor&>(static_cast<DeviceRegistry&>(*this)).get()) {}

  [[nodiscard]] constexpr auto& get() noexcept { return transceiver_; }
  [[nodiscard]] constexpr const auto& get() const noexcept { return transceiver_; }

 private:
  RfReceiver transceiver_;
};

template <Facility FACILITY, size_t INDEX>
struct DeviceDefinition;

// 1. Primary clock controller (no dependencies).
template <>
struct DeviceDefinition<Facility::RCC_FACILITY, 0> final {
  using configuration = ClockConfiguration;

  static constexpr DeviceId id() noexcept { return CORE_CLOCK_ID; }

  template <configuration CONFIGURATION>
  static constexpr bool is_valid() noexcept {
    return CONFIGURATION.frequency_megahertz > 0 and CONFIGURATION.frequency_megahertz <= 480;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    return std::array<DeviceId, 0>{};
  }

  template <configuration CONFIGURATION, typename DeviceRegistry,
            typename AccumulatedConfiguredDevices>
  using accessor = ClockControllerAccessor<id().index, CONFIGURATION, DeviceRegistry,
                                           AccumulatedConfiguredDevices>;

  template <size_t NUMBER_OF_INTERRUPTS>
  static constexpr void update_vector_table(VectorTable<NUMBER_OF_INTERRUPTS>&,
                                            const configuration&) noexcept {}
};

// 2. Secondary clock controller
template <>
struct DeviceDefinition<Facility::RCC_FACILITY, 1> final {
  using configuration = ClockConfiguration;

  static constexpr DeviceId id() noexcept { return SECONDARY_CLOCK_ID; }

  template <configuration CONFIGURATION>
  static constexpr bool is_valid() noexcept {
    return CONFIGURATION.frequency_megahertz > 0 and CONFIGURATION.frequency_megahertz <= 240;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    return std::array<DeviceId, 1>{CORE_CLOCK_ID};
  }

  template <configuration CONFIGURATION, typename DeviceRegistry,
            typename AccumulatedConfiguredDevices>
  using accessor = ClockControllerAccessor<id().index, CONFIGURATION, DeviceRegistry,
                                           AccumulatedConfiguredDevices>;

  template <size_t NUMBER_OF_INTERRUPTS>
  static constexpr void update_vector_table(VectorTable<NUMBER_OF_INTERRUPTS>&,
                                            const configuration&) noexcept {}
};

// 3. First serial port
template <>
struct DeviceDefinition<Facility::USART_FACILITY, 0> final {
  using configuration = SerialConfiguration;

  static constexpr DeviceId id() noexcept { return USART0_ID; }

  template <configuration CONFIGURATION>
  static constexpr bool is_valid() noexcept {
    return CONFIGURATION.baud_rate > 0 and CONFIGURATION.baud_rate <= 921600;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    return std::array<DeviceId, 1>{CORE_CLOCK_ID};
  }

  template <configuration CONFIGURATION, typename DeviceRegistry,
            typename AccumulatedConfiguredDevices>
  using accessor =
      SerialPortAccessor<id().index, CONFIGURATION, DeviceRegistry, AccumulatedConfiguredDevices>;

  template <size_t NUMBER_OF_INTERRUPTS>
  static constexpr void update_vector_table(VectorTable<NUMBER_OF_INTERRUPTS>& table,
                                            const configuration&) noexcept {
    if constexpr (NUMBER_OF_INTERRUPTS > 1) {
      table.register_handler(1, []() noexcept {});
    }
  }
};

// 4. Second serial port
template <>
struct DeviceDefinition<Facility::USART_FACILITY, 1> final {
  using configuration = SerialConfiguration;

  static constexpr DeviceId id() noexcept { return USART1_ID; }

  template <configuration CONFIGURATION>
  static constexpr bool is_valid() noexcept {
    return CONFIGURATION.baud_rate > 0 and CONFIGURATION.baud_rate <= 115200;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    return std::array<DeviceId, 2>{
        SECONDARY_CLOCK_ID,
        TIMER_ID,
    };
  }

  template <configuration CONFIGURATION, typename DeviceRegistry,
            typename AccumulatedConfiguredDevices>
  using accessor =
      SerialPortAccessor<id().index, CONFIGURATION, DeviceRegistry, AccumulatedConfiguredDevices>;

  template <size_t NUMBER_OF_INTERRUPTS>
  static constexpr void update_vector_table(VectorTable<NUMBER_OF_INTERRUPTS>& table,
                                            const configuration&) noexcept {
    if constexpr (NUMBER_OF_INTERRUPTS > 2) {
      table.register_handler(2, []() noexcept {});
    }
  }
};

// 5. Watchdog timer (empty configuration type; no dependencies).
template <>
struct DeviceDefinition<Facility::TIMER_FACILITY, 0> final {
  using configuration = EmptyConfiguration;

  static constexpr DeviceId id() noexcept { return TIMER_ID; }

  template <configuration>
  static constexpr bool is_valid() noexcept {
    return true;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    return std::array<DeviceId, 0>{};
  }

  template <configuration CONFIGURATION, typename DeviceRegistry,
            typename AccumulatedConfiguredDevices>
  using accessor =
      WatchdogTimerAccessor<CONFIGURATION, DeviceRegistry, AccumulatedConfiguredDevices>;

  template <size_t NUMBER_OF_INTERRUPTS>
  static constexpr void update_vector_table(VectorTable<NUMBER_OF_INTERRUPTS>& table,
                                            const configuration&) noexcept {
    if constexpr (NUMBER_OF_INTERRUPTS > 3) {
      table.register_handler(3, []() noexcept {});
    }
  }
};
template <>
struct DeviceDefinition<Facility::RF_RECEIVER_FACILITY, 0> final {
  using configuration = EmptyConfiguration;

  static constexpr DeviceId id() noexcept { return RF_RECEIVER_ID; }

  template <configuration>
  static constexpr bool is_valid() noexcept {
    return true;
  }

  static constexpr auto dependencies(const configuration&) noexcept {
    return std::array{USART1_ID};
  }

  template <configuration CONFIGURATION, typename DeviceRegistry,
            typename AccumulatedConfiguredDevices>
  using accessor = RfReceiverAccessor<CONFIGURATION, DeviceRegistry, AccumulatedConfiguredDevices>;

  template <size_t NUMBER_OF_INTERRUPTS>
  static constexpr void update_vector_table(VectorTable<NUMBER_OF_INTERRUPTS>& table,
                                            const configuration&) noexcept {
    if constexpr (NUMBER_OF_INTERRUPTS > 4) {
      table.register_handler(4, []() noexcept {});
    }
  }
};

struct TestBoard final {
  template <Facility FACILITY, size_t INDEX>
  using devices = DeviceDefinition<FACILITY, INDEX>;
};

/*
TEST(DeviceRegistryTest, DeviceDefinitionsSatisfyValidDeviceDefinitionConcept) {
  static_assert(ValidDeviceDefinition<DeviceDefinition<Facility::RCC_FACILITY, 0>, TestBoard>);
  static_assert(ValidDeviceDefinition<DeviceDefinition<Facility::RCC_FACILITY, 1>, TestBoard>);
  static_assert(ValidDeviceDefinition<DeviceDefinition<Facility::USART_FACILITY, 0>, TestBoard>);
  static_assert(ValidDeviceDefinition<DeviceDefinition<Facility::USART_FACILITY, 1>, TestBoard>);
  static_assert(ValidDeviceDefinition<DeviceDefinition<Facility::TIMER_FACILITY, 0>, TestBoard>);
  static_assert(
      ValidDeviceDefinition<DeviceDefinition<Facility::RF_RECEIVER_FACILITY, 0>, TestBoard>);
}
*/

TEST(DeviceRegistryTest, BuildsRegistryAndAccessesConfiguredDevices) {
  static constexpr ClockConfiguration secondary_clock_configuration{
      .frequency_megahertz = 160,
      .enable_external_oscillator = true,
  };
  static constexpr SerialConfiguration serial_configuration{
      .baud_rate = 9600,
      .parity_mode = 1,
  };

  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}                             //
                                      .add<CORE_CLOCK_ID>()                                      //
                                      .add<SECONDARY_CLOCK_ID, secondary_clock_configuration>()  //
                                      .add<USART0_ID, serial_configuration>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  auto& clock = registry.get_device<CORE_CLOCK_ID>();
  auto& secondary_clock = registry.get_device<SECONDARY_CLOCK_ID>();
  auto& serial = registry.get_device<USART0_ID>();

  EXPECT_EQ(clock.frequency_megahertz, 80);
  EXPECT_EQ(secondary_clock.frequency_megahertz, 160);
  EXPECT_EQ(serial.baud_rate, 9600);
}

TEST(DeviceRegistryTest, ResolvesDirectDependenciesAutomatically) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}  //
                                      .add<CORE_CLOCK_ID>()           //
                                      .add<USART1_ID>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  auto& primary_clock = registry.get_device<CORE_CLOCK_ID>();
  auto& secondary_clock = registry.get_device<SECONDARY_CLOCK_ID>();
  auto& watchdog = registry.get_device<TIMER_ID>();
  auto& serial_one = registry.get_device<USART1_ID>();

  EXPECT_EQ(primary_clock.frequency_megahertz, 80);
  EXPECT_EQ(secondary_clock.frequency_megahertz, 80);
  EXPECT_EQ(watchdog.timeout_milliseconds, 1000);
  EXPECT_EQ(serial_one.baud_rate, 115200);
}

TEST(DeviceRegistryTest, ResolvesTransitiveDependenciesAutomatically) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}  //
                                      .add<USART1_ID>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  auto& primary_clock = registry.get_device<CORE_CLOCK_ID>();
  auto& secondary_clock = registry.get_device<SECONDARY_CLOCK_ID>();
  auto& watchdog = registry.get_device<TIMER_ID>();
  auto& serial_one = registry.get_device<USART1_ID>();

  EXPECT_EQ(primary_clock.frequency_megahertz, 80);
  EXPECT_EQ(secondary_clock.frequency_megahertz, 80);
  EXPECT_EQ(watchdog.timeout_milliseconds, 1000);
  EXPECT_EQ(serial_one.baud_rate, 115200);
}

template <typename Accumulator, DeviceId DEVICE_ID>
consteval size_t count_device_id() noexcept {
  constexpr auto matches = Accumulator::for_each([]<typename CandidateDevice>() constexpr noexcept {
    return static_cast<size_t>(CandidateDevice::id() == DEVICE_ID);
  });
  return std::apply([](auto... counts) constexpr noexcept { return (counts + ... + size_t{0}); },
                    matches);
}

TEST(DeviceRegistryTest, RegistryIncludesOneParentAccessorPerDeviceId) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}  //
                                      .add<USART1_ID>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  using RegistryType = decltype(registry);
  using Accumulated = typename RegistryType::AccumulatedDevices;

  Accumulated::for_each([]<typename CurrentDevice>() constexpr noexcept {
    static_assert(count_device_id<Accumulated, CurrentDevice::id()>() == 1);
    return 0;
  });
}

TEST(DeviceRegistryTest,
     RegistryIncludesOneParentAccessorPerDeviceIdWithConfiguredTransitiveDependencies) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}  //
                                      .add<SECONDARY_CLOCK_ID, {.frequency_megahertz = 10}>()
                                      .add<RF_RECEIVER_ID>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  using RegistryType = decltype(registry);
  using Accumulated = typename RegistryType::AccumulatedDevices;

  Accumulated::for_each([]<typename CurrentDevice>() constexpr noexcept {
    static_assert(count_device_id<Accumulated, CurrentDevice::id()>() == 1);
    return 0;
  });
}

TEST(DeviceRegistryTest, DetectsExistingDirectDependenciesWithConfigurations) {
  static constexpr int SECONDARY_CLOCK_FREQUENCY_MHZ{16};
  static constexpr auto builder =
      DeviceRegistryBuilder<TestBoard>{}                                                      //
          .add<SECONDARY_CLOCK_ID, {.frequency_megahertz = SECONDARY_CLOCK_FREQUENCY_MHZ}>()  //
          .add<USART1_ID>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  auto& primary_clock = registry.get_device<CORE_CLOCK_ID>();
  auto& secondary_clock = registry.get_device<SECONDARY_CLOCK_ID>();
  auto& watchdog = registry.get_device<TIMER_ID>();
  auto& serial_one = registry.get_device<USART1_ID>();

  EXPECT_EQ(secondary_clock.frequency_megahertz, SECONDARY_CLOCK_FREQUENCY_MHZ);
  EXPECT_EQ(primary_clock.frequency_megahertz, 80);
  EXPECT_EQ(watchdog.timeout_milliseconds, 1000);
  EXPECT_EQ(serial_one.baud_rate, 115200);
}

TEST(DeviceRegistryTest, DetectsExistingTransitiveDependenciesWithConfigurations) {
  static constexpr int CLOCK_FREQUENCY_MHZ{16};
  static constexpr auto builder =
      DeviceRegistryBuilder<TestBoard>{}                                            //
          .add<SECONDARY_CLOCK_ID, {.frequency_megahertz = CLOCK_FREQUENCY_MHZ}>()  //
          .add<RF_RECEIVER_ID>();

  static_assert(builder.is_valid());

  static constinit auto registry = builder.registry();
  auto& primary_clock = registry.get_device<CORE_CLOCK_ID>();
  auto& secondary_clock = registry.get_device<SECONDARY_CLOCK_ID>();
  auto& serial_one = registry.get_device<USART1_ID>();
  auto& rf_receiver = registry.get_device<RF_RECEIVER_ID>();

  EXPECT_EQ(primary_clock.frequency_megahertz, 80);
  EXPECT_EQ(secondary_clock.frequency_megahertz, CLOCK_FREQUENCY_MHZ);
  EXPECT_EQ(serial_one.baud_rate, 115200);
  EXPECT_EQ(rf_receiver.queue_size, 1);
  EXPECT_EQ(rf_receiver.bus_clock->frequency_megahertz, CLOCK_FREQUENCY_MHZ);
}

TEST(DeviceRegistryTest, RejectsInvalidDeviceConfiguration) {
  static constexpr ClockConfiguration invalid_clock_configuration{
      .frequency_megahertz = -1,
      .enable_external_oscillator = false,
  };

  static constexpr auto builder =
      DeviceRegistryBuilder<TestBoard>{}.add<SECONDARY_CLOCK_ID, invalid_clock_configuration>();

  static_assert(not builder.is_valid());
}

TEST(DeviceRegistryTest, CreatesVectorTableFromConfiguredDevicesEmpty) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}.add<SECONDARY_CLOCK_ID>();

  static constexpr size_t interrupt_count = 8;
  static constexpr auto vector_table = builder.create_vector_table<interrupt_count>();
  EXPECT_EQ(vector_table.size(), interrupt_count);
  EXPECT_EQ(vector_table.count_non_default_isrs(), 0 /* None add an ISR. */);
}

TEST(DeviceRegistryTest, CreatesVectorTableFromConfiguredDevicesFirst) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}.add<USART1_ID>();

  static constexpr size_t interrupt_count = 8;
  static constexpr auto vector_table = builder.create_vector_table<interrupt_count>();
  EXPECT_EQ(vector_table.size(), interrupt_count);
  EXPECT_EQ(vector_table.count_non_default_isrs(),
            2 /* One for each of the DeviceDefinitions that adds an ISR. */);
}

TEST(DeviceRegistryTest, CreatesVectorTableFromConfiguredDevicesSecond) {
  static constexpr auto builder = DeviceRegistryBuilder<TestBoard>{}.add<RF_RECEIVER_ID>();

  static constexpr size_t interrupt_count = 8;
  static constexpr auto vector_table = builder.create_vector_table<interrupt_count>();
  EXPECT_EQ(vector_table.size(), interrupt_count);
  EXPECT_EQ(vector_table.count_non_default_isrs(),
            3 /* One for each of the DeviceDefinitions that adds an ISR. */);
}

}  // namespace tvsc::hal2::devices
