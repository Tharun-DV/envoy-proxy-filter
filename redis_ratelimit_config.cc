#include <string>

#include "envoy/registry/registry.h"
#include "envoy/server/filter_config.h"

#include "redis-ratelimit-example/redis_ratelimit.pb.h"
#include "redis-ratelimit-example/redis_ratelimit.pb.validate.h"
#include "redis_ratelimit.h"

namespace Envoy {
namespace Server {
namespace Configuration {

class RedisRateLimitFilterConfigFactory : public NamedHttpFilterConfigFactory {
public:
  Http::FilterFactoryCb createFilterFactoryFromProto(const Protobuf::Message& proto_config,
                                                     const std::string&,
                                                     FactoryContext& context) override {

    return createFilter(Envoy::MessageUtil::downcastAndValidate<const ratelimit::FilterConfig&>(
                            proto_config, context.messageValidationVisitor()),
                        context);
  }

  ProtobufTypes::MessagePtr createEmptyConfigProto() override {
    return ProtobufTypes::MessagePtr{new ratelimit::FilterConfig()};
  }

  std::string name() const override { return "redis_ratelimit"; }

private:
  Http::FilterFactoryCb createFilter(const ratelimit::FilterConfig& proto_config, FactoryContext&) {
    Http::RedisRateLimitFilterConfigSharedPtr config =
        std::make_shared<Http::RedisRateLimitFilterConfig>(
            Http::RedisRateLimitFilterConfig(proto_config));

    return [config](Http::FilterChainFactoryCallbacks& callbacks) -> void {
      auto filter = new Http::RedisRateLimitFilter(config);
      callbacks.addStreamDecoderFilter(Http::StreamDecoderFilterSharedPtr{filter});
    };
  }
};

static Registry::RegisterFactory<RedisRateLimitFilterConfigFactory, NamedHttpFilterConfigFactory>
    register_;

} // namespace Configuration
} // namespace Server
} // namespace Envoy
