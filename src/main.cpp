#include <iostream>
#include <memory>
#include <cstdlib>
#include <limits>
#include "Bank.h"
#include "MySQLDatabase.h"

static std::unique_ptr<IDatabase> makeDbFromEnv() {
    const char* host = std::getenv("DB_HOST"); if (!host) host = "127.0.0.1";
    const char* port = std::getenv("DB_PORT"); int p = port ? std::atoi(port) : 3306;
    const char* user = std::getenv("DB_USER"); if (!user) user = "root";
    const char* pass = std::getenv("DB_PASS"); if (!pass) pass = "";
    const char* name = std::getenv("DB_NAME"); if (!name) name = "bank_db";
    return std::make_unique<MySQLDatabase>(host, p, user, pass, name);
}

static void clearCin() { std::cin.clear(); std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); }

int main() {
    auto db = makeDbFromEnv();
    if (!db->connect()) { std::cerr << "Failed to connect to DB. Configure env vars DB_HOST/DB_PORT/DB_USER/DB_PASS/DB_NAME and MySQL Connector/C++ paths in CMake."; return 1; }
    Bank bank(std::move(db));

    std::optional<Account> current;
    while (true) {
        if (!current) {
            std::cout << "\n== Banking System ==\n";
            std::cout << "1) Sign Up\n2) Login\n0) Exit\n> ";
            int choice; if (!(std::cin >> choice)) { clearCin(); continue; }
            clearCin();
            if (choice == 0) break;
            if (choice == 1) {
                std::string username; std::cout << "Username: "; std::getline(std::cin, username);
                std::string pwd = Security::promptPasswordMasked("Password: ");
                std::string err; Account acc;
                if (!Security::isValidUsername(username)) { std::cout << "Invalid username\n"; continue; }
                bool isAdmin = false;
                if (username == "admin") { std::cout << "Create as admin? (y/N): "; char c; std::cin.get(c); clearCin(); isAdmin = (c=='y'||c=='Y'); }
                if (bank.signUp(username, pwd, isAdmin, acc, err)) { std::cout << "Account created.\n"; }
                else { std::cout << "Error: " << err << "\n"; }
            } else if (choice == 2) {
                std::string username; std::cout << "Username: "; std::getline(std::cin, username);
                std::string pwd = Security::promptPasswordMasked("Password: ");
                std::string err; auto acc = bank.login(username, pwd, err);
                if (acc) { current = acc; std::cout << "Logged in as " << acc->getUsername() << "\n"; }
                else { std::cout << "Login failed. " << err << "\n"; }
            }
        } else {
            std::cout << "\n== Menu (" << current->getUsername() << ") ==\n";
            std::cout << "1) Balance\n2) Deposit\n3) Withdraw\n4) Transfer\n5) Export CSV\n";
            if (current->isAdmin()) std::cout << "6) List Users (Admin)\n";
            std::cout << "9) Logout\n0) Exit\n> ";
            int choice; if (!(std::cin >> choice)) { clearCin(); continue; }
            clearCin();
            if (choice == 0) break;
            if (choice == 9) { current.reset(); continue; }
            std::string err;
            if (choice == 1) {
                double bal = 0.0; 
                if (bank.getBalance(current->getId(), bal, err)) {
                    std::cout << "Current balance: " << bal << "\n";
                } else {
                    std::cout << "Error: " << err << "\n";
                }
            } else if (choice == 2) {
                std::cout << "Amount: "; double amt; if (!(std::cin >> amt)) { clearCin(); continue; } clearCin();
                Transaction tx; if (bank.deposit(current->getId(), amt, "", tx, err)) {
                    std::cout << "Deposited. New balance: " << tx.balanceAfter << "\n";
                } else { std::cout << "Error: " << err << "\n"; }
            } else if (choice == 3) {
                std::cout << "Amount: "; double amt; if (!(std::cin >> amt)) { clearCin(); continue; } clearCin();
                Transaction tx; if (bank.withdraw(current->getId(), amt, "", tx, err)) {
                    std::cout << "Withdrawn. New balance: " << tx.balanceAfter << "\n";
                } else { std::cout << "Error: " << err << "\n"; }
            } else if (choice == 4) {
                std::string to; std::cout << "To username: "; std::getline(std::cin, to);
                std::cout << "Amount: "; double amt; if (!(std::cin >> amt)) { clearCin(); continue; } clearCin();
                Transaction txOut, txIn; if (bank.transfer(current->getId(), to, amt, "", txOut, txIn, err)) {
                    std::cout << "Transferred. New balance: " << txOut.balanceAfter << "\n";
                } else { std::cout << "Error: " << err << "\n"; }
            } else if (choice == 5) {
                std::string path; std::cout << "File path: "; std::getline(std::cin, path);
                if (bank.exportTransactionsCSV(current->getId(), path, err)) std::cout << "Exported." << "\n"; else std::cout << "Error: " << err << "\n";
            } else if (choice == 6 && current->isAdmin()) {
                std::vector<Account> users; if (bank.listAllUsers(users, err)) {
                    std::cout << "ID\tUsername\tBalance\tAdmin\n";
                    for (auto& u : users) std::cout << u.getId() << '\t' << u.getUsername() << '\t' << u.getBalance() << '\t' << (u.isAdmin()?"Y":"N") << '\n';
                } else { std::cout << "Error: " << err << "\n"; }
            }
        }
    }
    std::cout << "Goodbye!\n";
}
