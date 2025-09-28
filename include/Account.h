#pragma once
#include <string>
#include <cstdint>

class Account {
public:
    using ID = std::int64_t;

    Account() = default;
    Account(ID id, std::string username, double balance, bool isAdmin);

    ID getId() const { return id_; }
    const std::string& getUsername() const { return username_; }
    double getBalance() const { return balance_; }
    bool isAdmin() const { return isAdmin_; }

    void setBalance(double b) { balance_ = b; }

private:
    ID id_ {0};
    std::string username_;
    double balance_ {0.0};
    bool isAdmin_ {false};
};
