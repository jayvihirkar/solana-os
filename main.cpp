#include "memory.h"
#include "scheduler.h"
#include "transaction.h"
#include "utils.h"
#include "wallet.h"

#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

void printWalletCreated(const Wallet& wallet, const std::string& heading) {
    printTagged(heading, "", ansi::GREEN);
    std::cout << "Name: " << wallet.name << '\n';
    std::cout << "Balance: " << wallet.balance << '\n';
    std::cout << "Public Key: " << wallet.publicKey << '\n';
    std::cout << "Mnemonic: " << WalletManager::mnemonicToPhrase(wallet.mnemonic) << '\n';
    std::cout << "Private Key: (hidden)\n";
}

void showBanner() {
    std::cout << ansi::BOLD << ansi::CYAN
              << "=====================================\n"
              << "      Solana OS Simulator (CLI)      \n"
              << "=====================================\n"
              << ansi::RESET;
    std::cout << "OS analogy:\n";
    std::cout << "transaction -> process\n";
    std::cout << "priority fee -> scheduler priority\n";
    std::cout << "wallet -> shared resource\n";
    std::cout << "lock -> synchronization primitive\n\n";
}

void showHelp() {
    std::cout << "Commands:\n";
    std::cout << "  create_wallet <id> <balance>\n";
    std::cout << "  import_wallet \"word1 word2 ... word12\" name=<optional_name> balance=<optional_balance>\n";
    std::cout << "  update_balance <wallet_name|public_key> <amount>\n";
    std::cout << "  show_private <wallet_name>\n";
    std::cout << "  send <wallet_name|public_key> <wallet_name|public_key> <amount> priority_fee=<lamports> time=<n> memory=<n>\n";
    std::cout << "  run scheduler <fcfs|priority|rr>\n";
    std::cout << "  show wallets\n";
    std::cout << "  show transactions\n";
    std::cout << "  show memory\n";
    std::cout << "  help\n";
    std::cout << "  exit\n\n";
}

SchedulingAlgorithm parseAlgorithm(const std::string& token) {
    const std::string upper = toUpper(token);
    if (upper == "FCFS") {
        return SchedulingAlgorithm::FCFS;
    }

    if (upper == "PRIORITY") {
        return SchedulingAlgorithm::PRIORITY;
    }

    if (upper == "RR" || upper == "ROUND_ROBIN" || upper == "ROUNDROBIN") {
        return SchedulingAlgorithm::ROUND_ROBIN;
    }

    throw std::invalid_argument("Unknown scheduling algorithm.");
}

}  // namespace

