#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Database.h"
#include "Security.h"

class Bank {
public:
    explicit Bank(std::unique_ptr<IDatabase> db);

    bool signUp(const std::string& username, const std::string& password, bool isAdmin, Account& outAccount, std::string& err);
    std::optional<Account> login(const std::string& username, const std::string& password, std::string& err);

    bool deposit(Account::ID accountId, double amount, const std::string& note, Transaction& outTx, std::string& err);
    bool withdraw(Account::ID accountId, double amount, const std::string& note, Transaction& outTx, std::string& err);
    bool transfer(Account::ID fromId, const std::string& toUsername, double amount, const std::string& note, Transaction& outTxOut, Transaction& outTxIn, std::string& err);
    bool exportTransactionsCSV(Account::ID accountId, const std::string& filePath, std::string& err);
    bool getBalance(Account::ID accountId, double& outBalance, std::string& err);

    bool listAllUsers(std::vector<Account>& outUsers, std::string& err);

private:
    std::unique_ptr<IDatabase> db_;
};
