#include "ConsoleView.h"
#include "../models/Clock.h"
#include <iostream>
using namespace std;

ConsoleView::ConsoleView(Database* db, PaymentMethod* payment)
    : db(db), auth(db), vehicles(db), permits(db, payment), gate(db), visitors(db), fines(db, payment),
      admin(db), user(NULL) {}

// ===================== input helpers =====================
string ConsoleView::readText(string prompt) {
    cout << prompt << ": ";
    string text;
    getline(cin, text);
    return Controller::clean(text);
}

int ConsoleView::readNumber(string prompt) {
    string text = readText(prompt);
    if (text == "" || text.size() > 9) return -1;
    for (int i = 0; i < (int)text.size(); i++)
        if (text[i] < '0' || text[i] > '9') return -1;
    return stoi(text);
}

double ConsoleView::readMoney(string prompt) {
    string text = readText(prompt);
    int dots = 0;
    if (text == "" || text.size() > 12) return -1;
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == '.') dots++;
        else if (text[i] < '0' || text[i] > '9') return -1;
    }
    if (dots > 1 || text == ".") return -1;
    return stod(text);
}

bool ConsoleView::readYes(string prompt) {
    string answer = readText(prompt + " (y/n)");
    return answer == "y" || answer == "Y";
}

int ConsoleView::readDate(string prompt) {
    int day = Clock::parseDate(readText(prompt + " (YYYY-MM-DD)"));
    if (day == -1) cout << "  Wrong date\n";
    return day;
}

void ConsoleView::printResult(bool ok, string message) {
    if (ok) cout << "  [OK] " << message << "\n";
    else cout << "  [X] " << message << "\n";
}

// ===================== main loop =====================
void ConsoleView::run() {
    cout << "=========================================\n";
    cout << "   Campus Parking Management System\n";
    cout << "=========================================\n";
    while (true) {
        cout << "\n1. Log in\n0. Exit\n";
        string choice = readText("Choose");
        if (choice == "0" || cin.eof()) break;
        if (choice == "1") {
            login();
            if (user != NULL) showDashboard();
        }
    }
    cout << "Goodbye!\n";
}

void ConsoleView::login() {
    string email = readText("Email");
    string password = readText("Password");
    bool ok = auth.login(email, password);
    printResult(ok, auth.getMessage());
    user = auth.getLoggedIn();
}

// The menu comes from user->getMenu(): each role has its own menu (polymorphism).
void ConsoleView::showDashboard() {
    while (user != NULL && !cin.eof()) {
        cout << "\n----- " << user->getRole() << ": " << user->getName() << " -----\n";
        vector<string> menu = user->getMenu();
        for (int i = 0; i < (int)menu.size(); i++)
            cout << "  " << i + 1 << ". " << menu[i] << "\n";
        cout << "  0. Log out\n";

        int choice = readNumber("Choose");
        if (choice == 0) {
            auth.logout();
            user = NULL;
        } else if (choice >= 1 && choice <= (int)menu.size()) {
            doAction(choice);
        }
    }
}

void ConsoleView::doAction(int choice) {
    string role = user->getRole();
    if (role == "Student" || role == "Faculty/Staff") {
        switch (choice) {
        case 1: myVehicles(); break;
        case 2: requestPermit(); break;
        case 3: myPermits(); break;
        case 4: showAvailability(); break;
        case 5: myFines(); break;
        case 6: showNotifications(); break;
        case 7: requestVisitorPass(); break;     // Faculty/Staff menu only
        case 8: myVisitorPasses(); break;
        }
    } else if (role == "Parking Administrator") {
        switch (choice) {
        case 1: reviewPermits(); break;
        case 2: reviewVisitorPasses(); break;
        case 3: reviewAppeals(); break;
        case 4: manageZones(); break;
        case 5: manageFeesAndFines(); break;
        case 6: showReport(); break;
        case 7: showAuditLog(); break;
        }
    } else if (role == "Security Officer") {
        switch (choice) {
        case 1: gateCheck(); break;
        case 2: recordViolation(); break;
        case 3: correctFreeSpaces(); break;
        case 4: showAvailability(); break;
        }
    } else if (role == "Finance Staff") {
        switch (choice) {
        case 1: viewAllFines(); break;
        case 2: recordCashPayment(); break;
        }
    } else if (role == "System Administrator") {
        switch (choice) {
        case 1: createAccount(); break;
        case 2: listAccounts(); break;
        case 3: deactivateAccount(); break;
        case 4: showAuditLog(); break;
        }
    } else if (role == "University Management") {
        switch (choice) {
        case 1: showReport(); break;
        case 2: showAvailability(); break;
        }
    }
}

