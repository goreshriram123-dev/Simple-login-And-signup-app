/*
 ================================================================
   LOGIN & SIGNUP APP  —  C++ Console | Dev C++ / Windows
 ================================================================
   Concepts Covered:
   ✔ User Registration & Login
   ✔ File Storage  (simulates SharedPreferences / SQLite)
   ✔ Input Validation  (email, username, password rules)
   ✔ Password Masking & Hashing
   ✔ Session Management  (remember logged-in user)
   ✔ Activity-like screen flow (each screen = a function)
 ================================================================
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <ctime>
#include <limits>
#include <conio.h>        // _getch() for masked input
#include <windows.h>      // console color + title

using namespace std;

// ================================================================
//  CONFIGURATION  (like Android's constants / strings.xml)
// ================================================================
const string DB_FILE         = "users.txt";       // "SharedPreferences" file
const string SESSION_FILE    = "session.txt";     // stores logged-in user
const char   DELIM           = '|';               // field separator
const int    MIN_USERNAME    = 3;
const int    MAX_USERNAME    = 20;
const int    MIN_PASSWORD    = 6;
const int    MAX_LOGIN_TRY   = 3;

// ================================================================
//  COLOR  (simulates Android color resources)
// ================================================================
enum Color {
    CLR_DEFAULT = 15, CLR_SUCCESS = 10, CLR_ERROR = 12,
    CLR_WARN    = 14, CLR_TITLE   = 11, CLR_DIM   =  8,
    CLR_INPUT   =  7, CLR_ACCENT  = 13
};

void color(Color c) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), (WORD)c);
}
void reset() { color(CLR_DEFAULT); }

// ================================================================
//  USER  MODEL  (like a Java/Kotlin data class)
// ================================================================
struct User {
    string username;
    string email;
    string fullName;
    unsigned long passwordHash;
    string createdAt;         // registration timestamp

    // Serialize to one line  →  file storage
    string serialize() const {
        ostringstream ss;
        ss << username << DELIM << email    << DELIM
           << fullName << DELIM << passwordHash << DELIM
           << createdAt;
        return ss.str();
    }
};

// ================================================================
//  SESSION  MODEL  (like Android SharedPreferences session)
// ================================================================
struct Session {
    bool  isLoggedIn = false;
    string username;
};

// ================================================================
//  SIMPLE  HASH  — djb2  (educational; not production-safe)
// ================================================================
unsigned long hashPwd(const string& pwd) {
    unsigned long h = 5381;
    for (unsigned char c : pwd)
        h = ((h << 5) + h) + c;
    return h;
}

// ================================================================
//  TIMESTAMP  HELPER
// ================================================================
string getTimestamp() {
    time_t now = time(nullptr);
    char buf[20];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
    return string(buf);
}

// ================================================================
//  FILE  I/O  —  load all users from disk
// ================================================================
vector<User> loadUsers() {
    vector<User> users;
    ifstream f(DB_FILE);
    if (!f.is_open()) return users;

    string line;
    while (getline(f, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string u, e, n, h, t;
        if (getline(ss, u, DELIM) && getline(ss, e, DELIM) &&
            getline(ss, n, DELIM) && getline(ss, h, DELIM) &&
            getline(ss, t)) {
            User usr;
            usr.username     = u;
            usr.email        = e;
            usr.fullName     = n;
            usr.passwordHash = stoul(h);
            usr.createdAt    = t;
            users.push_back(usr);
        }
    }
    f.close();
    return users;
}

// ================================================================
//  FILE  I/O  —  append one user to disk
// ================================================================
bool saveUser(const User& u) {
    ofstream f(DB_FILE, ios::app);
    if (!f.is_open()) return false;
    f << u.serialize() << "\n";
    f.close();
    return true;
}

// ================================================================
//  SESSION  I/O  (simulates SharedPreferences isLoggedIn)
// ================================================================
void saveSession(const string& username) {
    ofstream f(SESSION_FILE);
    if (f.is_open()) { f << username; f.close(); }
}

Session loadSession() {
    Session s;
    ifstream f(SESSION_FILE);
    if (f.is_open() && getline(f, s.username) && !s.username.empty())
        s.isLoggedIn = true;
    return s;
}

void clearSession() {
    ofstream f(SESSION_FILE, ios::trunc);
    f.close();
}

// ================================================================
//  VALIDATORS  (like Android TextInputLayout error messages)
// ================================================================
bool isValidEmail(const string& e) {
    size_t at  = e.find('@');
    size_t dot = e.rfind('.');
    return at != string::npos && dot != string::npos &&
           at > 0 && dot > at + 1 && dot < e.size() - 1;
}

bool hasSpaces(const string& s) { return s.find(' ') != string::npos; }

bool isAlphaNum(const string& s) {
    for (char c : s)
        if (!isalnum(c) && c != '_') return false;
    return true;
}

bool usernameExists(const string& uname, const vector<User>& users) {
    for (const User& u : users)
        if (u.username == uname) return true;
    return false;
}

bool emailExists(const string& email, const vector<User>& users) {
    for (const User& u : users)
        if (u.email == email) return true;
    return false;
}

bool hasUppercase(const string& s) {
    for (char c : s) if (isupper(c)) return true;
    return false;
}

bool hasDigit(const string& s) {
    for (char c : s) if (isdigit(c)) return true;
    return false;
}

// ================================================================
//  INPUT  HELPERS
// ================================================================
void cls() { system("cls"); }

// Masked password input — shows '*' for each character
string readPassword() {
    string pwd;
    char ch;
    while ((ch = (char)_getch()) != '\r') {
        if (ch == '\b') {
            if (!pwd.empty()) {
                pwd.pop_back();
                cout << "\b \b";
            }
        } else if (ch >= 32) {
            pwd += ch;
            cout << '*';
        }
    }
    cout << '\n';
    return pwd;
}

// Safe integer read — prevents cin crash on bad input
int readInt() {
    int n;
    cin >> n;
    if (cin.fail()) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return -1;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return n;
}

// Read a full line (handles spaces in names)
string readLine() {
    string s;
    getline(cin, s);
    return s;
}

// ================================================================
//  UI  PRINTING  HELPERS
// ================================================================
void line(Color c = CLR_DIM, char ch = '-', int w = 46) {
    color(c);
    cout << "  ";
    for (int i = 0; i < w; i++) cout << ch;
    cout << '\n';
    reset();
}

void ok(const string& msg) {
    color(CLR_SUCCESS); cout << "  ✔  " << msg << '\n'; reset();
}
void err(const string& msg) {
    color(CLR_ERROR);   cout << "  ✘  " << msg << '\n'; reset();
}
void info(const string& msg) {
    color(CLR_WARN);    cout << "  ➜  " << msg << '\n'; reset();
}

void banner() {
    color(CLR_TITLE);
    cout << "\n";
    cout << "  ╔══════════════════════════════════════════╗\n";
    cout << "  ║         USER ACCOUNT MANAGER             ║\n";
    cout << "  ║   Register  ·  Login  ·  Session Store   ║\n";
    cout << "  ╚══════════════════════════════════════════╝\n";
    reset();
}

void pause() {
    color(CLR_DIM);
    cout << "\n  Press Enter to continue...";
    reset();
    // flush leftover newline then wait
    if (cin.peek() == '\n') cin.ignore();
    cin.get();
}

// ================================================================
//  SCREEN 1:  SIGN UP   (like RegisterActivity.java)
// ================================================================
void screenSignUp() {
    cls();
    banner();
    color(CLR_TITLE);
    cout << "\n  ──  CREATE NEW ACCOUNT  ──\n\n";
    reset();

    vector<User> users = loadUsers();
    User newUser;

    // ── Full Name ──────────────────────────────────────
    while (true) {
        color(CLR_ACCENT); cout << "  Full Name  : "; reset();
        newUser.fullName = readLine();
        if (newUser.fullName.length() < 2) {
            err("Name must be at least 2 characters.");
        } else break;
    }

    // ── Username ───────────────────────────────────────
    while (true) {
        color(CLR_ACCENT); cout << "  Username   : "; reset();
        cin >> newUser.username;
        cin.ignore();
        if ((int)newUser.username.length() < MIN_USERNAME) {
            err("Username must be at least " + to_string(MIN_USERNAME) + " characters.");
        } else if ((int)newUser.username.length() > MAX_USERNAME) {
            err("Username too long (max " + to_string(MAX_USERNAME) + ").");
        } else if (!isAlphaNum(newUser.username)) {
            err("Only letters, digits, and underscores allowed.");
        } else if (usernameExists(newUser.username, users)) {
            err("Username already taken.");
        } else break;
    }

    // ── Email ──────────────────────────────────────────
    while (true) {
        color(CLR_ACCENT); cout << "  Email      : "; reset();
        cin >> newUser.email;
        cin.ignore();
        if (!isValidEmail(newUser.email)) {
            err("Invalid email format.  Example: user@mail.com");
        } else if (emailExists(newUser.email, users)) {
            err("Email already registered.");
        } else break;
    }

    // ── Password ───────────────────────────────────────
    string pwd, confirm;
    while (true) {
        color(CLR_ACCENT); cout << "  Password   : "; reset();
        pwd = readPassword();

        color(CLR_DIM);
        cout << "  Rules: " << MIN_PASSWORD
             << "+ chars, 1 uppercase, 1 digit\n";
        reset();

        if ((int)pwd.length() < MIN_PASSWORD) {
            err("Password too short (min " + to_string(MIN_PASSWORD) + " chars).");
            continue;
        }
        if (!hasUppercase(pwd)) {
            err("Password must contain at least one uppercase letter.");
            continue;
        }
        if (!hasDigit(pwd)) {
            err("Password must contain at least one digit.");
            continue;
        }

        color(CLR_ACCENT); cout << "  Confirm    : "; reset();
        confirm = readPassword();
        if (pwd != confirm) {
            err("Passwords do not match. Try again.");
        } else break;
    }

    newUser.passwordHash = hashPwd(pwd);
    newUser.createdAt    = getTimestamp();

    if (saveUser(newUser)) {
        line(CLR_SUCCESS, '=');
        ok("Account created successfully!");
        ok("Welcome, " + newUser.fullName + "!");
        line(CLR_SUCCESS, '=');
    } else {
        err("Failed to save account. Check file permissions.");
    }
    pause();
}

// ================================================================
//  SCREEN 2:  LOGIN   (like LoginActivity.java)
// ================================================================
void screenLogin(Session& session) {
    cls();
    banner();
    color(CLR_TITLE);
    cout << "\n  ──  LOGIN  ──\n\n";
    reset();

    vector<User> users = loadUsers();
    if (users.empty()) {
        err("No accounts found. Please sign up first.");
        pause();
        return;
    }

    string username;
    color(CLR_ACCENT); cout << "  Username : "; reset();
    cin >> username;
    cin.ignore();

    // Find user
    User* found = nullptr;
    for (User& u : users)
        if (u.username == username) { found = &u; break; }

    if (!found) {
        err("Username \"" + username + "\" not found.");
        pause();
        return;
    }

    // ── Password attempts ──────────────────────────────
    bool success = false;
    for (int attempt = 1; attempt <= MAX_LOGIN_TRY; attempt++) {
        color(CLR_ACCENT);
        cout << "  Password : ";
        reset();
        string pwd = readPassword();

        if (hashPwd(pwd) == found->passwordHash) {
            success = true;
            break;
        }

        color(CLR_ERROR);
        cout << "  ✘  Wrong password.  Attempt "
             << attempt << " / " << MAX_LOGIN_TRY << "\n";
        reset();

        if (attempt < MAX_LOGIN_TRY) {
            info("Try again.");
        }
    }

    if (!success) {
        line(CLR_ERROR, '=');
        err("Too many failed attempts. Access denied.");
        line(CLR_ERROR, '=');
        pause();
        return;
    }

    // ── Success: create session ────────────────────────
    session.isLoggedIn = true;
    session.username   = found->username;
    saveSession(found->username);

    cls();
    banner();
    line(CLR_SUCCESS, '=');
    ok("Login successful!");
    ok("Welcome back, " + found->fullName + "!");
    line(CLR_SUCCESS, '=');

    // Profile card
    color(CLR_TITLE);
    cout << "\n  ┌───────────────────────────────────────┐\n";
    cout << "  │           YOUR  PROFILE               │\n";
    cout << "  ├───────────────────────────────────────┤\n";

    auto field = [](const string& label, const string& val) {
        color(CLR_DIM);   cout << "  │  " << label << ": ";
        color(CLR_DEFAULT); cout << val;
        // right-pad
        int total = 38 - (int)label.size() - 2 - (int)val.size();
        for (int i = 0; i < total && i < 30; i++) cout << ' ';
        color(CLR_TITLE); cout << "│\n";
    };

    field("Full Name ", found->fullName);
    field("Username  ", found->username);
    field("Email     ", found->email);
    field("Joined    ", found->createdAt);

    color(CLR_TITLE);
    cout << "  └───────────────────────────────────────┘\n";
    reset();

    pause();
}

// ================================================================
//  SCREEN 3:  DASHBOARD  (logged-in home screen)
// ================================================================
void screenDashboard(Session& session) {
    cls();
    banner();
    color(CLR_SUCCESS);
    cout << "\n  Logged in as: ";
    color(CLR_ACCENT);
    cout << session.username << "\n";
    reset();
    line();

    color(CLR_DEFAULT);
    cout << "\n   [1]  View My Profile\n";
    cout << "   [2]  Change Password  (coming soon)\n";
    cout << "   [3]  Logout\n";
    cout << "   [0]  Exit App\n\n";
    line();
    color(CLR_ACCENT); cout << "  Choose: "; reset();

    int ch = readInt();
    switch (ch) {
        case 1: {
            // Load and show profile
            vector<User> users = loadUsers();
            for (User& u : users) {
                if (u.username == session.username) {
                    cls(); banner();
                    color(CLR_TITLE);
                    cout << "\n  ── MY PROFILE ──\n\n";
                    color(CLR_DIM); cout << "  Full Name : "; reset();
                    cout << u.fullName << "\n";
                    color(CLR_DIM); cout << "  Username  : "; reset();
                    cout << u.username << "\n";
                    color(CLR_DIM); cout << "  Email     : "; reset();
                    cout << u.email << "\n";
                    color(CLR_DIM); cout << "  Joined    : "; reset();
                    cout << u.createdAt << "\n";
                    break;
                }
            }
            pause();
            break;
        }
        case 2:
            info("Feature coming soon!");
            pause();
            break;
        case 3:
            clearSession();
            session.isLoggedIn = false;
            session.username   = "";
            ok("Logged out successfully.");
            pause();
            break;
        case 0:
            exit(0);
        default:
            err("Invalid choice.");
            pause();
    }
}

// ================================================================
//  SCREEN 4:  VIEW ALL USERS  (Admin / Debug)
// ================================================================
void screenViewUsers() {
    cls();
    banner();
    color(CLR_TITLE);
    cout << "\n  ──  ALL REGISTERED USERS  ──\n\n";
    reset();

    vector<User> users = loadUsers();
    if (users.empty()) {
        info("No users registered yet.");
    } else {
        color(CLR_WARN);
        cout << "  #   Username             Email                Joined\n";
        line(CLR_WARN, '-', 60);
        reset();
        for (int i = 0; i < (int)users.size(); i++) {
            cout << "  " << (i+1) << ".  ";
            color(CLR_DEFAULT); cout << users[i].username;
            // pad username col
            int p = 22 - (int)users[i].username.size();
            for (int j=0;j<p;j++) cout << ' ';
            color(CLR_DIM); cout << users[i].email;
            p = 22 - (int)users[i].email.size();
            for (int j=0;j<p;j++) cout << ' ';
            color(CLR_DIM); cout << users[i].createdAt << "\n";
            reset();
        }
        line(CLR_DIM, '-', 60);
        color(CLR_WARN);
        cout << "  Total: " << users.size() << " user(s)\n";
        reset();
    }
    pause();
}

// ================================================================
//  MAIN  MENU   (like MainActivity / NavGraph)
// ================================================================
int main() {
    SetConsoleTitle(TEXT("Login & Signup App — C++ Console"));

    // ── Check for existing session ─────────────────────
    Session session = loadSession();

    int choice;
    do {
        cls();
        banner();

        // Show session status
        if (session.isLoggedIn) {
            color(CLR_SUCCESS);
            cout << "  Session active: " << session.username << "\n";
        } else {
            color(CLR_DIM);
            cout << "  No active session.\n";
        }
        reset();
        line();

        color(CLR_DEFAULT);
        if (session.isLoggedIn) {
            cout << "\n   [1]  Dashboard  (You are logged in)\n";
            cout << "   [2]  View All Users\n";
            cout << "   [0]  Exit\n\n";
        } else {
            cout << "\n   [1]  Sign Up   —  Create a new account\n";
            cout << "   [2]  Login     —  Access your account\n";
            cout << "   [3]  View All Users\n";
            cout << "   [0]  Exit\n\n";
        }

        line();
        color(CLR_ACCENT); cout << "  Choose: "; reset();
        choice = readInt();

        if (session.isLoggedIn) {
            switch(choice) {
                case 1: screenDashboard(session); break;
                case 2: screenViewUsers();        break;
                case 0: break;
                default: err("Invalid choice."); pause();
            }
        } else {
            switch(choice) {
                case 1: screenSignUp();           break;
                case 2: screenLogin(session);     break;
                case 3: screenViewUsers();        break;
                case 0: break;
                default: err("Invalid choice."); pause();
            }
        }

    } while (choice != 0);

    cls();
    color(CLR_TITLE);
    cout << "\n  Thank you for using the app. Goodbye!\n\n";
    reset();
    return 0;
}
