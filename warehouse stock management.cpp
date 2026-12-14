#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>

struct Product {
    int id;
    char name[50];
    int quantity;
    float price;
    int reorderLevel;
    Product* left;
    Product* right;
};

struct Transaction {
    int productId;
    char action[16];
    char productName[50];
    int quantity;
    Transaction* next;
};

Transaction* historyHead = NULL;

void logTransaction(int productId, const char* action, const char* productName, int quantity) {
    Transaction* newNode = (Transaction*)malloc(sizeof(Transaction));
    if (!newNode) {
        printf("Memory allocation failed for transaction log.\n");
        return;
    }
    newNode->productId = productId;
    strcpy(newNode->action, action);
    strcpy(newNode->productName, productName);
    newNode->quantity = quantity;
    newNode->next = historyHead;
    historyHead = newNode;
}

void displayTransactions() {
    if (!historyHead) {
        printf("\n[Info] No transactions recorded yet.\n");
        return;
    }
    printf("\n--- RECENT WAREHOUSE TRANSACTIONS (Latest First) ---\n");
    printf("%-10s %-22s %-12s %-10s\n", "Action", "Product Name", "Prod ID", "Quantity");
    printf("----------------------------------------------------------\n");
    Transaction* curr = historyHead;
    while (curr) {
        printf("%-10s %-22s %-12d %-10d\n", curr->action, curr->productName, curr->productId, curr->quantity);
        curr = curr->next;
    }
}

Product* createProduct(int id, const char* name, int quantity, float price, int reorderLevel) {
    Product* newNode = (Product*)malloc(sizeof(Product));
    if (!newNode) return NULL;
    newNode->id = id;
    strcpy(newNode->name, name);
    newNode->quantity = quantity;
    newNode->price = price;
    newNode->reorderLevel = reorderLevel;
    newNode->left = NULL;
    newNode->right = NULL;
    return newNode;
}

Product* searchByID(Product* root, int id) {
    if (!root || root->id == id) return root;
    if (id < root->id) return searchByID(root->left, id);
    return searchByID(root->right, id);
}

// Helper: Case-insensitive full-string equality check
bool equalsIgnoreCase(const char* a, const char* b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return false;
        }
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0');
}

// Checks the entire BST to prevent duplicate Product Names (case-insensitive)
bool exactNameExists(Product* root, const char* name) {
    if (!root) return false;
    if (equalsIgnoreCase(root->name, name)) return true;
    return exactNameExists(root->left, name) || exactNameExists(root->right, name);
}

Product* insertProduct(Product* root, int id, const char* name, int quantity, float price, int reorderLevel, int* inserted) {
    // Enforce uniqueness on both ID and Name before inserting
    if (searchByID(root, id) != NULL) {
        *inserted = -1; // Duplicate ID
        return root;
    }
    if (exactNameExists(root, name)) {
        *inserted = -2; // Duplicate Name
        return root;
    }

    if (!root) {
        *inserted = 1;
        return createProduct(id, name, quantity, price, reorderLevel);
    }
    if (id < root->id) {
        root->left = insertProduct(root->left, id, name, quantity, price, reorderLevel, inserted);
    } else if (id > root->id) {
        root->right = insertProduct(root->right, id, name, quantity, price, reorderLevel, inserted);
    }
    return root;
}

bool containsIgnoreCase(const char* str, const char* substr) {
    char s1[100], s2[100];
    int i;
    for (i = 0; str[i] && i < 99; i++) s1[i] = tolower((unsigned char)str[i]);
    s1[i] = '\0';
    for (i = 0; substr[i] && i < 99; i++) s2[i] = tolower((unsigned char)substr[i]);
    s2[i] = '\0';
    return strstr(s1, s2) != NULL;
}

void searchByName(Product* root, const char* keyword, int* foundCount) {
    if (!root) return;
    searchByName(root->left, keyword, foundCount);
    if (containsIgnoreCase(root->name, keyword)) {
        printf("%-8d %-22s %-10d $%-9.2f %-10d\n", root->id, root->name, root->quantity, root->price, root->reorderLevel);
        (*foundCount)++;
    }
    searchByName(root->right, keyword, foundCount);
}

Product* findMin(Product* root) {
    while (root && root->left) root = root->left;
    return root;
}

