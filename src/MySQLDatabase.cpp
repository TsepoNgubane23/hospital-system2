#include "MySQLDatabase.h"
#include <stdexcept>
#include <memory>
#include <iostream>
#ifdef HAVE_MYSQL
// MySQL Connector/C++ headers (legacy JDBC API)
#include <cppconn/driver.h>
#include <cppconn/connection.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#endif

using std::string;

MySQLDatabase::MySQLDatabase(std::string host, int port, std::string user, std::string pass, std::string dbName)
    : host_(std::move(host)), port_(port), user_(std::move(user)), pass_(std::move(pass)), dbName_(std::move(dbName)) {}

MySQLDatabase::~MySQLDatabase() = default;

bool MySQLDatabase::connect() {
#ifndef HAVE_MYSQL
    std::cerr << "MySQL Connector/C++ not configured. Set MYSQLCPPCONN_INCLUDE_DIR and MYSQLCPPCONN_LIBRARY in CMake." << '\n';
    return false;
#else
    try {
        driver_ = get_driver_instance();
        std::unique_ptr<sql::Connection> c(driver_->connect("tcp://" + host_ + ":" + std::to_string(port_), user_, pass_));
        c->setSchema(dbName_);
        conn_ = std::move(c);
        return true;
    } catch (const sql::SQLException& e) {
        std::cerr << "MySQL connect error: " << e.what() << "\n";
        return false;
    }
#endif
}

bool MySQLDatabase::beginTx(std::string& err) {
    try { conn_->setAutoCommit(false); return true; }
    catch (const sql::SQLException& e) { err = e.what(); return false; }
}
bool MySQLDatabase::commitTx(std::string& err) {
    try { conn_->commit(); conn_->setAutoCommit(true); return true; }
    catch (const sql::SQLException& e) { err = e.what(); return false; }
}
bool MySQLDatabase::rollbackTx(std::string& err) {
    try { conn_->rollback(); conn_->setAutoCommit(true); return true; }
    catch (const sql::SQLException& e) { err = e.what(); return false; }
}

bool MySQLDatabase::createAccount(const string& username, const string& passwordHash, bool isAdmin, Account& outAccount, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    try {
        auto ps = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("INSERT INTO users(username, password_hash, is_admin) VALUES(?,?,?)"));
        ps->setString(1, username);
        ps->setString(2, passwordHash);
        ps->setBoolean(3, isAdmin);
        ps->executeUpdate();

        auto rs = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT id, username, is_admin FROM users WHERE username='" + username + "'"));
        if (rs->next()) {
            auto id = rs->getInt64("id");
            auto ps2 = std::unique_ptr<sql::PreparedStatement>(
                conn_->prepareStatement("INSERT INTO accounts(user_id, balance) VALUES(?, 0.0)"));
            ps2->setInt64(1, id);
            ps2->executeUpdate();

            outAccount = Account(id, username, 0.0, rs->getBoolean("is_admin"));
            return true;
        }
        err = "Failed to read back created user.";
        return false;
    } catch (const sql::SQLException& e) {
        err = e.what();
        return false;
    }
#endif
}

std::optional<Account> MySQLDatabase::authenticate(const string& username, const string& passwordHash, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return std::nullopt;
#else
    try {
        auto ps = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("SELECT u.id, u.username, u.is_admin, a.balance FROM users u JOIN accounts a ON a.user_id=u.id WHERE u.username=? AND u.password_hash=?"));
        ps->setString(1, username);
        ps->setString(2, passwordHash);
        auto rs = std::unique_ptr<sql::ResultSet>(ps->executeQuery());
        if (rs->next()) {
            return Account(rs->getInt64("id"), rs->getString("username"), rs->getDouble("balance"), rs->getBoolean("is_admin"));
        }
        return std::nullopt;
    } catch (const sql::SQLException& e) {
        err = e.what();
        return std::nullopt;
    }
#endif
}

bool MySQLDatabase::getAccountByUsername(const string& username, Account& outAccount, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    try {
        auto ps = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("SELECT u.id, u.username, u.is_admin, a.balance FROM users u JOIN accounts a ON a.user_id=u.id WHERE u.username=?"));
        ps->setString(1, username);
        auto rs = std::unique_ptr<sql::ResultSet>(ps->executeQuery());
        if (rs->next()) {
            outAccount = Account(rs->getInt64("id"), rs->getString("username"), rs->getDouble("balance"), rs->getBoolean("is_admin"));
            return true;
        }
        err = "User not found";
        return false;
    } catch (const sql::SQLException& e) { err = e.what(); return false; }