// ===================== shared screens =====================
void ConsoleView::showAvailability() {
    cout << "\n  Parking availability:\n";
    for (int i = 0; i < (int)db->zones.size(); i++)
        cout << "  " << db->zones[i] << "\n";          // uses the overloaded <<
}

void ConsoleView::showNotifications() {
    string me = to_string(user->getId());
    bool found = false;
    for (int i = 0; i < (int)db->notifications.size(); i++) {
        if (db->notifications[i].to == me) {
            cout << "  [" << Clock::timeText(db->notifications[i].time) << "] " << db->notifications[i].message << "\n";
            found = true;
        }
    }
    if (!found) cout << "  (no notifications)\n";
}

// ===================== Student / Faculty-Staff =====================
void ConsoleView::myVehicles() {
    vector<Vehicle> list = vehicles.getMyVehicles(user);
    cout << "\n  My vehicles:\n";
    for (int i = 0; i < (int)list.size(); i++)
        cout << "  " << list[i] << "\n";
    if (list.size() == 0) cout << "  (no vehicles)\n";

    string action = readText("a = add, e = edit, r = remove, Enter = back");
    bool ok;
    if (action == "a") {
        string plate = readText("Plate number");
        string make = readText("Make");
        string model = readText("Model");
        string color = readText("Color");
        ok = vehicles.addVehicle(user, plate, make, model, color);
        printResult(ok, vehicles.getMessage());
    } else if (action == "e") {
        int id = readNumber("Vehicle number");
        string plate = readText("Plate number");
        string make = readText("Make");
        string model = readText("Model");
        string color = readText("Color");
        ok = vehicles.editVehicle(user, id, plate, make, model, color);
        printResult(ok, vehicles.getMessage());
    } else if (action == "r") {
        int id = readNumber("Vehicle number");
        if (readYes("Are you sure")) {
            ok = vehicles.removeVehicle(user, id);
            printResult(ok, vehicles.getMessage());
        }
    }
}

void ConsoleView::requestPermit() {
    vector<Vehicle> list = vehicles.getMyVehicles(user);
    if (list.size() == 0) {
        cout << "  Please add a vehicle first\n";
        return;
    }
    for (int i = 0; i < (int)list.size(); i++)
        cout << "  " << list[i] << "\n";
    int vehicleId = readNumber("Vehicle number");

    cout << "  1. Semester\n  2. Annual\n";
    string type = "Semester";
    if (readNumber("Permit type") == 2) type = "Annual";

    vector<Zone> zones = permits.getAllowedZones(user);
    for (int i = 0; i < (int)zones.size(); i++)
        cout << "  " << zones[i] << "\n";
    int zoneId = readNumber("Zone number");

    ZoneFee* fee = db->findFee(zoneId);
    if (fee != NULL) {
        if (type == "Semester") cout << "  Fee: " << Controller::money(fee->semesterFee) << " (simulated payment)\n";
        else cout << "  Fee: " << Controller::money(fee->annualFee) << " (simulated payment)\n";
    }
    bool confirmed = readYes("Confirm payment");
    bool ok = permits.requestPermit(user, vehicleId, type, zoneId, confirmed);
    printResult(ok, permits.getMessage());
}

