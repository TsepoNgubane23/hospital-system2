#include "Account.h"

Account::Account(ID id, std::string username, double balance, bool isAdmin)
    : id_(id), username_(std::move(username)), balance_(balance), isAdmin_(isAdmin) {}
