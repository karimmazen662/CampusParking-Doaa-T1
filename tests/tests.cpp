// Unit tests for the acceptance tests of Section 10 (bonus part of Phase 3).
//
// Compile:  g++ tests/tests.cpp models/*.cpp data/*.cpp controllers/*.cpp -o run_tests
// Run:      ./run_tests

#include "../data/Database.h"
#include "../controllers/Controllers.h"
#include "../models/Clock.h"
#include <iostream>
#include <cstdlib>
using namespace std;

int passed = 0, failed = 0;

void check(bool condition, string name) {
    if (condition) {
        cout << "  [PASS] " << name << "\n";
        passed++;
    } else {
        cout << "  [FAIL] " << name << "\n";
        failed++;
    }
}

bool startsWith(string text, string start) {
    return text.substr(0, start.size()) == start;
}

// A payment that always fails (to test that no request is sent without payment).
class FailingPayment : public PaymentMethod {
public:
    string pay(double) override { return ""; }
};

// ===================== FR1 =====================
void testLogin() {
    cout << "\nFR1 - Log in\n";
    Database db("");
    db.loadDemoData();
    AuthController auth(&db);

    check(auth.login("student1@uni.edu", "pass123") && auth.getLoggedIn() != NULL, "AT-FR1-01 correct login");
    check(!auth.login("student1@uni.edu", "wrong"), "AT-FR1-02 wrong password is refused");

    for (int i = 0; i < 4; i++) auth.login("student2@uni.edu", "wrong");
    auth.login("student2@uni.edu", "wrong");
    check(auth.getMessage().find("locked") != string::npos, "AT-FR1-03 5 wrong attempts lock the account");
    check(!auth.login("student2@uni.edu", "pass123"), "AT-FR1-04 locked account refused with right password");
    Clock::moveForward(16 * 60);
    check(auth.login("student2@uni.edu", "pass123"), "AT-FR1-05 account opens after 15 minutes");
}

// ===================== FR2 =====================
void testVehicles() {
    cout << "\nFR2 - Manage vehicles\n";
    Database db("");
    db.loadDemoData();
    VehicleController vehicles(&db);
    User* student = db.findUserByEmail("student1@uni.edu");
    User* other = db.findUserByEmail("student2@uni.edu");

    check(vehicles.addVehicle(student, "abc 111", "Kia", "Rio", "Red"), "AT-FR2-01 add a vehicle");
    check(db.findVehicleByPlate("ABC 111") != NULL, "AT-FR2-02 plate saved in capital letters");
    check(!vehicles.addVehicle(other, "ABC 111", "BMW", "X5", "Black"), "AT-FR2-03 duplicate plate refused");
    check(!vehicles.addVehicle(student, "", "Kia", "Rio", "Red"), "AT-FR2-04 empty plate refused");
    vehicles.addVehicle(student, "ABC 222", "Kia", "Cerato", "Blue");
    check(!vehicles.addVehicle(student, "ABC 333", "Fiat", "Tipo", "White"), "AT-FR2-05 third vehicle refused (BR1)");
}

