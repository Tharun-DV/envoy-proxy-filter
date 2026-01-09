#include <string>
#include <vector>

#include "redis_ratelimit.h"

#include "source/common/common/fmt.h"

namespace Envoy {
namespace Http {

// Static member definitions
std::mutex RedisRateLimitFilter::rate_limit_mutex_;
std::unordered_map<std::string, RateLimitBucket> RedisRateLimitFilter::rate_limit_buckets_;

RedisRateLimitFilterConfig::RedisRateLimitFilterConfig(const ratelimit::FilterConfig& proto_config)
    : key_prefix_(proto_config.key_prefix()), limit_(proto_config.limit()),
      window_seconds_(proto_config.window_seconds()) {}

RedisRateLimitFilter::RedisRateLimitFilter(RedisRateLimitFilterConfigSharedPtr config)
    : config_(config) {}

RedisRateLimitFilter::~RedisRateLimitFilter() {}

void RedisRateLimitFilter::onDestroy() {}

void RedisRateLimitFilter::setDecoderFilterCallbacks(StreamDecoderFilterCallbacks& callbacks) {
  decoder_callbacks_ = &callbacks;
}

FilterHeadersStatus RedisRateLimitFilter::decodeHeaders(RequestHeaderMap&, bool) {
  // Use downstream address as the key for simplicity
  std::string ip =
      decoder_callbacks_->streamInfo().downstreamAddressProvider().remoteAddress()->asString();
  std::string key = fmt::format("{}:{}", config_->keyPrefix(), ip);

  if (isRateLimited(key)) {
    sendRateLimitResponse();
    return FilterHeadersStatus::StopIteration;
  }

  return FilterHeadersStatus::Continue;
}

bool RedisRateLimitFilter::isRateLimited(const std::string& key) {
  std::lock_guard<std::mutex> lock(rate_limit_mutex_);

  auto now = std::chrono::steady_clock::now();
  auto window_duration = std::chrono::seconds(config_->windowSeconds());

  auto it = rate_limit_buckets_.find(key);
  if (it == rate_limit_buckets_.end()) {
    // New key, create bucket
    rate_limit_buckets_[key] = RateLimitBucket{1, now};
    return false;
  }

  auto& bucket = it->second;

  // Check if window has expired
  if (now - bucket.window_start >= window_duration) {
    // Reset the bucket
    bucket.count = 1;
    bucket.window_start = now;
    return false;
  }

  // Increment count
  bucket.count++;

  // Check if over limit
  return bucket.count > config_->limit();
}

void RedisRateLimitFilter::sendRateLimitResponse() {
  decoder_callbacks_->sendLocalReply(Http::Code::TooManyRequests,
                                     "Rate limit exceeded. Please try again later.", nullptr,
                                     absl::nullopt, "rate_limit_exceeded");
}

} // namespace Http
} // namespace Envoy
