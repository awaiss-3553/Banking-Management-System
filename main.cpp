#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>

using namespace std;

class Customer {
private:
    int customerId;
    string name;
    string cnic;

public:
    Customer() : customerId(0), name("Unknown"), cnic("N/A") {}

    Customer(int id, const string& custName, const string& custCnic)
        : customerId(id), name(custName), cnic(custCnic) {}

    int getId() const { return customerId; }
    string getName() const { return name; }
    string getCnic() const { return cnic; }
};

class TransactionLog {
private:
    static const int MAX_TX = 20;
    string entries[MAX_TX];
    int count;

public:
    TransactionLog() : count(0) {}

    void addEntry(const string& entry) {
        if (count < MAX_TX) {
            entries[count++] = entry;
        } else {
            for (int i = 0; i < MAX_TX - 1; i++) {
                entries[i] = entries[i + 1];
            }
            entries[MAX_TX - 1] = entry;
        }
    }

    void displayLog() const {
        if (count == 0) {
            cout << "    No transactions recorded.\n";
            return;
        }
        for (int i = 0; i < count; i++) {
            cout << "    - " << entries[i] << "\n";
        }
    }
};

class Account {
protected:
    int accountNumber;
    double balance;
    Customer* owner;        // Aggregation: Customer exists independently
    TransactionLog history; // Composition: TransactionLog belongs to Account
    bool active;

public:
    static int totalAccounts;

    Account() : accountNumber(0), balance(0.0), owner(nullptr), active(true) {
        totalAccounts++;
    }

    Account(int accNo, double initialBalance, Customer* cust)
        : accountNumber(accNo), balance(initialBalance), owner(cust), active(true) {
        totalAccounts++;
        history.addEntry("Account opened with balance " + to_string(initialBalance));
    }

    virtual ~Account() {
        totalAccounts--;
    }

    int getAccountNumber() const { return accountNumber; }
    double getBalance() const { return balance; }
    bool isActive() const { return active; }
    void setActive(bool status) { active = status; }

    void deposit(double amount) {
        if (!active || amount <= 0.0) {
            cout << "Invalid deposit or inactive account.\n";
            return;
        }
        balance += amount;
        history.addEntry("Deposit: +" + to_string(amount));
        cout << "Deposit successful.\n";
    }

    virtual bool withdraw(double amount) = 0;
    virtual string getType() const = 0;
    virtual string serialize() const = 0;

    virtual void display() const {
        cout << "Acc #" << accountNumber
             << " | Type: " << getType()
             << " | Holder: " << (owner ? owner->getName() : "N/A")
             << " | Balance: " << fixed << setprecision(2) << balance
             << " | Status: " << (active ? "Active" : "Frozen") << "\n";
        history.displayLog();
    }
};

int Account::totalAccounts = 0;

class SavingsAccount : public Account {
private:
    double interestRate;

public:
    SavingsAccount(int accNo, double initialBalance, Customer* cust, double rate)
        : Account(accNo, initialBalance, cust), interestRate(rate) {}

    string getType() const override { return "Savings"; }

    bool withdraw(double amount) override {
        if (!active || amount <= 0.0 || amount > balance) {
            cout << "Withdrawal denied (insufficient balance or inactive).\n";
            return false;
        }
        balance -= amount;
        history.addEntry("Withdrawal: -" + to_string(amount));
        cout << "Withdrawal successful.\n";
        return true;
    }

    void applyInterest() {
        if (!active) return;
        double interest = balance * (interestRate / 100.0);
        balance += interest;
        history.addEntry("Interest credited: +" + to_string(interest));
    }

    string serialize() const override {
        return "SAV|" + to_string(accountNumber) + "|" +
               to_string(owner ? owner->getId() : 0) + "|" +
               to_string(balance) + "|" + to_string(active ? 1 : 0) + "|" +
               to_string(interestRate);
    }
};

