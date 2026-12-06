#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// -------------------- DATA STRUCTURES --------------------

// 1. BST Node for Product Inventory (Keyed by Product ID)
typedef struct Product {
    int id;
    char name[50];
    int quantity;
    float price;
    int reorderLevel;
    struct Product *left;
    struct Product *right;
} Product;

// 2. Linked List Node for Transaction History
typedef struct Transaction {
    int productId;
    char productName[50];
    char type[15]; // "ADDED", "STOCK_IN", "STOCK_OUT", "DELETED"
    int qtyChanged;
    struct Transaction *next;
} Transaction;

// Global Head for Transaction Linked List
Transaction *historyHead = NULL;

// -------------------- LINKED LIST FUNCTIONS --------------------

// Insert transaction at head (O(1) time complexity)
void logTransaction(int id, const char *name, const char *type, int qty) {
    Transaction *newNode = (Transaction *)malloc(sizeof(Transaction));
    if (!newNode) {
        printf("Memory allocation failed for transaction log.\n");
        return;
    }
    newNode->productId = id;
    strcpy(newNode->productName, name);
    strcpy(newNode->type, type);
    newNode->qtyChanged = qty;
    newNode->next = historyHead;
    historyHead = newNode;
}

void displayTransactions() {
    if (historyHead == NULL) {
        printf("\n[Info] No transactions recorded yet.\n");
        return;
    }
    printf("\n--- RECENT WAREHOUSE TRANSACTIONS (Latest First) ---\n");
    printf("%-10s %-22s %-12s %-10s\n", "Prod ID", "Product Name", "Action", "Quantity");
    printf("----------------------------------------------------------\n");
    Transaction *temp = historyHead;
    while (temp != NULL) {
        printf("%-10d %-22s %-12s %-10d\n",
               temp->productId, temp->productName, temp->type, temp->qtyChanged);
        temp = temp->next;
    }
}

// -------------------- BST & SEARCH FUNCTIONS --------------------

Product* createProduct(int id, const char *name, int qty, float price, int reorder) {
    Product *newNode = (Product *)malloc(sizeof(Product));
    newNode->id = id;
    strcpy(newNode->name, name);
    newNode->quantity = qty;
    newNode->price = price;
    newNode->reorderLevel = reorder;
    newNode->left = newNode->right = NULL;
    return newNode;
}

// Insert into BST by Product ID
Product* insertProduct(Product *root, int id, const char *name, int qty, float price, int reorder, int *inserted) {
    if (root == NULL) {
        *inserted = 1;
        return createProduct(id, name, qty, price, reorder);
    }
    if (id < root->id) {
        root->left = insertProduct(root->left, id, name, qty, price, reorder, inserted);
    } else if (id > root->id) {
        root->right = insertProduct(root->right, id, name, qty, price, reorder, inserted);
    } else {
        *inserted = 0; // Duplicate ID not allowed
    }
    return root;
}

// Binary Search on BST by Product ID - O(h)
Product* searchByID(Product *root, int id) {
    if (root == NULL || root->id == id) {
        return root;
    }
    if (id < root->id) {
        return searchByID(root->left, id);
    }
    return searchByID(root->right, id);
}

// Case-insensitive substring check helper
int containsIgnoreCase(const char *text, const char *pattern) {
    char t[50], p[50];
    int i;
    for (i = 0; text[i] && i < 49; i++) t[i] = tolower((unsigned char)text[i]);
    t[i] = '\0';
    for (i = 0; pattern[i] && i < 49; i++) p[i] = tolower((unsigned char)pattern[i]);
    p[i] = '\0';
    return strstr(t, p) != NULL;
}

// Linear/Traversal Search by Product Name across BST - O(n)
void searchByName(Product *root, const char *query, int *foundCount) {
    if (root == NULL) return;
    searchByName(root->left, query, foundCount);
    if (containsIgnoreCase(root->name, query)) {
        printf("%-8d %-22s %-10d $%-9.2f %-10d\n",
               root->id, root->name, root->quantity, root->price, root->reorderLevel);
        (*foundCount)++;
    }
    searchByName(root->right, query, foundCount);
}

// Find Minimum Node (In-order successor for BST deletion)
Product* findMin(Product *root) {
    while (root && root->left != NULL) {
        root = root->left;
    }
    return root;
}

