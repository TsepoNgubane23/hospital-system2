#pragma once
#include <optional>
#include <string>
#include <vector>
#include "Account.h"
#include "Transaction.h"

class IDatabase {
public:
    virtual ~IDatabase() = default;

    virtual bool connect() = 0;

    virtual bool createAccount(const std::string& username, const std::string& passwordHash, bool isAdmin, Account& outAccount, std::string& err) = 0;
    virtual std::optional<Account> authenticate(const std::string& username, const std::string& passwordHash, std::string& err) = 0;

    virtual bool getAccountByUsername(const std::string& username, Account& outAccount, std::string& err) = 0;

    virtual bool deposit(Account::ID accountId, double amount, std::string note, Transaction& outTx, std::string& err) = 0;
    virtual bool withdraw(Account::ID accountId, double amount, std::string note, Transaction& outTx, std::string& err) = 0;
    virtual bool transfer(Account::ID fromId, const std::string& toUsername, double amount, std::string note, Transaction& outTxOut, Transaction& outTxIn, std::string& err) = 0;

    virtual bool getBalance(Account::ID accountId, double& outBalance, std::string& err) = 0;
    virtual bool getTransactions(Account::ID accountId, std::vector<Transaction>& outTxs, std::string& err, int limit = 100) = 0;

    // Admin
    virtual bool listAllUsers(std::vector<Account>& outUsers, std::string& err) = 0;
};
