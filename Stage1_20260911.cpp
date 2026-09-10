#include <iostream>
#include <string>
#include <fstream>
#include <cstdlib>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <map>
using namespace std;
using ll = long long;

class account
{
private:
    string id, pw;

public:
    account()
    {
        id = "";
        pw = "";
    }
    account(string x, string y)
    {
        id = x;
        pw = y;
    }
    bool operator^(account user)
    {
        if (id == user.id and pw == user.pw)
        {
            return true;
        }
        else
        {
            return false;
        }
    }
    bool operator==(account user)
    {
        return (id == user.id);
    }
    bool operator<(account user)
    {
        return (id < user.id);
    }
    void show()
    {
        cout << id << ' ' << pw << endl;
        return;
    }
    string getId()
    {
        return id;
    }
    string getPw()
    {
        return pw;
    }
    void setPw(string p)
    {
        pw = p;
    }
    bool admin()
    {
        return (id == "ADMIN001");
    }
};

ll state;
map<string, account> accounts;
account user;
bool isAdmin;

void clrscr()
{
    cout << "\033[2J\033[1;1H";
    return;
}

void save()
{
    ofstream fout("customers.txt");
    fout << accounts.size() << endl;
    for (auto &x : accounts)
    {
        fout << x.second.getId() << " " << x.second.getPw() << endl;
    }
    fout.close();
}

void readfile()
{
    ifstream fin;
    fin.open("customers.txt");
    if (!fin.is_open())
    {
        ofstream create("customers.txt");
        create << "0" << endl;
        create.close();
        return;
    }
    ll temp;
    fin >> temp;
    string line;
    getline(fin, line);
    accounts.clear();
    for (ll i = 1; i < temp; i++)
    {
        getline(fin, line);
        if (line.empty())
        {
            continue;
        }
        ll k = line.find(' ');
        if (k == string::npos)
        {
            continue;
        }
        string x = line.substr(0, k);
        string y = line.substr(k + 1);
        accounts[x] = account(x, y);
    }
    fin.close();
    return;
}

bool password(string pw)
{
    if (pw.length() < 8 or pw.length() > 16)
    {
        return false;
    }
    bool up = false, low = false, num = false, sym = false;
    string symbols = "~`!@#$%^&*()_-+={[}]|\\:;\"'<,>.?/";
    for (ll i = 0; i < (ll)pw.length(); i++)
    {
        char c = pw[i];
        if (isupper(c))
        {
            up = true;
        }
        else if (islower(c))
        {
            low = true;
        }
        else if (isdigit(c))
        {
            num = true;
        }
        else if (symbols.find(c) != string::npos)
        {
            sym = true;
        }
    }
    return (up and low and num and sym);
}

void wait()
{
    cout << "\nPress <Enter> to continue...";
    cout.flush();
    string temp;
    getline(cin, temp);
}

void login()
{
    clrscr();
    cout << "SkyLink Flight Booking System\n\n";
    cout << "If you would like to quit the system, just enter an empty ID.\n\n";
    cout << "Your ID: ";
    cout.flush();
    string x;
    getline(cin, x);
    if (x.empty())
    {
        state = -1;
        return;
    }
    cout << "Password: ";
    cout.flush();
    string y;
    getline(cin, y);
    if (x == "ADMIN001" and y == "Admin@1234")
    {
        user = account(x, y);
        isAdmin = true;
        state = 2;
        cout << "Login successful!" << endl;
        wait();
        return;
    }
    if (accounts.find(x) != accounts.end() and accounts[x].getPw() == y)
    {
        user = accounts[x];
        isAdmin = false;
        state = 1;
        cout << "Login successful!" << endl;
    }
    else
    {
        cout << "User ID and password do not match!" << endl;
    }
    wait();
}

void changePassword()
{
    clrscr();
    cout << "SkyLink Flight Booking System" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Change Password" << endl
         << endl;
    cout << "Old password: ";
    string old;
    getline(cin, old);
    if (old != user.getPw())
    {
        cout << "Your password is wrong! Request cancelled." << endl;
        wait();
        return;
    }
    cout << "New password: ";
    string npw;
    getline(cin, npw);
    cout << "Confirmation: ";
    string conf;
    getline(cin, conf);
    if (npw != conf)
    {
        cout << "New passwords do NOT match! Request cancelled." << endl;
        wait();
        return;
    }
    if (!password(npw))
    {
        cout << "Your password is NOT secure! Request cancelled." << endl;
        wait();
        return;
    }
    if (isAdmin)
    {
        user.setPw(npw);
    }
    else
    {
        if (accounts.find(user.getId()) != accounts.end())
        {
            accounts[user.getId()].setPw(npw);
            user.setPw(npw);
            save();
        }
    }
    cout << "Password changed!" << endl;
    wait();
}

