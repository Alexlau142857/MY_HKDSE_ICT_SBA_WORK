#include <iostream>
#include <string>
#include <fstream>
#include <map>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <ctime>
using namespace std;
using ll = long long;

#ifdef _WIN32
#include <conio.h>
ll getKey()
{
    return _getch();
}
#endif

const string SYMBOLS = "~`!@#$%^&*()_-+={[}]|\\:;\"'<,>.?/";
const ll IDMIN = 8;
const ll IDMAX = 16;
const ll MAX_TRY = 5;
const ll LOCK_TIME = 30; // 30s per lock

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
};

ll state;
/*
state = 0 : login
state = 1 : main menu
state = 2 : admin main menu
state = -1: quit my life
*/
map<string, account> admins;
map<string, account> accounts;
map<string, ll> wrongTimes;
map<string, time_t> lockedAt;
account user;
bool isAdmin;

void clrscr()
{
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[1;1H";
#endif
}

string trim(string s)
{
    ll a = 0, b = (ll)s.length();
    while (a < b and isspace(s[a]))
    {
        a++;
    }
    while (b > a and isspace(s[b - 1]))
    {
        b--;
    }
    return s.substr(a, b - a);
}

string readLine()
{
    string s;
    if (!getline(cin, s))
    {
        state = -1;
        return "";
    }
    return trim(s);
}

void wait()
{
    cout << endl
         << "Press <Enter> to continue...";
    cout.flush();
    string temp;
    if (!getline(cin, temp))
    {
        state = -1;
    }
    return;
}

// really difficult tired
string hidePassword(string temp)
{
    cout << temp;
    cout.flush();
    string pw = "";
    bool show = false;
    while (true)
    {
        ll ch = getKey();
        if (ch == 13 or ch == 10) // enter
        {
            cout << endl;
            break;
        }
        else if (ch == 8 or ch == 127) // backspace
        {
            if (!pw.empty())
            {
                pw.erase(pw.length() - 1);
                cout << "\b \b"; // go back
                cout.flush();
            }
        }
        else if (ch == 9) // Core part ar:: use "tab" to hide or show the password
        {
            for (ll i = 0; i < (ll)pw.length(); i++)
            {
                cout << "\b \b";
            }
            show = !show;
            for (ll i = 0; i < (ll)pw.length(); i++)
            {
                if (show)
                {
                    cout << pw[i];
                }
                else
                {
                    cout << '*';
                }
            }
            cout.flush();
        }
        else if (ch >= 32 and ch <= 126)
        {
            pw += (char)ch;
            if (show)
            {
                cout << (char)ch;
            }
            else
            {
                cout << '*';
            }
            cout.flush();
        }
        else if (ch < 0) // end of input
        {
            state = -1;
            cout << endl;
            break;
        }
    }
    return pw;
}

void saveAdmins()
{
    ofstream fout("admins.txt");
    fout << admins.size() << endl;
    for (auto &x : admins)
    {
        fout << x.second.getId() << " " << x.second.getPw() << endl;
    }
    fout.close();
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
    return;
}

void readAdmins()
{
    admins.clear();
    ifstream fin("admins.txt");
    if (!fin.is_open())
    {
        admins["ADMIN001"] = account("ADMIN001", "Admin@1234");
        saveAdmins();
        return;
    }
    ll n = 0;
    fin >> n;
    string id, pw;
    for (ll i = 0; i < n; i++)
    {
        if (!(fin >> id >> pw))
        {
            break;
        }
        admins[id] = account(id, pw);
    }
    fin.close();
    if (admins.empty())
    {
        admins["ADMIN001"] = account("ADMIN001", "Admin@1234");
        saveAdmins();
    }
    return;
}

void readfile()
{
    accounts.clear();
    ifstream fin("customers.txt");
    if (!fin.is_open())
    {
        accounts["C1234567"] = account("C1234567", "Travel+7%");
        save();
        return;
    }
    ll n = 0;
    fin >> n;
    string id, pw;
    for (ll i = 0; i < n; i++)
    {
        if (!(fin >> id >> pw))
        {
            break;
        }
        accounts[id] = account(id, pw);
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
    bool up = false, low = false, num = false, symbol = false;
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
        else if (SYMBOLS.find(c) != string::npos)
        {
            symbol = true;
        }
        else
        {
            return false;
        }
    }
    return (up and low and num and symbol);
}

bool validId(string id)
{
    if ((ll)id.length() < IDMIN or (ll) id.length() > IDMAX)
    {
        return false;
    }
    for (ll i = 0; i < (ll)id.length(); i++)
    {
        if (!isalnum(id[i]))
        {
            return false;
        }
    }
    return true;
}

void showRules()
{
    cout << "Password rules:" << endl;
    cout << "  1. length between 8 and 16" << endl;
    cout << "  2. at least one capital letter, one small letter and one number" << endl;
    cout << "  3. at least one symbol from  " << SYMBOLS << endl;
    cout << "(Press <Tab> while typing to show or hide your password.)" << endl
         << endl;
    return;
}

void login()
{
    clrscr();
    cout << "<<SkyLink Flight Booking System>>" << endl
         << endl;
    cout << "Tips:: If you would like to quit the system, just enter an empty ID." << endl
         << endl;
    cout << "Your ID: ";
    cout.flush();
    string x = readLine();
    if (state < 0)
    {
        return;
    }
    if (x.empty())
    {
        state = -1;
        return;
    }
    if (MAX_TRY > 0 and wrongTimes[x] >= MAX_TRY)
    {
        ll left = LOCK_TIME - (ll)difftime(time(NULL), lockedAt[x]);
        if (left > 0)
        {
            cout << "This account is locked! Please try again after "
                 << left << " second(s)." << endl;
            wait();
            return;
        }
        wrongTimes[x] = 0;
    }
    string y = hidePassword("Password: ");
    if (state < 0)
    {
        return;
    }
    if (admins.find(x) != admins.end() and (admins[x] ^ account(x, y)))
    {
        user = admins[x];
        isAdmin = true;
        state = 2;
        wrongTimes[x] = 0;
        cout << "Login successful!" << endl;
    }
    else if (accounts.find(x) != accounts.end() and (accounts[x] ^ account(x, y)))
    {
        user = accounts[x];
        isAdmin = false;
        state = 1;
        wrongTimes[x] = 0;
        cout << "Login successful!" << endl;
    }
    else
    {
        cout << "User ID and password do not match!" << endl;
        if (MAX_TRY > 0)
        {
            wrongTimes[x]++;
            lockedAt[x] = time(NULL);
            ll left = MAX_TRY - wrongTimes[x];
            if (left > 0)
            {
                cout << "(" << left << " trial(s) left before this account is locked.)" << endl;
            }
            else
            {
                cout << "(This account is locked for " << LOCK_TIME << " seconds.)" << endl;
            }
        }
    }
    wait();
    return;
}

void changePassword()
{
    clrscr();
    cout << "<<SkyLink Flight Booking System>>" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Change Password" << endl
         << endl;
    showRules();

    string old = hidePassword("Old password: ");
    if (state < 0)
    {
        return;
    }
    if (old != user.getPw())
    {
        cout << "Your password is wrong! Request cancelled." << endl;
        wait();
        return;
    }
    string npw = hidePassword("New password: ");
    string conf = hidePassword("Confirmation: ");
    if (state < 0)
    {
        return;
    }
    if (npw != conf)
    {
        cout << "New passwords do not match! Request cancelled." << endl;
        wait();
        return;
    }
    if (!password(npw))
    {
        cout << "Your password is not secure! Request cancelled." << endl;
        wait();
        return;
    }
    if (npw == old)
    {
        cout << "Your new password is the same as the old one! Request cancelled." << endl;
        wait();
        return;
    }
    user.setPw(npw);
    if (isAdmin)
    {
        admins[user.getId()].setPw(npw);
        saveAdmins();
    }
    else
    {
        accounts[user.getId()].setPw(npw);
        save();
    }
    cout << "Password changed!" << endl;
    wait();
    return;
}

void showCustomers()
{
    cout << "Customers in the system (" << accounts.size() << "):" << endl;
    if (accounts.empty())
    {
        cout << "  (none)" << endl;
    }
    else
    {
        ll cnt = 0;
        cout << "  ";
        for (auto &x : accounts)
        {
            cout << x.first << "  ";
            cnt++;
            if (cnt % 5 == 0)
            {
                cout << endl
                     << "  ";
            }
        }
        cout << endl;
    }
    cout << endl;
    return;
}

void addCustomer()
{
    clrscr();
    cout << "<<SkyLink Flight Booking System>>" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Add Customer" << endl
         << endl;
    cout << "ID rules: 8 to 16 letters or digits, no space." << endl;
    showRules();
    cout << "(Give an empty ID to go back.)" << endl
         << endl;

    cout << "Customer ID: ";
    cout.flush();
    string id = readLine();
    if (state < 0 or id.empty())
    {
        return;
    }
    if (!validId(id))
    {
        cout << "Invalid ID! Request cancelled." << endl;
        wait();
        return;
    }
    if (admins.find(id) != admins.end())
    {
        cout << "This ID belongs to an administrator! Request cancelled." << endl;
        wait();
        return;
    }
    if (accounts.find(id) != accounts.end())
    {
        cout << "Customer ID already exists! Request cancelled." << endl;
        wait();
        return;
    }
    string pw1 = hidePassword("Password: ");
    string pw2 = hidePassword("Confirmation: ");
    if (state < 0)
    {
        return;
    }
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
    return;
}

void modifyCustomer()
{
    clrscr();
    cout << "<<SkyLink Flight Booking System>>" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Modify Customer" << endl
         << endl;
    showCustomers();
    cout << "(Give an empty ID to go back.)" << endl
         << endl;

    cout << "Enter Customer ID to modify: ";
    cout.flush();
    string id = readLine();
    if (state < 0 or id.empty())
    {
        return;
    }
    if (accounts.find(id) == accounts.end())
    {
        cout << "Customer not found! Request cancelled." << endl;
        wait();
        return;
    }
    cout << endl;
    showRules();
    string pw1 = hidePassword("New password: ");
    string pw2 = hidePassword("Confirmation: ");
    if (state < 0)
    {
        return;
    }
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
    wrongTimes[id] = 0;
    cout << "Customer password updated successfully!" << endl;
    wait();
    return;
}

void removeCustomer()
{
    clrscr();
    cout << "<<SkyLink Flight Booking System>>" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Remove Customer" << endl
         << endl;
    showCustomers();
    cout << "(Give an empty ID to go back.)" << endl
         << endl;

    cout << "Enter Customer ID to remove: ";
    cout.flush();
    string id = readLine();
    if (state < 0 or id.empty())
    {
        return;
    }
    if (accounts.find(id) == accounts.end())
    {
        cout << "Customer not found! Request cancelled." << endl;
        wait();
        return;
    }
    cout << "Are you sure to remove " << id << "? (Y/N): ";
    cout.flush();
    string c = readLine();
    if (state < 0)
    {
        return;
    }
    if (c == "Y" or c == "y")
    {
        accounts.erase(id);
        wrongTimes.erase(id);
        lockedAt.erase(id);
        save();
        cout << "Customer removed successfully!" << endl;
    }
    else
    {
        cout << "Request cancelled." << endl;
    }
    wait();
    return;
}

void manageCustomers()
{
    while (state >= 0)
    {
        clrscr();
        cout << "<<SkyLink Flight Booking System>>" << endl;
        cout << user.getId() << endl
             << endl;
        cout << "Manage Customers" << endl
             << endl;
        cout << "Please choose from the following:" << endl;
        cout << "1. Add Customer" << endl;
        cout << "2. Modify Customer" << endl;
        cout << "3. Remove Customer" << endl;
        cout << "4. Back to Main Menu" << endl
             << endl;
        cout << "Enter your choice: ";
        cout.flush();
        string temp = readLine();
        if (state < 0)
        {
            return;
        }
        ll ch = 0;
        if (temp.length() == 1 and isdigit((char)temp[0]))
        {
            ch = temp[0] - '0';
        }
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
    return;
}

void menu(ll &choice)
{
    clrscr();
    cout << "<<SkyLink Flight Booking System>>" << endl;
    cout << user.getId() << endl
         << endl;
    cout << "Please choose from the following:" << endl;
    if (state == 1) // customer
    {
        cout << "1. Change Password" << endl;
        cout << "2. Book Flights" << endl;
        cout << "3. Browse Booked Flights" << endl;
        cout << "4. Logout" << endl;
    }
    else if (state == 2) // admin
    {
        cout << "1. Change Password" << endl;
        cout << "2. Manage Customers" << endl;
        cout << "3. Manage Flight Spots" << endl;
        cout << "4. Manage Flights" << endl;
        cout << "5. Logout" << endl;
    }
    cout << endl;
    cout << "Enter your choice: ";
    cout.flush();
    string temp = readLine();
    choice = 0;
    if (temp.length() == 1 and isdigit((char)temp[0]))
    {
        choice = temp[0] - '0';
    }
    return;
}

void logout()
{
    cout << "Logout successful!" << endl;
    state = 0;
    isAdmin = false;
    user = account();
    wait();
    return;
}

void soon()
{
    cout << "Lazy tag:: TODO" << endl;
    wait();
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
        else if (choice == 2 or choice == 3)
        {
            soon();
        }
        else if (choice == 4)
        {
            logout();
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
        else if (choice == 3 or choice == 4)
        {
            soon();
        }
        else if (choice == 5)
        {
            logout();
        }
        else
        {
            cout << "Invalid choice." << endl;
            wait();
        }
    }
    return;
}

int main()
{
    isAdmin = false;
    readAdmins();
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
            if (state < 0)
            {
                break;
            }
            process(choice);
        }
    }
    clrscr();
    cout << "Thank you for using " << "SkyLink Flight Booking System" << "!" << endl;
    return 0;
}