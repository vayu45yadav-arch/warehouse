#include "warehouse.h"

using namespace std;

void Warehouse::receiveGoods()
{
    Receipt receipt;

    receipt.id = readNumber<int>("Receipt number: ", 1);
    if (receiptIds.count(receipt.id))
        throw runtime_error("Duplicate receipt number.");
    receipt.itemId = readNumber<int>("Item ID: ", 1);
    Item *item = findItem(receipt.itemId);
    if (!item)
        throw runtime_error("Item not found.");
    receipt.quantity = readNumber<int>("Received quantity: ", 1);
    receipt.rejected = readNumber<int>("Rejected/damaged quantity: ", 0);
    if (receipt.rejected > receipt.quantity)
        throw runtime_error("Rejected quantity exceeds received quantity.");
    receipt.supplier = readText("Supplier: ");
    receipt.batch = readText("Batch/lot: ");
    while (true)
    {
        receipt.receivedDate = readText("Received date (YYYY-MM-DD): ");
        if (validDate(receipt.receivedDate))
            break;
        cout << "Invalid calendar date.\n";
    }
    receipt.inspectionStatus = readText("Inspection status (ACCEPTED/PARTIAL/REJECTED): ");
    if (receipt.inspectionStatus != "ACCEPTED" && receipt.inspectionStatus != "PARTIAL" &&
        receipt.inspectionStatus != "REJECTED")
        throw runtime_error("Invalid inspection status.");
    int accepted = receipt.quantity - receipt.rejected;
    if (accepted > 0)
    {
        receipt.locationId = readNumber<int>("Put-away location ID: ", 1);
        Location *location = findLocation(receipt.locationId);
        if (!location)
            throw runtime_error("Storage location not found.");
        if (location->quantity + accepted > location->capacity)
            throw runtime_error("Location capacity exceeded.");
        location->quantity += accepted;
        setLocationStock(receipt.itemId, receipt.locationId, locationStock(receipt.itemId, receipt.locationId) + accepted);
        item->onHand += accepted;
    }
    item->damaged += receipt.rejected;
    item->batch = receipt.batch;
    receipts.push_back(receipt);
    receiptIds.insert(receipt.id);
    StockMovement movement{nextMovementId(), receipt.itemId, 0, receipt.locationId,
                           accepted, "RECEIPT", "Goods receipt " + to_string(receipt.id), receipt.receivedDate};
    movements.push_back(movement);
    movementIds.insert(movement.id);
    ++transactionCount;
    log("Goods receipt " + to_string(receipt.id));
    cout << "Receipt and put-away recorded.\n";
}

void Warehouse::transferStock()
{
    int itemId = readNumber<int>("Item ID: ", 1);
    Item *item = findItem(itemId);
    if (!item)
        throw runtime_error("Item not found.");
    int fromId = readNumber<int>("From location ID: ", 1);
    int toId = readNumber<int>("To location ID: ", 1);
    Location *from = findLocation(fromId);
    Location *to = findLocation(toId);
    if (!from || !to)
        throw runtime_error("Location not found.");
    if (fromId == toId)
        throw runtime_error("Source and destination locations must differ.");
    int quantity = readNumber<int>("Transfer quantity: ", 1);
    if (locationStock(itemId, fromId) < quantity)
        throw runtime_error("Insufficient stock at source location.");
    if (item->available() < quantity)
        throw runtime_error("Insufficient available item stock.");
    if (to->quantity + quantity > to->capacity)
        throw runtime_error("Destination capacity exceeded.");
    setLocationStock(itemId, fromId, locationStock(itemId, fromId) - quantity);
    setLocationStock(itemId, toId, locationStock(itemId, toId) + quantity);
    from->quantity -= quantity;
    to->quantity += quantity;
    StockMovement movement{nextMovementId(), itemId, fromId, toId, quantity,
                           "TRANSFER", "Location transfer", "2026-01-01"};
    movements.push_back(movement);
    movementIds.insert(movement.id);
    ++transactionCount;
    log("Transfer item " + to_string(itemId) + " quantity " + to_string(quantity));
    cout << "Stock transferred.\n";
}

void Warehouse::adjustStock()
{
    int itemId = readNumber<int>("Item ID: ", 1);
    Item *item = findItem(itemId);
    if (!item)
        throw runtime_error("Item not found.");
    int locationId = readNumber<int>("Location ID: ", 1);
    Location *location = findLocation(locationId);
    if (!location)
        throw runtime_error("Location not found.");
    int quantity = readNumber<int>("Quantity to remove: ", 1);
    if (locationStock(itemId, locationId) < quantity || item->available() < quantity)
        throw runtime_error("Adjustment exceeds available stock.");
    string reason = readText("Adjustment reason: ");
    setLocationStock(itemId, locationId, locationStock(itemId, locationId) - quantity);
    location->quantity -= quantity;
    item->onHand -= quantity;
    StockMovement movement{nextMovementId(), itemId, locationId, 0, quantity,
                           "ADJUSTMENT", reason, "2026-01-01"};
    movements.push_back(movement);
    movementIds.insert(movement.id);
    ++transactionCount;
    log("Adjusted item " + to_string(itemId) + ": " + reason);
    cout << "Stock adjusted.\n";
}
