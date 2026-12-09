#include <chrono>
#include <cstdint>

#include "base/enums.h"
#include "base/initializer.h"
#include "hal2/board/board.h"
#include "hal2/board_identification/board_ids.h"
#include "hal2/devices/device.h"
#include "hal2/devices/device_registry.h"
#include "hal2/gpio/gpio.h"
#include "platforms/linker_sections.h"

using namespace std::chrono_literals;
using namespace tvsc;
using namespace tvsc::hal2;
using namespace tvsc::hal2::board_identification;
using namespace tvsc::hal2::devices;

DEBUG_VAR BoardId board_id{};

static constexpr gpio::PinRef BOARD_ID_POWER_PIN{
    board::Board::devices<Facility::BOARD_IDENTIFICATION_FACILITY, 0>::BOARD_ID_POWER_PIN};
static constexpr gpio::PinRef BOARD_ID_SENSE_PIN{
    board::Board::devices<Facility::BOARD_IDENTIFICATION_FACILITY, 0>::BOARD_ID_SENSE_PIN};

static_assert(
    BOARD_ID_POWER_PIN.port == BOARD_ID_SENSE_PIN.port,
    "If the BOARD_ID_SENSE and _POWER pins are on different GPIO banks (different "
    "ports), the device registry will need to be updated. For simplicity, the current "
    "structure assumes they are on the same port. As a consequence the port for the "
    "_SENSE pin is NOT added directly to the device_registry_builder. Note that "
    "DeviceRegistryBuilder defensively prevents the same device from being added twice in order to "
    "enforce that each device gets configured exactly once and to ensure that each device's "
    "dependencies are configured before the device that depends on them.");

static constexpr auto device_registry_builder{
    DeviceRegistryBuilder<board::Board>{}
        .add<gpio::gpio_bank_id<BOARD_ID_POWER_PIN>()>()
        .add<Facility::ADC_FACILITY, 0>()
        .add<Facility::CLOCK_FACILITY, 0, {.sleep_strategy = clock::SleepStrategy::STOP}>()
        .add<Facility::LED_FACILITY, 0>()};

INTERRUPT_VECTOR_TABLE static constexpr auto interrupt_vector_table{
    device_registry_builder.create_vector_table()};

int main(int argc, char* argv[]) {
  tvsc::initialize(&argc, &argv);
  auto device_registry{device_registry_builder.registry()};
  auto& clock{device_registry.steady_clock()};
  auto led{device_registry.debug_led().access()};
  auto adc{device_registry.adc0().access()};

  // Since devices for individual pins are not allocated on the device_registry, we must keep the
  // devices here on the stack.
  auto power_pin_device{gpio::get_pin_device<BOARD_ID_POWER_PIN>(device_registry)};
  auto sense_pin_device{gpio::get_pin_device<BOARD_ID_SENSE_PIN>(device_registry)};
  auto power_pin{power_pin_device.access()};
  auto sense_pin{sense_pin_device.access()};
  power_pin.set_pin_mode(gpio::PinMode::OUTPUT_PUSH_PULL, gpio::PinSpeed::LOW);
  sense_pin.set_pin_mode(gpio::PinMode::ANALOG);

  led.set_pin_mode(gpio::PinMode::OUTPUT_PUSH_PULL, gpio::PinSpeed::LOW);
  led.off();

  uint32_t iteration_count{};
  while (true) {
    static constexpr uint32_t CALIBRATION_FREQUENCY{1024};
    if (iteration_count++ % CALIBRATION_FREQUENCY == 0) {
      adc.calibrate_single_ended_input();
    }

    {
      power_pin.on();
      auto measured_value = adc.measure_value(BOARD_ID_SENSE_PIN);
      power_pin.off();
      board_id = determine_board_id(measured_value);
    }

    if (board_id == cast_to_underlying_type(CanonicalBoardIds::UNKNOWN)) {
      for (int i = 0; i < 10; ++i) {
        led.on();
        clock.sleep(50ms);
        led.off();
        clock.sleep(100ms);
      }
    } else {
      for (int i = 0; i < 3; ++i) {
        led.on();
        clock.sleep(50ms);
        led.off();
        clock.sleep(950ms);
      }
    }
    led.off();
    clock.sleep(2s);
  }

  return 0;
}