Product* deleteProduct(Product* root, int id, int* deleted, char* deletedName, int* deletedQty) {
    if (!root) {
        *deleted = 0;
        return NULL;
    }
    if (id < root->id) {
        root->left = deleteProduct(root->left, id, deleted, deletedName, deletedQty);
    } else if (id > root->id) {
        root->right = deleteProduct(root->right, id, deleted, deletedName, deletedQty);
    } else {
        *deleted = 1;
        strcpy(deletedName, root->name);
        *deletedQty = root->quantity;

        if (!root->left) {
            Product* temp = root->right;
            free(root);
            return temp;
        } else if (!root->right) {
            Product* temp = root->left;
            free(root);
            return temp;
        }

        Product* temp = findMin(root->right);
        root->id = temp->id;
        strcpy(root->name, temp->name);
        root->quantity = temp->quantity;
        root->price = temp->price;
        root->reorderLevel = temp->reorderLevel;

        int dummyDeleted = 0, dummyQty = 0;
        char dummyName[50];
        root->right = deleteProduct(root->right, temp->id, &dummyDeleted, dummyName, &dummyQty);
    }
    return root;
}

void displayInventory(Product* root) {
    if (!root) return;
    displayInventory(root->left);
    const char* status = (root->quantity <= root->reorderLevel) ? "[LOW STOCK]" : "OK";
    printf("%-8d %-22s %-10d $%-9.2f %-10d %s\n", root->id, root->name, root->quantity, root->price, root->reorderLevel, status);
    displayInventory(root->right);
}

void checkLowStock(Product* root, int* alertCount) {
    if (!root) return;
    checkLowStock(root->left, alertCount);
    if (root->quantity <= root->reorderLevel) {
        printf("ALERT -> ID: %d | %s | Current Qty: %d (Reorder Level: %d)\n",
               root->id, root->name, root->quantity, root->reorderLevel);
        (*alertCount)++;
    }
    checkLowStock(root->right, alertCount);
}

