#ifndef TRANSACTION_H
#define TRANSACTION_H

#include "process.h"

#include <string>

enum class TransactionStatus {
    PENDING,
    SUCCESS,
    FAILED
};

class Transaction {
public:
    static constexpr int kStandardGasFeeLamports = 5000;

    Transaction();
    Transaction(
        int pid,
        const std::string& senderName,
        const std::string& receiverName,
        const std::string& senderPublicKey,
        const std::string& receiverPublicKey,
        double amount,
        int priorityFeeLamports,
        int executionTime,
        int memoryRequired
    );

    Process& getProcess();
    const Process& getProcess() const;
    const std::string& getSenderName() const;
    const std::string& getReceiverName() const;
    const std::string& getSenderPublicKey() const;
    const std::string& getReceiverPublicKey() const;
    double getAmount() const;
    int getPriorityFeeLamports() const;
    int getBaseGasFeeLamports() const;
    double getTotalDebit() const;
    TransactionStatus getStatus() const;
    const std::string& getFailureReason() const;
    const std::string& getSignature() const;

    void markSuccess();
    void markFailed(const std::string& reason);
    void setSignature(const std::string& signature);
    std::string buildSigningPayload() const;

    static std::string statusToString(TransactionStatus status);
    std::string toTableRow() const;

private:
    Process process_;
    std::string senderName_;
    std::string receiverName_;
    std::string senderPublicKey_;
    std::string receiverPublicKey_;
    double amount_;
    TransactionStatus status_;
    std::string failureReason_;
    std::string signature_;
};

#endif
