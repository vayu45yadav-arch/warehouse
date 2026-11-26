#include "warehouse.h"

using namespace std;

static void showMenu() {
    cout << "\n===== WAREHOUSE INVENTORY & GOODS DISPATCH SYSTEM =====\n"
         << " 1. Register item                 2. Update item\n"
         << " 3. Add storage location          4. Update location\n"
         << " 5. Goods receipt / put-away      6. Transfer stock\n"
         << " 7. Adjust stock                  8. Create dispatch order\n"
         << " 9. Generate / confirm pick       10. Dispatch picked order\n"
         << "11. Cancel pending dispatch       12. Display items\n"
         << "13. Display locations             14. Display receipts\n"
         << "15. Display movements             16. Display dispatches\n"
         << "17. Stock ledger                  18. Low-stock report\n"
         << "19. Damaged-stock report          20. Location utilization\n"
         << "21. Pending picks report          22. Dispatch status report\n"
         << "23. Search item                   24. Sort items\n"
         << "25. Recursive available total     26. Filter dispatches by status\n"
         << "27. Pending order queue           28. Movement history\n"
         << "29. Save text and binary          30. Load text\n"
         << "31. Load binary                   32. Transaction count\n"
         << " 0. Exit\n";
}

int main() {
    Warehouse warehouse;
    try {
        warehouse.loadText();
    } catch (const exception& e) {
        cout << "Startup load warning: " << e.what() << '\n';
    }

    int choice;
    do {
        showMenu();
        choice = readNumber<int>("Enter choice: ", 0);
        try {
            switch (choice) {
                case 1: warehouse.addItem(); break;
                case 2: warehouse.updateItem(); break;
                case 3: warehouse.addLocation(); break;
                case 4: warehouse.updateLocation(); break;
                case 5: warehouse.receiveGoods(); break;
                case 6: warehouse.transferStock(); break;
                case 7: warehouse.adjustStock(); break;
                case 8: warehouse.createDispatch(); break;
                case 9: warehouse.pickDispatch(); break;
                case 10: warehouse.dispatchOrder(); break;
                case 11: warehouse.cancelDispatch(); break;
                case 12: warehouse.showItems(); break;
                case 13: warehouse.showLocations(); break;
                case 14: warehouse.showReceipts(); break;
                case 15: warehouse.showMovements(); break;
                case 16: warehouse.showDispatches(); break;
                case 17: warehouse.stockLedgerReport(); break;
                case 18: warehouse.lowStockReport(); break;
                case 19: warehouse.damagedReport(); break;
                case 20: warehouse.locationUtilization(); break;
                case 21: warehouse.pendingPicksReport(); break;
                case 22: warehouse.dispatchStatusReport(); break;
                case 23: warehouse.searchItem(); break;
                case 24: warehouse.sortItems(); break;
                case 25: warehouse.recursiveStockTotal(); break;
                case 26: warehouse.filterDispatches(); break;
                case 27: warehouse.processPendingQueue(); break;
                case 28: warehouse.movementReport(); break;
                case 29: warehouse.saveAll(); break;
                case 30: warehouse.loadText(); break;
                case 31: warehouse.loadBinary(); break;
                case 32: cout << "Completed stock transactions: "
                              << Warehouse::getTransactionCount() << '\n'; break;
                case 0:
                    try { warehouse.saveAll(); }
                    catch (const exception& e) { cout << "Auto-save failed: " << e.what() << '\n'; }
                    cout << "Exiting application.\n";
                    break;
                default: cout << "Invalid menu selection.\n";
            }
        } catch (const exception& e) {
            cout << "Error: " << e.what() << '\n';
        }
    } while (choice != 0);
    return 0;
}
