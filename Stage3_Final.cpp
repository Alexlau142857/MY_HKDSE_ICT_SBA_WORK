#include <iostream>
#include <string>
#include <fstream>
#include <map>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <random>
using namespace std;
using ll = long long;

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>
ll getKey()
{
    return _getch();
}
#else
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
ll getKey()
{
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    int ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}
#endif

const string SYM = "~`!@#$%^&*()_-+={[}]|\\:;\"'<,>.?/";
const ll IDMIN = 8, IDMAX = 16, MAXTRY = 5, LOCKT = 30;
const ll EL_P = 100003, EL_G = 2, PRIV_KEY = 12345;
mt19937 gen(random_device{}());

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
    bool operator^(account u) { return id == u.id && pw == u.pw; }
    bool operator==(account u) { return id == u.id; }
    bool operator<(account u) { return id < u.id; }
    string getId() { return id; }
    string getPw() { return pw; }
    void setPw(string p) { pw = p; }
};

struct spot
{
    string id, name;
    ll tz;
};

struct flight
{
    string num, dep, dest, dur, date, time;
};

struct booking
{
    string cid, fnum, seat;
};

struct arrInfo
{
    string date, time;
    ll diff;
};

ll state;
map<string, account> admins, accounts;
map<string, ll> wrong;
map<string, time_t> lockt;
account user;
bool isAdmin;
map<string, spot> spots;
map<string, flight> flights;
vector<booking> bookings;

bool useColor = false;
bool colorInit = false;

void initConsoleStyle()
{
    if (colorInit)
    {
        return;
    }
    colorInit = true;
#ifdef _WIN32
    DWORD mode = 0;
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(hOut, &mode))
    {
        SetConsoleMode(hOut, mode | 0x0004);
        useColor = true;
    }
#else
    if (isatty(STDOUT_FILENO))
    {
        useColor = true;
    }
#endif
}

string clr(string code)
{
    return useColor ? code : "";
}

string C_RESET() { return clr("\033[0m"); }
string C_BOLD() { return clr("\033[1m"); }
string C_CYAN() { return clr("\033[96m"); }
string C_GREEN() { return clr("\033[92m"); }
string C_RED() { return clr("\033[91m"); }
string C_YELLOW() { return clr("\033[93m"); }
string C_GRAY() { return clr("\033[90m"); }
string C_WHITE() { return clr("\033[97m"); }

void printOk(string msg)
{
    cout << C_GREEN() << "[OK] " << msg << C_RESET() << '\n';
}

void printErr(string msg)
{
    cout << C_RED() << "[!] " << msg << C_RESET() << '\n';
}

void printTip(string msg)
{
    cout << C_YELLOW() << "[Tip] " << msg << C_RESET() << '\n';
}

void printSectionTitle(string title)
{
    cout << C_CYAN() << C_BOLD() << "=== " << title << " ===" << C_RESET() << "\n\n";
}

void printMenuOption(ll idx, string label)
{
    cout << "  " << C_CYAN() << "[" << idx << "]" << C_RESET() << " " << label << '\n';
}

string seatStatusTag(ll seatsLeft)
{
    if (seatsLeft <= 0)
    {
        return C_RED() + "[FULL]" + C_RESET();
    }
    else if (seatsLeft <= 20)
    {
        return C_RED() + "[Almost Full]" + C_RESET();
    }
    else if (seatsLeft <= 60)
    {
        return C_YELLOW() + "[Filling Fast]" + C_RESET();
    }
    return C_GREEN() + "[Open]" + C_RESET();
}

void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[1;1H";
#endif
}

ll getConsoleWidth()
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi))
    {
        ll w = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        if (w > 0)
        {
            return w;
        }
    }
#else
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0)
    {
        return (ll)w.ws_col;
    }
#endif
    return 80;
}

string centerInBox(string s, ll innerW)
{
    if ((ll)s.length() >= innerW)
    {
        return s.substr(0, innerW);
    }
    ll leftPad = (innerW - (ll)s.length()) / 2;
    ll rightPad = innerW - (ll)s.length() - leftPad;
    return string(leftPad, ' ') + s + string(rightPad, ' ');
}

void printCentered(string s)
{
    ll w = getConsoleWidth();
    ll pad = (w - (ll)s.length()) / 2;
    if (pad > 0)
    {
        cout << string(pad, ' ');
    }
    cout << s << '\n';
}

void printHeader(bool showUser = true)
{
    initConsoleStyle();
    clearScreen();
    ll w = getConsoleWidth();
    if (w < 60)
    {
        w = 60;
    }
    if (w > 96)
    {
        w = 96;
    }
    ll inner = w - 2;
    string bar = "+" + string(inner, '=') + "+";
    cout << C_CYAN() << bar << C_RESET() << '\n';
    cout << C_CYAN() << "|" << C_WHITE() << C_BOLD()
         << centerInBox("<< SkyLink Flight Booking System >>", inner)
         << C_RESET() << C_CYAN() << "|" << C_RESET() << '\n';

    time_t now = time(0);
    tm cur;
    bool hasTime = false;
#ifdef _WIN32
    hasTime = (localtime_s(&cur, &now) == 0);
#else
    hasTime = (localtime_r(&now, &cur) != 0);
#endif
    string sub = "";
    if (hasTime)
    {
        static const string DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
        string dateLine = to_string(cur.tm_year + 1900) + "-" +
                          (cur.tm_mon + 1 < 10 ? "0" : "") + to_string(cur.tm_mon + 1) + "-" +
                          (cur.tm_mday < 10 ? "0" : "") + to_string(cur.tm_mday) + " " + DAYS[cur.tm_wday];
        if (showUser)
        {
            string greet = (cur.tm_hour < 12) ? "Good morning, " : (cur.tm_hour < 18 ? "Good afternoon, " : "Good evening, ");
            sub = dateLine + "  |  " + greet + user.getId() + "!";
        }
        else
        {
            sub = dateLine + "  |  Welcome to SkyLink";
        }
    }
    else if (showUser)
    {
        sub = "User: " + user.getId();
    }
    if (!sub.empty())
    {
        cout << C_CYAN() << "|" << C_YELLOW() << centerInBox(sub, inner) << C_CYAN() << "|" << C_RESET() << '\n';
    }
    cout << C_CYAN() << bar << C_RESET() << "\n\n";
}

string trim(string s)
{
    ll a = 0, b = (ll)s.length();
    while (a < b && isspace((unsigned char)s[a]))
    {
        a++;
    }
    while (b > a && isspace((unsigned char)s[b - 1]))
    {
        b--;
    }
    return s.substr(a, b - a);
}

string toLowerStr(string s)
{
    for (char &c : s)
    {
        c = (char)tolower((unsigned char)c);
    }
    return s;
}

string toUpperStr(string s)
{
    for (char &c : s)
    {
        c = (char)toupper((unsigned char)c);
    }
    return s;
}

bool safeStoll(string s, ll &ans)
{
    if (s.empty())
    {
        return false;
    }
    ll i = 0, n = (ll)s.length();
    bool neg = false;
    if (s[0] == '-' || s[0] == '+')
    {
        neg = (s[0] == '-');
        i = 1;
    }
    if (i >= n)
    {
        return false;
    }
    unsigned long long cur = 0;
    unsigned long long lim = neg ? ((unsigned long long)LLONG_MAX + 1ULL) : (unsigned long long)LLONG_MAX;
    for (; i < n; i++)
    {
        if (!isdigit((unsigned char)s[i]))
        {
            return false;
        }
        unsigned long long d = (unsigned long long)(s[i] - '0');
        if (cur > (lim - d) / 10ULL)
        {
            return false;
        }
        cur = cur * 10ULL + d;
    }
    ans = neg ? (cur == (unsigned long long)LLONG_MAX + 1ULL ? LLONG_MIN : -(ll)cur) : (ll)cur;
    return true;
}

