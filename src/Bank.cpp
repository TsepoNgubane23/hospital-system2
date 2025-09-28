#include "Bank.h"
#include <fstream>
#include <iostream>

Bank::Bank(std::unique_ptr<IDatabase> db) : db_(std::move(db)) {}

bool Bank::signUp(const std::string& username, const std::string& password, bool isAdmin, Account& outAccount, std::string& err) {
    if (!Security::isValidUsername(username)) { err = "Invalid username (3-32 chars, alnum/._-)"; return false; }
    if (password.size() < 6) { err = "Password too short"; return false; }
    const auto hash = Security::sha256(password);
    return db_->createAccount(username, hash, isAdmin, outAccount, err);
}

std::optional<Account> Bank::login(const std::string& username, const std::string& password, std::string& err) {
    const auto hash = Security::sha256(password);
    return db_->authenticate(username, hash, err);
}

bool Bank::deposit(Account::ID accountId, double amount, const std::string& note, Transaction& outTx, std::string& err) {
    if (!Security::isValidAmount(amount)) { err = "Invalid amount"; return false; }
    return db_->deposit(accountId, amount, note, outTx, err);
}

bool Bank::withdraw(Account::ID accountId, double amount, const std::string& note, Transaction& outTx, std::string& err) {
    if (!Security::isValidAmount(amount)) { err = "Invalid amount"; return false; }
    return db_->withdraw(accountId, amount, note, outTx, err);
}

bool Bank::transfer(Account::ID fromId, const std::string& toUsername, double amount, const std::string& note, Transaction& outTxOut, Transaction& outTxIn, std::string& err) {
    if (!Security::isValidAmount(amount)) { err = "Invalid amount"; return false; }
    if (!Security::isValidUsername(toUsername)) { err = "Invalid destination username"; return false; }
    return db_->transfer(fromId, toUsername, amount, note, outTxOut, outTxIn, err);
}

bool Bank::exportTransactionsCSV(Account::ID accountId, const std::string& filePath, std::string& err) {
    std::vector<Transaction> txs;
    if (!db_->getTransactions(accountId, txs, err, 1000)) return false;
    std::ofstream out(filePath);
    if (!out) { err = "Cannot open file"; return false; }
    out << "id,type,amount,note,counterparty,balance_after\n";
    for (const auto& t : txs) {
        std::string typeStr = (t.type==TransactionType::DEPOSIT?"DEPOSIT": t.type==TransactionType::WITHDRAW?"WITHDRAW": t.type==TransactionType::TRANSFER_OUT?"TRANSFER_OUT":"TRANSFER_IN");
        out << t.id << ',' << typeStr << ',' << t.amount << ',' << '"' << t.note << '"' << ',' << t.counterparty << ',' << t.balanceAfter << "\n";
    }
    return true;
}

bool Bank::listAllUsers(std::vector<Account>& outUsers, std::string& err) {
    return db_->listAllUsers(outUsers, err);
}

bool Bank::getBalance(Account::ID accountId, double& outBalance, std::string& err) {
    return db_->getBalance(accountId, outBalance, err);
}