// ===================== FR3 + FR4 =====================
void testPermits() {
    cout << "\nFR3/FR4 - Permits\n";
    Database db("");
    db.loadDemoData();
    SimulatedPayment payment;
    FailingPayment badPayment;
    VehicleController vehicles(&db);
    PermitController permits(&db, &payment);
    User* student = db.findUserByEmail("student1@uni.edu");
    User* admin = db.findUserByEmail("parking@uni.edu");
    int zoneA = db.findZoneByName("Zone A")->getId();
    int zoneB = db.findZoneByName("Zone B")->getId();

    vehicles.addVehicle(student, "PRM 100", "Kia", "Rio", "Red");
    int car = vehicles.getLastId();
    check(!permits.requestPermit(student, car, "Semester", zoneA, true), "AT-FR3-01 student can't use Zone A (BR2)");
    check(!permits.requestPermit(student, car, "Semester", zoneB, false), "AT-FR3-02 no request without payment");

    permits.setPaymentMethod(&badPayment);
    check(!permits.requestPermit(student, car, "Semester", zoneB, true), "AT-FR3-03 failed payment sends nothing");
    permits.setPaymentMethod(&payment);

    bool ok = permits.requestPermit(student, car, "Semester", zoneB, true);
    int id = permits.getLastId();
    check(ok && db.findPermit(id)->getStatus() == "Pending Approval", "AT-FR3-04 request is Pending Approval");
    check(!permits.requestPermit(student, car, "Annual", zoneB, true), "AT-FR3-05 one open permit per vehicle (BR3)");

    check(!permits.approve(student, id), "AT-FR4-01 student can't approve");
    check(permits.approve(admin, id), "AT-FR4-02 admin approves");
    Permit* p = db.findPermit(id);
    check(p->getStatus() == "Active" && p->getQrCode() != "", "AT-FR4-03 active permit has a QR code");
    check(p->getExpiryDate() - p->getStartDate() == 120, "AT-FR4-04 semester permit is 120 days");

    vehicles.addVehicle(student, "PRM 200", "Fiat", "Tipo", "White");
    int car2 = vehicles.getLastId();
    permits.requestPermit(student, car2, "Annual", zoneB, true);
    int id2 = permits.getLastId();
    check(!permits.reject(admin, id2, ""), "AT-FR4-05 reject needs a reason");
    permits.reject(admin, id2, "Missing documents");
    check(db.findPayment(db.findPermit(id2)->getPaymentId())->isRefundPending(), "AT-FR4-06 rejected fee is refunded (BR5)");
}

// ===================== FR5 + FR6 =====================
void testGate() {
    cout << "\nFR5/FR6 - Gate and spaces\n";
    Database db("");
    db.loadDemoData();
    SimulatedPayment payment;
    VehicleController vehicles(&db);
    PermitController permits(&db, &payment);
    GateController gate(&db);
    User* student = db.findUserByEmail("student1@uni.edu");
    User* admin = db.findUserByEmail("parking@uni.edu");
    User* officer = db.findUserByEmail("officer@uni.edu");
    int zoneId = db.findZoneByName("Zone B")->getId();

    vehicles.addVehicle(student, "GAT 100", "Kia", "Rio", "Red");
    permits.requestPermit(student, vehicles.getLastId(), "Semester", zoneId, true);
    permits.approve(admin, permits.getLastId());

    int freeBefore = db.findZone(zoneId)->getFreeSpaces();
    gate.checkAccess(officer, "GAT 100", "G1", true);
    check(startsWith(gate.getMessage(), "ALLOW"), "AT-FR5-01 valid permit is allowed");
    check(db.findZone(zoneId)->getFreeSpaces() == freeBefore - 1, "AT-FR6-01 free spaces go down on entry");

    gate.checkAccess(officer, "GAT 100", "G1", false);
    check(db.findZone(zoneId)->getFreeSpaces() == freeBefore, "AT-FR6-02 free spaces go up on exit");

    gate.checkAccess(officer, "XYZ 999", "G1", true);
    int deniedLog = gate.getLastId();
    check(startsWith(gate.getMessage(), "DENY"), "AT-FR5-02 unregistered car is denied");
    gate.checkAccess(officer, "XYZ 999", "G1", false);
    check(startsWith(gate.getMessage(), "ALLOW"), "AT-FR5-03 exit always allowed");
    check(!gate.overrideDecision(officer, deniedLog, ""), "AT-FR5-04 override needs a reason");
    check(gate.overrideDecision(officer, deniedLog, "Ambulance"), "AT-FR5-05 override with reason is saved");

    db.findZone(zoneId)->setFreeSpaces(0);
    gate.checkAccess(officer, "GAT 100", "G1", true);
    check(gate.getMessage().find("full") != string::npos, "AT-FR5-06 full zone denies (BR6)");

    check(!gate.correctFreeSpaces(officer, zoneId, -1), "AT-FR6-03 negative free spaces refused");
    check(!gate.correctFreeSpaces(officer, zoneId, 9999), "AT-FR6-04 more than capacity refused");
    check(gate.correctFreeSpaces(officer, zoneId, 10), "AT-FR6-05 correct value accepted");
}

