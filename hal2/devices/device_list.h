#pragma once

#include "hal2/devices/type_accumulator.h"

namespace tvsc::hal2::devices {

template <DeviceId DEVICE, auto CONFIG>
struct ConfiguredDeviceId final {
  static constexpr DeviceId device{DEVICE};
  static constexpr auto config{CONFIG};
};

template <typename Board, typename AccumulatedDevices = TypeAccumulator<>>
class DeviceList final {
 public:
  template <DeviceId DEVICE_ID, typename Board::template devices<
                                    DEVICE_ID.facility, DEVICE_ID.index>::configuration CONFIG = {}>
  [[nodiscard]] consteval auto add() noexcept {
    using DefinitionType = Board::devices<DEVICE_ID.facility, DEVICE_ID.index>;

    using DeviceType = ConfiguredDeviceId<DEVICE_ID, CONFIG>;
    using NextAccumulatedDevices = AccumulatedDevices::template AppendUnique<DeviceType>;
    return DeviceList<Board, NextAccumulatedDevices>{};
  }
};

}  // namespace tvsc::hal2::devices
