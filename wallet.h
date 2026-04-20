#ifndef WALLET_H
#define WALLET_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct Wallet {
    // publicKey acts like the wallet address that can be shared safely with other users.
    std::string name;
    double balance;
    std::string publicKey;
    // privateKey is kept secret and proves wallet ownership in this simulation.
    std::string privateKey;
    // mnemonic is the recovery phrase used to rebuild the same wallet later.
    std::vector<std::string> mnemonic;
    bool locked;

    Wallet(
        const std::string& walletName,
        double walletBalance,
        const std::string& walletPublicKey,
        const std::string& walletPrivateKey,
        const std::vector<std::string>& walletMnemonic
    )
        : name(walletName),
          balance(walletBalance),
          publicKey(walletPublicKey),
          privateKey(walletPrivateKey),
          mnemonic(walletMnemonic),
          locked(false) {}
};

class WalletManager {
public:
    bool createWallet(const std::string& id, double initialBalance, std::string& message);
    bool importWallet(
        const std::string& mnemonicPhrase,
        double initialBalance,
        const std::string& preferredName,
        std::string& assignedName,
        std::string& message
    );
    bool updateBalance(const std::string& walletIdentifier, double amount, std::string& message);
    bool walletExists(const std::string& id) const;
    std::shared_ptr<Wallet> resolveWallet(const std::string& identifier) const;
    bool getPrivateKey(const std::string& walletIdentifier, std::string& privateKey, std::string& message) const;
    double calculateRequiredDebit(double amount, int baseGasFeeLamports, int priorityFeeLamports) const;
    bool signTransaction(
        const std::string& walletIdentifier,
        const std::string& payload,
        std::string& signature,
        std::string& message
    ) const;
    bool transfer(
        const std::string& sender,
        const std::string& receiver,
        double amount,
        int baseGasFeeLamports,
        int priorityFeeLamports,
        std::vector<std::string>& lockEvents,
        std::string& message
    );
    void showWallets() const;
    static std::string mnemonicToPhrase(const std::vector<std::string>& mnemonic);

private:
    std::shared_ptr<Wallet> getWalletByName(const std::string& name) const;
    bool registerWallet(const std::shared_ptr<Wallet>& wallet, std::string& message);
    std::vector<std::string> generateMnemonic() const;
    std::vector<std::string> parseMnemonicPhrase(const std::string& mnemonicPhrase) const;
    std::string makeUniqueImportedName(const std::string& preferredName);

    std::unordered_map<std::string, std::shared_ptr<Wallet>> walletsByName_;
    std::unordered_map<std::string, std::string> publicKeyToName_;
    int importedWalletCounter_ = 1;
};

#endif