ll parseMenuChoice(string s)
{
    for (char c : s)
    {
        if (!isdigit((unsigned char)c))
        {
            return 0;
        }
    }
    ll x = 0;
    if (!safeStoll(s, x) || x <= 0)
    {
        return 0;
    }
    return x;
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

void waitForEnter()
{
    cout << '\n'
         << C_GRAY() << "[Enter] Continue..." << C_RESET();
    cout.flush();
    string t;
    if (!getline(cin, t))
    {
        state = -1;
    }
}

string ruleBadge(bool ok, string label)
{
    return (ok ? C_GREEN() + "[v] " : C_RED() + "[X] ") + label + C_RESET();
}

string buildPwStatus(string pw, bool chkRules, string matchPw, bool show)
{
    string visTag = show ? (C_CYAN() + " [SHOW]" + C_RESET()) : "";
    if (chkRules)
    {
        bool lenOk = (pw.length() >= 8 && pw.length() <= 16);
        bool up = false, low = false, num = false, sym = false, bad = false;
        for (char c : pw)
        {
            unsigned char uc = (unsigned char)c;
            if (isupper(uc))
            {
                up = true;
            }
            else if (islower(uc))
            {
                low = true;
            }
            else if (isdigit(uc))
            {
                num = true;
            }
            else if (SYM.find(c) != string::npos)
            {
                sym = true;
            }
            else
            {
                bad = true;
            }
        }
        string s = visTag + "  ";
        s += ruleBadge(lenOk, "Len " + to_string(pw.length()) + "/8-16") + " ";
        s += ruleBadge(up, "A-Z") + " ";
        s += ruleBadge(low, "a-z") + " ";
        s += ruleBadge(num, "0-9") + " ";
        s += ruleBadge(sym, "Sym");
        if (bad)
        {
            s += " " + C_RED() + "[! BadChar]" + C_RESET();
        }
        else if (lenOk && up && low && num && sym)
        {
            s += " " + C_GREEN() + C_BOLD() + "[STRONG]" + C_RESET();
        }
        return s;
    }
    if (!matchPw.empty())
    {
        return visTag + "  " + ruleBadge(pw == matchPw, "Match");
    }
    return visTag;
}

string inputMaskedPassword(string tip, bool chkRules = false, string matchPw = "")
{
    string pw = "";
    bool show = false;
    ll plen = 0;
    auto redraw = [&]()
    {
        string disp = show ? pw : string(pw.length(), '*');
        string out = tip + disp + buildPwStatus(pw, chkRules, matchPw, show);
        if (useColor)
        {
            cout << '\r' << out << "\033[K";
        }
        else
        {
            cout << '\r' << out;
            if ((ll)out.length() < plen)
            {
                cout << string(plen - (ll)out.length(), ' ') << '\r' << out;
            }
            plen = (ll)out.length();
        }
        cout.flush();
    };
    redraw();
    while (true)
    {
        ll ch = getKey();
        if (ch == 0 || ch == 224)
        {
            getKey();
            continue;
        }
        else if (ch == 27)
        {
#ifndef _WIN32
            ll nx = getKey();
            if (nx == '[' || nx == 'O')
            {
                while (true)
                {
                    ll c2 = getKey();
                    if (c2 < 0 || (c2 >= '@' && c2 <= '~'))
                    {
                        break;
                    }
                }
            }
#endif
            continue;
        }
        else if (ch == 13 || ch == 10)
        {
            cout << '\n';
            break;
        }
        else if (ch == 8 || ch == 127)
        {
            if (!pw.empty())
            {
                pw.erase(pw.length() - 1);
                redraw();
            }
        }
        else if (ch == 9)
        {
            show = !show;
            redraw();
        }
        else if (ch >= 32 && ch <= 126)
        {
            pw += (char)ch;
            redraw();
        }
        else if (ch < 0)
        {
            state = -1;
            cout << '\n';
            break;
        }
    }
    return pw;
}

string encode(ll x)
{
    string code = "";
    for (int i = 0; i < 3; i++)
    {
        int temp = x % 52;
        x /= 52;
        char c = (temp < 26) ? (char)(65 + temp) : (char)(97 + temp - 26);
        code = c + code;
    }
    return code;
}

ll decode(string s)
{
    ll x = 0;
    for (char m : s)
    {
        int temp = (m < 'a') ? (m - 65) : (m - 97 + 26);
        x = x * 52 + temp;
    }
    return x;
}

ll qpow(ll a, ll b, ll mod)
{
    ll ans = 1;
    a %= mod;
    for (; b; b >>= 1)
    {
        if (b & 1)
        {
            ans = (ans * a) % mod;
        }
        a = (a * a) % mod;
    }
    return ans;
}

string encryptLine(string text)
{
    ll pub = qpow(EL_G, PRIV_KEY, EL_P);
    string res = "";
    uniform_int_distribution<ll> distrib(1, EL_P - 2);
    for (char ch : text)
    {
        ll m = (unsigned char)ch;
        ll k = distrib(gen);
        ll c1 = qpow(EL_G, k, EL_P);
        ll s = qpow(pub, k, EL_P);
        ll c2 = (m * s) % EL_P;
        res += encode(c1) + encode(c2);
    }
    return res;
}

string decryptLine(string text)
{
    string res = "";
    for (size_t i = 0; i + 5 < text.length(); i += 6)
    {
        ll c1 = decode(text.substr(i, 3));
        ll c2 = decode(text.substr(i + 3, 3));
        ll s = qpow(c1, PRIV_KEY, EL_P);
        ll sInv = qpow(s, EL_P - 2, EL_P);
        char m = (char)((c2 * sInv) % EL_P);
        res += m;
    }
    return res;
}

bool isEncryptedLine(string s)
{
    if (s.empty() || s.length() % 6 != 0)
    {
        return false;
    }
    for (char c : s)
    {
        if (!isalpha((unsigned char)c))
        {
            return false;
        }
    }
    return true;
}

string decryptIfNeeded(string s)
{
    s = trim(s);
    if (isEncryptedLine(s))
    {
        return decryptLine(s);
    }
    return s;
}

void saveAdmins()
{
    ofstream fout("admins.txt");
    fout << encryptLine(to_string(admins.size())) << '\n';
    for (auto &x : admins)
    {
        fout << encryptLine(x.second.getId() + " " + x.second.getPw()) << '\n';
    }
    fout.close();
}

void saveCustomers()
{
    ofstream fout("customers.txt");
    fout << encryptLine(to_string(accounts.size())) << '\n';
    for (auto &x : accounts)
    {
        fout << encryptLine(x.second.getId() + " " + x.second.getPw()) << '\n';
    }
    fout.close();
}

void saveFlightSpots()
{
    ofstream fout("Flight_Spots.txt");
    for (auto &x : spots)
    {
        fout << encryptLine(x.second.id + " " + x.second.name + " " + to_string(x.second.tz)) << '\n';
    }
    fout.close();
}

void saveFlights()
{
    ofstream fout("Flights.txt");
    for (auto &x : flights)
    {
        fout << encryptLine(x.second.num + " " + x.second.dep + " " + x.second.dest + " " + x.second.dur + " " + x.second.date + " " + x.second.time) << '\n';
    }
    fout.close();
}

void saveBookings()
{
    ofstream fout("Bookings.txt");
    for (auto &b : bookings)
    {
        fout << encryptLine(b.cid + " " + b.fnum + " " + b.seat) << '\n';
    }
    fout.close();
}

void loadAdmins()
{
    admins.clear();
    ifstream fin("admins.txt");
    if (!fin.is_open())
    {
        admins["ADMIN001"] = account("ADMIN001", "Admin@1234");
        saveAdmins();
        return;
    }
    string line;
    if (getline(fin, line))
    {
        line = decryptIfNeeded(line);
        ll n = 0;
        istringstream iss(line);
        if (iss >> n)
        {
            for (ll i = 0; i < n && getline(fin, line); i++)
            {
                line = decryptIfNeeded(line);
                istringstream ls(line);
                string id, pw;
                if (ls >> id >> pw)
                {
                    admins[id] = account(id, pw);
                }
            }
        }
    }
    fin.close();
    if (admins.empty())
    {
        admins["ADMIN001"] = account("ADMIN001", "Admin@1234");
        saveAdmins();
    }
}

void loadCustomers()
{
    accounts.clear();
    ifstream fin("customers.txt");
    if (!fin.is_open())
    {
        accounts["C1234567"] = account("C1234567", "Travel+7%");
        saveCustomers();
        return;
    }
    string line;
    if (getline(fin, line))
    {
        line = decryptIfNeeded(line);
        ll n = 0;
        istringstream iss(line);
        if (iss >> n)
        {
            for (ll i = 0; i < n && getline(fin, line); i++)
            {
                line = decryptIfNeeded(line);
                istringstream ls(line);
                string id, pw;
                if (ls >> id >> pw)
                {
                    accounts[id] = account(id, pw);
                }
            }
        }
    }
    fin.close();
}

void loadFlightSpots()
{
    spots.clear();
    ifstream fin("Flight_Spots.txt");
    if (!fin.is_open())
    {
        spots["HKG"] = {"HKG", "Hong Kong", 8};
        spots["HND"] = {"HND", "Tokyo", 9};
        spots["NRT"] = {"NRT", "Tokyo", 9};
        spots["JFK"] = {"JFK", "New York", -4};
        spots["LHR"] = {"LHR", "London", 1};
        spots["FRA"] = {"FRA", "Frankfurt", 2};
        spots["PEK"] = {"PEK", "Beijing", 8};
        spots["SYD"] = {"SYD", "Sydney", 10};
        spots["MEX"] = {"MEX", "Mexico", -6};
        spots["BKK"] = {"BKK", "Bangkok", 7};
        saveFlightSpots();
        return;
    }
    string line;
    while (getline(fin, line))
    {
        line = trim(decryptIfNeeded(line));
        if (line.empty())
        {
            continue;
        }
        size_t last = line.find_last_of(' ');
        if (last == string::npos)
        {
            continue;
        }
        string tzs = line.substr(last + 1);
        string left = trim(line.substr(0, last));
        size_t first = left.find(' ');
        if (first == string::npos)
        {
            continue;
        }
        string sid = left.substr(0, first);
        string sname = trim(left.substr(first + 1));
        bool ok = !tzs.empty(), has = false;
        for (ll i = 0; i < (ll)tzs.length(); i++)
        {
            char c = tzs[i];
            if (i == 0 && c == '-')
            {
                continue;
            }
            if (!isdigit((unsigned char)c))
            {
                ok = false;
                break;
            }
            has = true;
        }
        ll tz = 0;
        if (!ok || !has || !safeStoll(tzs, tz))
        {
            continue;
        }
        spots[sid] = {sid, sname, tz};
    }
    fin.close();
    if (spots.empty())
    {
        spots["HKG"] = {"HKG", "Hong Kong", 8};
        spots["HND"] = {"HND", "Tokyo", 9};
        spots["NRT"] = {"NRT", "Tokyo", 9};
        spots["JFK"] = {"JFK", "New York", -4};
        spots["LHR"] = {"LHR", "London", 1};
        spots["FRA"] = {"FRA", "Frankfurt", 2};
        spots["PEK"] = {"PEK", "Beijing", 8};
        spots["SYD"] = {"SYD", "Sydney", 10};
        spots["MEX"] = {"MEX", "Mexico", -6};
        spots["BKK"] = {"BKK", "Bangkok", 7};
        saveFlightSpots();
    }
}

void loadFlights()
{
    flights.clear();
    ifstream fin("Flights.txt");
    if (!fin.is_open())
    {
        flights["LK687"] = {"LK687", "HKG", "NRT", "4h30", "27/07/2026", "19:15"};
        flights["LK177"] = {"LK177", "HKG", "FRA", "13h20", "27/07/2026", "23:55"};
        saveFlights();
        return;
    }
    string line;
    while (getline(fin, line))
    {
        line = trim(decryptIfNeeded(line));
        if (line.empty())
        {
            continue;
        }
        istringstream ls(line);
        string num, dep, dest, dur, date, tm;
        if (ls >> num >> dep >> dest >> dur >> date >> tm)
        {
            flights[num] = {num, dep, dest, dur, date, tm};
        }
    }
    fin.close();
}

void loadBookings()
{
    bookings.clear();
    ifstream fin("Bookings.txt");
    if (!fin.is_open())
    {
        return;
    }
    string line;
    while (getline(fin, line))
    {
        line = trim(decryptIfNeeded(line));
        if (line.empty())
        {
            continue;
        }
        istringstream ls(line);
        string cid, fnum, seat;
        if (ls >> cid >> fnum >> seat)
        {
            bookings.push_back({cid, fnum, seat});
        }
    }
    fin.close();
}

bool isValidPassword(string pw, bool showErr = false)
{
    bool lenOk = (pw.length() >= 8 && pw.length() <= 16);
    bool up = false, low = false, num = false, sym = false, bad = false;
    for (char c : pw)
    {
        unsigned char uc = (unsigned char)c;
        if (isupper(uc))
        {
            up = true;
        }
        else if (islower(uc))
        {
            low = true;
        }
        else if (isdigit(uc))
        {
            num = true;
        }
        else if (SYM.find(c) != string::npos)
        {
            sym = true;
        }
        else
        {
            bad = true;
        }
    }
    bool ok = lenOk && up && low && num && sym && !bad;
    if (!ok && showErr)
    {
        if (!lenOk)
        {
            cout << "  - Length must be between 8 and 16 characters." << '\n';
        }
        if (!up)
        {
            cout << "  - Must contain at least one capital letter (A-Z)." << '\n';
        }
        if (!low)
        {
            cout << "  - Must contain at least one small letter (a-z)." << '\n';
        }
        if (!num)
        {
            cout << "  - Must contain at least one number (0-9)." << '\n';
        }
        if (!sym)
        {
            cout << "  - Must contain at least one symbol from " << SYM << '\n';
        }
        if (bad)
        {
            cout << "  - Contains unsupported character(s) (e.g. space)." << '\n';
        }
    }
    return ok;
}

bool isValidCustomerId(string id)
{
    if ((ll)id.length() < IDMIN || (ll)id.length() > IDMAX)
    {
        return false;
    }
    for (char c : id)
    {
        if (!isalnum((unsigned char)c))
        {
            return false;
        }
    }
    return true;
}

bool isValidSpotId(string id)
{
    if (id.length() != 3)
    {
        return false;
    }
    for (char c : id)
    {
        if (!isupper((unsigned char)c))
        {
            return false;
        }
    }
    return true;
}

bool isValidFlightNumber(string num)
{
    if (num.length() != 5)
    {
        return false;
    }
    if (!isupper((unsigned char)num[0]) || !isupper((unsigned char)num[1]))
    {
        return false;
    }
    if (!isdigit((unsigned char)num[2]) || !isdigit((unsigned char)num[3]) || !isdigit((unsigned char)num[4]))
    {
        return false;
    }
    return true;
}

int validateDuration(string dur)
{
    size_t p = dur.find('h');
    if (p == string::npos || p == 0 || p + 1 >= dur.length())
    {
        return 1;
    }
    string hs = dur.substr(0, p), ms = dur.substr(p + 1);
    if (hs.empty() || ms.length() != 2)
    {
        return 1;
    }
    for (char c : hs)
    {
        if (!isdigit((unsigned char)c))
        {
            return 1;
        }
    }
    for (char c : ms)
    {
        if (!isdigit((unsigned char)c))
        {
            return 1;
        }
    }
    ll h = 0, m = 0;
    if (!safeStoll(hs, h) || !safeStoll(ms, m) || h < 0 || m < 0 || m > 59 || (h == 0 && m == 0))
    {
        return 2;
    }
    return 0;
}

int validateDate(string d)
{
    if (d.length() != 10 || d[2] != '/' || d[5] != '/')
    {
        return 1;
    }
    for (ll i = 0; i < 10; i++)
    {
        if (i == 2 || i == 5)
        {
            continue;
        }
        if (!isdigit((unsigned char)d[i]))
        {
            return 1;
        }
    }
    ll day = stoll(d.substr(0, 2)), mon = stoll(d.substr(3, 2)), year = stoll(d.substr(6, 4));
    if (year < 1000 || year > 2100 || mon < 1 || mon > 12)
    {
        return 2;
    }
    ll md[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    ll dim = (mon == 2 && leap) ? 29 : md[mon];
    if (day < 1 || day > dim)
    {
        return 2;
    }
    return 0;
}

int validateTime(string t)
{
    if (t.length() != 5 || t[2] != ':')
    {
        return 1;
    }
    if (!isdigit((unsigned char)t[0]) || !isdigit((unsigned char)t[1]) || !isdigit((unsigned char)t[3]) || !isdigit((unsigned char)t[4]))
    {
        return 1;
    }
    ll hh = stoll(t.substr(0, 2)), mm = stoll(t.substr(3, 2));
    if (hh < 0 || hh > 23 || mm < 0 || mm > 59)
    {
        return 2;
    }
    return 0;
}

bool checkDurationInput(string dur)
{
    int c = validateDuration(dur);
    if (c == 1)
    {
        cout << "Invalid duration format! Use XhYY (e.g. 4h30)." << '\n';
        return false;
    }
    if (c == 2)
    {
        cout << "Invalid duration! Minutes must be 00-59 and duration > 0." << '\n';
        return false;
    }
    return true;
}

bool checkDateInput(string d)
{
    int c = validateDate(d);
    if (c == 1)
    {
        cout << "Invalid date format! Use DD/MM/YYYY." << '\n';
        return false;
    }
    if (c == 2)
    {
        cout << "Invalid date! Day/month/year out of range." << '\n';
        return false;
    }
    return true;
}

bool checkTimeInput(string t)
{
    int c = validateTime(t);
    if (c == 1)
    {
        cout << "Invalid time format! Use HH:MM (24-hour)." << '\n';
        return false;
    }
    if (c == 2)
    {
        cout << "Invalid time! Hours must be 00-23 and minutes 00-59." << '\n';
        return false;
    }
    return true;
}

ll durationToMinutes(string dur)
{
    size_t p = dur.find('h');
    return stoll(dur.substr(0, p)) * 60 + stoll(dur.substr(p + 1));
}

arrInfo calculateArrival(flight &f)
{
    ll dday = stoll(f.date.substr(0, 2)), dmon = stoll(f.date.substr(3, 2)), dyear = stoll(f.date.substr(6, 4));
    ll dhh = stoll(f.time.substr(0, 2)), dmm = stoll(f.time.substr(3, 2));
    ll dtz1 = spots.count(f.dep) ? spots[f.dep].tz : 0;
    ll dtz2 = spots.count(f.dest) ? spots[f.dest].tz : 0;
    ll minn = dhh * 60 + dmm - dtz1 * 60 + durationToMinutes(f.dur) + dtz2 * 60;
    ll extra = 0;
    while (minn >= 24 * 60)
    {
        minn -= 24 * 60;
        extra++;
    }
    while (minn < 0)
    {
        minn += 24 * 60;
        extra--;
    }
    ll ahh = minn / 60, amm = minn % 60;
    ll md[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    auto leap = [](ll y)
    {
        return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    };
    ll aday = dday + extra, amon = dmon, ayear = dyear;
    while (true)
    {
        ll dim = (amon == 2 && leap(ayear)) ? 29 : md[amon];
        if (aday > dim)
        {
            aday -= dim;
            amon++;
            if (amon > 12)
            {
                amon = 1;
                ayear++;
            }
        }
        else if (aday < 1)
        {
            amon--;
            if (amon < 1)
            {
                amon = 12;
                ayear--;
            }
            aday += (amon == 2 && leap(ayear)) ? 29 : md[amon];
        }
        else
        {
            break;
        }
    }
    string adate = (aday < 10 ? "0" : "") + to_string(aday) + "/" + (amon < 10 ? "0" : "") + to_string(amon) + "/" + to_string(ayear);
    string atime = (ahh < 10 ? "0" : "") + to_string(ahh) + ":" + (amm < 10 ? "0" : "") + to_string(amm);
    return {adate, atime, extra};
}

string formatArrivalTime(arrInfo &info)
{
    string s = info.time;
    if (info.diff > 0)
    {
        s += "(+" + to_string(info.diff) + ")";
    }
    else if (info.diff < 0)
    {
        s += "(" + to_string(info.diff) + ")";
    }
    return s;
}

bool isSpotUsedInFlights(string id)
{
    for (auto &x : flights)
    {
        if (x.second.dep == id || x.second.dest == id)
        {
            return true;
        }
    }
    return false;
}

bool customerHasBooking(string cid)
{
    for (auto &b : bookings)
    {
        if (b.cid == cid)
        {
            return true;
        }
    }
    return false;
}

bool flightHasBooking(string fnum)
{
    for (auto &b : bookings)
    {
        if (b.fnum == fnum)
        {
            return true;
        }
    }
    return false;
}

void showPasswordRules()
{
    cout << C_CYAN() << "Rules: " << C_RESET() << "8-16 chars | A-Z, a-z, 0-9 | Symbol  "
         << C_GRAY() << "(<Tab> Show/Hide)" << C_RESET() << "\n\n";
}

bool isReservedWord(string id)
{
    string up = toUpperStr(id);
    return up == "REGISTER" || up == "HELP";
}

bool inputVerifiedPassword(string prompt, string &out, string old = "")
{
    string pw1 = inputMaskedPassword(prompt, true);
    if (state < 0)
    {
        return false;
    }
    string pw2 = inputMaskedPassword("Confirmation: ", false, pw1);
    if (state < 0)
    {
        return false;
    }
    if (pw1 != pw2)
    {
        cout << "New passwords do not match! Request cancelled." << '\n';
        waitForEnter();
        return false;
    }
    if (!isValidPassword(pw1, true))
    {
        cout << "Your password is not secure! Request cancelled." << '\n';
        waitForEnter();
        return false;
    }
    if (!old.empty() && pw1 == old)
    {
        cout << "Your new password is the same as the old one! Request cancelled." << '\n';
        waitForEnter();
        return false;
    }
    out = pw1;
    return true;
}

void createCustomerAccount(string title, bool showUser)
{
    printHeader(showUser);
    cout << title << "\n\n";
    cout << "ID rules: 8 to 16 letters or digits, no space." << '\n';
    showPasswordRules();
    cout << "(Give an empty ID to go back.)" << "\n\n";
    cout << "Customer ID: ";
    cout.flush();
    string id = readLine();
    if (state < 0 || id.empty())
    {
        return;
    }
    if (!isValidCustomerId(id) || isReservedWord(id))
    {
        cout << "Invalid ID! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (admins.count(id))
    {
        cout << "This ID belongs to an administrator! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (accounts.count(id))
    {
        cout << "Customer ID already exists! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    string pw;
    if (!inputVerifiedPassword("Password: ", pw))
    {
        return;
    }
    accounts[id] = account(id, pw);
    saveCustomers();
    cout << title << " successful!" << '\n';
    waitForEnter();
}

void showLoginHelp()
{
    printHeader(false);
    cout << "Help" << "\n\n";
    cout << "1. Enter your ID (8-16 letters/digits) and password to log in." << '\n';
    cout << "2. Type REGISTER at the ID prompt to create a customer account." << '\n';
    cout << "3. Press <Tab> while typing a password to show or hide it." << '\n';
    cout << "4. An account locks for " << LOCKT << "s after " << MAXTRY << " wrong attempts." << '\n';
    cout << "5. Leave ID empty to quit the system." << '\n';
    waitForEnter();
}

void loginUser()
{
    printHeader(false);
    cout << C_GRAY() << "  [Enter] Quit  |  " << C_CYAN() << "REGISTER" << C_GRAY()
         << " New Account  |  " << C_CYAN() << "HELP" << C_GRAY()
         << " Guide  |  " << C_CYAN() << "<Tab>" << C_GRAY() << " Show/Hide PW" << C_RESET() << "\n\n";
    cout << C_BOLD() << "Your ID  : " << C_RESET();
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
    if (toUpperStr(x) == "HELP" || x == "?")
    {
        showLoginHelp();
        return;
    }
    if (toUpperStr(x) == "REGISTER")
    {
        createCustomerAccount("Register Customer Account", false);
        return;
    }
    bool ok = admins.count(x) || accounts.count(x);
    if (ok && MAXTRY > 0 && wrong[x] >= MAXTRY)
    {
        ll left = LOCKT - (ll)difftime(time(NULL), lockt[x]);
        if (left > 0)
        {
            cout << "This account is locked! Please try again after " << left << " second(s)." << '\n';
            waitForEnter();
            return;
        }
        wrong[x] = 0;
    }
    string y = inputMaskedPassword("Password: ");
    if (state < 0)
    {
        return;
    }
    if (admins.count(x) && (admins[x] ^ account(x, y)))
    {
        user = admins[x];
        isAdmin = true;
        state = 2;
        wrong[x] = 0;
        cout << "Login successful!" << '\n';
    }
    else if (accounts.count(x) && (accounts[x] ^ account(x, y)))
    {
        user = accounts[x];
        isAdmin = false;
        state = 1;
        wrong[x] = 0;
        cout << "Login successful!" << '\n';
    }
    else
    {
        if (!ok)
        {
            cout << "User ID does not exist!" << '\n';
        }
        else
        {
            cout << "User ID and password do not match!" << '\n';
            if (MAXTRY > 0)
            {
                wrong[x]++;
                lockt[x] = time(NULL);
                ll left = MAXTRY - wrong[x];
                if (left > 0)
                {
                    cout << "(" << left << " trial(s) left before this account is locked.)" << '\n';
                }
                else
                {
                    cout << "(This account is locked for " << LOCKT << " seconds.)" << '\n';
                }
            }
        }
    }
    waitForEnter();
}

void changePassword()
{
    printHeader();
    cout << "Change Password" << "\n\n";
    showPasswordRules();
    string old = inputMaskedPassword("Old password: ");
    if (state < 0)
    {
        return;
    }
    if (old != user.getPw())
    {
        cout << "Your password is wrong! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    string npw;
    if (!inputVerifiedPassword("New password: ", npw, old))
    {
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
        saveCustomers();
    }
    cout << "Password changed!" << '\n';
    waitForEnter();
}

void changeUserId()
{
    printHeader();
    cout << "Change User ID" << "\n\n";
    cout << "ID rules: 8 to 16 letters or digits, no space." << '\n';
    cout << "(Give an empty ID to cancel.)" << "\n\n";
    string pw = inputMaskedPassword("Current password: ");
    if (state < 0)
    {
        return;
    }
    if (pw != user.getPw())
    {
        cout << "Your password is wrong! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    cout << "New User ID: ";
    cout.flush();
    string nid = readLine();
    if (state < 0 || nid.empty())
    {
        return;
    }
    string oid = user.getId();
    if (nid == oid)
    {
        cout << "New User ID is the same as the current one! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (!isValidCustomerId(nid) || isReservedWord(nid))
    {
        cout << "Invalid User ID! Must be 8 to 16 letters or digits, no space." << '\n';
        waitForEnter();
        return;
    }
    if (admins.count(nid) || accounts.count(nid))
    {
        cout << "This User ID already exists! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (isAdmin)
    {
        admins.erase(oid);
        admins[nid] = account(nid, user.getPw());
        saveAdmins();
    }
    else
    {
        accounts.erase(oid);
        accounts[nid] = account(nid, user.getPw());
        saveCustomers();
        for (auto &b : bookings)
        {
            if (b.cid == oid)
            {
                b.cid = nid;
            }
        }
        saveBookings();
    }
    wrong.erase(oid);
    lockt.erase(oid);
    wrong[nid] = 0;
    user = account(nid, user.getPw());
    cout << "User ID changed successfully to " << nid << "!" << '\n';
    waitForEnter();
}

void listCustomers()
{
    cout << "Customers in the system (" << accounts.size() << "):" << '\n';
    if (accounts.empty())
    {
        cout << "  (none)" << '\n';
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
                cout << '\n'
                     << "  ";
            }
        }
        cout << '\n';
    }
    cout << '\n';
}

void addCustomer()
{
    createCustomerAccount("Add Customer", true);
}

void modifyCustomer()
{
    printHeader();
    cout << "Modify Customer" << "\n\n";
    listCustomers();
    cout << "(Give an empty ID to go back.)" << "\n\n";
    cout << "Enter Customer ID to modify: ";
    cout.flush();
    string id = readLine();
    if (state < 0 || id.empty())
    {
        return;
    }
    if (!accounts.count(id))
    {
        cout << "Customer not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    cout << '\n'
         << "ID rules: 8 to 16 letters or digits, no space." << '\n';
    cout << "(Leave empty to keep current ID)" << '\n';
    cout << "New Customer ID [" << id << "]: ";
    cout.flush();
    string nid = readLine();
    if (state < 0)
    {
        return;
    }
    if (nid.empty())
    {
        nid = id;
    }
    if (nid != id)
    {
        if (!isValidCustomerId(nid) || isReservedWord(nid))
        {
            cout << "Invalid ID! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
        if (admins.count(nid))
        {
            cout << "This ID belongs to an administrator! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
        if (accounts.count(nid))
        {
            cout << "Customer ID already exists! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
    }
    cout << '\n';
    showPasswordRules();
    cout << "(Leave New password empty to keep current password.)" << "\n\n";
    string old = accounts[id].getPw();
    string pw1 = inputMaskedPassword("New password: ", true);
    if (state < 0)
    {
        return;
    }
    string npw = old;
    if (!pw1.empty())
    {
        string pw2 = inputMaskedPassword("Confirmation: ", false, pw1);
        if (state < 0)
        {
            return;
        }
        if (pw1 != pw2)
        {
            cout << "New passwords do not match! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
        if (!isValidPassword(pw1, true))
        {
            cout << "Your password is not secure! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
        if (pw1 == old)
        {
            cout << "Your new password is the same as the old one! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
        npw = pw1;
    }
    if (nid == id && pw1.empty())
    {
        cout << "No changes made." << '\n';
        waitForEnter();
        return;
    }
    if (nid != id)
    {
        accounts.erase(id);
        wrong.erase(id);
        lockt.erase(id);
        for (auto &b : bookings)
        {
            if (b.cid == id)
            {
                b.cid = nid;
            }
        }
        saveBookings();
    }
    accounts[nid] = account(nid, npw);
    saveCustomers();
    wrong[nid] = 0;
    cout << "Customer updated successfully!" << '\n';
    waitForEnter();
}

void removeCustomer()
{
    printHeader();
    cout << "Remove Customer" << "\n\n";
    listCustomers();
    cout << "(Give an empty ID to go back.)" << "\n\n";
    cout << "Enter Customer ID to remove: ";
    cout.flush();
    string id = readLine();
    if (state < 0 || id.empty())
    {
        return;
    }
    if (!accounts.count(id))
    {
        cout << "Customer not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (customerHasBooking(id))
    {
        cout << "This customer has existing flight booking(s) and cannot be removed!" << '\n';
        waitForEnter();
        return;
    }
    cout << "Are you sure to remove " << id << "? (Y/N): ";
    cout.flush();
    string c = readLine();
    if (state < 0)
    {
        return;
    }
    if (c == "Y" || c == "y")
    {
        accounts.erase(id);
        wrong.erase(id);
        lockt.erase(id);
        saveCustomers();
        cout << "Customer removed successfully!" << '\n';
    }
    else
    {
        cout << "Request cancelled." << '\n';
    }
    waitForEnter();
}

void unlockCustomer()
{
    printHeader();
    cout << "Unlock Customer Account" << "\n\n";
    vector<string> locked;
    time_t now = time(NULL);
    for (auto &x : accounts)
    {
        string id = x.first;
        if (MAXTRY > 0 && wrong[id] >= MAXTRY)
        {
            ll left = LOCKT - (ll)difftime(now, lockt[id]);
            if (left > 0)
            {
                locked.push_back(id);
                cout << "  " << id << "  (locked, " << left << "s remaining)" << '\n';
            }
            else
            {
                wrong[id] = 0;
            }
        }
    }
    if (locked.empty())
    {
        cout << "No customer accounts are currently locked." << '\n';
        waitForEnter();
        return;
    }
    cout << '\n'
         << "(Give an empty ID to go back, or type ALL to unlock all.)" << "\n\n";
    cout << "Enter Customer ID to unlock: ";
    cout.flush();
    string id = readLine();
    if (state < 0 || id.empty())
    {
        return;
    }
    if (toUpperStr(id) == "ALL")
    {
        for (auto &s : locked)
        {
            wrong[s] = 0;
        }
        cout << "All locked customer accounts have been unlocked!" << '\n';
        waitForEnter();
        return;
    }
    if (!accounts.count(id))
    {
        cout << "Customer not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    wrong[id] = 0;
    cout << "Customer account " << id << " unlocked successfully!" << '\n';
    waitForEnter();
}

void viewCustomerDetails()
{
    printHeader();
    cout << "View Customer Details & Bookings" << "\n\n";
    listCustomers();
    cout << "(Give an empty ID to go back.)" << "\n\n";
    cout << "Enter Customer ID: ";
    cout.flush();
    string id = readLine();
    if (state < 0 || id.empty())
    {
        return;
    }
    if (!accounts.count(id))
    {
        cout << "Customer not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    string st = "Active";
    if (MAXTRY > 0 && wrong[id] >= MAXTRY)
    {
        ll left = LOCKT - (ll)difftime(time(NULL), lockt[id]);
        if (left > 0)
        {
            st = "Locked (" + to_string(left) + "s remaining)";
        }
        else
        {
            wrong[id] = 0;
        }
    }
    cout << '\n'
         << "Customer ID : " << id << '\n';
    cout << "Status      : " << st << "\n\n";
    cout << "Booked Flights:" << '\n';
    ll cnt = 0;
    for (auto &b : bookings)
    {
        if (b.cid != id)
        {
            continue;
        }
        cnt++;
        if (flights.count(b.fnum))
        {
            flight &f = flights[b.fnum];
            arrInfo arr = calculateArrival(f);
            string tag = f.num + "{" + b.seat + "}";
            cout << "  " << left << setw(13) << tag << f.dep << " to " << left << setw(6) << f.dest
                 << left << setw(13) << f.date << f.time << " - "
                 << left << setw(10) << formatArrivalTime(arr) << "[" << f.dur << "]" << '\n';
        }
        else
        {
            cout << "  " << b.fnum << "{" << b.seat << "}" << '\n';
        }
    }
    if (cnt == 0)
    {
        cout << "  (no bookings)" << '\n';
    }
    else
    {
        cout << '\n'
             << "Total booked ticket(s): " << cnt << '\n';
    }
    waitForEnter();
}

void manageCustomersMenu()
{
    while (state >= 0)
    {
        printHeader();
        printSectionTitle("Manage Customers");
        printMenuOption(1, "Add Customer");
        printMenuOption(2, "Modify Customer");
        printMenuOption(3, "Remove Customer");
        printMenuOption(4, "Unlock Customer Account");
        printMenuOption(5, "View Customer Details & Bookings");
        printMenuOption(6, "Back to Main Menu");
        cout << '\n';
        cout << "Enter your choice: ";
        cout.flush();
        string t = readLine();
        if (state < 0)
        {
            return;
        }
        ll ch = parseMenuChoice(t);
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
            unlockCustomer();
        }
        else if (ch == 5)
        {
            viewCustomerDetails();
        }
        else if (ch == 6)
        {
            break;
        }
        else
        {
            cout << "Invalid choice." << '\n';
            waitForEnter();
        }
    }
}

void printSpotListCompact()
{
    cout << C_CYAN() << "Spots (" << spots.size() << "):" << C_RESET() << '\n';
    if (spots.empty())
    {
        cout << "  (none)" << '\n';
        return;
    }
    ll cnt = 0;
    for (auto &x : spots)
    {
        cnt++;
        string idx = (cnt < 10 ? " " : "") + to_string(cnt);
        string cityShort = x.second.name.length() > 13 ? x.second.name.substr(0, 13) : x.second.name;
        cout << " " << C_GRAY() << "[" << idx << "]" << C_RESET() << " "
             << C_CYAN() << x.second.id << C_RESET() << " " << left << setw(14) << cityShort;
        if (cnt % 4 == 0)
        {
            cout << '\n';
        }
    }
    if (cnt % 4 != 0)
    {
        cout << '\n';
    }
}

bool resolveSpotInput(string raw, string &outSid, string &errMsg)
{
    string s = trim(raw);
    if (s.empty())
    {
        errMsg = "Input cannot be empty.";
        return false;
    }
    ll idx = 0;
    if (safeStoll(s, idx) && idx >= 1 && idx <= (ll)spots.size())
    {
        ll cur = 0;
        for (auto &x : spots)
        {
            cur++;
            if (cur == idx)
            {
                outSid = x.second.id;
                return true;
            }
        }
    }
    string up = toUpperStr(s);
    if (spots.count(up))
    {
        outSid = up;
        return true;
    }
    string low = toLowerStr(s);
    vector<string> exactCity, prefixCity;
    for (auto &x : spots)
    {
        string cname = toLowerStr(x.second.name);
        if (cname == low)
        {
            exactCity.push_back(x.second.id);
        }
        else if (cname.find(low) == 0)
        {
            prefixCity.push_back(x.second.id);
        }
    }
    if (exactCity.size() == 1)
    {
        outSid = exactCity[0];
        return true;
    }
    if (exactCity.size() > 1)
    {
        errMsg = "City '" + s + "' has multiple airports (";
        for (size_t i = 0; i < exactCity.size(); i++)
        {
            errMsg += exactCity[i] + (i + 1 < exactCity.size() ? ", " : "");
        }
        errMsg += "). Please enter the 3-letter Spot ID or list number.";
        return false;
    }
    if (prefixCity.size() == 1)
    {
        outSid = prefixCity[0];
        return true;
    }
    if (prefixCity.size() > 1)
    {
        errMsg = "Input '" + s + "' matches multiple spots (";
        for (size_t i = 0; i < prefixCity.size(); i++)
        {
            errMsg += prefixCity[i] + (i + 1 < prefixCity.size() ? ", " : "");
        }
        errMsg += "). Please be more specific or enter Spot ID / number.";
        return false;
    }
    errMsg = "Flight spot '" + s + "' not found! Enter Spot ID (e.g. HKG), City Name (e.g. Hong Kong), or number.";
    return false;
}

bool parseTimeZone(string tzs, ll &tz)
{
    if (tzs.empty())
    {
        return false;
    }
    bool has = false;
    for (ll i = 0; i < (ll)tzs.length(); i++)
    {
        char c = tzs[i];
        if (i == 0 && (c == '-' || c == '+'))
        {
            continue;
        }
        if (!isdigit((unsigned char)c))
        {
            return false;
        }
        has = true;
    }
    if (!has || !safeStoll(tzs, tz))
    {
        return false;
    }
    return tz >= -12 && tz <= 14;
}

void showFlightSpots()
{
    printHeader();
    printSectionTitle("Flight Spots (" + to_string(spots.size()) + ")");
    cout << C_CYAN() << left << setw(10) << "Code" << setw(22) << "City" << "Time Zone" << C_RESET() << '\n';
    cout << C_GRAY() << string(44, '-') << C_RESET() << '\n';
    for (auto &x : spots)
    {
        string tzStr = "UTC" + string(x.second.tz >= 0 ? "+" : "") + to_string(x.second.tz);
        cout << C_CYAN() << C_BOLD() << left << setw(10) << x.second.id << C_RESET()
             << left << setw(22) << x.second.name << C_YELLOW() << tzStr << C_RESET() << '\n';
    }
    waitForEnter();
}

void addFlightSpot()
{
    printHeader();
    printSectionTitle("Add Flight Spot");
    printTip("Spot ID must be 3 capital letters (e.g. CTS). Leave any field empty to cancel.");
    cout << '\n';
    string sid = "";
    while (true)
    {
        cout << "Spot ID (empty to cancel): ";
        cout.flush();
        sid = readLine();
        if (state < 0 || sid.empty())
        {
            return;
        }
        if (!isValidSpotId(sid))
        {
            printErr("Invalid Spot ID! Must be exactly 3 capital letters. Please try again.");
            continue;
        }
        if (spots.count(sid))
        {
            printErr("This Spot ID already exists! Please enter a different Spot ID.");
            continue;
        }
        break;
    }
    string sname = "";
    while (true)
    {
        cout << "City Name (empty to cancel): ";
        cout.flush();
        sname = readLine();
        if (state < 0 || sname.empty())
        {
            printTip("Cancelled adding flight spot.");
            waitForEnter();
            return;
        }
        break;
    }
    ll tz = 0;
    while (true)
    {
        cout << "Time Zone (-12 to 14, empty to cancel): ";
        cout.flush();
        string tzs = readLine();
        if (state < 0 || tzs.empty())
        {
            printTip("Cancelled adding flight spot.");
            waitForEnter();
            return;
        }
        if (!parseTimeZone(tzs, tz))
        {
            printErr("Invalid time zone! Please enter an integer between -12 and 14.");
            continue;
        }
        break;
    }
    spots[sid] = {sid, sname, tz};
    saveFlightSpots();
    printOk("Flight spot " + sid + " (" + sname + ", UTC" + (tz >= 0 ? "+" : "") + to_string(tz) + ") added successfully!");
    waitForEnter();
}

void modifyFlightSpot()
{
    printHeader();
    cout << "Modify Flight Spot" << "\n\n";
    cout << "Flight Spots in the system (" << spots.size() << "):" << '\n';
    cout << left << setw(10) << "Code" << setw(22) << "City Name" << "Time zone" << '\n';
    for (auto &x : spots)
    {
        cout << left << setw(10) << x.second.id << setw(22) << x.second.name << x.second.tz << '\n';
    }
    cout << '\n'
         << "(Give an empty Spot ID to go back.)" << "\n\n";
    cout << "Enter Spot ID to modify: ";
    cout.flush();
    string sid = toUpperStr(readLine());
    if (state < 0 || sid.empty())
    {
        return;
    }
    if (!spots.count(sid))
    {
        cout << "Flight Spot not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    spot old = spots[sid];
    cout << '\n'
         << "Leave a field empty to keep the current value." << "\n\n";
    cout << "New City Name [" << old.name << "]: ";
    cout.flush();
    string sname = readLine();
    if (state < 0)
    {
        return;
    }
    if (sname.empty())
    {
        sname = old.name;
    }
    cout << "New Time Zone (-12 to 14) [" << old.tz << "]: ";
    cout.flush();
    string tzs = readLine();
    if (state < 0)
    {
        return;
    }
    ll tz = old.tz;
    if (!tzs.empty() && !parseTimeZone(tzs, tz))
    {
        cout << "Invalid time zone. Please enter an integer between -12 and 14." << '\n';
        waitForEnter();
        return;
    }
    spots[sid] = {sid, sname, tz};
    saveFlightSpots();
    cout << "Flight spot updated successfully!" << '\n';
    waitForEnter();
}

void removeFlightSpot()
{
    printHeader();
    cout << "Remove Flight Spot" << "\n\n";
    cout << "Flight Spots in the system (" << spots.size() << "):" << '\n';
    for (auto &x : spots)
    {
        cout << "  " << left << setw(6) << x.second.id << left << setw(20) << x.second.name
             << left << setw(6) << x.second.tz
             << (isSpotUsedInFlights(x.second.id) ? "(in use)" : "") << '\n';
    }
    cout << '\n'
         << "(Give an empty Spot ID to go back.)" << "\n\n";
    cout << "Enter Spot ID to remove: ";
    cout.flush();
    string sid = toUpperStr(readLine());
    if (state < 0 || sid.empty())
    {
        return;
    }
    if (!spots.count(sid))
    {
        cout << "Flight Spot not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (isSpotUsedInFlights(sid))
    {
        cout << "This flight spot is linked to existing flight(s) and cannot be removed!" << '\n';
        waitForEnter();
        return;
    }
    cout << "Are you sure to remove " << sid << "? (Y/N): ";
    cout.flush();
    string c = readLine();
    if (state < 0)
    {
        return;
    }
    if (c == "Y" || c == "y")
    {
        spots.erase(sid);
        saveFlightSpots();
        cout << "Flight spot removed successfully!" << '\n';
    }
    else
    {
        cout << "Request cancelled." << '\n';
    }
    waitForEnter();
}

void manageFlightSpotsMenu()
{
    while (state >= 0)
    {
        printHeader();
        printSectionTitle("Manage Flight Spots");
        printMenuOption(1, "Show Flight Spots");
        printMenuOption(2, "Add Flight Spot");
        printMenuOption(3, "Modify Flight Spot");
        printMenuOption(4, "Remove Flight Spot");
        printMenuOption(5, "Back to Main Menu");
        cout << '\n';
        cout << "Enter your choice: ";
        cout.flush();
        string t = readLine();
        if (state < 0)
        {
            return;
        }
        ll ch = parseMenuChoice(t);
        if (ch == 1)
        {
            showFlightSpots();
        }
        else if (ch == 2)
        {
            addFlightSpot();
        }
        else if (ch == 3)
        {
            modifyFlightSpot();
        }
        else if (ch == 4)
        {
            removeFlightSpot();
        }
        else if (ch == 5)
        {
            break;
        }
        else
        {
            cout << "Invalid choice." << '\n';
            waitForEnter();
        }
    }
}

bool matchesFlightSpot(string sid, string input)
{
    string low = toLowerStr(trim(input));
    if (toLowerStr(sid) == low)
    {
        return true;
    }
    if (spots.count(sid) && toLowerStr(spots[sid].name) == low)
    {
        return true;
    }
    return false;
}

void printFlightRow(flight &f)
{
    arrInfo arr = calculateArrival(f);
    cout << left << setw(12) << f.num << setw(12) << f.dep << setw(12) << f.dest
         << setw(10) << f.dur << setw(14) << f.date << setw(12) << f.time
         << setw(14) << arr.date << arr.time << '\n';
}

void printFlightListCompact(bool markBooked = false)
{
    cout << "Flights in the system (" << flights.size() << "):" << '\n';
    if (flights.empty())
    {
        cout << "  (none)" << '\n';
        return;
    }
    for (auto &x : flights)
    {
        flight &f = x.second;
        cout << "  " << left << setw(8) << f.num << f.dep << " -> " << left << setw(6) << f.dest
             << left << setw(13) << f.date << f.time;
        if (markBooked && flightHasBooking(f.num))
        {
            cout << "  (has bookings)";
        }
        cout << '\n';
    }
}

void searchFlights()
{
    printHeader();
    cout << "Search Flight" << "\n\n";
    cout << "You may leave any field empty to match all." << '\n';
    cout << "Flight number: ";
    cout.flush();
    string fnum = toUpperStr(readLine());
    if (state < 0)
    {
        return;
    }
    cout << "Departure (City or Spot ID): ";
    cout.flush();
    string dep = readLine();
    if (state < 0)
    {
        return;
    }
    cout << "Destination (City or Spot ID): ";
    cout.flush();
    string dest = readLine();
    if (state < 0)
    {
        return;
    }
    cout << "Depart Date (DD/MM/YYYY): ";
    cout.flush();
    string ddate = readLine();
    if (state < 0)
    {
        return;
    }
    if (!ddate.empty() && !checkDateInput(ddate))
    {
        waitForEnter();
        return;
    }
    cout << '\n';
    cout << left << setw(12) << "Flight" << setw(12) << "Departure" << setw(12) << "Destination"
         << setw(10) << "Duration" << setw(14) << "Depart Date" << setw(12) << "Depart Time"
         << setw(14) << "Arrive Date" << "Arrive Time" << '\n';
    ll cnt = 0;
    for (auto &x : flights)
    {
        flight &f = x.second;
        if (!fnum.empty() && f.num != fnum)
        {
            continue;
        }
        if (!dep.empty() && !matchesFlightSpot(f.dep, dep))
        {
            continue;
        }
        if (!dest.empty() && !matchesFlightSpot(f.dest, dest))
        {
            continue;
        }
        if (!ddate.empty() && f.date != ddate)
        {
            continue;
        }
        printFlightRow(f);
        cnt++;
    }
    if (cnt == 0)
    {
        cout << "(no matching flight)" << '\n';
    }
    else
    {
        cout << '\n'
             << cnt << " flight(s) found." << '\n';
    }
    waitForEnter();
}

void addFlight()
{
    printHeader();
    printSectionTitle("Add Flight");
    printSpotListCompact();
    cout << '\n';
    printTip("Flight number: 2 capital letters + 3 digits (e.g. LK687). Leave any field empty to cancel.");
    cout << '\n';
    string fnum = "";
    while (true)
    {
        cout << "Flight number (empty to cancel): ";
        cout.flush();
        fnum = readLine();
        if (state < 0 || fnum.empty())
        {
            return;
        }
        if (!isValidFlightNumber(fnum))
        {
            printErr("Invalid flight number format! Example: LK687. Please try again.");
            continue;
        }
        if (flights.count(fnum))
        {
            printErr("Flight number already exists! Please enter another flight number.");
            continue;
        }
        break;
    }
    string dep = "", err = "";
    while (true)
    {
        cout << "Departure (Spot ID / City / No., empty to cancel): ";
        cout.flush();
        string raw = readLine();
        if (state < 0 || raw.empty())
        {
            return;
        }
        if (!resolveSpotInput(raw, dep, err))
        {
            printErr(err);
            continue;
        }
        cout << C_GRAY() << "  -> Selected Departure: " << dep << " (" << spots[dep].name << ")" << C_RESET() << '\n';
        break;
    }
    string dest = "";
    while (true)
    {
        cout << "Destination (Spot ID / City / No., empty to cancel): ";
        cout.flush();
        string raw = readLine();
        if (state < 0 || raw.empty())
        {
            return;
        }
        if (!resolveSpotInput(raw, dest, err))
        {
            printErr(err);
            continue;
        }
        if (dest == dep)
        {
            printErr("Destination cannot be the same as Departure (" + dep + ")! Please try again.");
            continue;
        }
        cout << C_GRAY() << "  -> Selected Destination: " << dest << " (" << spots[dest].name << ")" << C_RESET() << '\n';
        break;
    }
    string dur = "";
    while (true)
    {
        cout << "Duration (e.g. 4h30, empty to cancel): ";
        cout.flush();
        dur = readLine();
        if (state < 0 || dur.empty())
        {
            return;
        }
        if (!checkDurationInput(dur))
        {
            continue;
        }
        break;
    }
    string ddate = "";
    while (true)
    {
        cout << "Depart Date (DD/MM/YYYY, empty to cancel): ";
        cout.flush();
        ddate = readLine();
        if (state < 0 || ddate.empty())
        {
            return;
        }
        if (!checkDateInput(ddate))
        {
            continue;
        }
        break;
    }
    string dtime = "";
    while (true)
    {
        cout << "Depart Time (HH:MM, empty to cancel): ";
        cout.flush();
        dtime = readLine();
        if (state < 0 || dtime.empty())
        {
            return;
        }
        if (!checkTimeInput(dtime))
        {
            continue;
        }
        break;
    }
    flights[fnum] = {fnum, dep, dest, dur, ddate, dtime};
    saveFlights();
    arrInfo arr = calculateArrival(flights[fnum]);
    cout << '\n';
    printOk("Flight " + fnum + " (" + dep + " -> " + dest + ") added successfully!");
    cout << "  Calculated arrival: " << arr.date << " " << arr.time << '\n';
    waitForEnter();
}

void modifyFlight()
{
    printHeader();
    cout << "Modify Flight" << "\n\n";
    printFlightListCompact();
    cout << '\n'
         << "(Give an empty Flight number to go back.)" << "\n\n";
    cout << "Enter Flight number to modify: ";
    cout.flush();
    string fnum = toUpperStr(readLine());
    if (state < 0 || fnum.empty())
    {
        return;
    }
    if (!flights.count(fnum))
    {
        cout << "Flight not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    flight old = flights[fnum];
    cout << '\n'
         << "Current information:" << '\n';
    printFlightRow(old);
    cout << '\n';
    printSpotListCompact();
    cout << '\n'
         << "Leave a field empty to keep the old value." << "\n\n";
    cout << "New Departure (Spot ID) [" << old.dep << "]: ";
    cout.flush();
    string dep = toUpperStr(readLine());
    if (state < 0)
    {
        return;
    }
    if (dep.empty())
    {
        dep = old.dep;
    }
    if (!spots.count(dep))
    {
        cout << "Departure spot does not exist! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    cout << "New Destination (Spot ID) [" << old.dest << "]: ";
    cout.flush();
    string dest = toUpperStr(readLine());
    if (state < 0)
    {
        return;
    }
    if (dest.empty())
    {
        dest = old.dest;
    }
    if (!spots.count(dest))
    {
        cout << "Destination spot does not exist! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (dep == dest)
    {
        cout << "Departure and Destination cannot be the same! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    cout << "New Duration [" << old.dur << "]: ";
    cout.flush();
    string dur = readLine();
    if (state < 0)
    {
        return;
    }
    if (dur.empty())
    {
        dur = old.dur;
    }
    if (!checkDurationInput(dur))
    {
        waitForEnter();
        return;
    }
    cout << "New Depart Date [" << old.date << "]: ";
    cout.flush();
    string ddate = readLine();
    if (state < 0)
    {
        return;
    }
    if (ddate.empty())
    {
        ddate = old.date;
    }
    if (!checkDateInput(ddate))
    {
        waitForEnter();
        return;
    }
    cout << "New Depart Time [" << old.time << "]: ";
    cout.flush();
    string dtime = readLine();
    if (state < 0)
    {
        return;
    }
    if (dtime.empty())
    {
        dtime = old.time;
    }
    if (!checkTimeInput(dtime))
    {
        waitForEnter();
        return;
    }
    flights[fnum] = {fnum, dep, dest, dur, ddate, dtime};
    saveFlights();
    arrInfo arr = calculateArrival(flights[fnum]);
    cout << "Flight modified successfully!" << '\n';
    cout << "New calculated arrival: " << arr.date << " " << arr.time << '\n';
    waitForEnter();
}

void removeFlight()
{
    printHeader();
    cout << "Remove Flight" << "\n\n";
    printFlightListCompact(true);
    cout << '\n'
         << "(Give an empty Flight number to go back.)" << "\n\n";
    cout << "Enter Flight number to remove: ";
    cout.flush();
    string fnum = toUpperStr(readLine());
    if (state < 0 || fnum.empty())
    {
        return;
    }
    if (!flights.count(fnum))
    {
        cout << "Flight not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (flightHasBooking(fnum))
    {
        cout << "This flight has existing booking(s) and cannot be removed!" << '\n';
        waitForEnter();
        return;
    }
    cout << "Are you sure to remove " << fnum << "? (Y/N): ";
    cout.flush();
    string c = readLine();
    if (state < 0)
    {
        return;
    }
    if (c == "Y" || c == "y")
    {
        flights.erase(fnum);
        saveFlights();
        cout << "Flight removed successfully!" << '\n';
    }
    else
    {
        cout << "Request cancelled." << '\n';
    }
    waitForEnter();
}

void printSeatingPlan(string fnum);

void viewFlightSeatingPlan()
{
    printHeader();
    cout << "View Flight Seating Plan" << "\n\n";
    printFlightListCompact();
    cout << '\n'
         << "(Give an empty Flight number to go back.)" << "\n\n";
    cout << "Enter Flight number: ";
    cout.flush();
    string fnum = toUpperStr(readLine());
    if (state < 0 || fnum.empty())
    {
        return;
    }
    if (!flights.count(fnum))
    {
        cout << "Flight not found! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    flight &f = flights[fnum];
    arrInfo arr = calculateArrival(f);
    printHeader();
    cout << "Flight Seating Plan" << "\n\n";
    cout << left << setw(8) << f.num << f.dep << " to " << left << setw(6) << f.dest
         << left << setw(13) << f.date << f.time << " - "
         << left << setw(10) << formatArrivalTime(arr) << "[" << f.dur << "]" << "\n\n";
    printSeatingPlan(fnum);
    ll cnt = 0;
    for (auto &b : bookings)
    {
        if (b.fnum == fnum)
        {
            cnt++;
        }
    }
    cout << '\n'
         << "Booked: " << cnt << "/120  (" << (120 - cnt) << " empty)" << '\n';
    if (cnt > 0)
    {
        cout << "Passengers:" << '\n';
        for (auto &b : bookings)
        {
            if (b.fnum == fnum)
            {
                cout << "  Seat " << b.seat << " -> " << b.cid << '\n';
            }
        }
    }
    waitForEnter();
}

void manageFlightsMenu()
{
    while (state >= 0)
    {
        printHeader();
        printSectionTitle("Manage Flights");
        printMenuOption(1, "Search Flight");
        printMenuOption(2, "Add Flight");
        printMenuOption(3, "Modify Flight");
        printMenuOption(4, "Remove Flight");
        printMenuOption(5, "View Flight Seating Plan");
        printMenuOption(6, "Back to Main Menu");
        cout << '\n';
        cout << "Enter your choice: ";
        cout.flush();
        string t = readLine();
        if (state < 0)
        {
            return;
        }
        ll ch = parseMenuChoice(t);
        if (ch == 1)
        {
            searchFlights();
        }
        else if (ch == 2)
        {
            addFlight();
        }
        else if (ch == 3)
        {
            modifyFlight();
        }
        else if (ch == 4)
        {
            removeFlight();
        }
        else if (ch == 5)
        {
            viewFlightSeatingPlan();
        }
        else if (ch == 6)
        {
            break;
        }
        else
        {
            cout << "Invalid choice." << '\n';
            waitForEnter();
        }
    }
}

bool parseSeatCode(string s, string &res)
{
    s = toUpperStr(s);
    if (s.length() != 3)
    {
        return false;
    }
    if (s[0] < 'A' || s[0] > 'F')
    {
        return false;
    }
    if (!isdigit((unsigned char)s[1]) || !isdigit((unsigned char)s[2]))
    {
        return false;
    }
    ll col = (s[1] - '0') * 10 + (s[2] - '0');
    if (col < 1 || col > 20)
    {
        return false;
    }
    res = s;
    return true;
}

map<string, bool> getOccupiedSeats(string fnum)
{
    map<string, bool> occ;
    for (auto &b : bookings)
    {
        if (b.fnum == fnum)
        {
            occ[b.seat] = true;
        }
    }
    return occ;
}

void printSeatingPlan(string fnum)
{
    map<string, bool> occ = getOccupiedSeats(fnum);
    cout << C_CYAN() << "Seating plan:" << C_RESET()
         << C_GRAY() << "   [01-05: Front Cabin | 06-20: Main Cabin]" << C_RESET() << '\n';
    cout << C_GRAY() << "   ";
    for (ll c = 1; c <= 20; c++)
    {
        cout << (c < 10 ? "0" : "") << c << (c < 20 ? " " : "");
    }
    cout << C_RESET() << '\n';
    for (char r = 'A'; r <= 'F'; r++)
    {
        if (r == 'D')
        {
            cout << C_GRAY() << "   " << string(59, '-') << "  (Aisle)" << C_RESET() << '\n';
        }
        cout << C_BOLD() << r << C_RESET() << "  ";
        for (ll c = 1; c <= 20; c++)
        {
            string s = string(1, r) + (c < 10 ? "0" : "") + to_string(c);
            if (occ.count(s))
            {
                cout << C_RED() << "><" << C_RESET();
            }
            else
            {
                cout << C_GREEN() << "[]" << C_RESET();
            }
            if (c < 20)
            {
                cout << " ";
            }
        }
        string posTag = (r == 'A' || r == 'F') ? " (Window)" : ((r == 'B' || r == 'E') ? " (Middle)" : " (Aisle)");
        cout << C_GRAY() << posTag << C_RESET() << '\n';
    }
    ll used = (ll)occ.size();
    ll availSeats = 120 - used;
    ll filled = (used * 20) / 120;
    string bar = "[" + string(filled, '#') + string(20 - filled, '.') + "]";
    cout << C_GREEN() << "[]" << C_RESET() << " = Empty   "
         << C_RED() << "><" << C_RESET() << " = Occupied   |   "
         << C_CYAN() << bar << C_RESET() << "  "
         << used << "/120 Occupied (" << availSeats << " Available)" << '\n';
}

void bookFlights()
{
    printHeader();
    printSectionTitle("Book Flights");
    printSpotListCompact();
    if (!flights.empty())
    {
        map<string, bool> routes;
        for (auto &x : flights)
        {
            flight &f = x.second;
            routes[f.dep + "->" + f.dest + " (" + f.date.substr(0, 5) + ")"] = true;
        }
        cout << '\n'
             << C_CYAN() << "Routes:" << C_RESET() << '\n';
        ll rcnt = 0;
        for (auto &r : routes)
        {
            cout << "  " << left << setw(21) << r.first;
            rcnt++;
            if (rcnt % 3 == 0)
            {
                cout << '\n';
            }
        }
        if (rcnt % 3 != 0)
        {
            cout << '\n';
        }
    }
    cout << '\n'
         << C_GRAY() << "[Tip] Enter Spot ID (HKG), City, or # (Empty = Back)" << C_RESET() << '\n';
    string dep = "", dest = "", ddate = "", err = "";
    vector<flight> avail;
    map<string, bool> ids;
    while (true)
    {
        while (true)
        {
            cout << "Departure (City / Spot ID / No., empty to cancel): ";
            cout.flush();
            string rawDep = readLine();
            if (state < 0 || rawDep.empty())
            {
                return;
            }
            if (!resolveSpotInput(rawDep, dep, err))
            {
                printErr(err);
                continue;
            }
            cout << C_GRAY() << "  -> Departure: " << dep << " (" << spots[dep].name << ")" << C_RESET() << '\n';
            break;
        }
        while (true)
        {
            cout << "Destination (City / Spot ID / No., empty to cancel): ";
            cout.flush();
            string rawDest = readLine();
            if (state < 0 || rawDest.empty())
            {
                return;
            }
            if (!resolveSpotInput(rawDest, dest, err))
            {
                printErr(err);
                continue;
            }
            if (dest == dep)
            {
                printErr("Destination cannot be the same as Departure (" + dep + ")! Please try again.");
                continue;
            }
            cout << C_GRAY() << "  -> Destination: " << dest << " (" << spots[dest].name << ")" << C_RESET() << '\n';
            break;
        }
        while (true)
        {
            cout << "Date of Departure (DD/MM/YYYY, empty for all dates): ";
            cout.flush();
            ddate = readLine();
            if (state < 0)
            {
                return;
            }
            if (!ddate.empty() && !checkDateInput(ddate))
            {
                continue;
            }
            break;
        }
        avail.clear();
        ids.clear();
        for (auto &x : flights)
        {
            flight &f = x.second;
            if (f.dep == dep && f.dest == dest && (ddate.empty() || f.date == ddate))
            {
                avail.push_back(f);
                ids[f.num] = true;
            }
        }
        cout << '\n';
        if (avail.empty())
        {
            printErr("No available flights found for " + dep + " -> " + dest + (ddate.empty() ? "." : (" on " + ddate + ".")));
            printTip("Please try another route or leave Date empty to see all dates (empty Departure to return).");
            cout << '\n';
            continue;
        }
        break;
    }

    cout << C_CYAN() << "Available Flights (" << (ddate.empty() ? "All Dates" : ddate) << "):" << C_RESET() << '\n';
    for (ll i = 0; i < (ll)avail.size(); i++)
    {
        flight &f = avail[i];
        arrInfo arr = calculateArrival(f);
        ll seatsLeft = 120 - (ll)getOccupiedSeats(f.num).size();
        cout << "  " << C_CYAN() << "[" << (i + 1) << "]" << C_RESET() << " "
             << left << setw(8) << f.num << f.dep << " to " << left << setw(6) << f.dest;
        if (ddate.empty())
        {
            cout << left << setw(13) << f.date;
        }
        cout << f.time << " - " << left << setw(10) << formatArrivalTime(arr)
             << "[" << f.dur << "]  (" << seatsLeft << "/120 left) " << seatStatusTag(seatsLeft) << '\n';
    }
    cout << '\n';
    string fnum = "";
    while (true)
    {
        cout << "Input Flight Number or [No.] to proceed (empty to cancel): ";
        cout.flush();
        string rawFnum = readLine();
        if (state < 0 || rawFnum.empty())
        {
            return;
        }
        ll fidx = 0;
        if (safeStoll(rawFnum, fidx) && fidx >= 1 && fidx <= (ll)avail.size())
        {
            fnum = avail[fidx - 1].num;
        }
        else
        {
            fnum = toUpperStr(rawFnum);
        }
        if (!ids.count(fnum))
        {
            printErr("Flight '" + rawFnum + "' is not in the list above! Please try again.");
            continue;
        }
        break;
    }
    flight &f = flights[fnum];
    arrInfo arr = calculateArrival(f);
    printHeader();
    printSectionTitle("Book Flights");
    cout << "Flight: " << C_BOLD() << f.num << C_RESET() << "   " << f.dep << " to " << f.dest
         << "   " << f.date << "   " << f.time << " - " << formatArrivalTime(arr) << " [" << f.dur << "]" << "\n\n";
    printSeatingPlan(fnum);
    cout << '\n';
    printTip("Enter one or more seats separated by spaces (e.g. B05 B06). Empty input returns to main menu.");

    vector<string> list;
    map<string, bool> occ = getOccupiedSeats(fnum);
    while (true)
    {
        cout << "Input seat number(s): ";
        cout.flush();
        string line = readLine();
        if (state < 0 || line.empty())
        {
            return;
        }
        istringstream iss(line);
        string tok;
        list.clear();
        map<string, bool> seen;
        bool bad = false;
        while (iss >> tok)
        {
            string s;
            if (!parseSeatCode(tok, s))
            {
                printErr("Invalid seat number: '" + tok + "'! Use row A-F + col 01-20 (e.g. B05). Please try again.");
                bad = true;
                break;
            }
            if (seen.count(s))
            {
                printErr("Duplicate seat selected: " + s + "! Please re-enter unique seats.");
                bad = true;
                break;
            }
            if (occ.count(s))
            {
                printErr("Seat " + s + " is already occupied! Please choose empty [] seats.");
                bad = true;
                break;
            }
            seen[s] = true;
            list.push_back(s);
        }
        if (bad || list.empty())
        {
            continue;
        }
        break;
    }
    for (auto &s : list)
    {
        bookings.push_back({user.getId(), fnum, s});
    }
    saveBookings();
    cout << '\n'
         << "Booking successful! Seat(s) booked:";
    for (auto &s : list)
    {
        cout << " " << s;
    }
    string c1 = spots.count(f.dep) ? spots[f.dep].name : f.dep;
    string c2 = spots.count(f.dest) ? spots[f.dest].name : f.dest;
    cout << "\n\n"
         << "Booking Summary:" << '\n';
    cout << "  Passenger : " << user.getId() << '\n';
    cout << "  Flight    : " << f.num << " [" << f.dur << "]" << '\n';
    cout << "  Route     : " << c1 << " (" << f.dep << ") -> " << c2 << " (" << f.dest << ")" << '\n';
    cout << "  Departure : " << f.date << " " << f.time << '\n';
    ll tzDiff = (spots.count(f.dest) ? spots[f.dest].tz : 0) - (spots.count(f.dep) ? spots[f.dep].tz : 0);
    string dayTag = (arr.diff > 0) ? "[Next Day +" + to_string(arr.diff) + "]" : (arr.diff < 0 ? "[Prev Day " + to_string(arr.diff) + "]" : "[Same Day]");
    cout << "  Arrival   : " << arr.date << " " << arr.time << " " << dayTag
         << " (TZ diff: " << (tzDiff >= 0 ? "+" : "") << tzDiff << "h)" << '\n';
    cout << "  Seat(s)   :";
    for (auto &s : list)
    {
        cout << " " << s;
    }
    cout << "\n\n";
    printSeatingPlan(fnum);
    waitForEnter();
}

void browseBookedFlights()
{
    printHeader();
    printSectionTitle("Show Booked Flights");
    cout << C_CYAN() << left << setw(13) << "Ticket" << setw(13) << "Route"
         << setw(13) << "Date" << setw(18) << "Time" << "Duration" << C_RESET() << '\n';
    cout << C_GRAY() << string(65, '-') << C_RESET() << '\n';
    ll cnt = 0;
    for (auto &b : bookings)
    {
        if (b.cid != user.getId() || !flights.count(b.fnum))
        {
            continue;
        }
        flight &f = flights[b.fnum];
        arrInfo arr = calculateArrival(f);
        string route = f.dep + " -> " + f.dest;
        cout << C_BOLD() << f.num << C_GREEN() << "{" << b.seat << "}" << C_RESET() << "   "
             << C_CYAN() << left << setw(13) << route << C_RESET()
             << left << setw(13) << f.date << f.time << " - "
             << left << setw(10) << formatArrivalTime(arr) << C_GRAY() << "[" << f.dur << "]" << C_RESET() << '\n';
        cnt++;
    }
    if (cnt == 0)
    {
        cout << "(none)" << '\n';
    }
    else
    {
        cout << '\n'
             << "Total booked ticket(s): " << cnt << '\n';
    }
    cout << '\n'
         << "Press <Enter> to return to main menu.";
    cout.flush();
    string t;
    if (!getline(cin, t))
    {
        state = -1;
    }
}

ll selectCustomerBooking(string title, string act, bool allowAll, bool &all)
{
    all = false;
    printHeader();
    cout << title << "\n\n";
    vector<ll> idx;
    for (ll i = 0; i < (ll)bookings.size(); i++)
    {
        if (bookings[i].cid == user.getId() && flights.count(bookings[i].fnum))
        {
            idx.push_back(i);
            flight &f = flights[bookings[i].fnum];
            arrInfo arr = calculateArrival(f);
            string tag = f.num + "{" + bookings[i].seat + "}";
            cout << idx.size() << ". " << left << setw(13) << tag << f.dep << " to " << left << setw(6) << f.dest
                 << left << setw(13) << f.date << f.time << " - " << left << setw(10) << formatArrivalTime(arr) << "[" << f.dur << "]" << '\n';
        }
    }
    if (idx.empty())
    {
        cout << "You have no booked flights." << '\n';
        waitForEnter();
        return -1;
    }
    cout << '\n'
         << "(Give an empty input to go back" << (allowAll ? ", or type ALL to cancel all tickets" : "") << ".)" << '\n';
    cout << "Enter ticket number to " << act << " (1-" << idx.size() << "): ";
    cout.flush();
    string t = readLine();
    if (state < 0 || t.empty())
    {
        return -1;
    }
    if (allowAll && toUpperStr(t) == "ALL")
    {
        all = true;
        return (ll)idx.size();
    }
    ll ch = 0;
    bool ok = true;
    for (char c : t)
    {
        if (!isdigit((unsigned char)c))
        {
            ok = false;
            break;
        }
    }
    if (!ok || !safeStoll(t, ch) || ch < 1 || ch > (ll)idx.size())
    {
        cout << "Invalid ticket number! Request cancelled." << '\n';
        waitForEnter();
        return -1;
    }
    return idx[ch - 1];
}

void cancelBookedFlight()
{
    bool all = false;
    ll idx = selectCustomerBooking("Cancel Booked Flight", "cancel", true, all);
    if (idx < 0)
    {
        return;
    }
    if (all)
    {
        cout << "Are you sure to cancel ALL " << idx << " booked ticket(s)? (Y/N): ";
        cout.flush();
        string c = readLine();
        if (state < 0)
        {
            return;
        }
        if (c == "Y" || c == "y")
        {
            vector<booking> kept;
            for (auto &b : bookings)
            {
                if (b.cid != user.getId())
                {
                    kept.push_back(b);
                }
            }
            bookings = kept;
            saveBookings();
            cout << "All your bookings have been cancelled!" << '\n';
        }
        else
        {
            cout << "Request cancelled." << '\n';
        }
        waitForEnter();
        return;
    }
    cout << "Are you sure to cancel " << bookings[idx].fnum << "{" << bookings[idx].seat << "}? (Y/N): ";
    cout.flush();
    string c = readLine();
    if (state < 0)
    {
        return;
    }
    if (c == "Y" || c == "y")
    {
        bookings.erase(bookings.begin() + idx);
        saveBookings();
        cout << "Booking cancelled successfully!" << '\n';
    }
    else
    {
        cout << "Request cancelled." << '\n';
    }
    waitForEnter();
}

void browseAvailableFlights()
{
    printHeader();
    cout << "Browse Available Flights" << "\n\n";
    cout << "You may leave any field empty to show all flights." << '\n';
    cout << "Departure (City or Spot ID): ";
    cout.flush();
    string dep = readLine();
    if (state < 0)
    {
        return;
    }
    cout << "Destination (City or Spot ID): ";
    cout.flush();
    string dest = readLine();
    if (state < 0)
    {
        return;
    }
    cout << "Date of Departure (DD/MM/YYYY): ";
    cout.flush();
    string ddate = readLine();
    if (state < 0)
    {
        return;
    }
    if (!ddate.empty() && !checkDateInput(ddate))
    {
        waitForEnter();
        return;
    }
    cout << '\n';
    cout << left << setw(10) << "Flight" << setw(14) << "Route" << setw(13) << "Depart Date"
         << setw(20) << "Time" << setw(10) << "Duration" << "Seats Left" << '\n';
    ll cnt = 0;
    for (auto &x : flights)
    {
        flight &f = x.second;
        if (!dep.empty() && !matchesFlightSpot(f.dep, dep))
        {
            continue;
        }
        if (!dest.empty() && !matchesFlightSpot(f.dest, dest))
        {
            continue;
        }
        if (!ddate.empty() && f.date != ddate)
        {
            continue;
        }
        arrInfo arr = calculateArrival(f);
        ll seatsLeft = 120 - (ll)getOccupiedSeats(f.num).size();
        string route = f.dep + " -> " + f.dest;
        string tr = f.time + "-" + formatArrivalTime(arr);
        cout << left << setw(10) << f.num << setw(14) << route << setw(13) << f.date
             << setw(20) << tr << setw(10) << f.dur << seatsLeft << "/120" << '\n';
        cnt++;
    }
    if (cnt == 0)
    {
        cout << "(no matching flights)" << '\n';
    }
    else
    {
        cout << '\n'
             << cnt << " flight(s) found." << '\n';
    }
    waitForEnter();
}

void viewAllBookings()
{
    printHeader();
    cout << "View All Bookings" << "\n\n";
    cout << "Filter by Flight Number or Customer ID (leave empty for all): ";
    cout.flush();
    string filt = toUpperStr(readLine());
    if (state < 0)
    {
        return;
    }
    cout << '\n';
    cout << left << setw(18) << "Customer ID" << setw(10) << "Flight" << setw(8) << "Seat"
         << setw(14) << "Route" << "Depart" << '\n';
    ll cnt = 0;
    for (auto &b : bookings)
    {
        if (!filt.empty() && toUpperStr(b.cid) != filt && toUpperStr(b.fnum) != filt)
        {
            continue;
        }
        string route = "-", dep = "-";
        if (flights.count(b.fnum))
        {
            flight &f = flights[b.fnum];
            route = f.dep + " -> " + f.dest;
            dep = f.date + " " + f.time;
        }
        cout << left << setw(18) << b.cid << setw(10) << b.fnum << setw(8) << b.seat
             << setw(14) << route << dep << '\n';
        cnt++;
    }
    if (cnt == 0)
    {
        cout << "(no matching bookings)" << '\n';
    }
    else
    {
        cout << '\n'
             << "Total booking(s): " << cnt << '\n';
    }
    waitForEnter();
}

void changeBookedSeat()
{
    bool tmp = false;
    ll idx = selectCustomerBooking("Change Booked Seat", "change seat", false, tmp);
    if (idx < 0)
    {
        return;
    }
    string fnum = bookings[idx].fnum;
    string oldSeat = bookings[idx].seat;
    printHeader();
    cout << "Change Booked Seat (" << fnum << " - current: " << oldSeat << ")" << "\n\n";
    printSeatingPlan(fnum);
    cout << '\n'
         << "(Give an empty input to cancel.)" << '\n';
    cout << "Enter new seat number: ";
    cout.flush();
    string s = readLine();
    if (state < 0 || s.empty())
    {
        return;
    }
    string ns;
    if (!parseSeatCode(s, ns))
    {
        cout << "Invalid seat number! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    if (ns == oldSeat)
    {
        cout << "New seat is the same as your current seat! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    map<string, bool> occ = getOccupiedSeats(fnum);
    if (occ.count(ns))
    {
        cout << "Seat " << ns << " is already occupied! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    bookings[idx].seat = ns;
    saveBookings();
    cout << '\n'
         << "Seat changed from " << oldSeat << " to " << ns << " successfully!" << "\n\n";
    printSeatingPlan(fnum);
    waitForEnter();
}

bool exportSingleDecryptedFile(string inFile, string outFile)
{
    ifstream fin(inFile);
    if (!fin.is_open())
    {
        return false;
    }
    ofstream fout(outFile);
    if (!fout.is_open())
    {
        fin.close();
        return false;
    }
    string line;
    while (getline(fin, line))
    {
        line = trim(line);
        if (line.empty())
        {
            continue;
        }
        fout << decryptIfNeeded(line) << '\n';
    }
    fin.close();
    fout.close();
    return true;
}

void exportDecryptedDatabase()
{
    printHeader();
    cout << "Export Decrypted Files" << "\n\n";
    string pw = inputMaskedPassword("Confirm admin password (empty to cancel): ");
    if (state < 0 || pw.empty())
    {
        return;
    }
    if (pw != user.getPw())
    {
        cout << "Your password is wrong! Request cancelled." << '\n';
        waitForEnter();
        return;
    }
    cout << '\n'
         << "Please choose from the following:" << '\n';
    cout << "1. Export all database files one by one" << '\n';
    cout << "2. Decrypt a specific file" << '\n';
    cout << "3. Back to Main Menu" << "\n\n";
    cout << "Enter your choice: ";
    cout.flush();
    string ch = readLine();
    if (state < 0 || ch == "3" || ch.empty())
    {
        return;
    }
    if (ch == "1")
    {
        vector<pair<string, string>> files = {
            {"admins.txt", "admins_decrypted.txt"},
            {"customers.txt", "customers_decrypted.txt"},
            {"Flight_Spots.txt", "Flight_Spots_decrypted.txt"},
            {"Flights.txt", "Flights_decrypted.txt"},
            {"Bookings.txt", "Bookings_decrypted.txt"}};
        cout << '\n';
        for (auto &p : files)
        {
            if (exportSingleDecryptedFile(p.first, p.second))
            {
                cout << "Exported: " << p.second << '\n';
            }
            else
            {
                cout << "Skipped (not found): " << p.first << '\n';
            }
        }
    }
    else if (ch == "2")
    {
        cout << "Input encrypted file name (e.g. customers.txt): ";
        cout.flush();
        string inFile = readLine();
        if (state < 0 || inFile.empty())
        {
            return;
        }
        ifstream fin(inFile);
        if (!fin.is_open())
        {
            cout << "Input file not found: " << inFile << '\n';
            waitForEnter();
            return;
        }
        fin.close();
        cout << "Output decrypted file name: ";
        cout.flush();
        string outFile = readLine();
        if (state < 0 || outFile.empty())
        {
            return;
        }
        if (outFile.length() < 4 || toLowerStr(outFile.substr(outFile.length() - 4)) != ".txt")
        {
            outFile += ".txt";
        }
        if (outFile == inFile)
        {
            cout << "Output file name cannot be the same as input file! Request cancelled." << '\n';
            waitForEnter();
            return;
        }
        if (exportSingleDecryptedFile(inFile, outFile))
        {
            cout << "Decrypted and saved to " << outFile << "!" << '\n';
        }
        else
        {
            cout << "Failed to write output file: " << outFile << '\n';
        }
    }
    else
    {
        cout << "Invalid choice." << '\n';
    }
    waitForEnter();
}

void showUserGuide()
{
    printHeader();
    cout << "Help" << "\n\n";
    cout << "General:" << '\n';
    cout << "  - Press <Tab> while typing a password to show or hide it." << '\n';
    cout << "  - Leave input empty in sub-menus to cancel and go back." << '\n';
    cout << "  - User IDs: 8-16 letters or digits, no spaces." << '\n';
    cout << "  - Passwords: 8-16 chars with A-Z, a-z, 0-9, and a symbol." << "\n\n";
    if (!isAdmin)
    {
        cout << "Customer Guide:" << '\n';
        cout << "  - Book Flights: Enter city name or 3-letter code; leave date empty for all." << '\n';
        cout << "  - Seats: Rows A-F, columns 01-20 (example: B05 B06)." << '\n';
        cout << "  - Change Booked Seat: Move an existing ticket to another empty seat." << '\n';
        cout << "  - Cancel Booked Flight: Cancel one ticket by number or type ALL." << '\n';
    }
    else
    {
        cout << "Admin Guide:" << '\n';
        cout << "  - Manage Customers: Add, modify ID/password, remove, unlock, or view." << '\n';
        cout << "  - Manage Flight Spots: 3 capital letters; timezone -12 to 14." << '\n';
        cout << "  - Manage Flights: 2 capital letters + 3 digits (example: LK687)." << '\n';
        cout << "  - Spots in flights, and booked customers/flights, cannot be removed." << '\n';
        cout << "  - Export Decrypted Files: Decrypts database files one by one." << '\n';
    }
    waitForEnter();
}

void showMainMenu(ll &ch)
{
    printHeader();
    if (state == 1)
    {
        printSectionTitle("Customer Main Menu");
        printMenuOption(1, "Change Password");
        printMenuOption(2, "Change User ID");
        printMenuOption(3, "Book Flights");
        printMenuOption(4, "Browse Booked Flights");
        printMenuOption(5, "Change Booked Seat");
        printMenuOption(6, "Cancel Booked Flight");
        printMenuOption(7, "Browse Available Flights");
        printMenuOption(8, "Help");
        printMenuOption(9, "Logout");
    }
    else if (state == 2)
    {
        printSectionTitle("Administrator Main Menu");
        printMenuOption(1, "Change Password");
        printMenuOption(2, "Change User ID");
        printMenuOption(3, "Manage Customers");
        printMenuOption(4, "Manage Flight Spots");
        printMenuOption(5, "Manage Flights");
        printMenuOption(6, "View All Bookings");
        printMenuOption(7, "Export Decrypted Files");
        printMenuOption(8, "Help");
        printMenuOption(9, "Logout");
    }
    cout << '\n';
    if (state == 1)
    {
        ll myCnt = 0;
        for (auto &b : bookings)
        {
            if (b.cid == user.getId())
            {
                myCnt++;
            }
        }
        cout << C_GRAY() << "Status: " << spots.size() << " Spots | " << flights.size()
             << " Flights | Your Booked Tickets: " << myCnt << C_RESET() << "\n\n";
    }
    else if (state == 2)
    {
        cout << C_GRAY() << "Status: " << accounts.size() << " Customers | " << spots.size()
             << " Spots | " << flights.size() << " Flights | " << bookings.size()
             << " Bookings" << C_RESET() << "\n\n";
    }
    cout << C_BOLD() << "Enter your choice: " << C_RESET();
    cout.flush();
    string t = readLine();
    ch = parseMenuChoice(t);
}

void logoutUser()
{
    printOk("Logout successful!");
    state = 0;
    isAdmin = false;
    user = account();
    waitForEnter();
}

void handleMenuChoice(ll ch)
{
    if (state == 1)
    {
        if (ch == 1)
        {
            changePassword();
        }
        else if (ch == 2)
        {
            changeUserId();
        }
        else if (ch == 3)
        {
            bookFlights();
        }
        else if (ch == 4)
        {
            browseBookedFlights();
        }
        else if (ch == 5)
        {
            changeBookedSeat();
        }
        else if (ch == 6)
        {
            cancelBookedFlight();
        }
        else if (ch == 7)
        {
            browseAvailableFlights();
        }
        else if (ch == 8)
        {
            showUserGuide();
        }
        else if (ch == 9)
        {
            logoutUser();
        }
        else
        {
            cout << "Invalid choice." << '\n';
            waitForEnter();
        }
    }
    else if (state == 2)
    {
        if (ch == 1)
        {
            changePassword();
        }
        else if (ch == 2)
        {
            changeUserId();
        }
        else if (ch == 3)
        {
            manageCustomersMenu();
        }
        else if (ch == 4)
        {
            manageFlightSpotsMenu();
        }
        else if (ch == 5)
        {
            manageFlightsMenu();
        }
        else if (ch == 6)
        {
            viewAllBookings();
        }
        else if (ch == 7)
        {
            exportDecryptedDatabase();
        }
        else if (ch == 8)
        {
            showUserGuide();
        }
        else if (ch == 9)
        {
            logoutUser();
        }
        else
        {
            cout << "Invalid choice." << '\n';
            waitForEnter();
        }
    }
}

int main()
{
    ios::sync_with_stdio(0);
    cin.tie(0);
    isAdmin = false;
    loadAdmins();
    loadCustomers();
    loadFlightSpots();
    loadFlights();
    loadBookings();
    state = 0;
    ll ch;
    while (state >= 0)
    {
        if (state == 0)
        {
            loginUser();
        }
        else
        {
            showMainMenu(ch);
            if (state < 0)
            {
                break;
            }
            handleMenuChoice(ch);
        }
    }
    clearScreen();
    cout << "Thank you for using SkyLink Flight Booking System!" << '\n';
    return 0;
}
