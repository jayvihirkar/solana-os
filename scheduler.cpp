#include "scheduler.h"

#include <algorithm>
#include <deque>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>

Scheduler::Scheduler() : roundRobinQuantum_(2) {}

void Scheduler::addTransaction(const Transaction& transaction) {
    transactions_.push_back(transaction);
}

void Scheduler::showTransactions() const {
    if (transactions_.empty()) {
        printTagged("INFO", "Transaction queue is empty.", ansi::YELLOW);
        return;
    }

    std::cout << "\nTransaction Table:\n";
    for (const auto& transaction : transactions_) {
        std::cout << transaction.toTableRow() << '\n';
    }
}

void Scheduler::executeAll(
    SchedulingAlgorithm algorithm,
    WalletManager& walletManager,
    MemoryManager& memoryManager,
    Logger& logger
) {
    if (!hasPendingTransactions()) {
        printTagged("INFO", "No pending transactions to execute.", ansi::YELLOW);
        logger.log("INFO", "Scheduler skipped because no pending transactions were found.");
        return;
    }

    printTagged("INFO", "Starting Scheduler: " + algorithmToString(algorithm), ansi::CYAN);
    logger.log("INFO", "Scheduler started with algorithm " + algorithmToString(algorithm));

    if (algorithm == SchedulingAlgorithm::ROUND_ROBIN) {
        executeRoundRobin(walletManager, memoryManager, logger);
        return;
    }

    std::vector<Transaction*> order = buildExecutionOrder(algorithm);
    printGanttChart(order, algorithm);
    executeNonPreemptive(order, walletManager, memoryManager, logger);
}

bool Scheduler::hasPendingTransactions() const {
    for (const auto& transaction : transactions_) {
        if (transaction.getStatus() == TransactionStatus::PENDING) {
            return true;
        }
    }

    return false;
}

std::string Scheduler::algorithmToString(SchedulingAlgorithm algorithm) {
    switch (algorithm) {
        case SchedulingAlgorithm::FCFS:
            return "FCFS";
        case SchedulingAlgorithm::PRIORITY:
            return "PRIORITY";
        case SchedulingAlgorithm::ROUND_ROBIN:
            return "ROUND ROBIN";
        default:
            return "UNKNOWN";
    }
}

std::vector<Transaction*> Scheduler::buildExecutionOrder(SchedulingAlgorithm algorithm) {
    std::vector<Transaction*> order;

    for (auto& transaction : transactions_) {
        if (transaction.getStatus() == TransactionStatus::PENDING) {
            order.push_back(&transaction);
        }
    }

    if (algorithm == SchedulingAlgorithm::PRIORITY) {
        // Higher priority fee gets CPU time first, like higher-fee transactions in a network queue.
        std::sort(order.begin(), order.end(), [](const Transaction* left, const Transaction* right) {
            const int leftPriority = left->getProcess().getPriority();
            const int rightPriority = right->getProcess().getPriority();

            if (leftPriority == rightPriority) {
                return left->getProcess().getPid() < right->getProcess().getPid();
            }

            return leftPriority > rightPriority;
        });
    } else {
        std::sort(order.begin(), order.end(), [](const Transaction* left, const Transaction* right) {
            return left->getProcess().getPid() < right->getProcess().getPid();
        });
    }

    return order;
}

void Scheduler::printGanttChart(const std::vector<Transaction*>& order, SchedulingAlgorithm algorithm) const {
    std::vector<std::string> blocks;
    blocks.push_back(algorithmToString(algorithm));

    for (const auto* transaction : order) {
        blocks.push_back("P" + std::to_string(transaction->getProcess().getPid()));
    }

    std::cout << "\nGantt Chart:\n| " << join(blocks, " | ") << " |\n\n";
}

void Scheduler::executeNonPreemptive(
    const std::vector<Transaction*>& order,
    WalletManager& walletManager,
    MemoryManager& memoryManager,
    Logger& logger
) {
    for (Transaction* transaction : order) {
        Process& process = transaction->getProcess();
        process.setState(ProcessState::RUNNING);

        printTagged("ALLOCATING MEMORY...", "PID " + std::to_string(process.getPid()), ansi::BLUE);
        logger.log("INFO", "Allocating memory for PID " + std::to_string(process.getPid()));

        std::size_t startAddress = 0;
        if (!memoryManager.allocate(process.getPid(), static_cast<std::size_t>(process.getMemoryRequired()), startAddress)) {
            transaction->markFailed("Not enough memory available.");
            printTagged("ERROR", "PID " + std::to_string(process.getPid()) + " failed: insufficient memory.", ansi::RED);
            logger.log("ERROR", "PID " + std::to_string(process.getPid()) + " failed because memory allocation was unsuccessful.");
            continue;
        }

        printTagged(
            "MEMORY",
            "PID " + std::to_string(process.getPid()) + " allocated at block start " + std::to_string(startAddress),
            ansi::BLUE
        );

        std::ostringstream activity;
        activity << "Executing PID " << process.getPid()
                 << " (Priority Fee " << transaction->getPriorityFeeLamports()
                 << ", Base Gas " << transaction->getBaseGasFeeLamports()
                 << ", Time " << process.getExecutionTime() << ")...";
        std::cout << activity.str();
        logger.log("INFO", activity.str());
        sleepMillis(350);
        process.consumeTime(process.getExecutionTime());

        const bool transferSuccess = executeTransfer(*transaction, walletManager, logger);
        memoryManager.freeByPid(process.getPid());

        if (transferSuccess) {
            std::cout << " DONE\n";
            logger.log("INFO", "PID " + std::to_string(process.getPid()) + " completed successfully.");
        } else {
            std::cout << " FAILED\n";
            logger.log("ERROR", "PID " + std::to_string(process.getPid()) + " finished with failure.");
        }

        printTagged("MEMORY FREED", "PID " + std::to_string(process.getPid()), ansi::MAGENTA);
    }
}