// ===================== FR7 =====================
void testVisitors() {
    cout << "\nFR7 - Visitor passes\n";
    Database db("");
    db.loadDemoData();
    VisitorController visitors(&db);
    User* staff = db.findUserByEmail("staff1@uni.edu");
    User* student = db.findUserByEmail("student1@uni.edu");
    User* admin = db.findUserByEmail("parking@uni.edu");
    int t = Clock::today();

    check(!visitors.requestPass(student, "Ali", "VIS 1", "0100", t, t), "AT-FR7-01 students can't host visitors");
    check(!visitors.requestPass(staff, "Ali", "VIS 1", "0100", t, t + 3), "AT-FR7-02 4 days refused (BR7)");

    bool ok = visitors.requestPass(staff, "Ali", "VIS 1", "0100", t, t + 2);
    int id = visitors.getLastId();
    check(ok, "AT-FR7-03 3-day pass accepted");
    visitors.requestPass(staff, "Sara", "VIS 2", "0101", t, t);
    visitors.requestPass(staff, "Omar", "VIS 3", "0102", t, t);
    check(!visitors.requestPass(staff, "Mona", "VIS 4", "0103", t, t), "AT-FR7-04 4th pass in a day refused (BR8)");
    check(visitors.decidePass(admin, id, true) && db.findVisitorPass(id)->isValidToday(), "AT-FR7-05 approved pass is valid");
}

// ===================== FR8 + FR9 =====================
void testFines() {
    cout << "\nFR8/FR9 - Violations, fines and appeals\n";
    Database db("");
    db.loadDemoData();
    SimulatedPayment payment;
    VehicleController vehicles(&db);
    PermitController permits(&db, &payment);
    FineController fines(&db, &payment);
    User* student = db.findUserByEmail("student1@uni.edu");
    User* admin = db.findUserByEmail("parking@uni.edu");
    User* officer = db.findUserByEmail("officer@uni.edu");
    User* finance = db.findUserByEmail("finance@uni.edu");
    int zoneId = db.findZoneByName("Zone B")->getId();

    vehicles.addVehicle(student, "FIN 100", "Kia", "Rio", "Red");
    permits.requestPermit(student, vehicles.getLastId(), "Semester", zoneId, true);
    int permitId = permits.getLastId();
    permits.approve(admin, permitId);

    bool ok = fines.recordViolation(officer, "XYZ 555", 0, "Gate 2", "");
    check(ok && db.findViolation(fines.getLastId())->isUnregistered(), "AT-FR8-01 unregistered car saved");
    check(!fines.recordViolation(student, "FIN 100", 1, "Zone A", ""), "AT-FR8-02 only officers record");

    fines.recordViolation(officer, "FIN 100", 1, "Zone A", "");          // Wrong Zone
    check(db.findFine(1) != NULL && db.findFine(1)->getAmount() == 100, "AT-FR8-03 fine has the fixed amount (BR9)");

    fines.recordViolation(officer, "FIN 100", 3, "Gate 1", "");          // Blocking
    check(db.findPermit(permitId)->getStatus() == "Active", "AT-FR9-01 2 unpaid fines: permit still active");
    fines.recordViolation(officer, "FIN 100", 2, "Zone B", "");          // Expired Permit
    check(db.findPermit(permitId)->getStatus() == "Suspended", "AT-FR9-02 3 unpaid fines suspend the permit (BR11)");

    check(fines.payFine(student, 1), "AT-FR9-03 student pays a fine");
    check(db.findPermit(permitId)->getStatus() == "Active", "AT-FR9-04 below 3 fines: permit active again");

    ok = fines.submitAppeal(student, 2, "I was not there");
    int appealId = fines.getLastId();
    check(ok && db.findFine(2)->getStatus() == "Under Appeal", "AT-FR9-05 appeal makes the fine Under Appeal");
    check(!fines.payFine(student, 2), "AT-FR9-06 fine under appeal can't be paid");
    fines.decideAppeal(admin, appealId, true, "Camera shows another car");
    check(db.findFine(2)->getStatus() == "Cancelled", "AT-FR9-07 accepted appeal cancels the fine");

    check(fines.recordCashPayment(finance, 3, "RC-77"), "AT-FR9-08 finance records a cash payment");

    fines.recordViolation(officer, "FIN 100", 1, "Zone A", "");
    int lastFine = db.fines.size();
    Clock::moveForward(8 * 24 * 3600);
    check(!fines.submitAppeal(student, lastFine, "late"), "AT-FR9-09 appeal after 7 days refused (BR10)");

    fines.recordViolation(officer, "FIN 100", 4, "Zone B", "");          // Disabled Space (severe)
    check(db.findPermit(permitId)->getStatus() == "Suspended", "AT-FR9-10 severe violation suspends at once (BR12)");
    fines.payFine(student, db.fines.size());
    check(db.findPermit(permitId)->getStatus() == "Suspended", "AT-FR9-11 severe suspension stays after paying");
}