int main() {
    Logger logger("log.txt");
    WalletManager walletManager;
    MemoryManager memoryManager(1024);
    Scheduler scheduler;
    int nextPid = 1;

    logger.log("INFO", "Solana OS Simulator started.");
    showBanner();
    showHelp();

    std::string line;
    while (true) {
        std::cout << ansi::GREEN << "solana-os> " << ansi::RESET;
        if (!std::getline(std::cin, line)) {
            break;
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        const std::vector<std::string> tokens = split(line);
        const std::string command = toUpper(tokens[0]);

        try {
            if (command == "EXIT" || command == "QUIT") {
                logger.log("INFO", "Simulator terminated by user.");
                printTagged("INFO", "Exiting simulator.", ansi::CYAN);
                break;
            }

            if (command == "HELP") {
                showHelp();
                continue;
            }

            if (command == "CREATE_WALLET") {
                if (tokens.size() < 3) {
                    printTagged("ERROR", "Usage: create_wallet <id> <balance>", ansi::RED);
                    continue;
                }

                const std::string walletId = tokens[1];
                const double balance = std::stod(tokens[2]);
                std::string message;

                if (walletManager.createWallet(walletId, balance, message)) {
                    const auto wallet = walletManager.resolveWallet(walletId);
                    printWalletCreated(*wallet, "WALLET CREATED");
                    printTagged("IMPORTANT", "Save your mnemonic safely!", ansi::YELLOW);
                    logger.log("WALLET", "Created wallet " + wallet->name + " with public key " + wallet->publicKey);
                    logger.log("KEYGEN", "Generated simulated public/private keys for wallet " + wallet->name);
                } else {
                    printTagged("ERROR", message, ansi::RED);
                    logger.log("ERROR", message);
                }
                continue;
            }

            if (command == "IMPORT_WALLET") {
                if (tokens.size() < 2) {
                    printTagged(
                        "ERROR",
                        "Usage: import_wallet \"word1 word2 ... word12\" name=<optional_name> balance=<optional_balance>",
                        ansi::RED
                    );
                    continue;
                }

                const std::string mnemonicPhrase = tokens[1];
                const auto options = parseKeyValueTokens(tokens, 2);
                const std::string preferredName = options.count("NAME") ? options.at("NAME") : "";
                const double balance = options.count("BALANCE") ? std::stod(options.at("BALANCE")) : 0.0;

                std::string assignedName;
                std::string message;
                if (walletManager.importWallet(mnemonicPhrase, balance, preferredName, assignedName, message)) {
                    const auto wallet = walletManager.resolveWallet(assignedName);
                    printWalletCreated(*wallet, "WALLET IMPORTED");
                    printTagged("INFO", "Mnemonic-based recovery generated the same deterministic keys.", ansi::CYAN);
                    logger.log("WALLET", "Imported wallet " + wallet->name + " with public key " + wallet->publicKey);
                    logger.log("KEYGEN", "Recovered simulated keys from mnemonic for wallet " + wallet->name);
                } else {
                    printTagged("ERROR", message, ansi::RED);
                    logger.log("ERROR", message);
                }
                continue;
            }

            if (command == "SHOW_PRIVATE") {
                if (tokens.size() < 2) {
                    printTagged("ERROR", "Usage: show_private <wallet_name>", ansi::RED);
                    continue;
                }

                std::string privateKey;
                std::string message;
                if (walletManager.getPrivateKey(tokens[1], privateKey, message)) {
                    printTagged("WARNING", "Accessing private key", ansi::YELLOW);
                    std::cout << "Private Key: " << privateKey << '\n';
                    logger.log("WARNING", "Private key viewed for wallet " + tokens[1]);
                } else {
                    printTagged("ERROR", message, ansi::RED);
                    logger.log("ERROR", message);
                }
                continue;
            }

            if (command == "UPDATE_BALANCE") {
                if (tokens.size() < 3) {
                    printTagged("ERROR", "Usage: update_balance <wallet_name|public_key> <amount>", ansi::RED);
                    continue;
                }

                const std::string walletIdentifier = tokens[1];
                const double rechargeAmount = std::stod(tokens[2]);
                std::string message;

                if (walletManager.updateBalance(walletIdentifier, rechargeAmount, message)) {
                    printTagged("INFO", message, ansi::GREEN);
                    logger.log("WALLET", message);
                } else {
                    printTagged("ERROR", message, ansi::RED);
                    logger.log("ERROR", message);
                }
                continue;
            }

            if (command == "SEND") {
                if (tokens.size() < 4) {
                    printTagged(
                        "ERROR",
                        "Usage: send <wallet_name|public_key> <wallet_name|public_key> <amount> priority_fee=<lamports> time=<n> memory=<n>",
                        ansi::RED
                    );
                    continue;
                }

                const std::string senderIdentifier = tokens[1];
                const std::string receiverIdentifier = tokens[2];
                const double amount = std::stod(tokens[3]);

                const auto options = parseKeyValueTokens(tokens, 4);
                int priorityFeeLamports = 0;
                int executionTime = 2;
                int memoryRequired = 64;

                const auto priorityFeeIt = options.find("PRIORITY_FEE");
                if (priorityFeeIt != options.end()) {
                    priorityFeeLamports = std::stoi(priorityFeeIt->second);
                }

                const auto priorityIt = options.find("PRIORITY");
                if (priorityIt != options.end()) {
                    priorityFeeLamports = std::stoi(priorityIt->second);
                }

                const auto timeIt = options.find("TIME");
                if (timeIt != options.end()) {
                    executionTime = std::stoi(timeIt->second);
                }

                const auto memoryIt = options.find("MEMORY");
                if (memoryIt != options.end()) {
                    memoryRequired = std::stoi(memoryIt->second);
                }

                if (priorityFeeLamports < 0) {
                    printTagged("ERROR", "Priority fee cannot be negative.", ansi::RED);
                    continue;
                }

                const auto senderWallet = walletManager.resolveWallet(senderIdentifier);
                const auto receiverWallet = walletManager.resolveWallet(receiverIdentifier);

                if (!senderWallet || !receiverWallet) {
                    printTagged(
                        "ERROR",
                        "Both sender and receiver wallets must exist before queuing a transaction.",
                        ansi::RED
                    );
                    continue;
                }

                const double requiredDebit = walletManager.calculateRequiredDebit(
                    amount,
                    Transaction::kStandardGasFeeLamports,
                    priorityFeeLamports
                );

                if (senderWallet->balance < requiredDebit) {
                    std::ostringstream warning;
                    warning << "Low balance in wallet " << senderWallet->name
                            << ". Required=" << std::fixed << std::setprecision(2) << requiredDebit
                            << ", available=" << senderWallet->balance
                            << ". Recharge first using: update_balance " << senderWallet->name
                            << " " << (requiredDebit - senderWallet->balance);
                    printTagged("WARNING", warning.str(), ansi::YELLOW);
                    logger.log("WARNING", warning.str());
                    continue;
                }

                Transaction transaction(
                    nextPid,
                    senderWallet->name,
                    receiverWallet->name,
                    senderWallet->publicKey,
                    receiverWallet->publicKey,
                    amount,
                    priorityFeeLamports,
                    executionTime,
                    memoryRequired
                );
                scheduler.addTransaction(transaction);

                printTagged(
                    "QUEUED",
                    "PID " + std::to_string(nextPid) + " added with base gas 5000 and priority fee " +
                        std::to_string(priorityFeeLamports) + " (" + senderWallet->name + " -> " + receiverWallet->name + ")",
                    ansi::CYAN
                );
                logger.log(
                    "INFO",
                    "Queued PID " + std::to_string(nextPid) + " from " + senderWallet->name + " to " +
                        receiverWallet->name + " with base gas 5000 and priority fee " +
                        std::to_string(priorityFeeLamports)
                );
                ++nextPid;
                continue;
            }

            if (command == "RUN") {
                if (tokens.size() < 3 || toUpper(tokens[1]) != "SCHEDULER") {
                    printTagged("ERROR", "Usage: run scheduler <fcfs|priority|rr>", ansi::RED);
                    continue;
                }

                const SchedulingAlgorithm algorithm = parseAlgorithm(tokens[2]);
                scheduler.executeAll(algorithm, walletManager, memoryManager, logger);
                walletManager.showWallets();
                continue;
            }

            if (command == "SHOW") {
                if (tokens.size() < 2) {
                    printTagged("ERROR", "Usage: show <wallets|transactions|memory>", ansi::RED);
                    continue;
                }

                const std::string target = toUpper(tokens[1]);
                if (target == "WALLETS") {
                    walletManager.showWallets();
                } else if (target == "TRANSACTIONS") {
                    scheduler.showTransactions();
                } else if (target == "MEMORY") {
                    memoryManager.showMemoryMap();
                } else {
                    printTagged("ERROR", "Unknown show target. Use wallets, transactions, or memory.", ansi::RED);
                }
                continue;
            }

            printTagged("ERROR", "Unknown command. Type help to see available commands.", ansi::RED);
        } catch (const std::exception& error) {
            printTagged("ERROR", std::string("Invalid command or value: ") + error.what(), ansi::RED);
            logger.log("ERROR", std::string("Command parsing failed: ") + error.what());
        }
    }

    return 0;
}