#endif
}

bool MySQLDatabase::deposit(Account::ID accountId, double amount, string note, Transaction& outTx, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    if (amount <= 0) { err = "Invalid amount"; return false; }
    try {
        if (!beginTx(err)) return false;
        auto ps1 = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("UPDATE accounts SET balance = balance + ? WHERE user_id = ?"));
        ps1->setDouble(1, amount);
        ps1->setInt64(2, accountId);
        ps1->executeUpdate();

        auto rs = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(accountId)));
        double bal = 0.0; if (rs->next()) bal = rs->getDouble("balance");

        auto ps2 = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("INSERT INTO transactions(account_id, type, amount, note, balance_after) VALUES(?, 'DEPOSIT', ?, ?, ?)"));
        ps2->setInt64(1, accountId);
        ps2->setDouble(2, amount);
        ps2->setString(3, note);
        ps2->setDouble(4, bal);
        ps2->executeUpdate();

        if (!commitTx(err)) return false;
        outTx = Transaction{0, accountId, TransactionType::DEPOSIT, amount, note, "", std::chrono::system_clock::now(), bal};
        return true;
    } catch (const sql::SQLException& e) { rollbackTx(err); err = e.what(); return false; }
#endif
}

bool MySQLDatabase::withdraw(Account::ID accountId, double amount, string note, Transaction& outTx, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    if (amount <= 0) { err = "Invalid amount"; return false; }
    try {
        if (!beginTx(err)) return false;
        auto rs = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(accountId)));
        double bal = 0.0; if (rs->next()) bal = rs->getDouble("balance");
        if (bal < amount) { rollbackTx(err); err = "Insufficient funds"; return false; }

        auto ps1 = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("UPDATE accounts SET balance = balance - ? WHERE user_id = ?"));
        ps1->setDouble(1, amount);
        ps1->setInt64(2, accountId);
        ps1->executeUpdate();

        auto rs2 = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(accountId)));
        double newBal = 0.0; if (rs2->next()) newBal = rs2->getDouble("balance");

        auto ps2 = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("INSERT INTO transactions(account_id, type, amount, note, balance_after) VALUES(?, 'WITHDRAW', ?, ?, ?)"));
        ps2->setInt64(1, accountId);
        ps2->setDouble(2, amount);
        ps2->setString(3, note);
        ps2->setDouble(4, newBal);
        ps2->executeUpdate();

        if (!commitTx(err)) return false;
        outTx = Transaction{0, accountId, TransactionType::WITHDRAW, amount, note, "", std::chrono::system_clock::now(), newBal};
        return true;
    } catch (const sql::SQLException& e) { rollbackTx(err); err = e.what(); return false; }
}

