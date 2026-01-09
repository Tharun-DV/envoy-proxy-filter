load(
    "@envoy//bazel:envoy_build_system.bzl",
    "envoy_cc_binary",
    "envoy_cc_library",
    "envoy_cc_test",
)
load("@envoy_api//bazel:api_build_system.bzl", "api_proto_package")

package(default_visibility = ["//visibility:public"])

envoy_cc_binary(
    name = "envoy",
    repository = "@envoy",
    deps = [
        ":redis_ratelimit_config",
        "@envoy//source/exe:envoy_main_entry_lib",
    ],
)

api_proto_package()

envoy_cc_library(
    name = "redis_ratelimit_lib",
    srcs = ["redis_ratelimit.cc"],
    hdrs = ["redis_ratelimit.h"],
    repository = "@envoy",
    deps = [
        ":pkg_cc_proto",
        "@envoy//source/extensions/filters/http/common:pass_through_filter_lib",
    ],
)

envoy_cc_library(
    name = "redis_ratelimit_config",
    srcs = ["redis_ratelimit_config.cc"],
    repository = "@envoy",
    deps = [
        ":redis_ratelimit_lib",
        "@envoy//envoy/server:filter_config_interface",
    ],
)

envoy_cc_test(
    name = "redis_ratelimit_test",
    srcs = ["redis_ratelimit_test.cc"],
    repository = "@envoy",
    deps = [
        ":redis_ratelimit_lib",
        "@envoy//test/mocks/http:http_mocks",
    ],
)
