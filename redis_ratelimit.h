#pragma once

#include <string>
#include <unordered_map>
#include <mutex>
#include <chrono>

#include "source/extensions/filters/http/common/pass_through_filter.h"

#include "redis-ratelimit-example/redis_ratelimit.pb.h"

namespace Envoy {
namespace Http {

// Simple in-memory rate limit bucket
struct RateLimitBucket {
  uint32_t count{0};
  std::chrono::steady_clock::time_point window_start;
};

class RedisRateLimitFilterConfig {
public:
  RedisRateLimitFilterConfig(const ratelimit::FilterConfig& proto_config);

  const std::string& keyPrefix() const { return key_prefix_; }
  uint32_t limit() const { return limit_; }
  uint32_t windowSeconds() const { return window_seconds_; }

private:
  const std::string key_prefix_;
  const uint32_t limit_;
  const uint32_t window_seconds_;
};

using RedisRateLimitFilterConfigSharedPtr = std::shared_ptr<RedisRateLimitFilterConfig>;

class RedisRateLimitFilter : public PassThroughDecoderFilter {
public:
  RedisRateLimitFilter(RedisRateLimitFilterConfigSharedPtr config);
  ~RedisRateLimitFilter() override;

  // Http::StreamFilterBase
  void onDestroy() override;

  // Http::StreamDecoderFilter
  FilterHeadersStatus decodeHeaders(RequestHeaderMap&, bool) override;
  void setDecoderFilterCallbacks(StreamDecoderFilterCallbacks&) override;

private:
  const RedisRateLimitFilterConfigSharedPtr config_;
  StreamDecoderFilterCallbacks* decoder_callbacks_{};

  // Simple in-memory rate limit storage (thread-safe)
  static std::mutex rate_limit_mutex_;
  static std::unordered_map<std::string, RateLimitBucket> rate_limit_buckets_;

  bool isRateLimited(const std::string& key);
  void sendRateLimitResponse();
};

} // namespace Http
} // namespace Envoy
