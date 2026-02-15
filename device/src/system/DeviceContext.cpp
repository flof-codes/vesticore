#include "DeviceContext.h"
#include "config.h"
#include "Logger.h"
#include "../commands/CommandParser.h"
#include "../commands/CMD/HelpCommand.h"
#include "../commands/CMD/CalibrationCommand.h"

DeviceContext::DeviceContext()
    : orientationEstimator(SYSTEM_IMU_SAMPLE_RATE_HZ)
    , deadZone(SYSTEM_DATA_TRACKING_RATE_HZ)
    , homePositionManager(SYSTEM_DATA_TRACKING_RATE_HZ, HomeConfig())  // Initialize with default config
    , audioGenerator(new AudioGenerator())  // Must come before jumpLandingDetector per header order
    , dataGateway(new DataGateway())  // Create DataGateway
    , downsamplingService(SYSTEM_IMU_SAMPLE_RATE_HZ, SYSTEM_DATA_TRACKING_RATE_HZ)  // Explicit downsampling
    , tactileFeedback()
    , latencyBuffer(0, SYSTEM_IMU_SAMPLE_RATE_HZ)
    , metronome(audioGenerator)
    , jumpLandingDetector(SYSTEM_DATA_TRACKING_RATE_HZ)  // Declared after metronome in header
    , stabilityTracker(SYSTEM_DATA_TRACKING_RATE_HZ)
    , settingsStorage(new SettingsStorage())
    , rateManager(nullptr)
{
    // Create rate manager
    rateManager = new RateManager(
        &feedbackController,
        &orientationEstimator,
        &downsamplingService
    );

    // Register all rate-configurable components
    // These will be reconfigured whenever rates change
    rateManager->registerComponent(&homePositionManager);
    rateManager->registerComponent(&deadZone);
    rateManager->registerComponent(&jumpLandingDetector);
    rateManager->registerComponent(&stabilityTracker);
    rateManager->registerComponent(&latencyBuffer);
}

DeviceContext::~DeviceContext() {
    if (audioGenerator) {
        delete audioGenerator;
        audioGenerator = nullptr;
    }
    
    if (dataGateway) {
        delete dataGateway;
        dataGateway = nullptr;
    }

    if (settingsStorage) {
        delete settingsStorage;
        settingsStorage = nullptr;
    }

    if (rateManager) {
        delete rateManager;
        rateManager = nullptr;
    }

    if (commandParser) {
        delete commandParser;
        commandParser = nullptr;
    }

}

void DeviceContext::initializeLogger() {
    Logger &logger = Logger::getInstance();
    logger.begin(Logger::OutputMode::SERIAL_ONLY); // Will be updated to BOTH once BLE is ready
    logger.setLogLevel(Logger::LogLevel::INFO);

    delay(3000); // Give time for serial to connect
    logger.println("\\n================================================");
    logger.println("Vestibular Training System with Dual IMU");
    logger.println("================================================");
}

bool DeviceContext::initializeAudioGenerator() {
    Logger &logger = Logger::getInstance();

    logger.println("\\nInitializing audio generator...");
    if (!audioGenerator->begin()) {
        LOG_ERROR("Failed to initialize audio generator!");
        // Error indicator - rapid blink
        while (1) {
            LED_ON();
            delay(100);
            LED_OFF();
            delay(100);
        }
    }
    LOG_INFO("Audio generator initialized!");
    return true;
}

bool DeviceContext::initializeDualIMU() {
    Logger &logger = Logger::getInstance();

    logger.println("\\nInitializing dual IMU system...");
    if (!orientationEstimator.init(true)) {  // Enable sync for IMU synchronization
        LOG_ERROR("Failed to initialize IMU hardware!");
        // Error indicator - rapid blink
        while (1) {
            LED_ON();
            delay(100);
            LED_OFF();
            delay(100);
        }
    }
    LOG_INFO("IMU hardware initialized!");
    return true;
}


void DeviceContext::initializeTactileFeedback() {
    Logger &logger = Logger::getInstance();
    
    logger.println("\\nInitializing tactile feedback...");
    tactileFeedback.begin();
    LOG_INFO("Tactile feedback initialized!");
    
    // Latency buffer already initialized in constructor
    LOG_INFO("Latency buffer initialized with 0ms delay!");
}

bool DeviceContext::initializeBleService() {
    Logger &logger = Logger::getInstance();
    
    logger.println("\\nInitializing BLE service...");
    // Initialize BLE - command handler will be set later in main.cpp
    if (!bleService.begin()) {
        LOG_ERROR("Failed to initialize BLE service!");
        return false;
    } else {
        LOG_INFO("BLE service initialized!");
        LOG_INFO("Device should now be discoverable as 'VestiCore-1'");
        // Now update logger to use both Serial and BLE
        logger.begin(Logger::OutputMode::BOTH, &bleService);
    }
    
    // Success indicator - three slow blinks
    for (int i = 0; i < 3; i++) {
        LED_ON();
        delay(500);
        LED_OFF();
        delay(500);
    }

    return true;
}

bool DeviceContext::initializeCommandParser() {
    Logger &logger = Logger::getInstance();

    logger.println("\nInitializing command parser...");

    if (commandParser) {
        LOG_WARNING("CommandParser already initialized");
        return true;
    }

    commandParser = new CommandParser(*this);
    LOG_INFO("Command parser initialized!");
    return true;
}

void DeviceContext::initializeBatteryMonitor() {
    Logger &logger = Logger::getInstance();
    logger.println("\nInitializing battery monitor...");
    batteryMonitor.begin();
    LOG_INFO("Battery monitor initialized!");
}