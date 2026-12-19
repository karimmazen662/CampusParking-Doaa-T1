# Campus Parking Management System - Phase 3

Team T1 - Software Engineering (Prof. Dr. Lamia Abo Zaid, Dr. Doaa Ghalb)

A console prototype in C++ that manages campus parking: vehicles, permits, gate control,
visitor passes, violations, fines, appeals, settings and reports. It follows the MVC structure
and saves all data in CSV files.

## Requirements
- A C++11 compiler (g++ or MinGW). Tested with g++ on Linux.
- No other libraries.

## Compile and run
```
g++ main.cpp models/*.cpp data/*.cpp controllers/*.cpp views/*.cpp -o parking
./parking
```
On Windows the second line is `parking.exe`.

The first run creates the `data_files` folder with the demo data. After that the program
loads the saved files. To start again from fresh demo data, delete the `data_files` folder.

## Run the tests
```
g++ tests/tests.cpp models/*.cpp data/*.cpp controllers/*.cpp -o run_tests
./run_tests
```
76 automated tests: the acceptance tests of FR1 - FR10, extra edge cases and data saving/loading.
The tests use their own in-memory data (and a temporary `test_data` folder), so they never
change `data_files`.

## Demo accounts (password: pass123)
| Email | Role |
|---|---|
| student1@uni.edu, student2@uni.edu | Student |
| staff1@uni.edu | Faculty/Staff |
| parking@uni.edu | Parking Administrator |
| officer@uni.edu | Security Officer |
| finance@uni.edu | Finance Staff |
| sysadmin@uni.edu | System Administrator |
| management@uni.edu | University Management |

## Folders (MVC)
- `models/` - the classes: User and its sub-classes, Vehicle, Zone, Permit, Fine, Clock, ...
- `controllers/` - the business rules (FR1 - FR10, BR1 - BR12)
- `views/` - the console screens (`ConsoleView`)
- `data/` - `Database`: keeps the data in memory and saves/loads the CSV files
- `tests/` - unit tests
- `docs/` - the three phase reports (PDF):
  - `Phase1_Requirements.pdf` - requirements and specification
  - `Phase2_Analysis_Modeling.pdf` - use cases, acceptance tests, UML diagrams
  - `Phase3_Design_Implementation_Testing.pdf` - refined class diagram, automated tests and manual tests

## Notes
- Payments are simulated (BR4): no real money is used.
- Passwords are saved as a hash, never as plain text. The hash is the same on every system,
  but files made by an older version must be deleted (delete `data_files`).
- If a data file is damaged, the program starts again from the demo data.
- Commas and line breaks are removed from the text the user types, because the CSV files use
  `,` and one line per record.

## Team
Ahmed Waleed, Aly Tamer Hanafy, Karim Mazen Samir, Mariam Mohamed Mortada, Mona Ahmed Abdelsamad
