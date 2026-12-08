def register_all_toolchains():
    native.register_toolchains(
        "//toolchain/stm32l4:stm32l4xx-armv7e-mf_none_toolchain",
    )
