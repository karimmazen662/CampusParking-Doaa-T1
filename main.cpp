// Campus Parking Management System - Phase 3 prototype
//
// Compile:  g++ main.cpp models/*.cpp data/*.cpp controllers/*.cpp views/*.cpp -o parking
// Run:      ./parking
//
// Demo accounts (password: pass123):
//   student1@uni.edu, staff1@uni.edu, parking@uni.edu, officer@uni.edu,
//   finance@uni.edu, sysadmin@uni.edu, management@uni.edu

#include "data/Database.h"
#include "views/ConsoleView.h"
#include <cstdlib>
#include <ctime>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

int main() {
    srand(time(0));

    // make the folder of the CSV files (nothing happens if it is already there)
#ifdef _WIN32
    _mkdir("data_files");
#else
    mkdir("data_files", 0777);
#endif

    Database db("data_files");
    if (!db.load()) {          // first run: no saved files yet
        db.loadDemoData();
        db.save();
    }

    SimulatedPayment payment;
    ConsoleView view(&db, &payment);
    view.run();
    return 0;
}
