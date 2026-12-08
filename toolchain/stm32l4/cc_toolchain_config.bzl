load("@bazel_tools//tools/build_defs/cc:action_names.bzl", "ACTION_NAMES")
load(
    "@bazel_tools//tools/cpp:cc_toolchain_config_lib.bzl",
    "feature",
    "feature_set",
    "flag_group",
    "flag_set",
    "tool_path",
    "with_feature_set",
)

all_link_actions = [
    ACTION_NAMES.cpp_link_executable,
    ACTION_NAMES.cpp_link_dynamic_library,
    ACTION_NAMES.cpp_link_nodeps_dynamic_library,
]

all_compile_actions = [
    ACTION_NAMES.assemble,
    ACTION_NAMES.c_compile,
    ACTION_NAMES.clif_match,
    ACTION_NAMES.cpp_compile,
    ACTION_NAMES.cpp_header_parsing,
    ACTION_NAMES.cpp_module_codegen,
    ACTION_NAMES.cpp_module_compile,
    ACTION_NAMES.linkstamp_compile,
    ACTION_NAMES.lto_backend,
    ACTION_NAMES.preprocess_assemble,
]

def _impl(ctx):
    tool_paths = [
        tool_path(
            name = "ar",
            path = "wrappers/arm-none-eabi-ar",
        ),
        tool_path(
            name = "cpp",
            path = "wrappers/arm-none-eabi-cpp",
        ),
        tool_path(
            name = "gcc",
            path = "wrappers/arm-none-eabi-gcc",
        ),
        tool_path(
            name = "gcov",
            path = "wrappers/arm-none-eabi-gcov",
        ),
        tool_path(
            name = "ld",
            path = "wrappers/arm-none-eabi-ld",
        ),
        tool_path(
            name = "nm",
            path = "wrappers/arm-none-eabi-nm",
        ),
        tool_path(
            name = "objcopy",
            path = "wrappers/arm-none-eabi-objcopy",
        ),
        tool_path(
            name = "objdump",
            path = "wrappers/arm-none-eabi-objdump",
        ),
        tool_path(
            name = "strip",
            path = "wrappers/arm-none-eabi-strip",
        ),
    ]

    dbg_feature = feature(name = "dbg")
    fastbuild_feature = feature(name = "fastbuild")
    opt_feature = feature(name = "opt")

    shared_library_feature = feature(
        name = "supports_dynamic_linker",
        enabled = False,
    )

    default_compiler_flags = feature(
        name = "default_compiler_flags",
        enabled = True,
        flag_sets = [
            flag_set(
                actions = all_compile_actions,
                flag_groups = [
                    flag_group(
                        flags = [
                            "-mcpu=cortex-m4",
                            "-mfpu=fpv4-sp-d16",
                            "-mfloat-abi=hard",
                            "-mthumb",
                            "-no-canonical-prefixes",
                        ],
                    ),
                ],
            ),
            flag_set(
                actions = [ACTION_NAMES.c_compile, ACTION_NAMES.cpp_compile],
                flag_groups = [
                    flag_group(
                        flags = [
                            "-Wall",
                            "-fstack-usage",
                            "-ffunction-sections",
                            "-fdata-sections",
                            "-ffreestanding",
                        ],
                    ),
                ],
            ),
            # Currently, this flag_set is just a placeholder. It's flags are redundant with those
            # in all_compile_actions, but allows us an easy way to remember how to set up flags for
            # C language files only.
            flag_set(
                actions = [ACTION_NAMES.c_compile],
                flag_groups = [
                    flag_group(
                        flags = [
                            "-std=c17",
                        ],
                    ),
                ],
            ),
            flag_set(
                actions = [ACTION_NAMES.cpp_compile],
                flag_groups = [
                    flag_group(
                        flags = [
                            "-std=c++20",
                            "-fno-exceptions",
                            "-fno-rtti",
                            "-fno-use-cxa-atexit",
                        ],
                    ),
                ],
            ),
        ],
    )

    opt_compiler_flags = feature(
        name = "opt_compiler_flags",
        enabled = True,
        requires = [feature_set(features = ["opt"])],
        flag_sets = [
            flag_set(
                actions = [ACTION_NAMES.c_compile, ACTION_NAMES.cpp_compile],
                flag_groups = [
                    flag_group(
                        flags = [
                            "-Os",
                        ],
                    ),
                ],
            ),
        ],
    )

    fastbuild_compiler_flags = feature(
        name = "fastbuild_compiler_flags",
        enabled = True,
        requires = [feature_set(features = ["fastbuild"])],
        flag_sets = [
            flag_set(
                actions = [ACTION_NAMES.c_compile, ACTION_NAMES.cpp_compile],
                flag_groups = [
                    flag_group(
                        flags = [
                            "-O",
                        ],
                    ),
                ],
            ),
        ],
    )

    dbg_compiler_flags = feature(
        name = "dbg_compiler_flags",
        enabled = True,
        requires = [feature_set(features = ["dbg"])],
        flag_sets = [
            flag_set(
                actions = [ACTION_NAMES.c_compile, ACTION_NAMES.cpp_compile],
                flag_groups = [
                    flag_group(
                        flags = [
                            "-g",
                        ],
                    ),
                ],
            ),
        ],
    )

    toolchain_debug_linker_flags = feature(
        name = "toolchain_debug_linker_flags",
        enabled = False,
        flag_sets = [
            flag_set(
                actions = all_link_actions,
                flag_groups = [
                    flag_group(
                        flags = [
                            "-Wl,--verbose",
                        ],
                    ),
                ],
            ),
        ],
    )

    default_linker_flags = feature(
        name = "default_linker_flags",
        enabled = True,
        flag_sets = [
            flag_set(
                actions = [ACTION_NAMES.cpp_link_executable],
                flag_groups = [
                    flag_group(
                        flags = [
                            # TODO(james): Add -Wl,-Map option to generate the link map for optimization and debugging.
                            "-mcpu=cortex-m4",
                            "-Wl,--gc-sections",
                            "-static",
                            "--specs=nano.specs",
                            "-mfpu=fpv4-sp-d16",
                            "-mfloat-abi=hard",
                            "-mthumb",
                            "-Wl,--start-group",
                            "-lstdc++",
                            "-Wl,--end-group",
                        ],
                    ),
                ],
            ),
        ],
    )

    features = [
        opt_feature,
        fastbuild_feature,
        dbg_feature,
        opt_compiler_flags,
        fastbuild_compiler_flags,
        dbg_compiler_flags,
        shared_library_feature,
        default_compiler_flags,
        default_linker_flags,
        toolchain_debug_linker_flags,
    ]

    return cc_common.create_cc_toolchain_config_info(
        ctx = ctx,
        features = features,
        toolchain_identifier = "stm32l4xx-armv7e-mf-toolchain",
        host_system_name = "local",
        target_system_name = "arm-none-eabi-gcc",
        target_cpu = "armv7e-mf",
        target_libc = "unknown",
        compiler = "arm-none-eabi-gcc",
        abi_version = "unknown",
        abi_libc_version = "unknown",
        tool_paths = tool_paths,
        builtin_sysroot = "external/com_github_tvsc_arm-none-eabi-gcc-11.3.1/tools",
    )

cc_toolchain_config = rule(
    implementation = _impl,
    attrs = {},
    provides = [CcToolchainConfigInfo],
)
