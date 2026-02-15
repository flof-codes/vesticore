#ifndef ICONFIGSTATE_H
#define ICONFIGSTATE_H

/**
 * Interface for components using "Config IS the State" pattern.
 *
 * - applyConfig(nullptr) = disable component
 * - applyConfig(&config) = enable with copied config
 * - isEnabled() = check if component has valid config
 */
template<typename TConfig>
class IConfigState {
public:
    virtual void applyConfig(const TConfig* config) = 0;
    virtual bool isEnabled() const = 0;
    virtual ~IConfigState() = default;
};

#endif // ICONFIGSTATE_H
