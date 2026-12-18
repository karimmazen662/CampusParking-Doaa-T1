#include "Controllers.h"

// ===================== FR2: vehicles =====================
bool VehicleController::hasOpenPermit(int vehicleId) {
    for (int i = 0; i < (int)db->permits.size(); i++)
        if (db->permits[i].getVehicleId() == vehicleId && db->permits[i].isOpen())
            return true;
    return false;
}

vector<Vehicle> VehicleController::getMyVehicles(User* user) {
    vector<Vehicle> list;
    for (int i = 0; i < (int)db->vehicles.size(); i++)
        if (db->vehicles[i].getOwnerId() == user->getId())
            list.push_back(db->vehicles[i]);
    return list;
}

bool VehicleController::addVehicle(User* user, string plate, string make, string model, string color) {
    if (user->getZoneType() == "")                  // only students and faculty/staff have vehicles
        return failure("Access denied");
    plate = cleanPlate(plate);
    make = clean(make);
    model = clean(model);
    color = clean(color);

    if (plate == "" || make == "" || model == "" || color == "")
        return failure("All fields are required (plate, make, model, color)");
    if (db->findVehicleByPlate(plate) != NULL)
        return failure("Plate number already registered");
    if (getMyVehicles(user).size() >= 2)            // BR1
        return failure("Vehicle limit reached (maximum 2 vehicles)");

    int id = db->nextVehicleId();
    db->vehicles.push_back(Vehicle(id, user->getId(), plate, make, model, color));
    db->save();
    return success("Vehicle " + plate + " registered", id);
}

bool VehicleController::editVehicle(User* user, int vehicleId, string plate, string make, string model, string color) {
    Vehicle* vehicle = db->findVehicle(vehicleId);
    if (vehicle == NULL || vehicle->getOwnerId() != user->getId())
        return failure("Vehicle not found");
    plate = cleanPlate(plate);
    make = clean(make);
    model = clean(model);
    color = clean(color);
    if (plate == "" || make == "" || model == "" || color == "")
        return failure("All fields are required (plate, make, model, color)");

    Vehicle* other = db->findVehicleByPlate(plate);
    if (other != NULL && other->getId() != vehicleId)
        return failure("Plate number already registered");
    if (plate != vehicle->getPlate() && hasOpenPermit(vehicleId))
        return failure("You can't change the plate of a vehicle that has a permit");

    vehicle->setDetails(plate, make, model, color);
    db->save();
    return success("Vehicle updated", vehicleId);
}

bool VehicleController::removeVehicle(User* user, int vehicleId) {
    Vehicle* vehicle = db->findVehicle(vehicleId);
    if (vehicle == NULL || vehicle->getOwnerId() != user->getId())
        return failure("Vehicle not found");
    if (hasOpenPermit(vehicleId))
        return failure("You can't remove a vehicle that has an active permit");

    for (int i = 0; i < (int)db->vehicles.size(); i++) {
        if (db->vehicles[i].getId() == vehicleId) {
            db->vehicles.erase(db->vehicles.begin() + i);
            break;
        }
    }
    db->save();
    return success("Vehicle removed");
}
