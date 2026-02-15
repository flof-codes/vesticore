#ifndef ICONFIG_H
#define ICONFIG_H

#include <ArduinoJson.h>

/**
 * Interface for configuration structs.
 *
 * All config types should implement:
 * - isValid(): Validate configuration values
 * - parseFromJson(): Deserialize from JSON
 * - serializeToJson(): Serialize to JSON
 *
 * This interface documents the expected contract for configs but
 * does NOT enforce static factory methods (parseFromJson can modify
 * the instance in-place rather than returning a new one).
 */
class IConfig {
public:
    /**
     * Validate configuration parameters
     * @return true if all parameters are within valid ranges
     */
    virtual bool isValid() const = 0;

    /**
     * Parse configuration from JSON
     * @param json JSON object containing configuration
     * @return true if parsing succeeded and config is valid
     */
    virtual bool parseFromJson(const JsonObjectConst& json) = 0;

    /**
     * Serialize configuration to JSON
     * @param json JSON object to write into
     */
    virtual void serializeToJson(JsonObject& json) const = 0;

    virtual ~IConfig() = default;
};

#endif // ICONFIG_H
