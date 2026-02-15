#include "MetadataService.h"
#include "../config/config.h"

MetadataService::MetadataService()
    : phaseTransitionCounter(0) {
    // Empty initialization - metadata map starts empty
}

void MetadataService::setMetadata(const String& key, const String& value) {
    metadata[key] = value;
}

void MetadataService::setMetadata(const String& key, int value) {
    metadata[key] = String(value);
}

void MetadataService::setMetadata(const String& key, float value) {
    metadata[key] = String(value, 3);  // 3 decimal places to match DataTracker
}

void MetadataService::setMetadata(const String& key, unsigned long value) {
    metadata[key] = String(value);
}

void MetadataService::addPhaseTransition(uint32_t timestamp, const String& oldPhase,
                                       const String& newPhase, uint32_t sampleIndex, const String& reason) {
    // Create phase transition in app-compatible format
    // Key: "transition_X_to_Y"
    // Value: "sample:N,time:T,type:reason"
    String transitionKey = "transition_" + oldPhase + "_to_" + newPhase;
    String transitionValue = "sample:" + String(sampleIndex) +
                           ",time:" + String(timestamp) +
                           ",type:" + reason;

    // Store complete formatted line in list to preserve insertion order
    String line = "# " + transitionKey + ": " + transitionValue;
    phaseTransitions.push_back(line);
    phaseTransitionCounter++;
}

void MetadataService::exportMetadata(std::function<void(const String&)> outputCallback) {
    setMetadata("device_id", DEVICE_ID);
    setMetadata("firmware_version", FIRMWARE_VERSION);
    setMetadata("hardware_version", HARDWARE_VERSION);

    // Export regular metadata first (sorted alphabetically by map)
    for (const auto& pair : metadata) {
        String line = "# " + pair.first + ": " + pair.second;
        outputCallback(line);
    }

    // Export phase transitions in insertion order (chronological)
    for (const auto& line : phaseTransitions) {
        outputCallback(line);
    }
}

void MetadataService::clear() {
    metadata.clear();
    phaseTransitions.clear();
    phaseTransitionCounter = 0;
}

size_t MetadataService::getMetadataCount() {
    return metadata.size();
}