void ConsoleView::myPermits() {
    permits.checkExpiredPermits();
    bool found = false;
    for (int i = 0; i < (int)db->permits.size(); i++) {
        Permit& p = db->permits[i];
        if (p.getOwnerId() != user->getId()) continue;
        found = true;
        cout << "  " << p.getRequestNumber() << "  " << p.getPlate() << "  " << p.getType() << "  "
             << db->findZone(p.getZoneId())->getName() << "  " << p.getStatus();
        if (p.getStatus() == "Active" || p.getStatus() == "Suspended")
            cout << "  until " << Clock::dateText(p.getExpiryDate()) << "  QR: " << p.getQrCode();
        if (p.getStatus() == "Rejected")
            cout << "  (" << p.getRejectReason() << ")";
        cout << "\n";
    }
    if (!found) cout << "  (no permits)\n";
}

void ConsoleView::myFines() {
    bool found = false;
    for (int i = 0; i < (int)db->fines.size(); i++) {
        Fine& f = db->fines[i];
        if (f.getOwnerId() != user->getId()) continue;
        found = true;
        Violation* v = db->findViolation(f.getViolationId());
        cout << "  Fine #" << f.getId() << "  " << Violation::typeName(v->getType()) << "  "
             << Controller::money(f.getAmount()) << "  " << f.getStatus() << "  ("
             << Clock::timeText(f.getIssuedAt()) << ")\n";
    }
    if (!found) {
        cout << "  (no fines)\n";
        return;
    }
    string action = readText("p = pay, a = appeal, Enter = back");
    bool ok;
    if (action == "p") {
        ok = fines.payFine(user, readNumber("Fine number"));
        printResult(ok, fines.getMessage());
    } else if (action == "a") {
        int id = readNumber("Fine number");
        string reason = readText("Reason");
        ok = fines.submitAppeal(user, id, reason);
        printResult(ok, fines.getMessage());
    }
}

void ConsoleView::requestVisitorPass() {
    cout << "  (max 3 days, Zone V only)\n";
    string name = readText("Visitor name");
    string plate = readText("Plate number");
    string contact = readText("Visitor phone or email");
    int start = readDate("Start date");
    int end = readDate("End date");
    bool ok = visitors.requestPass(user, name, plate, contact, start, end);
    printResult(ok, visitors.getMessage());
}

void ConsoleView::myVisitorPasses() {
    bool found = false;
    for (int i = 0; i < (int)db->visitorPasses.size(); i++) {
        VisitorPass& v = db->visitorPasses[i];
        if (v.getHostId() != user->getId()) continue;
        found = true;
        cout << "  #" << v.getId() << "  " << v.getVisitorName() << "  " << v.getPlate() << "  "
             << Clock::dateText(v.getStartDate()) << " to " << Clock::dateText(v.getEndDate()) << "  "
             << v.getStatus() << "\n";
    }
    if (!found) cout << "  (no visitor passes)\n";
}

// ===================== Parking Administrator =====================
void ConsoleView::reviewPermits() {
    bool found = false;
    for (int i = 0; i < (int)db->permits.size(); i++) {
        Permit& p = db->permits[i];
        if (p.getStatus() != "Pending Approval") continue;
        found = true;
        cout << "  #" << p.getId() << "  " << p.getRequestNumber() << "  " << p.getPlate() << "  " << p.getType()
             << "  " << db->findZone(p.getZoneId())->getName() << "\n";
    }
    if (!found) {
        cout << "  No pending requests\n";
        return;
    }
    int id = readNumber("Request number");
    bool ok;
    if (readText("a = approve, r = reject") == "a")
        ok = permits.approve(user, id);
    else
        ok = permits.reject(user, id, readText("Reason"));
    printResult(ok, permits.getMessage());
}

void ConsoleView::reviewVisitorPasses() {
    bool found = false;
    for (int i = 0; i < (int)db->visitorPasses.size(); i++) {
        VisitorPass& v = db->visitorPasses[i];
        if (v.getStatus() != "Pending Approval") continue;
        found = true;
        cout << "  #" << v.getId() << "  " << v.getVisitorName() << "  " << v.getPlate() << "  "
             << Clock::dateText(v.getStartDate()) << " to " << Clock::dateText(v.getEndDate()) << "\n";
    }
    if (!found) {
        cout << "  No pending visitor passes\n";
        return;
    }
    int id = readNumber("Pass number");
    bool approve = readText("a = approve, r = reject") == "a";
    bool ok = visitors.decidePass(user, id, approve);
    printResult(ok, visitors.getMessage());
}