void addCustomer()
{
    clrscr();
    cout << "SkyLink Flight Booking System" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Add Customer" << endl
         << endl;
    cout << "Customer ID: ";
    string id;
    getline(cin, id);
    if (id.length() < 8 or id.length() > 16 or id == "ADMIN001")
    {
        cout << "Invalid ID!" << endl;
        wait();
        return;
    }
    if (accounts.find(id) != accounts.end())
    {
        cout << "Customer ID already exists!" << endl;
        wait();
        return;
    }
    cout << "Password: ";
    string pw1;
    getline(cin, pw1);
    cout << "Confirmation: ";
    string pw2;
    getline(cin, pw2);
    if (pw1 != pw2)
    {
        cout << "New passwords do not match! Request cancelled." << endl;
        wait();
        return;
    }
    if (!password(pw1))
    {
        cout << "Your password is not secure! Request cancelled." << endl;
        wait();
        return;
    }
    accounts[id] = account(id, pw1);
    save();
    cout << "Customer added successfully!" << endl;
    wait();
}

void modifyCustomer()
{
    clrscr();
    cout << "SkyLink Flight Booking System" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Modify Customer" << endl
         << endl;
    cout << "Enter Customer ID to modify: ";
    cout.flush();
    string id;
    getline(cin, id);
    if (accounts.find(id) == accounts.end())
    {
        cout << "Customer not found!" << endl;
        wait();
        return;
    }
    cout << "New password: ";
    string pw1;
    getline(cin, pw1);
    cout << "Confirmation: ";
    string pw2;
    getline(cin, pw2);
    if (pw1 != pw2)
    {
        cout << "New passwords do not match! Request cancelled." << endl;
        wait();
        return;
    }
    if (!password(pw1))
    {
        cout << "Your password is not secure! Request cancelled." << endl;
        wait();
        return;
    }
    accounts[id].setPw(pw1);
    save();
    cout << "Customer password updated successfully!" << endl;
    wait();
}

void removeCustomer()
{
    clrscr();
    cout << "SkyLink Flight Booking System" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Remove Customer" << endl
         << endl;
    cout << "Enter Customer ID to remove: ";
    string id;
    getline(cin, id);
    if (accounts.find(id) == accounts.end())
    {
        cout << "Customer not found!" << endl;
        wait();
        return;
    }
    cout << "Are you sure? (Y/N): ";
    string c;
    getline(cin, c);
    if (c == "Y" or c == "y")
    {
        accounts.erase(id);
        save();
        cout << "Customer removed successfully!" << endl;
    }
    else if (c == "N" or c == "n")
    {
        cout << "Request cancelled." << endl;
    }
    wait();
}

void manageCustomers()
{
    while (true)
    {
        clrscr();
        cout << "SkyLink Flight Booking System" << endl;
        cout << user.getId() << endl
             << endl;
        cout << "Manage Customers" << endl
             << endl;
        cout << "Please choose from the following:" << endl;
        cout << "1. Add Customer" << endl;
        cout << "2. Modify Customer" << endl;
        cout << "3. Remove Customer" << endl;
        cout << "4. Back to Main Menu" << endl;
        cout << endl;
        cout << "Enter your choice: ";
        string temp;
        getline(cin, temp);
        ll ch = temp.empty() ? 0 : temp[0] - '0';
        if (ch == 1)
        {
            addCustomer();
        }
        else if (ch == 2)
        {
            modifyCustomer();
        }
        else if (ch == 3)
        {
            removeCustomer();
        }
        else if (ch == 4)
        {
            break;
        }
        else
        {
            cout << "Invalid choice." << endl;
            wait();
        }
    }
}

void menu(ll &choice)
{
    clrscr();
    cout << "SkyLink Flight Booking System" << endl;
    if (state == 1)
    {
        cout << user.getId() << endl
             << endl;
        cout << "Please choose from the following:" << endl;
        cout << "1. Change Password" << endl;
        cout << "2. Logout" << endl;
    }
    else if (state == 2)
    {
        cout << user.getId() << endl
             << endl;
        cout << "Please choose from the following:" << endl;
        cout << "1. Change Password" << endl;
        cout << "2. Manage Customers" << endl;
        cout << "3. Logout" << endl;
    }
    cout << endl;
    cout << "Enter your choice: ";
    string temp;
    getline(cin, temp);
    choice = temp.empty() ? 0 : temp[0] - '0';
    return;
}

void process(ll choice)
{
    if (state == 1)
    {
        if (choice == 1)
        {
            changePassword();
        }
        else if (choice == 2)
        {
            cout << "Logout successful!" << endl;
            state = 0;
            isAdmin = false;
            user = account();
            wait();
        }
        else
        {
            cout << "Invalid choice." << endl;
            wait();
        }
    }
    else if (state == 2)
    {
        if (choice == 1)
        {
            changePassword();
        }
        else if (choice == 2)
        {
            manageCustomers();
        }
        else if (choice == 3)
        {
            cout << "Logout successful!" << endl;
            state = 0;
            isAdmin = false;
            user = account();
            wait();
        }
        else
        {
            cout << "Invalid choice." << endl;
            wait();
        }
    }
}

int main()
{
    isAdmin = false;
    readfile();
    state = 0;
    ll choice;
    while (state >= 0)
    {
        if (state == 0)
        {
            login();
        }
        else
        {
            menu(choice);
            process(choice);
        }
    }

    return 0;
}