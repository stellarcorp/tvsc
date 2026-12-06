load("//third_party:dev_environment_deps.bzl", "load_dev_environment_dependencies")
load("//third_party:source_deps.bzl", "load_source_dependencies")
load("//third_party:toolchains.bzl", "load_toolchains")

def load_dependencies():
    load_toolchains()
    load_dev_environment_dependencies()
    load_source_dependencies()