void ConsoleView::reviewAppeals() {
    bool found = false;
    for (int i = 0; i < (int)db->appeals.size(); i++) {
        Appeal& a = db->appeals[i];
        if (a.getStatus() != "Pending") continue;
        found = true;
        cout << "  #" << a.getId() << "  fine #" << a.getFineId() << "  \"" << a.getReason() << "\"\n";
    }
    if (!found) {
        cout << "  No pending appeals\n";
        return;
    }
    int id = readNumber("Appeal number");
    bool accept = readText("a = accept, r = reject") == "a";
    string note = readText("Note");
    bool ok = fines.decideAppeal(user, id, accept, note);
    printResult(ok, fines.getMessage());
}

void ConsoleView::manageZones() {
    showAvailability();
    string action = readText("n = new zone, c = change capacity, Enter = back");
    bool ok;
    if (action == "n") {
        string name = readText("Zone name");
        int capacity = readNumber("Capacity");
        string type = readText("For (Student / FacultyStaff / Visitor)");
        ok = admin.addZone(user, name, capacity, type);
        printResult(ok, admin.getMessage());
    } else if (action == "c") {
        int zoneId = readNumber("Zone number");
        int capacity = readNumber("New capacity");
        ok = admin.changeCapacity(user, zoneId, capacity);
        printResult(ok, admin.getMessage());
    }
}

void ConsoleView::manageFeesAndFines() {
    cout << "\n  Permit fees:\n";
    for (int i = 0; i < (int)db->fees.size(); i++)
        cout << "  Zone #" << db->fees[i].zoneId << ": Semester " << Controller::money(db->fees[i].semesterFee)
             << ", Annual " << Controller::money(db->fees[i].annualFee) << "\n";
    cout << "  Fines:\n";
    for (int i = 0; i < Violation::TYPES; i++) {
        cout << "  " << i + 1 << ". " << Violation::typeName(i) << ": " << Controller::money(db->fineRules[i].amount);
        if (db->fineRules[i].severe) cout << " (severe)";
        cout << "\n";
    }

    string action = readText("p = permit fees, f = fine, Enter = back");
    bool ok;
    if (action == "p") {
        int zoneId = readNumber("Zone number");
        double semester = readMoney("Semester fee");
        double annual = readMoney("Annual fee");
        ok = admin.setPermitFee(user, zoneId, semester, annual);
        printResult(ok, admin.getMessage());
    } else if (action == "f") {
        int type = readNumber("Violation type (1-5)");
        double amount = readMoney("Amount");
        bool severe = readYes("Severe (suspends the permit at once)");
        ok = admin.setFine(user, type - 1, amount, severe);
        printResult(ok, admin.getMessage());
    }
}

void ConsoleView::showReport() {
    cout << "  Leave the dates empty for the last 30 days\n";
    int from = Clock::today() - 30;
    int to = Clock::today();
    string text = readText("From (YYYY-MM-DD)");
    if (text != "") from = Clock::parseDate(text);
    text = readText("To (YYYY-MM-DD)");
    if (text != "") to = Clock::parseDate(text);
    if (from == -1 || to == -1) {
        cout << "  Wrong date\n";
        return;
    }

    if (!admin.makeReport(user, from, to)) {
        printResult(false, admin.getMessage());
        return;
    }
    Report r = admin.getReport();
    cout << "\n  Report from " << Clock::dateText(r.fromDay) << " to " << Clock::dateText(r.toDay) << "\n";
    cout << "  Cars allowed in: " << r.carsAllowed << ", denied: " << r.carsDenied << ", overrides: " << r.overrides << "\n";
    cout << "  Violations: " << r.violations << "\n";
    cout << "  Permit fees: " << Controller::money(r.permitFees) << ", refunds pending: " << Controller::money(r.refunds) << "\n";
    cout << "  Fines paid: " << Controller::money(r.finesPaid) << ", fines unpaid: " << Controller::money(r.finesUnpaid) << "\n";
    showAvailability();
}