class CurrentAccount : public Account {
private:
    double overdraftLimit;

public:
    CurrentAccount(int accNo, double initialBalance, Customer* cust, double limit)
        : Account(accNo, initialBalance, cust), overdraftLimit(limit) {}

    string getType() const override { return "Current"; }

    bool withdraw(double amount) override {
        if (!active || amount <= 0.0 || (balance + overdraftLimit) < amount) {
            cout << "Withdrawal denied (exceeds overdraft limit).\n";
            return false;
        }
        balance -= amount;
        history.addEntry("Withdrawal: -" + to_string(amount));
        cout << "Withdrawal successful.\n";
        return true;
    }

    string serialize() const override {
        return "CUR|" + to_string(accountNumber) + "|" +
               to_string(owner ? owner->getId() : 0) + "|" +
               to_string(balance) + "|" + to_string(active ? 1 : 0) + "|" +
               to_string(overdraftLimit);
    }
};

class Bank {
private:
    static const int MAX_CUSTOMERS = 50;
    static const int MAX_ACCOUNTS = 100;

    Customer customers[MAX_CUSTOMERS];
    int customerCount;

    Account* accounts[MAX_ACCOUNTS];
    int accountCount;

    Customer* findCustomer(int id) {
        for (int i = 0; i < customerCount; i++) {
            if (customers[i].getId() == id) {
                return &customers[i];
            }
        }
        return nullptr;
    }

    int findAccountIndex(int accNo) const {
        for (int i = 0; i < accountCount; i++) {
            if (accounts[i] != nullptr && accounts[i]->getAccountNumber() == accNo) {
                return i;
            }
        }
        return -1;
    }

    int readInt(const string& prompt) const {
        int val;
        while (true) {
            cout << prompt;
            if (cin >> val) {
                cin.ignore(10000, '\n');
                return val;
            }
            cout << "Invalid integer.\n";
            cin.clear();
            cin.ignore(10000, '\n');
        }
    }

    double readDouble(const string& prompt) const {
        double val;
        while (true) {
            cout << prompt;
            if (cin >> val) {
                cin.ignore(10000, '\n');
                return val;
            }
            cout << "Invalid number.\n";
            cin.clear();
            cin.ignore(10000, '\n');
        }
    }

public:
    Bank() : customerCount(0), accountCount(0) {
        customers[customerCount++] = Customer(101, "Ali Hassan", "35202-1111111-1");
        customers[customerCount++] = Customer(102, "Hina Tariq", "35202-2222222-2");
    }

    ~Bank() {
        for (int i = 0; i < accountCount; i++) {
            delete accounts[i];
            accounts[i] = nullptr;
        }
    }

    void openAccount() {
        if (accountCount >= MAX_ACCOUNTS) {
            cout << "Account capacity reached.\n";
            return;
        }

        int accNo = readInt("Account Number: ");
        if (accNo <= 0 || findAccountIndex(accNo) != -1) {
            cout << "Invalid or duplicate account number.\n";
            return;
        }

        int custId = readInt("Customer ID (101/102): ");
        Customer* cust = findCustomer(custId);
        if (cust == nullptr) {
            cout << "Customer not found.\n";
            return;
        }

        double initial = readDouble("Initial Deposit: ");
        if (initial < 0.0) {
            cout << "Initial deposit cannot be negative.\n";
            return;
        }

        cout << "1. Savings  2. Current\n";
        int type = readInt("Choice: ");
        if (type == 1) {
            double rate = readDouble("Interest Rate (%): ");
            accounts[accountCount++] = new SavingsAccount(accNo, initial, cust, rate);
        } else if (type == 2) {
            double limit = readDouble("Overdraft Limit: ");
            accounts[accountCount++] = new CurrentAccount(accNo, initial, cust, limit);
        } else {
            cout << "Invalid account type.\n";
            return;
        }

        cout << "Account created.\n";
    }

    void displayAll() const {
        if (accountCount == 0) {
            cout << "No accounts found.\n";
            return;
        }
        for (int i = 0; i < accountCount; i++) {
            accounts[i]->display();
        }
    }

