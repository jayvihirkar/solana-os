#include "wallet.h"

#include "utils.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

const std::vector<std::string>& mnemonicWordPool() {
    static const std::vector<std::string> words = {
        "apple", "anchor", "amber", "arcade", "autumn", "banner", "beacon", "breeze", "bridge", "bronze",
        "cactus", "candle", "carbon", "castle", "cedar", "circle", "cloud", "cobalt", "comet", "copper",
        "crystal", "desert", "dolphin", "dragon", "echo", "ember", "falcon", "feather", "forest", "fossil",
        "galaxy", "garden", "glacier", "golden", "granite", "harbor", "horizon", "island", "ivory", "jungle",
        "keeper", "lagoon", "lantern", "legend", "lemon", "lotus", "marble", "matrix", "meadow", "meteor",
        "mirror", "misty", "monsoon", "nebula", "nectar", "oasis", "ocean", "onyx", "orchid", "orbit",
        "panda", "pebble", "phoenix", "planet", "prism", "quartz", "radar", "rainbow", "raven", "river",
        "saffron", "sandal", "saturn", "shadow", "silver", "solar", "stone", "summit", "sunset", "tiger",
        "timber", "topaz", "tower", "velvet", "violet", "voyage", "water", "whisper", "willow", "yellow"
    };

    return words;
}

}  // namespace

bool WalletManager::createWallet(const std::string& id, double initialBalance, std::string& message) {
    if (initialBalance < 0.0) {
        message = "Initial balance cannot be negative.";
        return false;
    }

    const std::shared_ptr<Wallet> wallet = std::make_shared<Wallet>(
        id,
        initialBalance,
        randomHex(64),
        randomHex(64),
        generateMnemonic()
    );

    return registerWallet(wallet, message);
}

bool WalletManager::importWallet(
    const std::string& mnemonicPhrase,
    double initialBalance,
    const std::string& preferredName,
    std::string& assignedName,
    std::string& message
) {
    if (initialBalance < 0.0) {
        message = "Initial balance cannot be negative.";
        return false;
    }

    const std::vector<std::string> mnemonic = parseMnemonicPhrase(mnemonicPhrase);
    if (mnemonic.size() != 12) {
        message = "Mnemonic must contain exactly 12 words.";
        return false;
    }

    assignedName = makeUniqueImportedName(preferredName);
    const std::string phrase = mnemonicToPhrase(mnemonic);
    const std::shared_ptr<Wallet> wallet = std::make_shared<Wallet>(
        assignedName,
        initialBalance,
        deterministicHex("PUB|" + phrase, 64),
        deterministicHex("PRIV|" + phrase, 64),
        mnemonic
    );

    return registerWallet(wallet, message);
}

bool WalletManager::updateBalance(const std::string& walletIdentifier, double amount, std::string& message) {
    if (amount <= 0.0) {
        message = "Recharge amount must be positive.";
        return false;
    }

    const auto wallet = resolveWallet(walletIdentifier);
    if (!wallet) {
        message = "Wallet not found.";
        return false;
    }

    wallet->balance += amount;

    std::ostringstream output;
    output << "Balance updated for wallet " << wallet->name
           << ". Added " << std::fixed << std::setprecision(2) << amount
           << ". New balance=" << wallet->balance;
    message = output.str();
    return true;
}

bool WalletManager::walletExists(const std::string& id) const {
    return static_cast<bool>(resolveWallet(id));
}

std::shared_ptr<Wallet> WalletManager::resolveWallet(const std::string& identifier) const {
    auto byName = walletsByName_.find(identifier);
    if (byName != walletsByName_.end()) {
        return byName->second;
    }

    const auto byPublicKey = publicKeyToName_.find(identifier);
    if (byPublicKey == publicKeyToName_.end()) {
        return nullptr;
    }

    return getWalletByName(byPublicKey->second);
}

bool WalletManager::getPrivateKey(
    const std::string& walletIdentifier,
    std::string& privateKey,
    std::string& message
) const {
    const auto wallet = resolveWallet(walletIdentifier);
    if (!wallet) {
        message = "Wallet not found.";
        return false;
    }

    privateKey = wallet->privateKey;
    message = "Private key retrieved.";
    return true;
}

double WalletManager::calculateRequiredDebit(double amount, int baseGasFeeLamports, int priorityFeeLamports) const {
    return amount + static_cast<double>(baseGasFeeLamports + priorityFeeLamports);
}

bool WalletManager::signTransaction(
    const std::string& walletIdentifier,
    const std::string& payload,
    std::string& signature,
    std::string& message
) const {
    const auto wallet = resolveWallet(walletIdentifier);
    if (!wallet) {
        message = "Wallet not found for signing.";
        return false;
    }

    // The private key authorizes the transaction. This is only a simulation, not real cryptography.
    signature = "0x" + deterministicHex(wallet->privateKey + "|" + payload + "|" + currentTimestamp(), 32);
    message = "Transaction signed.";
    return true;
}