// ===================== FR10 =====================
void testAdmin() {
    cout << "\nFR10 - Settings and reports\n";
    Database db("");
    db.loadDemoData();
    AdminController admin(&db);
    User* pa = db.findUserByEmail("parking@uni.edu");
    User* student = db.findUserByEmail("student1@uni.edu");
    User* management = db.findUserByEmail("management@uni.edu");
    Zone* zoneB = db.findZoneByName("Zone B");
    int zoneId = zoneB->getId();

    zoneB->carEntered();
    zoneB->carEntered();
    check(!admin.changeCapacity(pa, zoneId, 1), "AT-FR10-01 capacity can't be less than cars inside");
    check(admin.changeCapacity(pa, zoneId, 60), "AT-FR10-02 capacity changed");
    check(!admin.setFine(student, 0, 300, false), "AT-FR10-03 student can't change settings");
    check(admin.setFine(pa, 0, 300, false) && db.fineRules[0].amount == 300, "AT-FR10-04 fine amount changed");

    int today = Clock::today();
    check(admin.makeReport(management, today - 30, today), "AT-FR10-05 management sees reports");
    check(!admin.makeReport(student, today - 30, today), "AT-FR10-06 student can't see reports");
    check(db.auditLog.size() > 0, "AT-FR10-07 changes are saved in the audit log");
}


