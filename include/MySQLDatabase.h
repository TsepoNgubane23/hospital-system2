#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Database.h"

namespace sql { class Connection; class PreparedStatement; class ResultSet; class Driver; }

class MySQLDatabase : public IDatabase {
public:
    MySQLDatabase(std::string host, int port, std::string user, std::string pass, std::string dbName);
    ~MySQLDatabase();

    bool connect() override;

    bool createAccount(const std::string& username, const std::string& passwordHash, bool isAdmin, Account& outAccount, std::string& err) override;
    std::optional<Account> authenticate(const std::string& username, const std::string& passwordHash, std::string& err) override;

    bool getAccountByUsername(const std::string& username, Account& outAccount, std::string& err) override;

    bool deposit(Account::ID accountId, double amount, std::string note, Transaction& outTx, std::string& err) override;
    bool withdraw(Account::ID accountId, double amount, std::string note, Transaction& outTx, std::string& err) override;
    bool transfer(Account::ID fromId, const std::string& toUsername, double amount, std::string note, Transaction& outTxOut, Transaction& outTxIn, std::string& err) override;

    bool getBalance(Account::ID accountId, double& outBalance, std::string& err) override;
    bool getTransactions(Account::ID accountId, std::vector<Transaction>& outTxs, std::string& err, int limit = 100) override;

    bool listAllUsers(std::vector<Account>& outUsers, std::string& err) override;

private:
    std::string host_;
    int port_;
    std::string user_;
    std::string pass_;
    std::string dbName_;

    std::unique_ptr<sql::Connection> conn_;
    sql::Driver* driver_ {nullptr};

    bool beginTx(std::string& err);
    bool commitTx(std::string& err);
    bool rollbackTx(std::string& err);
};
