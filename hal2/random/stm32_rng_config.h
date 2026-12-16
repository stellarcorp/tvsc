#pragma once

#include "hal2/devices/device.h"
#include "hal2/devices/device_registry.h"
#include "hal2/random/rng.h"
#include "hal2/random/stm32_rng.h"
#include "hal2/rcc/stm32l4_rcc_config.h"

namespace tvsc::hal2::random {

static constexpr size_t HSI48_OSCILLATOR_INDEX{2};

template <typename DeviceRegistry, typename AccumulatedDevices>
class Stm32RngAccessor {
 private:
  static constexpr devices::DeviceId hsi48_id{devices::Facility::OSCILLATOR_FACILITY,
                                              HSI48_OSCILLATOR_INDEX};

  Stm32Rng rng_{devices::get_device<DeviceRegistry, AccumulatedDevices, hsi48_id>(*this)};

 public:
  [[nodiscard]] RngDevice<uint32_t>& get() noexcept { return rng_; }
  [[nodiscard]] auto& random_device() noexcept { return get(); }
};

}  // namespace tvsc::hal2::random
