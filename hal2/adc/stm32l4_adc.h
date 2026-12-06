#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <utility>

#include "error/except.h"
#include "hal2/adc/adc.h"
#include "hal2/dma/dma.h"
#include "hal2/dma/stm32l4_dma.h"
#include "hal2/dma/stream.h"
#include "hal2/gpio/gpio.h"
#include "third_party/stm32/stm32.h"
#include "third_party/stm32/stm32_hal.h"

namespace tvsc::hal2::adc {

class Stm32L4Adc final : public AdcDevice {
 public:
  static constexpr size_t NUM_ADCS = []() {
#if defined(ADC3)
    return 3;
#elif defined(ADC2)
    return 2;
#elif defined(ADC1)
    return 1;
#else
    return 0;
#endif
  }();

 private:
  ADC_HandleTypeDef adc_{};
  dma::DmaController* dma_controller_;
  dma::DmaChannel dma_channel_{};
  const uint8_t adc_index_;
  const uint8_t dma_channel_index_;

  static inline std::array<dma::StreamCallback, NUM_ADCS> isr_callback_configurations_{};

  template <size_t INDEX>
    requires(INDEX < NUM_ADCS)
  static void do_callback(ADC_HandleTypeDef*) noexcept {
    if (isr_callback_configurations_[INDEX].callback != nullptr) {
      isr_callback_configurations_[INDEX].callback(isr_callback_configurations_[INDEX].context);
    }
  }

  template <size_t... Indices>
  static consteval std::array<void (*)(ADC_HandleTypeDef*), sizeof...(Indices)>
  build_callbacks_array(std::index_sequence<Indices...>) noexcept {
    return {&do_callback<Indices>...};
  }

  static constexpr std::array<void (*)(ADC_HandleTypeDef*), NUM_ADCS> isr_callbacks_ =
      []() consteval noexcept {
        std::array<void (*)(ADC_HandleTypeDef*), NUM_ADCS> callbacks{};
        [&callbacks]<size_t... Is>(std::index_sequence<Is...>) consteval noexcept {
          ((callbacks[Is] = &do_callback<Is>), ...);
        }(std::make_index_sequence<NUM_ADCS>{});
        return callbacks;
      }();

  void enable() noexcept override;
  void disable() noexcept override;

  void start(const AdcSessionConfiguration&) noexcept override;
  [[nodiscard]] bool is_running() noexcept override;
  void stop() noexcept override;

  [[nodiscard]] uint16_t measure_value(
      gpio::PinRef pin, AdcSessionConfiguration::SampleCycles sample_time =
                            AdcSessionConfiguration::DEFAULT_SAMPLE_CYCLES) noexcept override;

  void calibrate_single_ended_input() noexcept override;
  void calibrate_differential_input() noexcept override;
  [[nodiscard]] uint32_t read_calibration_factor() noexcept override;
  void write_calibration_factor(uint32_t factor) noexcept override;

 public:
  Stm32L4Adc(uint8_t adc_index, dma::DmaController& dma_controller, uint8_t dma_channel_index)
      : dma_controller_(&dma_controller),
        adc_index_(adc_index),
        dma_channel_index_(dma_channel_index) {
    if (adc_index_ == 0) {
      adc_.Instance = ADC1;
#ifdef ADC2
    } else if (adc_index_ == 1) {
      adc_.Instance = ADC2;
#endif
#ifdef ADC3
    } else if (adc_index_ == 2) {
      adc_.Instance = ADC3;
#endif
    } else {
      except<std::logic_error>("Requested adc_index not defined in HAL.");
    }
  }
};

}  // namespace tvsc::hal2::adc
