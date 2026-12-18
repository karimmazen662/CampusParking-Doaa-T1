#ifndef CONSOLEVIEW_H
#define CONSOLEVIEW_H

#include "../controllers/Controllers.h"

// The View: it only reads from the keyboard and prints.
// All the rules are in the controllers (MVC).
class ConsoleView {
private:
    Database* db;
    // Composition: the view owns its controllers
    AuthController auth;
    VehicleController vehicles;
    PermitController permits;
    GateController gate;
    VisitorController visitors;
    FineController fines;
    AdminController admin;
    User* user;               // the logged-in user

    // input helpers
    string readText(string prompt);
    int readNumber(string prompt);          // -1 if not a number
    double readMoney(string prompt);        // -1 if not a number
    bool readYes(string prompt);
    int readDate(string prompt);            // -1 if wrong
    void printResult(bool ok, string message);

    void login();
    void showDashboard();
    void doAction(int choice);

    // shared
    void showAvailability();
    void showNotifications();
    // Student / Faculty-Staff
    void myVehicles();
    void requestPermit();
    void myPermits();
    void myFines();
    void requestVisitorPass();
    void myVisitorPasses();
    // Parking Administrator
    void reviewPermits();
    void reviewVisitorPasses();
    void reviewAppeals();
    void manageZones();
    void manageFeesAndFines();
    void showReport();
    void showAuditLog();
    // Security Officer
    void gateCheck();
    void recordViolation();
    void correctFreeSpaces();
    // Finance Staff
    void viewAllFines();
    void recordCashPayment();
    // System Administrator
    void createAccount();
    void listAccounts();
    void deactivateAccount();

public:
    ConsoleView(Database* db, PaymentMethod* payment);
    void run();
};

#endif
