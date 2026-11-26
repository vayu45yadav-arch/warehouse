#include "warehouse.h"

using namespace std;

void Warehouse::createDispatch() {
    Dispatch dispatch;
    dispatch.id = readNumber<int>("Dispatch order ID: ", 1);
    if (dispatchIds.count(dispatch.id)) throw runtime_error("Duplicate dispatch ID.");
    dispatch.destination = readText("Destination: ");
    dispatch.createdDate = readText("Created date (YYYY-MM-DD): ");
    if (!validDate(dispatch.createdDate)) throw runtime_error("Invalid date.");
    int types = readNumber<int>("Number of item types: ", 1);
    for (int i = 0; i < types; ++i) {
        int itemId = readNumber<int>("Item ID: ", 1);
        Item* item = findItem(itemId);
        if (!item) throw runtime_error("Unknown item ID.");
        if (dispatch.requested.count(itemId)) throw runtime_error("Duplicate item in dispatch.");
        int quantity = readNumber<int>("Requested quantity: ", 1);
        if (item->available() < quantity) throw runtime_error("Insufficient available quantity.");
        dispatch.requested[itemId] = quantity;
    }
    for (const auto& pair : dispatch.requested)
        findItem(pair.first)->reserved += pair.second;
    dispatches.push_back(dispatch);
    dispatchIds.insert(dispatch.id);
    pendingOrders.push(dispatch.id);
    ++transactionCount;
    log("Created dispatch " + to_string(dispatch.id));
    cout << "Dispatch created; stock reserved.\n";
}

void Warehouse::pickDispatch() {
    int id = readNumber<int>("Dispatch order ID: ", 1);
    Dispatch* dispatch = findDispatch(id);
    if (!dispatch) throw runtime_error("Dispatch not found.");
    if (dispatch->status != "PENDING") throw runtime_error("Only PENDING dispatches can be picked.");
    cout << "\nPICKING LIST\n";
    for (const auto& pair : dispatch->requested) {
        cout << "Item " << pair.first << " | Requested " << pair.second << '\n';
        int picked = readNumber<int>("Picked quantity: ", 0);
        if (picked > pair.second) throw runtime_error("Picked quantity exceeds requested quantity.");
        dispatch->picked[pair.first] = picked;
    }
    dispatch->status = "PICKED";
    ++transactionCount;
    log("Picked dispatch " + to_string(id));
    cout << "Picking confirmed.\n";
}

void Warehouse::dispatchOrder() {
    int id = readNumber<int>("Dispatch order ID: ", 1);
    Dispatch* dispatch = findDispatch(id);
    if (!dispatch) throw runtime_error("Dispatch not found.");
    if (dispatch->status != "PICKED") throw runtime_error("Only PICKED dispatches can be dispatched.");
    for (const auto& pair : dispatch->requested) {
        Item* item = findItem(pair.first);
        int picked = dispatch->picked[pair.first];
        if (item->reserved < pair.second) throw runtime_error("Invalid reserved balance.");
        item->reserved -= pair.second;
        if (picked > item->onHand) throw runtime_error("Insufficient on-hand stock.");
        item->onHand -= picked;
        StockMovement movement{nextMovementId(), pair.first, 0, 0, picked,
                               "DISPATCH", "Dispatch " + to_string(id), dispatch->createdDate};
        movements.push_back(movement);
        movementIds.insert(movement.id);
    }
    dispatch->status = "DISPATCHED";
    ++transactionCount;
    log("Dispatched order " + to_string(id));
    cout << "Order dispatched.\n";
}

void Warehouse::cancelDispatch() {
    int id = readNumber<int>("Dispatch order ID: ", 1);
    Dispatch* dispatch = findDispatch(id);
    if (!dispatch) throw runtime_error("Dispatch not found.");
    if (dispatch->status != "PENDING") throw runtime_error("Only PENDING dispatches can be cancelled.");
    for (const auto& pair : dispatch->requested) {
        Item* item = findItem(pair.first);
        item->reserved -= pair.second;
    }
    dispatch->status = "CANCELLED";
    ++transactionCount;
    log("Cancelled dispatch " + to_string(id));
    cout << "Dispatch cancelled and reservations released.\n";
}