void freeBST(Product* root) {
    if (!root) return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

void freeTransactions() {
    Transaction* curr = historyHead;
    while (curr) {
        Transaction* next = curr->next;
        free(curr);
        curr = next;
    }
    historyHead = NULL;
}

int main() {
    Product* root = NULL;
    int flag = 0;

    root = insertProduct(root, 105, "Wireless Mouse", 45, 25.50f, 10, &flag);
    if (flag == 1) logTransaction(105, "ADDED", "Wireless Mouse", 45);

    root = insertProduct(root, 102, "Mechanical Keyboard", 8, 79.99f, 10, &flag);
    if (flag == 1) logTransaction(102, "ADDED", "Mechanical Keyboard", 8);

    root = insertProduct(root, 110, "USB-C Hub", 12, 34.00f, 15, &flag);
    if (flag == 1) logTransaction(110, "ADDED", "USB-C Hub", 12);

    int choice;
    while (1) {
        printf("\n==============================================\n");
        printf("     WAREHOUSE STOCK MANAGEMENT SYSTEM\n");
        printf("==============================================\n");
        printf("1. Add New Product (BST Insert)\n");
        printf("2. Update Stock: Incoming / Dispatch (BST Search + Log)\n");
        printf("3. Search Product by ID (BST Search)\n");
        printf("4. Search Product by Name (Traversal Linear Search)\n");
        printf("5. View Full Inventory Sorted by ID (In-Order)\n");
        printf("6. View Low-Stock Alerts\n");
        printf("7. View Transaction History (Linked List)\n");
        printf("8. Remove Product (BST Delete)\n");
        printf("0. Exit\n");
        printf("Enter choice: ");

        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("Invalid input. Please enter a number.\n");
            continue;
        }
        getchar();

        if (choice == 0) {
            freeBST(root);
            freeTransactions();
            printf("Memory freed. Exiting Warehouse System.\n");
            break;
        }

        switch (choice) {
            case 1: {
                int id, qty, reorder, inserted = 0;
                float price;
                char name[50];

                printf("Enter Product ID (integer): ");
                if (scanf("%d", &id) != 1) {
                    while (getchar() != '\n');
                    printf("[Error] Invalid Product ID.\n");
                    break;
                }
                getchar();

                // Check for duplicate ID immediately
                if (searchByID(root, id) != NULL) {
                    printf("[Error] Duplicate rejected: Product ID %d already exists!\n", id);
                    break;
                }

                printf("Enter Product Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';

                if (strlen(name) == 0) {
                    printf("[Error] Product Name cannot be empty.\n");
                    break;
                }

                // Check for duplicate Name immediately (case-insensitive)
                if (exactNameExists(root, name)) {
                    printf("[Error] Duplicate rejected: Product '%s' already exists in inventory!\n", name);
                    break;
                }

                printf("Enter Initial Quantity: ");
                scanf("%d", &qty);
                printf("Enter Unit Price: ");
                scanf("%f", &price);
                printf("Enter Reorder Alert Level: ");
                scanf("%d", &reorder);

                if (qty < 0 || price < 0 || reorder < 0) {
                    printf("[Error] Quantity, price, and reorder level cannot be negative.\n");
                    break;
                }

                root = insertProduct(root, id, name, qty, price, reorder, &inserted);
                if (inserted == 1) {
                    logTransaction(id, "ADDED", name, qty);
                    printf("[Success] Product '%s' (ID: %d) added to warehouse.\n", name, id);
                } else if (inserted == -1) {
                    printf("[Error] Product ID %d already exists!\n", id);
                } else if (inserted == -2) {
                    printf("[Error] Product '%s' already exists!\n", name);
                }
                break;
            }
            case 2: {
                int id, op, qty;
                printf("Enter Product ID to update: ");
                scanf("%d", &id);
                Product* p = searchByID(root, id);
                if (!p) {
                    printf("[Error] Product ID %d not found.\n", id);
                    break;
                }
                printf("Found: %s (Current Stock: %d)\n", p->name, p->quantity);
                printf("1. Stock IN (Restock)  2. Stock OUT (Dispatch): ");
                scanf("%d", &op);
                printf("Enter Quantity: ");
                scanf("%d", &qty);

                if (qty <= 0) {
                    printf("[Error] Quantity must be positive.\n");
                    break;
                }
                if (op == 1) {
                    p->quantity += qty;
                    logTransaction(p->id, "STOCK_IN", p->name, qty);
                    printf("[Success] Updated stock: %d\n", p->quantity);
                } else if (op == 2) {
                    if (qty > p->quantity) {
                        printf("[Error] Insufficient stock! Available: %d\n", p->quantity);
                    } else {
                        p->quantity -= qty;
                        logTransaction(p->id, "STOCK_OUT", p->name, qty);
                        printf("[Success] Dispatched %d units. Remaining: %d\n", qty, p->quantity);
                    }
                } else {
                    printf("[Error] Invalid operation.\n");
                }
                break;
            }
            case 3: {
                int id;
                printf("Enter Product ID to search: ");
                scanf("%d", &id);
                Product* p = searchByID(root, id);
                if (p) {
                    printf("\n[Product Found]\nID: %d | Name: %s | Qty: %d | Price: $%.2f | Reorder Level: %d\n",
                           p->id, p->name, p->quantity, p->price, p->reorderLevel);
                } else {
                    printf("[Not Found] No product with ID %d.\n", id);
                }
                break;
            }
            case 4: {
                char keyword[50];
                int foundCount = 0;
                printf("Enter Product Name (or partial keyword): ");
                fgets(keyword, sizeof(keyword), stdin);
                keyword[strcspn(keyword, "\n")] = '\0';

                printf("\n%-8s %-22s %-10s %-10s %-10s\n", "ID", "Name", "Qty", "Price", "Reorder");
                printf("----------------------------------------------------------------\n");
                searchByName(root, keyword, &foundCount);
                if (foundCount == 0) {
                    printf("No matching products found.\n");
                }
                break;
            }
            case 5: {
                if (!root) {
                    printf("\n[Info] Warehouse is empty.\n");
                } else {
                    printf("\n%-8s %-22s %-10s %-10s %-10s %-12s\n", "ID", "Name", "Qty", "Price", "Reorder", "Status");
                    printf("----------------------------------------------------------------------------\n");
                    displayInventory(root);
                }
                break;
            }
            case 6: {
                int alertCount = 0;
                printf("\n--- LOW-STOCK REORDER ALERTS ---\n");
                checkLowStock(root, &alertCount);
                if (alertCount == 0) {
                    printf("All items are sufficiently stocked.\n");
                }
                break;
            }
            case 7: {
                displayTransactions();
                break;
            }
            case 8: {
                int id, deleted = 0, deletedQty = 0;
                char deletedName[50];
                printf("Enter Product ID to delete: ");
                scanf("%d", &id);
                root = deleteProduct(root, id, &deleted, deletedName, &deletedQty);
                if (deleted) {
                    logTransaction(id, "DELETED", deletedName, deletedQty);
                    printf("[Success] Product ID %d (%s) removed.\n", id, deletedName);
                } else {
                    printf("[Error] Product ID %d not found.\n", id);
                }
                break;
            }
            default:
                printf("Invalid option. Try again.\n");
        }
    }
    return 0;
}