bool WalletManager::transfer(
    const std::string& sender,
    const std::string& receiver,
    double amount,
    int baseGasFeeLamports,
    int priorityFeeLamports,
    std::vector<std::string>& lockEvents,
    std::string& message
) {
    if (sender == receiver) {
        message = "Sender and receiver must be different wallets.";
        return false;
    }

    if (amount <= 0.0) {
        message = "Transfer amount must be positive.";
        return false;
    }

    if (baseGasFeeLamports < 0 || priorityFeeLamports < 0) {
        message = "Fee values cannot be negative.";
        return false;
    }

    auto senderWallet = resolveWallet(sender);
    auto receiverWallet = resolveWallet(receiver);

    if (!senderWallet || !receiverWallet) {
        message = "One or both wallets do not exist.";
        return false;
    }

    std::shared_ptr<Wallet> first = senderWallet;
    std::shared_ptr<Wallet> second = receiverWallet;
    if (first->name > second->name) {
        std::swap(first, second);
    }

    // Wallets remain shared resources, so the scheduler still simulates a critical section with locks.
    first->locked = true;
    lockEvents.push_back("LOCK ACQUIRED: Wallet " + first->name);

    second->locked = true;
    lockEvents.push_back("LOCK ACQUIRED: Wallet " + second->name);

    const double totalDebit = calculateRequiredDebit(amount, baseGasFeeLamports, priorityFeeLamports);

    if (senderWallet->balance < totalDebit) {
        second->locked = false;
        first->locked = false;
        std::ostringstream error;
        error << "Insufficient balance in wallet " << senderWallet->name
              << ". Required=" << std::fixed << std::setprecision(2) << totalDebit
              << ", available=" << senderWallet->balance
              << " (amount=" << amount
              << ", gas=" << baseGasFeeLamports
              << ", priority_fee=" << priorityFeeLamports << "). "
              << "Use: update_balance " << senderWallet->name << " <amount>";
        message = error.str();
        return false;
    }

    senderWallet->balance -= totalDebit;
    receiverWallet->balance += amount;
    second->locked = false;
    first->locked = false;
    std::ostringstream success;
    success << "Transfer completed successfully. Sender charged amount=" << std::fixed << std::setprecision(2) << amount
            << " + gas=" << baseGasFeeLamports
            << " + priority_fee=" << priorityFeeLamports << ".";
    message = success.str();
    return true;
}

void WalletManager::showWallets() const {
    if (walletsByName_.empty()) {
        printTagged("INFO", "No wallets created yet.", ansi::YELLOW);
        return;
    }

    std::vector<std::shared_ptr<Wallet>> sortedWallets;
    sortedWallets.reserve(walletsByName_.size());

    for (const auto& entry : walletsByName_) {
        sortedWallets.push_back(entry.second);
    }

    std::sort(sortedWallets.begin(), sortedWallets.end(), [](const auto& left, const auto& right) {
        return left->name < right->name;
    });

    std::cout << "\nWallet Summary:\n";
    for (const auto& wallet : sortedWallets) {
        std::cout << wallet->name
                  << " | balance=" << std::fixed << std::setprecision(2) << wallet->balance
                  << " | public_key=" << wallet->publicKey
                  << '\n';
    }
}

std::string WalletManager::mnemonicToPhrase(const std::vector<std::string>& mnemonic) {
    return join(mnemonic, " ");
}

std::shared_ptr<Wallet> WalletManager::getWalletByName(const std::string& name) const {
    const auto iterator = walletsByName_.find(name);
    if (iterator == walletsByName_.end()) {
        return nullptr;
    }

    return iterator->second;
}

bool WalletManager::registerWallet(const std::shared_ptr<Wallet>& wallet, std::string& message) {
    if (walletsByName_.find(wallet->name) != walletsByName_.end()) {
        message = "Wallet already exists: " + wallet->name;
        return false;
    }

    if (publicKeyToName_.find(wallet->publicKey) != publicKeyToName_.end()) {
        message = "A wallet with the same public key already exists.";
        return false;
    }

    walletsByName_[wallet->name] = wallet;
    publicKeyToName_[wallet->publicKey] = wallet->name;
    message = "Wallet created: " + wallet->name;
    return true;
}

std::vector<std::string> WalletManager::generateMnemonic() const {
    const auto& words = mnemonicWordPool();
    std::vector<std::string> mnemonic;
    mnemonic.reserve(12);

    for (int index = 0; index < 12; ++index) {
        const std::string seed = deterministicHex(randomHex(16) + std::to_string(index), 8);
        const std::size_t wordIndex = static_cast<std::size_t>(std::stoul(seed, nullptr, 16)) % words.size();
        mnemonic.push_back(words[wordIndex]);
    }

    return mnemonic;
}

std::vector<std::string> WalletManager::parseMnemonicPhrase(const std::string& mnemonicPhrase) const {
    std::vector<std::string> words;
    std::istringstream input(mnemonicPhrase);
    std::string word;

    while (input >> word) {
        words.push_back(word);
    }

    return words;
}

std::string WalletManager::makeUniqueImportedName(const std::string& preferredName) {
    if (!preferredName.empty()) {
        return preferredName;
    }

    int counter = importedWalletCounter_;
    std::string candidate;

    do {
        candidate = "Imported" + std::to_string(counter++);
    } while (walletsByName_.find(candidate) != walletsByName_.end());

    importedWalletCounter_ = counter;
    return candidate;
}