void ConsoleView::showAuditLog() {
    if (!admin.canSeeAuditLog(user)) {
        cout << "  Access denied\n";
        return;
    }
    string filter = readText("Show only this action (e.g. Gate Override) or Enter for all");
    for (int i = 0; i < (int)db->auditLog.size(); i++) {
        AuditEntry& e = db->auditLog[i];
        if (filter != "" && e.action != filter) continue;
        cout << "  " << Clock::timeText(e.time) << "  user " << e.userId << "  " << e.action << "  " << e.details << "\n";
    }
}

// ===================== Security Officer =====================
void ConsoleView::gateCheck() {
    string plate = readText("Plate number");
    string gateName = readText("Gate (e.g. G1)");
    bool goingIn = readText("i = in, o = out") != "o";
    bool ok = gate.checkAccess(user, plate, gateName, goingIn);
    printResult(ok, gate.getMessage());

    AccessLog* log = db->findAccessLog(gate.getLastId());
    if (ok && log != NULL && !log->isAllowed() && readYes("Allow an exception for this car")) {
        string reason = readText("Reason");
        ok = gate.overrideDecision(user, log->getId(), reason);
        printResult(ok, gate.getMessage());
    }
}

void ConsoleView::recordViolation() {
    string plate = readText("Plate number");
    for (int i = 0; i < Violation::TYPES; i++)
        cout << "  " << i + 1 << ". " << Violation::typeName(i) << "\n";
    int type = readNumber("Violation type");
    string location = readText("Location");
    string notes = readText("Notes");
    bool ok = fines.recordViolation(user, plate, type - 1, location, notes);
    printResult(ok, fines.getMessage());
}

void ConsoleView::correctFreeSpaces() {
    showAvailability();
    int zoneId = readNumber("Zone number");
    int freeSpaces = readNumber("Free spaces you counted");
    bool ok = gate.correctFreeSpaces(user, zoneId, freeSpaces);
    printResult(ok, gate.getMessage());
}

// ===================== Finance Staff =====================
void ConsoleView::viewAllFines() {
    for (int i = 0; i < (int)db->fines.size(); i++) {
        Fine& f = db->fines[i];
        cout << "  Fine #" << f.getId() << "  user " << f.getOwnerId() << "  " << Controller::money(f.getAmount())
             << "  " << f.getStatus() << "\n";
    }
    if (db->fines.size() == 0) cout << "  (no fines)\n";
}

void ConsoleView::recordCashPayment() {
    int id = readNumber("Fine number");
    string receipt = readText("Receipt number");
    bool ok = fines.recordCashPayment(user, id, receipt);
    printResult(ok, fines.getMessage());
}

// ===================== System Administrator =====================
void ConsoleView::createAccount() {
    string roles[7] = {"Student", "Faculty/Staff", "Parking Administrator", "Security Officer",
                       "Finance Staff", "System Administrator", "University Management"};
    for (int i = 0; i < 7; i++)
        cout << "  " << i + 1 << ". " << roles[i] << "\n";
    int choice = readNumber("Role");
    if (choice < 1 || choice > 7) {
        cout << "  Wrong choice\n";
        return;
    }
    string name = readText("Name");
    string email = readText("Email");
    string password = readText("Password");
    string universityId = "";
    if (choice <= 2) universityId = readText("University ID");
    bool ok = auth.createAccount(user, roles[choice - 1], name, email, password, universityId);
    printResult(ok, auth.getMessage());
}

void ConsoleView::listAccounts() {
    for (int i = 0; i < (int)db->users.size(); i++)
        cout << "  " << *db->users[i] << "\n";        // overloaded << of User
}

void ConsoleView::deactivateAccount() {
    int id = readNumber("User number");
    bool ok = auth.deactivateAccount(user, id);
    printResult(ok, auth.getMessage());
}
