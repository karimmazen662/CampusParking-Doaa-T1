#include "Controllers.h"
#include "../models/Clock.h"

// ===================== FR3: request a permit =====================
vector<Zone> PermitController::getAllowedZones(User* user) {
    vector<Zone> list;
    for (int i = 0; i < (int)db->zones.size(); i++)
        if (user->getZoneType() != "" && db->zones[i].getAllowedType() == user->getZoneType())    // BR2
            list.push_back(db->zones[i]);
    return list;
}

bool PermitController::requestPermit(User* user, int vehicleId, string type, int zoneId, bool paymentConfirmed) {
    if (user->getZoneType() == "")
        return failure("Access denied");

    if (type != "Semester" && type != "Annual")
        return failure("Permit type must be Semester or Annual");

    Vehicle* vehicle = db->findVehicle(vehicleId);
    if (vehicle == NULL || vehicle->getOwnerId() != user->getId())
        return failure("Please choose one of your vehicles");

    for (int i = 0; i < (int)db->permits.size(); i++)            // BR3
        if (db->permits[i].getVehicleId() == vehicleId && db->permits[i].isOpen())
            return failure("This vehicle already has an active or pending permit");

    Zone* zone = db->findZone(zoneId);
    if (zone == NULL || zone->getAllowedType() != user->getZoneType())
        return failure("You can't park in this zone");

    ZoneFee* zoneFee = db->findFee(zoneId);
    if (zoneFee == NULL)
        return failure("No fee is set for this zone");
    double fee = zoneFee->annualFee;
    if (type == "Semester") fee = zoneFee->semesterFee;

    // FR3: the request goes to the admin only after the fee is paid.
    if (!paymentConfirmed)
        return failure("Payment cancelled. The request was not sent.");
    string receipt = payment->pay(fee);       // polymorphism: works with any PaymentMethod
    if (receipt == "")
        return failure("Payment failed. The request was not sent.");

    int paymentId = db->payments.size() + 1;
    db->payments.push_back(Payment(paymentId, fee, "Permit Fee", receipt, 0));
    int permitId = db->permits.size() + 1;
    Permit permit(permitId, user->getId(), vehicleId, vehicle->getPlate(), type, zoneId, fee, paymentId);
    db->permits.push_back(permit);
    db->save();

    return success("Request " + permit.getRequestNumber() + " sent. Fee " + money(fee) +
                   " paid. Status: Pending Approval", permitId);
}

// ===================== FR4: approve or reject =====================
bool PermitController::approve(User* admin, int permitId) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    Permit* permit = db->findPermit(permitId);
    if (permit == NULL || permit->getStatus() != "Pending Approval")
        return failure("No pending request with this number");

    permit->approve();
    db->notify(to_string(permit->getOwnerId()), "Your permit " + permit->getRequestNumber() +
               " was approved. QR: " + permit->getQrCode() + ", valid until " +
               Clock::dateText(permit->getExpiryDate()));
    db->addAudit(admin->getId(), "Approve Permit", permit->getRequestNumber());
    db->save();
    return success("Permit " + permit->getRequestNumber() + " approved. QR code: " + permit->getQrCode(), permitId);
}

bool PermitController::reject(User* admin, int permitId, string reason) {
    if (admin->getRole() != "Parking Administrator")
        return failure("Access denied");
    reason = clean(reason);
    if (reason == "")
        return failure("You must write a reason for the rejection");
    Permit* permit = db->findPermit(permitId);
    if (permit == NULL || permit->getStatus() != "Pending Approval")
        return failure("No pending request with this number");

    permit->reject(reason);
    Payment* pay = db->findPayment(permit->getPaymentId());
    if (pay != NULL) pay->setRefundPending(true);                 // BR5
    db->notify(to_string(permit->getOwnerId()), "Your permit " + permit->getRequestNumber() +
               " was rejected: " + reason + ". Your fee will be refunded.");
    db->addAudit(admin->getId(), "Reject Permit", permit->getRequestNumber() + ": " + reason);
    db->save();
    return success("Request " + permit->getRequestNumber() + " rejected. Fee marked for refund.", permitId);
}

void PermitController::checkExpiredPermits() {
    for (int i = 0; i < (int)db->permits.size(); i++)
        db->permits[i].checkExpiry();
}
