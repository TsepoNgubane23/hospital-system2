#pragma once
#include <string>
#include <cstdint>
#include <chrono>

enum class TransactionType {
    DEPOSIT,
    WITHDRAW,
    TRANSFER_OUT,
    TRANSFER_IN
};

struct Transaction {
    std::int64_t id {0};
    std::int64_t accountId {0};
    TransactionType type {TransactionType::DEPOSIT};
    double amount {0.0};
    std::string note;
    std::string counterparty; // username if transfer
    std::chrono::system_clock::time_point timestamp {std::chrono::system_clock::now()};
    double balanceAfter {0.0};
};
