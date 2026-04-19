#include "process.h"

#include <algorithm>

Process::Process()
    : pid_(0), priority_(0), executionTime_(0), remainingTime_(0), memoryRequired_(0), state_(ProcessState::READY) {}

Process::Process(int pid, int priority, int executionTime, int memoryRequired)
    : pid_(pid),
      priority_(priority),
      executionTime_(executionTime),
      remainingTime_(executionTime),
      memoryRequired_(memoryRequired),
      state_(ProcessState::READY) {}

int Process::getPid() const {
    return pid_;
}

int Process::getPriority() const {
    return priority_;
}

int Process::getExecutionTime() const {
    return executionTime_;
}

int Process::getRemainingTime() const {
    return remainingTime_;
}

int Process::getMemoryRequired() const {
    return memoryRequired_;
}

ProcessState Process::getState() const {
    return state_;
}

void Process::setState(ProcessState newState) {
    state_ = newState;
}

void Process::consumeTime(int timeSlice) {
    remainingTime_ = std::max(0, remainingTime_ - timeSlice);
}

bool Process::isFinished() const {
    return remainingTime_ == 0;
}

std::string Process::stateToString(ProcessState state) {
    switch (state) {
        case ProcessState::READY:
            return "READY";
        case ProcessState::RUNNING:
            return "RUNNING";
        case ProcessState::COMPLETED:
            return "COMPLETED";
        case ProcessState::FAILED:
            return "FAILED";
        default:
            return "UNKNOWN";
    }
}
