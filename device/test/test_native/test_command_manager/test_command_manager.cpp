#include <unity.h>

#ifdef UNIT_TEST_BUILD
#include "../../mocks/ArduinoMock.h"
#else
#include <Arduino.h>
#endif

#ifdef UNIT_TEST_BUILD

// Mock Command Interface
class MockICommand {
public:
    enum State {
        IDLE,
        RUNNING,
        PAUSED,
        COMPLETED,
        ERROR
    };
    
private:
    State currentState;
    String name;
    float progress;
    String results;
    bool allowsParallel;
    
public:
    MockICommand(const String& commandName, bool parallel = false) 
        : currentState(IDLE), name(commandName), progress(0.0f), allowsParallel(parallel) {}
    
    virtual ~MockICommand() = default;
    
    virtual void execute() {
        currentState = RUNNING;
        progress = 0.0f;
    }
    
    virtual void update() {
        if (currentState == RUNNING) {
            progress += 0.1f;
            if (progress >= 1.0f) {
                currentState = COMPLETED;
                results = name + " completed successfully";
            }
        }
    }
    
    virtual void stop() {
        currentState = IDLE;
        progress = 0.0f;
    }
    
    State getState() const { return currentState; }
    String getName() const { return name; }
    float getProgress() const { return progress; }
    String getResults() { return results; }
    bool hasResults() const { return !results.isEmpty(); }
    bool allowsParallelExecution() const { return allowsParallel; }
    
    // Test utilities
    void setProgress(float p) { progress = p; }
    void setState(State s) { currentState = s; }
    void setResults(const String& r) { results = r; }
};

// Mock CommandManager for testing
class MockCommandManager {
private:
    MockICommand* currentCommand;
    std::vector<MockICommand*> parallelCommands;
    String lastResults;
    
public:
    MockCommandManager() : currentCommand(nullptr) {}
    
    ~MockCommandManager() {
        cleanup();
    }
    
    bool executeCommand(MockICommand* command) {
        if (!command) return false;
        
        if (command->allowsParallelExecution()) {
            parallelCommands.push_back(command);
            command->execute();
            return true;
        } else {
            if (currentCommand && currentCommand->getState() == MockICommand::RUNNING) {
                return false; // Busy with exclusive command
            }
            currentCommand = command;
            command->execute();
            return true;
        }
    }
    
    void update() {
        // Update main command
        if (currentCommand) {
            currentCommand->update();
            if (currentCommand->getState() == MockICommand::COMPLETED ||
                currentCommand->getState() == MockICommand::ERROR) {
                if (currentCommand->hasResults()) {
                    lastResults = currentCommand->getResults();
                }
                currentCommand = nullptr;
            }
        }
        
        // Update parallel commands
        for (auto it = parallelCommands.begin(); it != parallelCommands.end();) {
            (*it)->update();
            if ((*it)->getState() == MockICommand::COMPLETED ||
                (*it)->getState() == MockICommand::ERROR) {
                if ((*it)->hasResults()) {
                    lastResults = (*it)->getResults();
                }
                it = parallelCommands.erase(it);
            } else {
                ++it;
            }
        }
    }
    
    void stopCurrent() {
        if (currentCommand) {
            currentCommand->stop();
            currentCommand = nullptr;
        }
        
        for (auto cmd : parallelCommands) {
            cmd->stop();
        }
        parallelCommands.clear();
    }
    
    bool isBusy() const {
        return (currentCommand && currentCommand->getState() == MockICommand::RUNNING) ||
               !parallelCommands.empty();
    }
    
    String getCurrentStatus() const {
        if (currentCommand) {
            return currentCommand->getName() + " (" + 
                   String((int)(currentCommand->getProgress() * 100)) + "%)";
        }
        
        if (!parallelCommands.empty()) {
            return "Parallel commands: " + String(parallelCommands.size());
        }
        
        return "Idle";
    }
    
    String getLastResults() const {
        return lastResults;
    }
    
    bool hasResults() const {
        return !lastResults.isEmpty();
    }
    
    void cleanup() {
        if (currentCommand) {
            delete currentCommand;
            currentCommand = nullptr;
        }
        
        for (auto cmd : parallelCommands) {
            delete cmd;
        }
        parallelCommands.clear();
    }
};

#endif

// Test instance
MockCommandManager* commandManager = nullptr;

void setUp(void) {
    commandManager = new MockCommandManager();
}

void tearDown(void) {
    delete commandManager;
    commandManager = nullptr;
}

void test_command_manager_initial_state(void) {
    TEST_ASSERT_FALSE(commandManager->isBusy());
    TEST_ASSERT_EQUAL_STRING("Idle", commandManager->getCurrentStatus().c_str());
    TEST_ASSERT_FALSE(commandManager->hasResults());
}

