#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "memory.h"
#include "transaction.h"
#include "utils.h"
#include "wallet.h"

#include <string>
#include <vector>

enum class SchedulingAlgorithm {
    FCFS,
    PRIORITY,
    ROUND_ROBIN
};

class Scheduler {
public:
    Scheduler();

    void addTransaction(const Transaction& transaction);
    void showTransactions() const;
    void executeAll(
        SchedulingAlgorithm algorithm,
        WalletManager& walletManager,
        MemoryManager& memoryManager,
        Logger& logger
    );
    bool hasPendingTransactions() const;

    static std::string algorithmToString(SchedulingAlgorithm algorithm);

private:
    std::vector<Transaction*> buildExecutionOrder(SchedulingAlgorithm algorithm);
    void printGanttChart(const std::vector<Transaction*>& order, SchedulingAlgorithm algorithm) const;
    void executeNonPreemptive(
        const std::vector<Transaction*>& order,
        WalletManager& walletManager,
        MemoryManager& memoryManager,
        Logger& logger
    );
    void executeRoundRobin(
        WalletManager& walletManager,
        MemoryManager& memoryManager,
        Logger& logger
    );
    bool executeTransfer(Transaction& transaction, WalletManager& walletManager, Logger& logger);

    std::vector<Transaction> transactions_;
    int roundRobinQuantum_;
};

#endif
