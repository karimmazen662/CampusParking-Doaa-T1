#include "Controllers.h"
#include "../models/Clock.h"

// ===================== helpers of the base class =====================
string Controller::clean(string text) {
    string result = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == ',' || text[i] == '\n' || text[i] == '\r')
            result += ' ';                     // ',' and line breaks would break the CSV files
        else result += text[i];
    }
    int start = 0;
    while (start < (int)result.size() && result[start] == ' ') start++;
    int end = (int)result.size() - 1;
    while (end >= start && result[end] == ' ') end--;
    return result.substr(start, end - start + 1);
}

string Controller::cleanPlate(string plate) {
    plate = clean(plate);
    string result = "";
    for (int i = 0; i < (int)plate.size(); i++) {
        if (plate[i] == ' ' && result[result.size() - 1] == ' ')
            continue;                          // no double spaces
        if (plate[i] >= 'a' && plate[i] <= 'z')
            result += (char)(plate[i] - 'a' + 'A');      // small letter -> capital letter
        else
            result += plate[i];
    }
    return result;
}

string Controller::money(double amount) {
    long long cents = (long long)(amount * 100 + 0.5);
    string text = to_string(cents / 100) + ".";
    if (cents % 100 < 10) text += "0";
    return text + to_string(cents % 100);
}

// ===================== simulated payment =====================
int SimulatedPayment::receiptCount = 0;

string SimulatedPayment::pay(double amount) {
    if (amount < 0) return "";
    receiptCount++;
    // the time is part of the number, so it is not repeated after the program is started again
    return "SIM-" + to_string(Clock::now()) + "-" + to_string(receiptCount);
}

// ===================== FR1: log in =====================
bool AuthController::login(string email, string password) {
    loggedIn = NULL;
    email = clean(email);
    if (email == "" || password == "")
        return failure("Email and password are required");

    User* user = db->findUserByEmail(email);
    if (user == NULL || !user->isActive())
        return failure("Invalid email or password");

    // A locked account is refused even with the right password.
    if (user->isLocked())
        return failure("Account locked until " + Clock::timeText(user->getLockedUntil()));

    if (!user->checkPassword(password)) {
        bool lockedNow = user->addFailedAttempt();
        db->addAudit(user->getId(), "Failed Login", user->getEmail());
        db->save();
        if (lockedNow)
            return failure("Too many failed attempts. Account locked for 15 minutes.");
        return failure("Invalid email or password");
    }

    user->resetAttempts();
    db->addAudit(user->getId(), "Login", user->getEmail());
    db->save();
    loggedIn = user;
    return success("Welcome, " + user->getName() + " (" + user->getRole() + ")", user->getId());
}

// ===================== accounts (System Administrator only) =====================
bool AuthController::createAccount(User* admin, string role, string name, string email, string password,
                                   string universityId) {
    if (admin->getRole() != "System Administrator")
        return failure("Access denied");
    name = clean(name);
    email = clean(email);
    if (name == "" || email == "" || password == "")
        return failure("Name, email and password are required");
    if (email.find('@') == string::npos)
        return failure("Invalid email address");
    if (db->findUserByEmail(email) != NULL)
        return failure("This email is already used");

    User* user = makeUser(role, db->nextUserId(), name, email, password, clean(universityId));
    if (user == NULL)
        return failure("Wrong role");
    db->users.push_back(user);
    db->addAudit(admin->getId(), "Create Account", email + " as " + role);
    db->save();
    return success("Account created for " + email, user->getId());
}

bool AuthController::deactivateAccount(User* admin, int userId) {
    if (admin->getRole() != "System Administrator")
        return failure("Access denied");
    User* user = db->findUser(userId);
    if (user == NULL)
        return failure("User not found");
    if (user == admin)
        return failure("You can't deactivate your own account");

    user->setActive(false);
    db->addAudit(admin->getId(), "Deactivate Account", user->getEmail());
    db->save();
    return success("Account " + user->getEmail() + " deactivated", userId);
}