void test_command_manager_execute_exclusive_command(void) {
    MockICommand* cmd = new MockICommand("TestCommand");
    
    bool result = commandManager->executeCommand(cmd);
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(commandManager->isBusy());
    TEST_ASSERT_EQUAL_STRING("TestCommand (0%)", commandManager->getCurrentStatus().c_str());
}

void test_command_manager_execute_parallel_command(void) {
    MockICommand* cmd = new MockICommand("ParallelCommand", true);
    
    bool result = commandManager->executeCommand(cmd);
    
    TEST_ASSERT_TRUE(result);
    TEST_ASSERT_TRUE(commandManager->isBusy());
    TEST_ASSERT_EQUAL_STRING("Parallel commands: 1", commandManager->getCurrentStatus().c_str());
}

void test_command_manager_reject_while_busy(void) {
    MockICommand* cmd1 = new MockICommand("FirstCommand");
    MockICommand* cmd2 = new MockICommand("SecondCommand");
    
    // Execute first command
    bool result1 = commandManager->executeCommand(cmd1);
    TEST_ASSERT_TRUE(result1);
    
    // Try to execute second command while first is running
    bool result2 = commandManager->executeCommand(cmd2);
    TEST_ASSERT_FALSE(result2);
    
    delete cmd2; // Clean up unused command
}

void test_command_manager_allow_multiple_parallel(void) {
    MockICommand* cmd1 = new MockICommand("Parallel1", true);
    MockICommand* cmd2 = new MockICommand("Parallel2", true);
    
    bool result1 = commandManager->executeCommand(cmd1);
    bool result2 = commandManager->executeCommand(cmd2);
    
    TEST_ASSERT_TRUE(result1);
    TEST_ASSERT_TRUE(result2);
    TEST_ASSERT_EQUAL_STRING("Parallel commands: 2", commandManager->getCurrentStatus().c_str());
}

void test_command_manager_update_command_progress(void) {
    MockICommand* cmd = new MockICommand("ProgressCommand");
    commandManager->executeCommand(cmd);
    
    // Initial progress
    TEST_ASSERT_EQUAL_STRING("ProgressCommand (0%)", commandManager->getCurrentStatus().c_str());
    
    // Update once
    commandManager->update();
    TEST_ASSERT_EQUAL_STRING("ProgressCommand (10%)", commandManager->getCurrentStatus().c_str());
    
    // Update multiple times to completion
    for (int i = 0; i < 10; i++) {
        commandManager->update();
    }
    
    // Should be idle after completion
    TEST_ASSERT_FALSE(commandManager->isBusy());
    TEST_ASSERT_TRUE(commandManager->hasResults());
    TEST_ASSERT_EQUAL_STRING("ProgressCommand completed successfully", 
                            commandManager->getLastResults().c_str());
}

void test_command_manager_stop_current(void) {
    MockICommand* cmd = new MockICommand("StoppableCommand");
    commandManager->executeCommand(cmd);
    
    TEST_ASSERT_TRUE(commandManager->isBusy());
    
    commandManager->stopCurrent();
    
    TEST_ASSERT_FALSE(commandManager->isBusy());
    TEST_ASSERT_EQUAL_STRING("Idle", commandManager->getCurrentStatus().c_str());
}

void test_command_manager_parallel_command_completion(void) {
    MockICommand* cmd = new MockICommand("ParallelCommand", true);
    commandManager->executeCommand(cmd);
    
    TEST_ASSERT_TRUE(commandManager->isBusy());
    
    // Complete the parallel command
    for (int i = 0; i < 10; i++) {
        commandManager->update();
    }
    
    TEST_ASSERT_FALSE(commandManager->isBusy());
    TEST_ASSERT_EQUAL_STRING("Idle", commandManager->getCurrentStatus().c_str());
    TEST_ASSERT_TRUE(commandManager->hasResults());
}

void test_command_manager_null_command_rejection(void) {
    bool result = commandManager->executeCommand(nullptr);
    
    TEST_ASSERT_FALSE(result);
    TEST_ASSERT_FALSE(commandManager->isBusy());
}

int main() {
    UNITY_BEGIN();
    
    RUN_TEST(test_command_manager_initial_state);
    RUN_TEST(test_command_manager_execute_exclusive_command);
    RUN_TEST(test_command_manager_execute_parallel_command);
    RUN_TEST(test_command_manager_reject_while_busy);
    RUN_TEST(test_command_manager_allow_multiple_parallel);
    RUN_TEST(test_command_manager_update_command_progress);
    RUN_TEST(test_command_manager_stop_current);
    RUN_TEST(test_command_manager_parallel_command_completion);
    RUN_TEST(test_command_manager_null_command_rejection);
    
    return UNITY_END();
}