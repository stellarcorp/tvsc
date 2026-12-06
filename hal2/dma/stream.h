#pragma once

#include <cstddef>

namespace tvsc::hal2::dma {

struct StreamCallback final {
  using CallbackFn = void (*)(void* context) noexcept;

  CallbackFn callback{nullptr};
  void* context{nullptr};
};

}  // namespace tvsc::hal2::dma
