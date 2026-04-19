#ifndef PROCESS_H
#define PROCESS_H

#include <string>

enum class ProcessState {
    READY,
    RUNNING,
    COMPLETED,
    FAILED
};

class Process {
public:
    Process();
    Process(int pid, int priority, int executionTime, int memoryRequired);

    int getPid() const;
    int getPriority() const;
    int getExecutionTime() const;
    int getRemainingTime() const;
    int getMemoryRequired() const;
    ProcessState getState() const;

    void setState(ProcessState newState);
    void consumeTime(int timeSlice);
    bool isFinished() const;

    static std::string stateToString(ProcessState state);

private:
    int pid_;
    int priority_;
    int executionTime_;
    int remainingTime_;
    int memoryRequired_;
    ProcessState state_;
};

#endif