void Scheduler::executeRoundRobin(
    WalletManager& walletManager,
    MemoryManager& memoryManager,
    Logger& logger
) {
    std::deque<Transaction*> readyQueue;
    std::set<int> allocated;
    std::vector<std::string> ganttOrder{"ROUND ROBIN"};

    for (auto& transaction : transactions_) {
        if (transaction.getStatus() == TransactionStatus::PENDING) {
            readyQueue.push_back(&transaction);
        }
    }

    while (!readyQueue.empty()) {
        Transaction* transaction = readyQueue.front();
        readyQueue.pop_front();

        if (transaction->getStatus() != TransactionStatus::PENDING) {
            continue;
        }

        Process& process = transaction->getProcess();
        process.setState(ProcessState::RUNNING);

        if (allocated.find(process.getPid()) == allocated.end()) {
            printTagged("ALLOCATING MEMORY...", "PID " + std::to_string(process.getPid()), ansi::BLUE);
            std::size_t startAddress = 0;
            if (!memoryManager.allocate(process.getPid(), static_cast<std::size_t>(process.getMemoryRequired()), startAddress)) {
                transaction->markFailed("Not enough memory available.");
                printTagged("ERROR", "PID " + std::to_string(process.getPid()) + " failed: insufficient memory.", ansi::RED);
                logger.log("ERROR", "PID " + std::to_string(process.getPid()) + " failed because memory allocation was unsuccessful.");
                continue;
            }

            allocated.insert(process.getPid());
            printTagged(
                "MEMORY",
                "PID " + std::to_string(process.getPid()) + " allocated at block start " + std::to_string(startAddress),
                ansi::BLUE
            );
        }

        const int slice = std::min(roundRobinQuantum_, process.getRemainingTime());
        ganttOrder.push_back("P" + std::to_string(process.getPid()));

        std::ostringstream activity;
        activity << "Executing PID " << process.getPid()
                 << " for time slice " << slice
                 << " (Remaining before run: " << process.getRemainingTime() << ")";
        printTagged("RR", activity.str(), ansi::CYAN);
        logger.log("INFO", activity.str());

        sleepMillis(250);
        process.consumeTime(slice);

        if (!process.isFinished()) {
            // Round Robin simulates preemption by returning the process to the ready queue.
            process.setState(ProcessState::READY);
            readyQueue.push_back(transaction);
            continue;
        }

        const bool transferSuccess = executeTransfer(*transaction, walletManager, logger);
        memoryManager.freeByPid(process.getPid());
        allocated.erase(process.getPid());

        if (transferSuccess) {
            printTagged("DONE", "PID " + std::to_string(process.getPid()) + " completed in round robin.", ansi::GREEN);
        } else {
            printTagged("FAILED", "PID " + std::to_string(process.getPid()) + " failed in round robin.", ansi::RED);
        }

        printTagged("MEMORY FREED", "PID " + std::to_string(process.getPid()), ansi::MAGENTA);
    }

    std::cout << "\nGantt Chart:\n| " << join(ganttOrder, " | ") << " |\n";
}

bool Scheduler::executeTransfer(Transaction& transaction, WalletManager& walletManager, Logger& logger) {
    std::string signature;
    std::string signingMessage;

    printTagged("SIGNING TRANSACTION...", "PID " + std::to_string(transaction.getProcess().getPid()), ansi::CYAN);

    // Signing simulates authorization: the wallet owner proves control before the process can commit.
    if (!walletManager.signTransaction(
            transaction.getSenderName(),
            transaction.buildSigningPayload(),
            signature,
            signingMessage
        )) {
        transaction.markFailed(signingMessage);
        printTagged("ERROR", signingMessage, ansi::RED);
        logger.log("ERROR", signingMessage);
        return false;
    }

    transaction.setSignature(signature);
    std::cout << "Signature: " << signature << '\n';
    logger.log(
        "SIGN",
        "PID " + std::to_string(transaction.getProcess().getPid()) + " signed by wallet " +
            transaction.getSenderName() + " with signature " + signature
    );

    std::vector<std::string> lockEvents;
    std::string message;

    const bool success = walletManager.transfer(
        transaction.getSenderName(),
        transaction.getReceiverName(),
        transaction.getAmount(),
        transaction.getBaseGasFeeLamports(),
        transaction.getPriorityFeeLamports(),
        lockEvents,
        message
    );

    for (const auto& event : lockEvents) {
        printTagged(event, "", ansi::YELLOW);
        logger.log("SYNC", event);
    }

    if (success) {
        transaction.markSuccess();
        logger.log(
            "INFO",
            "Transfer success for PID " + std::to_string(transaction.getProcess().getPid()) +
                ": " + transaction.getSenderName() + " -> " + transaction.getReceiverName() +
                " total debit=" + std::to_string(transaction.getTotalDebit())
        );
        return true;
    }

    transaction.markFailed(message);
    printTagged("ERROR", message, ansi::RED);
    logger.log("ERROR", message);
    return false;
}
