/*
Project Title: Monthly Money Coach - Pro Sidebar Terminal
Student Name: Sree Vishnu M.S
Register No: 25BCE5223
*/

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <emscripten.h>

using namespace std;

void syncUI() { emscripten_sleep(1); }

class Expense {
private:
    string date, category, note;
    double amount;
public:
    Expense(string d, string c, double a, string n) : date(d), category(c), amount(a), note(n) {}
    string getCategory() const { return category; }
    double getAmount() const { return amount; }
    
    void display() const {
        cout << " [REC] " << date << " | " << left << setw(10) << category << " | $" << amount << " | " << note << endl;
        syncUI();
    }
    string toFileString() const {
        return date + "," + category + "," + to_string(amount) + "," + note;
    }
};

class BudgetManager {
private:
    vector<Expense> expenses;
    double monthlyBudget;
public:
    // Constructor handles initial file loading
    BudgetManager(double budget) : monthlyBudget(budget) { load(); }

    void load() {
        ifstream f("expenses.txt");
        if(!f.is_open()) return;
        string d, c, a, n;
        while (getline(f, d, ',') && getline(f, c, ',') && getline(f, a, ',') && getline(f, n)) {
            expenses.emplace_back(d, c, stod(a), n);
        }
        f.close();
    }

    void add(string d, string c, double a, string n) {
        Expense newExp(d, c, a, n);
        expenses.push_back(newExp);
        ofstream f("expenses.txt", ios::app);
        f << newExp.toFileString() << endl;
        f.close();
        cout << "[SUCCESS] Entry Saved. $" << a << " logged under " << c << ".\n"; syncUI();
        checkBudget();
    }

    void show() {
        cout << "\n--- CURRENT LEDGER ---\n"; syncUI();
        if(expenses.empty()) { cout << "No data found.\n"; syncUI(); return; }
        for (const auto& e : expenses) e.display();
    }

    void search(string cat) {
        cout << "\n--- SEARCH RESULTS: " << cat << " ---\n"; syncUI();
        bool found = false;
        for (const auto& e : expenses) {
            if (e.getCategory() == cat) { e.display(); found = true; }
        }
        if (!found) { cout << "No records found for this category.\n"; syncUI(); }
    }

    void generateReport() {
        cout << "\n--- MONTHLY REPORT ---\n"; syncUI();
        double total = 0;
        vector<string> cats = {"Food", "Transport", "Rent", "Shopping", "Other"};
        
        for (const string& c : cats) {
            double catTotal = 0;
            for (const auto& e : expenses) {
                if (e.getCategory() == c) catTotal += e.getAmount();
            }
            if (catTotal > 0) {
                cout << " > " << left << setw(10) << c << ": $" << catTotal << "\n"; syncUI();
                total += catTotal;
            }
        }
        cout << "------------------------\n"; syncUI();
        cout << " TOTAL SPENT:    $" << total << "\n"; syncUI();
        cout << " MONTHLY BUDGET: $" << monthlyBudget << "\n"; syncUI();
        checkBudget();
    }

    void checkBudget() {
        double total = 0;
        for (const auto& e : expenses) total += e.getAmount();
        if (total > monthlyBudget) {
            cout << "\n [!!!] BUDGET WARNING: You have exceeded your limit of $" << monthlyBudget << "!\n"; syncUI();
        }
    }
};

string getSidebarInput(const char* placeholder) {
    EM_ASM({
        document.getElementById('userInput').value = ""; 
        document.getElementById('userInput').placeholder = UTF8ToString($0);
        document.getElementById('userInput').focus();
        window.inputReady = false;
    }, placeholder);

    while (!EM_ASM_INT({ return window.inputReady; })) {
        emscripten_sleep(50);
    }

    char buf[100];
    EM_ASM({ stringToUTF8(window.lastInput, $0, $1); }, buf, 100);
    return string(buf);
}

int main() {
    cout << ">> SYSTEM BOOTING...\n"; syncUI();
    
    string b_str = getSidebarInput("Enter Monthly Budget Limit");
    double b = 0;
    try { 
        b = stod(b_str); 
        if (b <= 0) throw 1;
    } catch(...) { 
        b = 5000; // Failsafe default budget
        cout << " [!] Invalid budget entered. Defaulting to $5000.\n"; syncUI();
    }
    
    BudgetManager manager(b);
    cout << ">> TERMINAL READY. BUDGET SET TO $" << b << "\n"; syncUI();

    while (true) {
        cout << "\n====================================\n";
        cout << " 1. NEW ENTRY | 2. VIEW LEDGER\n 3. SEARCH    | 4. REPORTS\n 5. EXIT\n";
        cout << "====================================\n"; syncUI();

        string choice = getSidebarInput("Enter Choice (1-5)");

        if (choice == "1") {
            string d = getSidebarInput("Date (DD-MM)");
            cout << " > Date: " << d << endl; syncUI();
            
            string c = getSidebarInput("Category (Food/Transport/Rent/Shopping/Other)");
            cout << " > Category: " << c << endl; syncUI();
            
            string a_str = getSidebarInput("Amount");
            try {
                double a = stod(a_str);
                if (a <= 0) throw 1;
                cout << " > Amount: $" << a << endl; syncUI();
                
                string n = getSidebarInput("Note");
                manager.add(d, c, a, n);
            } catch (...) {
                cout << " [ERROR] Invalid amount. Must be a positive number.\n"; syncUI();
            }
        } 
        else if (choice == "2") manager.show();
        else if (choice == "3") {
            string s = getSidebarInput("Enter Category");
            manager.search(s);
        }
        else if (choice == "4") manager.generateReport();
        else if (choice == "5") { 
            cout << "\n>> SHUTTING DOWN TERMINAL. GOODBYE!\n"; syncUI(); 
            break; 
        } 
        else { 
            cout << "\n [!] PLEASE ENTER A VALID COMMAND (1-5)\n"; syncUI(); 
        }
    }
    return 0;
}