// ===================== extra tests for the fixes =====================
void testExtra() {
    cout << "\nExtra - edge cases\n";
    Database db("");
    db.loadDemoData();
    SimulatedPayment payment;
    VehicleController vehicles(&db);
    PermitController permits(&db, &payment);
    GateController gate(&db);
    FineController fines(&db, &payment);
    VisitorController visitors(&db);
    User* student = db.findUserByEmail("student1@uni.edu");
    User* staff = db.findUserByEmail("staff1@uni.edu");
    User* admin = db.findUserByEmail("parking@uni.edu");
    User* officer = db.findUserByEmail("officer@uni.edu");
    int zoneId = db.findZoneByName("Zone B")->getId();

    // permit type
    vehicles.addVehicle(student, "EXT 100", "Kia", "Rio", "Red");
    int car = vehicles.getLastId();
    check(!permits.requestPermit(student, car, "Weekly", zoneId, true), "EX-01 wrong permit type refused");
    permits.requestPermit(student, car, "Semester", zoneId, true);
    int permitId = permits.getLastId();
    permits.approve(admin, permitId);

    // double entry / double exit
    int free0 = db.findZone(zoneId)->getFreeSpaces();
    gate.checkAccess(officer, "EXT 100", "G1", true);
    gate.checkAccess(officer, "EXT 100", "G1", true);
    check(gate.getMessage().find("already inside") != string::npos, "EX-02 second entry is refused");
    check(db.findZone(zoneId)->getFreeSpaces() == free0 - 1, "EX-03 second entry takes no space");
    gate.checkAccess(officer, "EXT 100", "G1", false);
    gate.checkAccess(officer, "EXT 100", "G1", false);
    check(db.findZone(zoneId)->getFreeSpaces() == free0, "EX-04 second exit frees no space");

    // exception in a full zone, then exit
    db.findZone(zoneId)->setFreeSpaces(0);
    gate.checkAccess(officer, "EXT 100", "G1", true);
    int logId = gate.getLastId();
    check(gate.getMessage().find("full") != string::npos, "EX-05 full zone denies");
    gate.overrideDecision(officer, logId, "Director car");
    gate.checkAccess(officer, "EXT 100", "G1", false);
    check(db.findZone(zoneId)->getFreeSpaces() == 0, "EX-06 exit after exception in full zone frees no space");
    db.findZone(zoneId)->setFreeSpaces(free0);

    // accepted appeal of a severe violation lifts the suspension
    fines.recordViolation(officer, "EXT 100", 4, "Zone B", "");
    int severeFine = db.fines.size();
    check(db.findPermit(permitId)->getStatus() == "Suspended", "EX-07 severe violation suspends the permit");
    fines.submitAppeal(student, severeFine, "I have a disabled card");
    fines.decideAppeal(admin, fines.getLastId(), true, "Card checked");
    check(db.findPermit(permitId)->getStatus() == "Active", "EX-08 accepted severe appeal gives the permit back");

    // renamed visitor zone
    db.findZoneByName("Zone V")->getId();
    for (int i = 0; i < (int)db.zones.size(); i++)
        if (db.zones[i].getAllowedType() == "Visitor") {
            Zone z(db.zones[i].getId(), "Visitors", db.zones[i].getCapacity(), "Visitor");
            db.zones[i] = z;
        }
    int t = Clock::today();
    check(visitors.requestPass(staff, "Ali", "VIS 9", "0100", t, t), "EX-09 visitor pass works after the zone is renamed");

    // text cleaning
    check(Controller::clean("a,b\nc\r") == "a b c", "EX-10 commas and line breaks removed");
    check(User::hashPassword("pass123") == User::hashPassword("pass123") && User::hashPassword("a") != User::hashPassword("b"),
          "EX-11 password hash is stable");
    string r1 = payment.pay(10), r2 = payment.pay(10);
    check(r1 != r2, "EX-12 receipt numbers are different");
}

// ===================== saving to files =====================
void testSaveAndLoad() {
    cout << "\nData persistence\n";
    system("mkdir test_data");
    Database* db = new Database("test_data");
    db->loadDemoData();
    VehicleController vehicles(db);
    SimulatedPayment payment;
    PermitController permits(db, &payment);
    User* student = db->findUserByEmail("student1@uni.edu");
    vehicles.addVehicle(student, "SAV 100", "Kia", "Rio", "Red");     // every action saves the files
    permits.requestPermit(student, vehicles.getLastId(), "Semester", 2, true);
    permits.approve(db->findUserByEmail("parking@uni.edu"), permits.getLastId());
    delete db;

    Database db2("test_data");           // like starting the program again
    check(db2.load(), "files are loaded");
    check(db2.findVehicleByPlate("SAV 100") != NULL, "saved vehicle is still there after restart");
    User* u = db2.findUserByEmail("finance@uni.edu");
    check(u != NULL && u->getRole() == "Finance Staff", "users come back with the right class");
    check(u != NULL && u->checkPassword("pass123"), "saved password still works");
    check(db2.findPermit(1) != NULL && db2.findPermit(1)->getStatus() == "Active", "approved permit is still Active");
    check(db2.notifications.size() > 0, "notifications are loaded");
    system("rm -rf test_data");
}

int main() {
    srand(1);
    testLogin();
    testVehicles();
    testPermits();
    testGate();
    testVisitors();
    testFines();
    testAdmin();
    testExtra();
    testSaveAndLoad();
    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return 0;
}