// Delete Product from BST
Product* deleteProduct(Product *root, int id, int *deleted, char *deletedName, int *deletedQty) {
    if (root == NULL) return NULL;

    if (id < root->id) {
        root->left = deleteProduct(root->left, id, deleted, deletedName, deletedQty);
    } else if (id > root->id) {
        root->right = deleteProduct(root->right, id, deleted, deletedName, deletedQty);
    } else {
        *deleted = 1;
        strcpy(deletedName, root->name);
        *deletedQty = root->quantity;

        // Case 1 & 2: Zero or One child
        if (root->left == NULL) {
            Product *temp = root->right;
            free(root);
            return temp;
        } else if (root->right == NULL) {
            Product *temp = root->left;
            free(root);
            return temp;
        }

        // Case 3: Two children
        Product *temp = findMin(root->right);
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

// In-order Traversal (Displays inventory sorted by ID)
void displayInventory(Product *root) {
    if (root == NULL) return;
    displayInventory(root->left);
    printf("%-8d %-22s %-10d $%-9.2f %-10d %s\n",
           root->id,
           root->name,
           root->quantity,
           root->price,
           root->reorderLevel,
           (root->quantity <= root->reorderLevel) ? "[LOW STOCK]" : "OK");
    displayInventory(root->right);
}

// Traverse BST to filter Low-Stock items
void checkLowStock(Product *root, int *alertCount) {
    if (root == NULL) return;
    checkLowStock(root->left, alertCount);
    if (root->quantity <= root->reorderLevel) {
        printf("ALERT -> ID: %d | %s | Current Qty: %d (Reorder Level: %d)\n",
               root->id, root->name, root->quantity, root->reorderLevel);
        (*alertCount)++;
    }
    checkLowStock(root->right, alertCount);
}

// Free Memory on Exit
void freeBST(Product *root) {
    if (root == NULL) return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

void freeTransactions() {
    Transaction *temp;
    while (historyHead != NULL) {
        temp = historyHead;
        historyHead = historyHead->next;
        free(temp);
    }
}

// -------------------- MAIN CONSOLE MENU --------------------

int main() {
    Product *root = NULL;
    int choice, id, qty, reorder, inserted, deleted, count;
    float price;
    char name[50];

    // Pre-load sample warehouse items for immediate lab demo
    root = insertProduct(root, 105, "Wireless Mouse", 45, 18.50, 10, &inserted);
    logTransaction(105, "Wireless Mouse", "ADDED", 45);
    root = insertProduct(root, 102, "Mechanical Keyboard", 8, 65.00, 10, &inserted);
    logTransaction(102, "Mechanical Keyboard", "ADDED", 8);
    root = insertProduct(root, 110, "USB-C Hub", 25, 29.99, 12, &inserted);
    logTransaction(110, "USB-C Hub", "ADDED", 25);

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
            while (getchar() != '\n'); // Clear invalid input
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                printf("Enter Product ID (integer): ");
                scanf("%d", &id);
                getchar(); // consume newline
                printf("Enter Product Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';
                printf("Enter Initial Quantity: ");
                scanf("%d", &qty);
                printf("Enter Unit Price: ");
                scanf("%f", &price);
                printf("Enter Reorder Alert Level: ");
                scanf("%d", &reorder);

                inserted = 0;
                root = insertProduct(root, id, name, qty, price, reorder, &inserted);
                if (inserted) {
                    logTransaction(id, name, "ADDED", qty);
                    printf("[Success] Product '%s' added to warehouse.\n", name);
                } else {
                    printf("[Error] Product ID %d already exists!\n", id);
                }
                break;

            case 2: {
                printf("Enter Product ID to update: ");
                scanf("%d", &id);
                Product *item = searchByID(root, id);
                if (item == NULL) {
                    printf("[Error] Product ID %d not found.\n", id);
                    break;
                }
                printf("Found: %s (Current Stock: %d)\n", item->name, item->quantity);
                printf("1. Stock IN (Restock)  2. Stock OUT (Dispatch): ");
                int op;
                scanf("%d", &op);
                printf("Enter Quantity: ");
                scanf("%d", &qty);

                if (qty <= 0) {
                    printf("[Error] Quantity must be positive.\n");
                } else if (op == 1) {
                    item->quantity += qty;
                    logTransaction(item->id, item->name, "STOCK_IN", qty);
                    printf("[Success] Updated stock: %d\n", item->quantity);
                } else if (op == 2) {
                    if (qty > item->quantity) {
                        printf("[Error] Insufficient stock! Available: %d\n", item->quantity);
                    } else {
                        item->quantity -= qty;
                        logTransaction(item->id, item->name, "STOCK_OUT", qty);
                        printf("[Success] Dispatched %d units. Remaining: %d\n", qty, item->quantity);
                    }
                } else {
                    printf("[Error] Invalid operation.\n");
                }
                break;
            }

            case 3: {
                printf("Enter Product ID to search: ");
                scanf("%d", &id);
                Product *res = searchByID(root, id);
                if (res) {
                    printf("\n[Product Found]\nID: %d | Name: %s | Qty: %d | Price: $%.2f | Reorder Level: %d\n",
                           res->id, res->name, res->quantity, res->price, res->reorderLevel);
                } else {
                    printf("[Not Found] No product with ID %d.\n", id);
                }
                break;
            }

            case 4:
                getchar();
                printf("Enter Product Name (or partial keyword): ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';
                count = 0;
                printf("\n%-8s %-22s %-10s %-10s %-10s\n", "ID", "Name", "Qty", "Price", "Reorder");
                printf("----------------------------------------------------------------\n");
                searchByName(root, name, &count);
                if (count == 0) printf("No matching products found.\n");
                break;

            case 5:
                if (root == NULL) {
                    printf("\n[Info] Warehouse is empty.\n");
                } else {
                    printf("\n%-8s %-22s %-10s %-10s %-10s %-12s\n",
                           "ID", "Name", "Qty", "Price", "Reorder", "Status");
                    printf("----------------------------------------------------------------------------\n");
                    displayInventory(root);
                }
                break;

            case 6:
                count = 0;
                printf("\n--- LOW-STOCK REORDER ALERTS ---\n");
                checkLowStock(root, &count);
                if (count == 0) printf("All items are sufficiently stocked.\n");
                break;

            case 7:
                displayTransactions();
                break;

            case 8: {
                printf("Enter Product ID to delete: ");
                scanf("%d", &id);
                deleted = 0;
                char delName[50];
                int delQty = 0;
                root = deleteProduct(root, id, &deleted, delName, &delQty);
                if (deleted) {
                    logTransaction(id, delName, "DELETED", delQty);
                    printf("[Success] Product ID %d (%s) removed.\n", id, delName);
                } else {
                    printf("[Error] Product ID %d not found.\n", id);
                }
                break;
            }

            case 0:
                freeBST(root);
                freeTransactions();
                printf("Memory freed. Exiting Warehouse System.\n");
                return 0;

            default:
                printf("Invalid option. Try again.\n");
        }
    }
}#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// -------------------- DATA STRUCTURES --------------------

// 1. BST Node for Product Inventory (Keyed by Product ID)
typedef struct Product {
    int id;
    char name[50];
    int quantity;
    float price;
    int reorderLevel;
    struct Product *left;
    struct Product *right;
} Product;

// 2. Linked List Node for Transaction History
typedef struct Transaction {
    int productId;
    char productName[50];
    char type[15]; // "ADDED", "STOCK_IN", "STOCK_OUT", "DELETED"
    int qtyChanged;
    struct Transaction *next;
} Transaction;

// Global Head for Transaction Linked List
Transaction *historyHead = NULL;

// -------------------- LINKED LIST FUNCTIONS --------------------

// Insert transaction at head (O(1) time complexity)
void logTransaction(int id, const char *name, const char *type, int qty) {
    Transaction *newNode = (Transaction *)malloc(sizeof(Transaction));
    if (!newNode) {
        printf("Memory allocation failed for transaction log.\n");
        return;
    }
    newNode->productId = id;
    strcpy(newNode->productName, name);
    strcpy(newNode->type, type);
    newNode->qtyChanged = qty;
    newNode->next = historyHead;
    historyHead = newNode;
}

void displayTransactions() {
    if (historyHead == NULL) {
        printf("\n[Info] No transactions recorded yet.\n");
        return;
    }
    printf("\n--- RECENT WAREHOUSE TRANSACTIONS (Latest First) ---\n");
    printf("%-10s %-22s %-12s %-10s\n", "Prod ID", "Product Name", "Action", "Quantity");
    printf("----------------------------------------------------------\n");
    Transaction *temp = historyHead;
    while (temp != NULL) {
        printf("%-10d %-22s %-12s %-10d\n",
               temp->productId, temp->productName, temp->type, temp->qtyChanged);
        temp = temp->next;
    }
}

// -------------------- BST & SEARCH FUNCTIONS --------------------

Product* createProduct(int id, const char *name, int qty, float price, int reorder) {
    Product *newNode = (Product *)malloc(sizeof(Product));
    newNode->id = id;
    strcpy(newNode->name, name);
    newNode->quantity = qty;
    newNode->price = price;
    newNode->reorderLevel = reorder;
    newNode->left = newNode->right = NULL;
    return newNode;
}

// Insert into BST by Product ID
Product* insertProduct(Product *root, int id, const char *name, int qty, float price, int reorder, int *inserted) {
    if (root == NULL) {
        *inserted = 1;
        return createProduct(id, name, qty, price, reorder);
    }
    if (id < root->id) {
        root->left = insertProduct(root->left, id, name, qty, price, reorder, inserted);
    } else if (id > root->id) {
        root->right = insertProduct(root->right, id, name, qty, price, reorder, inserted);
    } else {
        *inserted = 0; // Duplicate ID not allowed
    }
    return root;
}

// Binary Search on BST by Product ID - O(h)
Product* searchByID(Product *root, int id) {
    if (root == NULL || root->id == id) {
        return root;
    }
    if (id < root->id) {
        return searchByID(root->left, id);
    }
    return searchByID(root->right, id);
}

// Case-insensitive substring check helper
int containsIgnoreCase(const char *text, const char *pattern) {
    char t[50], p[50];
    int i;
    for (i = 0; text[i] && i < 49; i++) t[i] = tolower((unsigned char)text[i]);
    t[i] = '\0';
    for (i = 0; pattern[i] && i < 49; i++) p[i] = tolower((unsigned char)pattern[i]);
    p[i] = '\0';
    return strstr(t, p) != NULL;
}

// Linear/Traversal Search by Product Name across BST - O(n)
void searchByName(Product *root, const char *query, int *foundCount) {
    if (root == NULL) return;
    searchByName(root->left, query, foundCount);
    if (containsIgnoreCase(root->name, query)) {
        printf("%-8d %-22s %-10d $%-9.2f %-10d\n",
               root->id, root->name, root->quantity, root->price, root->reorderLevel);
        (*foundCount)++;
    }
    searchByName(root->right, query, foundCount);
}

// Find Minimum Node (In-order successor for BST deletion)
Product* findMin(Product *root) {
    while (root && root->left != NULL) {
        root = root->left;
    }
    return root;
}

// Delete Product from BST
Product* deleteProduct(Product *root, int id, int *deleted, char *deletedName, int *deletedQty) {
    if (root == NULL) return NULL;

    if (id < root->id) {
        root->left = deleteProduct(root->left, id, deleted, deletedName, deletedQty);
    } else if (id > root->id) {
        root->right = deleteProduct(root->right, id, deleted, deletedName, deletedQty);
    } else {
        *deleted = 1;
        strcpy(deletedName, root->name);
        *deletedQty = root->quantity;

        // Case 1 & 2: Zero or One child
        if (root->left == NULL) {
            Product *temp = root->right;
            free(root);
            return temp;
        } else if (root->right == NULL) {
            Product *temp = root->left;
            free(root);
            return temp;
        }

        // Case 3: Two children
        Product *temp = findMin(root->right);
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

// In-order Traversal (Displays inventory sorted by ID)
void displayInventory(Product *root) {
    if (root == NULL) return;
    displayInventory(root->left);
    printf("%-8d %-22s %-10d $%-9.2f %-10d %s\n",
           root->id,
           root->name,
           root->quantity,
           root->price,
           root->reorderLevel,
           (root->quantity <= root->reorderLevel) ? "[LOW STOCK]" : "OK");
    displayInventory(root->right);
}

// Traverse BST to filter Low-Stock items
void checkLowStock(Product *root, int *alertCount) {
    if (root == NULL) return;
    checkLowStock(root->left, alertCount);
    if (root->quantity <= root->reorderLevel) {
        printf("ALERT -> ID: %d | %s | Current Qty: %d (Reorder Level: %d)\n",
               root->id, root->name, root->quantity, root->reorderLevel);
        (*alertCount)++;
    }
    checkLowStock(root->right, alertCount);
}

// Free Memory on Exit
void freeBST(Product *root) {
    if (root == NULL) return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

void freeTransactions() {
    Transaction *temp;
    while (historyHead != NULL) {
        temp = historyHead;
        historyHead = historyHead->next;
        free(temp);
    }
}

// -------------------- MAIN CONSOLE MENU --------------------

int main() {
    Product *root = NULL;
    int choice, id, qty, reorder, inserted, deleted, count;
    float price;
    char name[50];

    // Pre-load sample warehouse items for immediate lab demo
    root = insertProduct(root, 105, "Wireless Mouse", 45, 18.50, 10, &inserted);
    logTransaction(105, "Wireless Mouse", "ADDED", 45);
    root = insertProduct(root, 102, "Mechanical Keyboard", 8, 65.00, 10, &inserted);
    logTransaction(102, "Mechanical Keyboard", "ADDED", 8);
    root = insertProduct(root, 110, "USB-C Hub", 25, 29.99, 12, &inserted);
    logTransaction(110, "USB-C Hub", "ADDED", 25);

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
            while (getchar() != '\n'); // Clear invalid input
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                printf("Enter Product ID (integer): ");
                scanf("%d", &id);
                getchar(); // consume newline
                printf("Enter Product Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';
                printf("Enter Initial Quantity: ");
                scanf("%d", &qty);
                printf("Enter Unit Price: ");
                scanf("%f", &price);
                printf("Enter Reorder Alert Level: ");
                scanf("%d", &reorder);

                inserted = 0;
                root = insertProduct(root, id, name, qty, price, reorder, &inserted);
                if (inserted) {
                    logTransaction(id, name, "ADDED", qty);
                    printf("[Success] Product '%s' added to warehouse.\n", name);
                } else {
                    printf("[Error] Product ID %d already exists!\n", id);
                }
                break;

            case 2: {
                printf("Enter Product ID to update: ");
                scanf("%d", &id);
                Product *item = searchByID(root, id);
                if (item == NULL) {
                    printf("[Error] Product ID %d not found.\n", id);
                    break;
                }
                printf("Found: %s (Current Stock: %d)\n", item->name, item->quantity);
                printf("1. Stock IN (Restock)  2. Stock OUT (Dispatch): ");
                int op;
                scanf("%d", &op);
                printf("Enter Quantity: ");
                scanf("%d", &qty);

                if (qty <= 0) {
                    printf("[Error] Quantity must be positive.\n");
                } else if (op == 1) {
                    item->quantity += qty;
                    logTransaction(item->id, item->name, "STOCK_IN", qty);
                    printf("[Success] Updated stock: %d\n", item->quantity);
                } else if (op == 2) {
                    if (qty > item->quantity) {
                        printf("[Error] Insufficient stock! Available: %d\n", item->quantity);
                    } else {
                        item->quantity -= qty;
                        logTransaction(item->id, item->name, "STOCK_OUT", qty);
                        printf("[Success] Dispatched %d units. Remaining: %d\n", qty, item->quantity);
                    }
                } else {
                    printf("[Error] Invalid operation.\n");
                }
                break;
            }

            case 3: {
                printf("Enter Product ID to search: ");
                scanf("%d", &id);
                Product *res = searchByID(root, id);
                if (res) {
                    printf("\n[Product Found]\nID: %d | Name: %s | Qty: %d | Price: $%.2f | Reorder Level: %d\n",
                           res->id, res->name, res->quantity, res->price, res->reorderLevel);
                } else {
                    printf("[Not Found] No product with ID %d.\n", id);
                }
                break;
            }

            case 4:
                getchar();
                printf("Enter Product Name (or partial keyword): ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';
                count = 0;
                printf("\n%-8s %-22s %-10s %-10s %-10s\n", "ID", "Name", "Qty", "Price", "Reorder");
                printf("----------------------------------------------------------------\n");
                searchByName(root, name, &count);
                if (count == 0) printf("No matching products found.\n");
                break;

            case 5:
                if (root == NULL) {
                    printf("\n[Info] Warehouse is empty.\n");
                } else {
                    printf("\n%-8s %-22s %-10s %-10s %-10s %-12s\n",
                           "ID", "Name", "Qty", "Price", "Reorder", "Status");
                    printf("----------------------------------------------------------------------------\n");
                    displayInventory(root);
                }
                break;

            case 6:
                count = 0;
                printf("\n--- LOW-STOCK REORDER ALERTS ---\n");
                checkLowStock(root, &count);
                if (count == 0) printf("All items are sufficiently stocked.\n");
                break;

            case 7:
                displayTransactions();
                break;

            case 8: {
                printf("Enter Product ID to delete: ");
                scanf("%d", &id);
                deleted = 0;
                char delName[50];
                int delQty = 0;
                root = deleteProduct(root, id, &deleted, delName, &delQty);
                if (deleted) {
                    logTransaction(id, delName, "DELETED", delQty);
                    printf("[Success] Product ID %d (%s) removed.\n", id, delName);
                } else {
                    printf("[Error] Product ID %d not found.\n", id);
                }
                break;
            }

            case 0:
                freeBST(root);
                freeTransactions();
                printf("Memory freed. Exiting Warehouse System.\n");
                return 0;

            default:
                printf("Invalid option. Try again.\n");
        }
    }
}#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// -------------------- DATA STRUCTURES --------------------

// 1. BST Node for Product Inventory (Keyed by Product ID)
typedef struct Product {
    int id;
    char name[50];
    int quantity;
    float price;
    int reorderLevel;
    struct Product *left;
    struct Product *right;
} Product;

// 2. Linked List Node for Transaction History
typedef struct Transaction {
    int productId;
    char productName[50];
    char type[15]; // "ADDED", "STOCK_IN", "STOCK_OUT", "DELETED"
    int qtyChanged;
    struct Transaction *next;
} Transaction;

// Global Head for Transaction Linked List
Transaction *historyHead = NULL;

// -------------------- LINKED LIST FUNCTIONS --------------------

// Insert transaction at head (O(1) time complexity)
void logTransaction(int id, const char *name, const char *type, int qty) {
    Transaction *newNode = (Transaction *)malloc(sizeof(Transaction));
    if (!newNode) {
        printf("Memory allocation failed for transaction log.\n");
        return;
    }
    newNode->productId = id;
    strcpy(newNode->productName, name);
    strcpy(newNode->type, type);
    newNode->qtyChanged = qty;
    newNode->next = historyHead;
    historyHead = newNode;
}

void displayTransactions() {
    if (historyHead == NULL) {
        printf("\n[Info] No transactions recorded yet.\n");
        return;
    }
    printf("\n--- RECENT WAREHOUSE TRANSACTIONS (Latest First) ---\n");
    printf("%-10s %-22s %-12s %-10s\n", "Prod ID", "Product Name", "Action", "Quantity");
    printf("----------------------------------------------------------\n");
    Transaction *temp = historyHead;
    while (temp != NULL) {
        printf("%-10d %-22s %-12s %-10d\n",
               temp->productId, temp->productName, temp->type, temp->qtyChanged);
        temp = temp->next;
    }
}

// -------------------- BST & SEARCH FUNCTIONS --------------------

Product* createProduct(int id, const char *name, int qty, float price, int reorder) {
    Product *newNode = (Product *)malloc(sizeof(Product));
    newNode->id = id;
    strcpy(newNode->name, name);
    newNode->quantity = qty;
    newNode->price = price;
    newNode->reorderLevel = reorder;
    newNode->left = newNode->right = NULL;
    return newNode;
}

// Insert into BST by Product ID
Product* insertProduct(Product *root, int id, const char *name, int qty, float price, int reorder, int *inserted) {
    if (root == NULL) {
        *inserted = 1;
        return createProduct(id, name, qty, price, reorder);
    }
    if (id < root->id) {
        root->left = insertProduct(root->left, id, name, qty, price, reorder, inserted);
    } else if (id > root->id) {
        root->right = insertProduct(root->right, id, name, qty, price, reorder, inserted);
    } else {
        *inserted = 0; // Duplicate ID not allowed
    }
    return root;
}

// Binary Search on BST by Product ID - O(h)
Product* searchByID(Product *root, int id) {
    if (root == NULL || root->id == id) {
        return root;
    }
    if (id < root->id) {
        return searchByID(root->left, id);
    }
    return searchByID(root->right, id);
}

// Case-insensitive substring check helper
int containsIgnoreCase(const char *text, const char *pattern) {
    char t[50], p[50];
    int i;
    for (i = 0; text[i] && i < 49; i++) t[i] = tolower((unsigned char)text[i]);
    t[i] = '\0';
    for (i = 0; pattern[i] && i < 49; i++) p[i] = tolower((unsigned char)pattern[i]);
    p[i] = '\0';
    return strstr(t, p) != NULL;
}

// Linear/Traversal Search by Product Name across BST - O(n)
void searchByName(Product *root, const char *query, int *foundCount) {
    if (root == NULL) return;
    searchByName(root->left, query, foundCount);
    if (containsIgnoreCase(root->name, query)) {
        printf("%-8d %-22s %-10d $%-9.2f %-10d\n",
               root->id, root->name, root->quantity, root->price, root->reorderLevel);
        (*foundCount)++;
    }
    searchByName(root->right, query, foundCount);
}

// Find Minimum Node (In-order successor for BST deletion)
Product* findMin(Product *root) {
    while (root && root->left != NULL) {
        root = root->left;
    }
    return root;
}

// Delete Product from BST
Product* deleteProduct(Product *root, int id, int *deleted, char *deletedName, int *deletedQty) {
    if (root == NULL) return NULL;

    if (id < root->id) {
        root->left = deleteProduct(root->left, id, deleted, deletedName, deletedQty);
    } else if (id > root->id) {
        root->right = deleteProduct(root->right, id, deleted, deletedName, deletedQty);
    } else {
        *deleted = 1;
        strcpy(deletedName, root->name);
        *deletedQty = root->quantity;

        // Case 1 & 2: Zero or One child
        if (root->left == NULL) {
            Product *temp = root->right;
            free(root);
            return temp;
        } else if (root->right == NULL) {
            Product *temp = root->left;
            free(root);
            return temp;
        }

        // Case 3: Two children
        Product *temp = findMin(root->right);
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

// In-order Traversal (Displays inventory sorted by ID)
void displayInventory(Product *root) {
    if (root == NULL) return;
    displayInventory(root->left);
    printf("%-8d %-22s %-10d $%-9.2f %-10d %s\n",
           root->id,
           root->name,
           root->quantity,
           root->price,
           root->reorderLevel,
           (root->quantity <= root->reorderLevel) ? "[LOW STOCK]" : "OK");
    displayInventory(root->right);
}

// Traverse BST to filter Low-Stock items
void checkLowStock(Product *root, int *alertCount) {
    if (root == NULL) return;
    checkLowStock(root->left, alertCount);
    if (root->quantity <= root->reorderLevel) {
        printf("ALERT -> ID: %d | %s | Current Qty: %d (Reorder Level: %d)\n",
               root->id, root->name, root->quantity, root->reorderLevel);
        (*alertCount)++;
    }
    checkLowStock(root->right, alertCount);
}

// Free Memory on Exit
void freeBST(Product *root) {
    if (root == NULL) return;
    freeBST(root->left);
    freeBST(root->right);
    free(root);
}

void freeTransactions() {
    Transaction *temp;
    while (historyHead != NULL) {
        temp = historyHead;
        historyHead = historyHead->next;
        free(temp);
    }
}

// -------------------- MAIN CONSOLE MENU --------------------

int main() {
    Product *root = NULL;
    int choice, id, qty, reorder, inserted, deleted, count;
    float price;
    char name[50];

    // Pre-load sample warehouse items for immediate lab demo
    root = insertProduct(root, 105, "Wireless Mouse", 45, 18.50, 10, &inserted);
    logTransaction(105, "Wireless Mouse", "ADDED", 45);
    root = insertProduct(root, 102, "Mechanical Keyboard", 8, 65.00, 10, &inserted);
    logTransaction(102, "Mechanical Keyboard", "ADDED", 8);
    root = insertProduct(root, 110, "USB-C Hub", 25, 29.99, 12, &inserted);
    logTransaction(110, "USB-C Hub", "ADDED", 25);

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
            while (getchar() != '\n'); // Clear invalid input
            printf("Invalid input. Please enter a number.\n");
            continue;
        }

        switch (choice) {
            case 1:
                printf("Enter Product ID (integer): ");
                scanf("%d", &id);
                getchar(); // consume newline
                printf("Enter Product Name: ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';
                printf("Enter Initial Quantity: ");
                scanf("%d", &qty);
                printf("Enter Unit Price: ");
                scanf("%f", &price);
                printf("Enter Reorder Alert Level: ");
                scanf("%d", &reorder);

                inserted = 0;
                root = insertProduct(root, id, name, qty, price, reorder, &inserted);
                if (inserted) {
                    logTransaction(id, name, "ADDED", qty);
                    printf("[Success] Product '%s' added to warehouse.\n", name);
                } else {
                    printf("[Error] Product ID %d already exists!\n", id);
                }
                break;

            case 2: {
                printf("Enter Product ID to update: ");
                scanf("%d", &id);
                Product *item = searchByID(root, id);
                if (item == NULL) {
                    printf("[Error] Product ID %d not found.\n", id);
                    break;
                }
                printf("Found: %s (Current Stock: %d)\n", item->name, item->quantity);
                printf("1. Stock IN (Restock)  2. Stock OUT (Dispatch): ");
                int op;
                scanf("%d", &op);
                printf("Enter Quantity: ");
                scanf("%d", &qty);

                if (qty <= 0) {
                    printf("[Error] Quantity must be positive.\n");
                } else if (op == 1) {
                    item->quantity += qty;
                    logTransaction(item->id, item->name, "STOCK_IN", qty);
                    printf("[Success] Updated stock: %d\n", item->quantity);
                } else if (op == 2) {
                    if (qty > item->quantity) {
                        printf("[Error] Insufficient stock! Available: %d\n", item->quantity);
                    } else {
                        item->quantity -= qty;
                        logTransaction(item->id, item->name, "STOCK_OUT", qty);
                        printf("[Success] Dispatched %d units. Remaining: %d\n", qty, item->quantity);
                    }
                } else {
                    printf("[Error] Invalid operation.\n");
                }
                break;
            }

            case 3: {
                printf("Enter Product ID to search: ");
                scanf("%d", &id);
                Product *res = searchByID(root, id);
                if (res) {
                    printf("\n[Product Found]\nID: %d | Name: %s | Qty: %d | Price: $%.2f | Reorder Level: %d\n",
                           res->id, res->name, res->quantity, res->price, res->reorderLevel);
                } else {
                    printf("[Not Found] No product with ID %d.\n", id);
                }
                break;
            }

            case 4:
                getchar();
                printf("Enter Product Name (or partial keyword): ");
                fgets(name, sizeof(name), stdin);
                name[strcspn(name, "\n")] = '\0';
                count = 0;
                printf("\n%-8s %-22s %-10s %-10s %-10s\n", "ID", "Name", "Qty", "Price", "Reorder");
                printf("----------------------------------------------------------------\n");
                searchByName(root, name, &count);
                if (count == 0) printf("No matching products found.\n");
                break;

            case 5:
                if (root == NULL) {
                    printf("\n[Info] Warehouse is empty.\n");
                } else {
                    printf("\n%-8s %-22s %-10s %-10s %-10s %-12s\n",
                           "ID", "Name", "Qty", "Price", "Reorder", "Status");
                    printf("----------------------------------------------------------------------------\n");
                    displayInventory(root);
                }
                break;

            case 6:
                count = 0;
                printf("\n--- LOW-STOCK REORDER ALERTS ---\n");
                checkLowStock(root, &count);
                if (count == 0) printf("All items are sufficiently stocked.\n");
                break;

            case 7:
                displayTransactions();
                break;

            case 8: {
                printf("Enter Product ID to delete: ");
                scanf("%d", &id);
                deleted = 0;
                char delName[50];
                int delQty = 0;
                root = deleteProduct(root, id, &deleted, delName, &delQty);
                if (deleted) {
                    logTransaction(id, delName, "DELETED", delQty);
                    printf("[Success] Product ID %d (%s) removed.\n", id, delName);
                } else {
                    printf("[Error] Product ID %d not found.\n", id);
                }
                break;
            }

            case 0:
                freeBST(root);
                freeTransactions();
                printf("Memory freed. Exiting Warehouse System.\n");
                return 0;

            default:
                printf("Invalid option. Try again.\n");
        }
    }
}