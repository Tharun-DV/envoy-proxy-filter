#include <memory>
#include <string>

#include "envoy/http/filter.h"

#include "source/common/http/header_map_impl.h"

#include "test/mocks/http/mocks.h"

#include "redis-ratelimit-example/redis_ratelimit.h"

#include "gmock/gmock.h"
#include "gtest/gtest.h"

using testing::_;
using testing::NiceMock;
using testing::Return;

namespace Envoy {
namespace Http {

class RedisRateLimitFilterTest : public testing::Test {
public:
  RedisRateLimitFilterTest() {
    auto proto_config = ratelimit::FilterConfig();
    proto_config.set_key_prefix("test_prefix");
    proto_config.set_limit(2);
    proto_config.set_window_seconds(60);

    config_ = std::make_shared<RedisRateLimitFilterConfig>(proto_config);
    filter_ = std::make_unique<RedisRateLimitFilter>(config_);
    filter_->setDecoderFilterCallbacks(callbacks_);
  }

  void SetUp() override {
    // Mock the downstream address
    auto address = std::make_shared<Network::Address::Ipv4Instance>("127.0.0.1", 12345);
    stream_info_.downstream_connection_info_provider_->setRemoteAddress(address);
    ON_CALL(callbacks_, streamInfo()).WillByDefault(testing::ReturnRef(stream_info_));
  }

  RedisRateLimitFilterConfigSharedPtr config_;
  NiceMock<MockStreamDecoderFilterCallbacks> callbacks_;
  std::unique_ptr<RedisRateLimitFilter> filter_;
  NiceMock<StreamInfo::MockStreamInfo> stream_info_;
};

TEST_F(RedisRateLimitFilterTest, UnderLimit) {
  Http::TestRequestHeaderMapImpl headers{{":method", "GET"}, {":path", "/"}};

  // First request should pass
  EXPECT_EQ(FilterHeadersStatus::Continue, filter_->decodeHeaders(headers, true));
}

TEST_F(RedisRateLimitFilterTest, AtLimit) {
  Http::TestRequestHeaderMapImpl headers{{":method", "GET"}, {":path", "/"}};

  // First request should pass
  EXPECT_EQ(FilterHeadersStatus::Continue, filter_->decodeHeaders(headers, true));

  // Second request should pass (limit is 2)
  auto filter2 = std::make_unique<RedisRateLimitFilter>(config_);
  filter2->setDecoderFilterCallbacks(callbacks_);
  EXPECT_EQ(FilterHeadersStatus::Continue, filter2->decodeHeaders(headers, true));
}

TEST_F(RedisRateLimitFilterTest, OverLimit) {
  Http::TestRequestHeaderMapImpl headers{{":method", "GET"}, {":path", "/"}};

  // First request should pass
  EXPECT_EQ(FilterHeadersStatus::Continue, filter_->decodeHeaders(headers, true));

  // Second request should pass (limit is 2)
  auto filter2 = std::make_unique<RedisRateLimitFilter>(config_);
  filter2->setDecoderFilterCallbacks(callbacks_);
  EXPECT_EQ(FilterHeadersStatus::Continue, filter2->decodeHeaders(headers, true));

  // Third request should be rate limited
  auto filter3 = std::make_unique<RedisRateLimitFilter>(config_);
  filter3->setDecoderFilterCallbacks(callbacks_);
  EXPECT_CALL(callbacks_, sendLocalReply(Http::Code::TooManyRequests, _, _, _, _));
  EXPECT_EQ(FilterHeadersStatus::StopIteration, filter3->decodeHeaders(headers, true));
}

} // namespace Http
} // namespace Envoy
