#pragma once

#include "hal2/adc/adc.h"
#include "hal2/adc/stm32l4_adc.h"
#include "hal2/devices/device.h"
#include "hal2/devices/device_accessors.h"
#include "hal2/devices/device_definitions.h"
#include "hal2/devices/device_registry.h"

namespace tvsc::hal2::adc {

template <size_t INDEX>
concept ValidAdcIndex = (INDEX < Stm32L4Adc::NUM_ADCS);

template <typename DeviceRegistry, typename AccumulatedDevices, size_t INDEX,
          size_t DMA_CONTROLLER_INDEX, uint8_t CHANNEL_INDEX>
class Stm32L4AdcAccessor;

template <typename DeviceRegistry, typename AccumulatedDevices,
          size_t DMA_CONTROLLER_INDEX, uint8_t CHANNEL_INDEX>
  requires ValidAdcIndex<0>
class Stm32L4AdcAccessor<DeviceRegistry, AccumulatedDevices, 0, DMA_CONTROLLER_INDEX,
                         CHANNEL_INDEX> {
 private:
  static constexpr devices::DeviceId DMA_CONTROLLER_ID{devices::Facility::DMA_FACILITY,
                                                       DMA_CONTROLLER_INDEX};
  Stm32L4Adc adc_{
      0,
      devices::get_device<DeviceRegistry, AccumulatedDevices, DMA_CONTROLLER_ID>(*this),
      CHANNEL_INDEX};

 public:
  [[nodiscard]] AdcDevice& get() noexcept { return adc_; }
  [[nodiscard]] auto& adc0() noexcept { return get(); }
};

template <typename DeviceRegistry, typename AccumulatedDevices,
          size_t DMA_CONTROLLER_INDEX, uint8_t CHANNEL_INDEX>
  requires ValidAdcIndex<1>
class Stm32L4AdcAccessor<DeviceRegistry, AccumulatedDevices, 1, DMA_CONTROLLER_INDEX,
                         CHANNEL_INDEX> {
 private:
  static constexpr devices::DeviceId DMA_CONTROLLER_ID{devices::Facility::DMA_FACILITY,
                                                       DMA_CONTROLLER_INDEX};
  Stm32L4Adc adc_{
      1,
      devices::get_device<DeviceRegistry, AccumulatedDevices, DMA_CONTROLLER_ID>(*this),
      CHANNEL_INDEX};

 public:
  [[nodiscard]] AdcDevice& get() noexcept { return adc_; }
  [[nodiscard]] auto& adc1() noexcept { return get(); }
};

}  // namespace tvsc::hal2::adc
