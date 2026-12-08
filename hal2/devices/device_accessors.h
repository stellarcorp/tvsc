#pragma once

#include <cstddef>
#include <type_traits>

#include "hal2/devices/device.h"

namespace tvsc::hal2::devices {

template <Facility F, size_t INDEX, typename T>
struct has_matching_accessor_name : std::false_type {};

template <typename T, DeviceId ID>
concept ValidDeviceAccessor =  //
    requires(T t) {
      { t.get() };
    } and                                                            //
    has_matching_accessor_name<ID.facility, ID.index, T>::value and  //
    true;

// Rules to enforce the naming conventions for each facility.
template <typename T>
struct has_matching_accessor_name<Facility::RCC_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.rcc() };
  };
};

/**
 * The primary oscillator for the system.
 *
 * On STM32 MCUs, this is usually the HSI (High-Speed Internal), MSI (Multi-Speed Internal), or HSE
 * (High-Speed External) oscillator.
 */
template <typename T>
struct has_matching_accessor_name<Facility::OSCILLATOR_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.oscillator0() };
    { t.primary_oscillator() };
  };
};

/**
 * This oscillator is contrived to be used during sleep and stop modes. In many architectures where
 * the watchdog uses a separate oscillator, this would be the one to use for the watchdog as well.
 *
 * On STM32 MCUs, this is the LSI (Low-Speed Internal) or LSE (Low-Speed External).
 */
template <typename T>
struct has_matching_accessor_name<Facility::OSCILLATOR_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.oscillator1() };
    { t.low_power_oscillator() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::OSCILLATOR_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.oscillator2() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::OSCILLATOR_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.oscillator3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::SYSTICK_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.systick() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::RNG_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.random_device() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio0() };
    { t.gpio_a() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio1() };
    { t.gpio_b() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio2() };
    { t.gpio_c() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio3() };
    { t.gpio_d() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 4, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio4() };
    { t.gpio_e() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 5, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio5() };
    { t.gpio_f() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 6, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio6() };
    { t.gpio_g() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::GPIO_FACILITY, 7, T> {
  static constexpr bool value = requires(T t) {
    { t.gpio7() };
    { t.gpio_h() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.lp_timer() };
    { t.lp_timer0() };
    { t.timer0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.lp_timer1() };
    { t.timer1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.timer2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.timer3() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 4, T> {
  static constexpr bool value = requires(T t) {
    { t.timer4() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 5, T> {
  static constexpr bool value = requires(T t) {
    { t.timer5() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 6, T> {
  static constexpr bool value = requires(T t) {
    { t.timer6() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::TIMER_FACILITY, 7, T> {
  static constexpr bool value = requires(T t) {
    { t.timer7() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::CLOCK_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.steady_clock() };
    { t.clock0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::CLOCK_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.clock1() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::WATCHDOG_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.watchdog0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::WATCHDOG_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.watchdog1() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::DMA_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.dma0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::DMA_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.dma1() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::ADC_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.adc0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::ADC_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.adc1() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::DAC_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.dac0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::DAC_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.dac1() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::I2C_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.i2c0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::I2C_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.i2c1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::I2C_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.i2c2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::I2C_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.i2c3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::SPI_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.spi0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::SPI_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.spi1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::SPI_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.spi2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::SPI_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.spi3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::CAN_BUS_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.can_bus0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::CAN_BUS_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.can_bus1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::CAN_BUS_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.can_bus2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::CAN_BUS_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.can_bus3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::LED_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.debug_led() };
    { t.led0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::LED_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.led1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::LED_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.led2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::LED_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.led3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::PROGRAMMER_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.programmer0() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::BOARD_IDENTIFICATION_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.board_id() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::IMU_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.imu0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::IMU_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.imu1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::IMU_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.imu2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::IMU_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.imu3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::POWER_MONITOR_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.power_monitor0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::POWER_MONITOR_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.power_monitor1() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::POWER_MONITOR_FACILITY, 2, T> {
  static constexpr bool value = requires(T t) {
    { t.power_monitor2() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::POWER_MONITOR_FACILITY, 3, T> {
  static constexpr bool value = requires(T t) {
    { t.power_monitor3() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::RF_RECEIVER_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.rf_receiver0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::RF_RECEIVER_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.rf_receiver1() };
  };
};

template <typename T>
struct has_matching_accessor_name<Facility::RF_TRANSMITTER_FACILITY, 0, T> {
  static constexpr bool value = requires(T t) {
    { t.rf_transmitter0() };
  };
};
template <typename T>
struct has_matching_accessor_name<Facility::RF_TRANSMITTER_FACILITY, 1, T> {
  static constexpr bool value = requires(T t) {
    { t.rf_transmitter1() };
  };
};

}  // namespace tvsc::hal2::devices