bool MySQLDatabase::transfer(Account::ID fromId, const string& toUsername, double amount, string note, Transaction& outTxOut, Transaction& outTxIn, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    if (amount <= 0) { err = "Invalid amount"; return false; }
    try {
        if (!beginTx(err)) return false;
        // Get source balance
        auto rs = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(fromId)));
        double fromBal = 0.0; if (rs->next()) fromBal = rs->getDouble("balance");
        if (fromBal < amount) { rollbackTx(err); err = "Insufficient funds"; return false; }

        // Get dest id
        auto psFind = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("SELECT u.id, a.balance FROM users u JOIN accounts a ON a.user_id=u.id WHERE u.username=?"));
        psFind->setString(1, toUsername);
        auto rsDest = std::unique_ptr<sql::ResultSet>(psFind->executeQuery());
        if (!rsDest->next()) { rollbackTx(err); err = "Destination user not found"; return false; }
        auto toId = rsDest->getInt64("id");
        double toBal = rsDest->getDouble("balance");

        // Update balances
        auto ps1 = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("UPDATE accounts SET balance = balance - ? WHERE user_id = ?"));
        ps1->setDouble(1, amount);
        ps1->setInt64(2, fromId);
        ps1->executeUpdate();

        auto ps2 = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("UPDATE accounts SET balance = balance + ? WHERE user_id = ?"));
        ps2->setDouble(1, amount);
        ps2->setInt64(2, toId);
        ps2->executeUpdate();

        // New balances
        auto rsNewFrom = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(fromId)));
        double newFromBal = 0.0; if (rsNewFrom->next()) newFromBal = rsNewFrom->getDouble("balance");
        auto rsNewTo = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(toId)));
        double newToBal = 0.0; if (rsNewTo->next()) newToBal = rsNewTo->getDouble("balance");

        // Insert transactions
        auto psOut = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("INSERT INTO transactions(account_id, type, amount, note, counterparty, balance_after) VALUES(?, 'TRANSFER_OUT', ?, ?, ?, ?)"));
        psOut->setInt64(1, fromId);
        psOut->setDouble(2, amount);
        psOut->setString(3, note);
        psOut->setString(4, toUsername);
        psOut->setDouble(5, newFromBal);
        psOut->executeUpdate();

        auto psIn = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("INSERT INTO transactions(account_id, type, amount, note, counterparty, balance_after) VALUES(?, 'TRANSFER_IN', ?, ?, ?, ?)"));
        psIn->setInt64(1, toId);
        psIn->setDouble(2, amount);
        psIn->setString(3, note);
        psIn->setString(4, std::to_string(fromId));
        psIn->setDouble(5, newToBal);
        psIn->executeUpdate();

        if (!commitTx(err)) return false;
        outTxOut = Transaction{0, fromId, TransactionType::TRANSFER_OUT, amount, note, toUsername, std::chrono::system_clock::now(), newFromBal};
        outTxIn  = Transaction{0, toId,   TransactionType::TRANSFER_IN,  amount, note, "",          std::chrono::system_clock::now(), newToBal};
        return true;
    } catch (const sql::SQLException& e) { rollbackTx(err); err = e.what(); return false; }
}

bool MySQLDatabase::getBalance(Account::ID accountId, double& outBalance, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    try {
        auto rs = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT balance FROM accounts WHERE user_id=" + std::to_string(accountId)));
        if (rs->next()) { outBalance = rs->getDouble("balance"); return true; }
        err = "Account not found"; return false;
    } catch (const sql::SQLException& e) { err = e.what(); return false; }
#endif
}

bool MySQLDatabase::getTransactions(Account::ID accountId, std::vector<Transaction>& outTxs, string& err, int limit) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    try {
        auto ps = std::unique_ptr<sql::PreparedStatement>(
            conn_->prepareStatement("SELECT id, type, amount, note, counterparty, created_at, balance_after FROM transactions WHERE account_id=? ORDER BY id DESC LIMIT ?"));
        ps->setInt64(1, accountId);
        ps->setInt(2, limit);
        auto rs = std::unique_ptr<sql::ResultSet>(ps->executeQuery());
        while (rs->next()) {
            Transaction t;
            t.id = rs->getInt64("id");
            t.accountId = accountId;
            const auto typeStr = rs->getString("type");
            if (typeStr == "DEPOSIT") t.type = TransactionType::DEPOSIT;
            else if (typeStr == "WITHDRAW") t.type = TransactionType::WITHDRAW;
            else if (typeStr == "TRANSFER_OUT") t.type = TransactionType::TRANSFER_OUT;
            else t.type = TransactionType::TRANSFER_IN;
            t.amount = rs->getDouble("amount");
            t.note = rs->getString("note");
            t.counterparty = rs->getString("counterparty");
            t.balanceAfter = rs->getDouble("balance_after");
            outTxs.push_back(t);
        }
        return true;
    } catch (const sql::SQLException& e) { err = e.what(); return false; }
#endif
}

bool MySQLDatabase::listAllUsers(std::vector<Account>& outUsers, string& err) {
#ifndef HAVE_MYSQL
    err = "MySQL not available"; return false;
#else
    try {
        auto rs = std::unique_ptr<sql::ResultSet>(conn_->createStatement()->executeQuery(
            "SELECT u.id, u.username, u.is_admin, a.balance FROM users u JOIN accounts a ON a.user_id=u.id ORDER BY u.id ASC"));
        while (rs->next()) {
            outUsers.emplace_back(rs->getInt64("id"), rs->getString("username"), rs->getDouble("balance"), rs->getBoolean("is_admin"));
        }
        return true;
    } catch (const sql::SQLException& e) { err = e.what(); return false; }
#endif
}