    void performDeposit() {
        int accNo = readInt("Account Number: ");
        int idx = findAccountIndex(accNo);
        if (idx == -1) {
            cout << "Account not found.\n";
            return;
        }
        double amt = readDouble("Amount: ");
        accounts[idx]->deposit(amt);
    }

    void performWithdraw() {
        int accNo = readInt("Account Number: ");
        int idx = findAccountIndex(accNo);
        if (idx == -1) {
            cout << "Account not found.\n";
            return;
        }
        double amt = readDouble("Amount: ");
        accounts[idx]->withdraw(amt);
    }

    void transferFunds() {
        int fromAcc = readInt("From Account: ");
        int toAcc = readInt("To Account: ");
        double amt = readDouble("Transfer Amount: ");

        int fromIdx = findAccountIndex(fromAcc);
        int toIdx = findAccountIndex(toAcc);
        if (fromIdx == -1 || toIdx == -1 || fromIdx == toIdx) {
            cout << "Invalid account selection.\n";
            return;
        }
        if (accounts[fromIdx]->withdraw(amt)) {
            accounts[toIdx]->deposit(amt);
            cout << "Transfer complete.\n";
        }
    }

    void saveAccounts(const string& filename = "bank_accounts.txt") const {
        ofstream out(filename.c_str());
        if (!out) {
            cout << "Failed to open file.\n";
            return;
        }
        out << accountCount << "\n";
        for (int i = 0; i < accountCount; i++) {
            out << accounts[i]->serialize() << "\n";
        }
        out.close();
        cout << "Saved to " << filename << ".\n";
    }

    void loadAccounts(const string& filename = "bank_accounts.txt") {
        ifstream in(filename.c_str());
        if (!in) return;

        for (int i = 0; i < accountCount; i++) {
            delete accounts[i];
            accounts[i] = nullptr;
        }
        accountCount = 0;

        int count = 0;
        if (!(in >> count)) return;
        in.ignore(10000, '\n');

        for (int i = 0; i < count && accountCount < MAX_ACCOUNTS; i++) {
            string line;
            if (!getline(in, line)) break;

            string parts[6];
            int idx = 0;
            string cur = "";
            for (size_t c = 0; c < line.size(); c++) {
                if (line[c] == '|') {
                    if (idx < 6) parts[idx++] = cur;
                    cur = "";
                } else {
                    cur += line[c];
                }
            }
            if (idx < 6) parts[idx] = cur;

            string type = parts[0];
            int accNo = stoi(parts[1]);
            int custId = stoi(parts[2]);
            double bal = stod(parts[3]);
            bool active = (stoi(parts[4]) == 1);
            double extra = stod(parts[5]);

            Customer* cust = findCustomer(custId);
            Account* acc = nullptr;
            if (type == "SAV") acc = new SavingsAccount(accNo, bal, cust, extra);
            else if (type == "CUR") acc = new CurrentAccount(accNo, bal, cust, extra);

            if (acc != nullptr) {
                acc->setActive(active);
                accounts[accountCount++] = acc;
            }
        }
        in.close();
    }

    void run() {
        loadAccounts();
        while (true) {
            cout << "\n1. Open Account\n"
                 << "2. Display All Accounts\n"
                 << "3. Deposit\n"
                 << "4. Withdraw\n"
                 << "5. Transfer Funds\n"
                 << "6. Save Accounts\n"
                 << "0. Exit\n";
            int choice = readInt("Choice: ");

            if (choice == 1) openAccount();
            else if (choice == 2) displayAll();
            else if (choice == 3) performDeposit();
            else if (choice == 4) performWithdraw();
            else if (choice == 5) transferFunds();
            else if (choice == 6) saveAccounts();
            else if (choice == 0) {
                saveAccounts();
                break;
            } else {
                cout << "Invalid choice.\n";
            }
        }
    }
};

int main() {
    Bank bank;
    bank.run();
    return 0;
}
