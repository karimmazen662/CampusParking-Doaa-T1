# Campus Parking Management System - Phase 3

Team T1 - Software Engineering

## Compile and run
```
g++ main.cpp models/*.cpp data/*.cpp controllers/*.cpp views/*.cpp -o parking
./parking
```

## Run the tests
```
g++ tests/tests.cpp models/*.cpp data/*.cpp controllers/*.cpp -o run_tests
./run_tests
```

## Demo accounts (password: pass123)
student1@uni.edu, staff1@uni.edu, parking@uni.edu, officer@uni.edu,
finance@uni.edu, sysadmin@uni.edu, management@uni.edu

## Folders (MVC)
- models: the classes (User and its sub-classes, Vehicle, Zone, Permit, Fine, ...)
- controllers: the business rules (FR1 - FR10)
- views: the console screens
- data: saving and loading the CSV files (data_files folder)
- tests: unit tests for the acceptance tests
- docs: class diagram, automated tests and manual tests (PDF)
