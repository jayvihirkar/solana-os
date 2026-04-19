#include "transaction.h"

#include "utils.h"

#include <iomanip>
#include <sstream>

Transaction::Transaction() : amount_(0.0), status_(TransactionStatus::PENDING) {}

Transaction::Transaction(
    int pid,
    const std::string& senderName,
    const std::string& receiverName,
    const std::string& senderPublicKey,
    const std::string& receiverPublicKey,
    double amount,
    int priorityFeeLamports,
    int executionTime,
    int memoryRequired
)
    : process_(pid, priorityFeeLamports, executionTime, memoryRequired),
      senderName_(senderName),
      receiverName_(receiverName),
      senderPublicKey_(senderPublicKey),
      receiverPublicKey_(receiverPublicKey),
      amount_(amount),
      status_(TransactionStatus::PENDING) {}

Process& Transaction::getProcess() {
    return process_;
}

const Process& Transaction::getProcess() const {
    return process_;
}

const std::string& Transaction::getSenderName() const {
    return senderName_;
}

const std::string& Transaction::getReceiverName() const {
    return receiverName_;
}

const std::string& Transaction::getSenderPublicKey() const {
    return senderPublicKey_;
}

const std::string& Transaction::getReceiverPublicKey() const {
    return receiverPublicKey_;
}

double Transaction::getAmount() const {
    return amount_;
}

int Transaction::getPriorityFeeLamports() const {
    return process_.getPriority();
}

int Transaction::getBaseGasFeeLamports() const {
    return kStandardGasFeeLamports;
}

double Transaction::getTotalDebit() const {
    return amount_ + static_cast<double>(kStandardGasFeeLamports + getPriorityFeeLamports());
}

TransactionStatus Transaction::getStatus() const {
    return status_;
}

const std::string& Transaction::getFailureReason() const {
    return failureReason_;
}

const std::string& Transaction::getSignature() const {
    return signature_;
}

void Transaction::markSuccess() {
    status_ = TransactionStatus::SUCCESS;
    failureReason_.clear();
    process_.setState(ProcessState::COMPLETED);
}

void Transaction::markFailed(const std::string& reason) {
    status_ = TransactionStatus::FAILED;
    failureReason_ = reason;
    process_.setState(ProcessState::FAILED);
}

void Transaction::setSignature(const std::string& signature) {
    signature_ = signature;
}

std::string Transaction::buildSigningPayload() const {
    std::ostringstream payload;
    payload << "PID=" << process_.getPid()
            << "|FROM=" << senderPublicKey_
            << "|TO=" << receiverPublicKey_
            << "|AMOUNT=" << std::fixed << std::setprecision(2) << amount_
            << "|BASE_GAS=" << kStandardGasFeeLamports
            << "|PRIORITY_FEE=" << getPriorityFeeLamports();
    return payload.str();
}

std::string Transaction::statusToString(TransactionStatus status) {
    switch (status) {
        case TransactionStatus::PENDING:
            return "PENDING";
        case TransactionStatus::SUCCESS:
            return "SUCCESS";
        case TransactionStatus::FAILED:
            return "FAILED";
        default:
            return "UNKNOWN";
    }
}

std::string Transaction::toTableRow() const {
    std::ostringstream output;
    output << "PID " << process_.getPid()
           << " | " << senderName_ << " -> " << receiverName_
           << " | amount=" << std::fixed << std::setprecision(2) << amount_
           << " | gas_fee=" << kStandardGasFeeLamports
           << " | priority_fee=" << getPriorityFeeLamports()
           << " | total_debit=" << std::fixed << std::setprecision(2) << getTotalDebit()
           << " | exec=" << process_.getExecutionTime()
            << " | memory=" << process_.getMemoryRequired()
           << " | status=" << statusToString(status_)
           << " | from_pk=" << truncateMiddle(senderPublicKey_)
           << " | to_pk=" << truncateMiddle(receiverPublicKey_);

    if (!signature_.empty()) {
        output << " | signature=" << truncateMiddle(signature_, 10, 8);
    }

    if (!failureReason_.empty()) {
        output << " | reason=" << failureReason_;
    }

    return output.str();
}
