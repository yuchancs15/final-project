#include <stdio.h>
#include <string.h>
#include "inventory.h"

int main(void) {
    Store store;
    init_store(&store);

    char cmd[32];
    char arg1[LINE_LEN];
    char arg2[ID_LEN];
    int val1, val2;

    /* 逐行讀取標準輸入指令，直到讀到 QUIT 或檔案結尾 */
    while (scanf("%31s", cmd) == 1) {
        if (strcmp(cmd, "IMPORT") == 0) {
            if (scanf("%255s", arg1) == 1) {
                cmd_import(&store, arg1);
            }
        } else if (strcmp(cmd, "PRICE") == 0) {
            if (scanf("%15s %d", arg1, &val1) == 2) {
                cmd_price(&store, arg1, val1);
            }
        } else if (strcmp(cmd, "PROMO") == 0) {
            if (scanf("%15s %d %15s %d", arg1, &val1, arg2, &val2) == 4) {
                cmd_promo(&store, arg1, val1, arg2, val2);
            }
        } else if (strcmp(cmd, "CART") == 0) {
            if (scanf("%15s", arg1) == 1) {
                cmd_cart(&store, arg1);
            }
        } else if (strcmp(cmd, "ADD") == 0) {
            if (scanf("%15s %15s %d", arg1, arg2, &val1) == 3) {
                cmd_add(&store, arg1, arg2, val1);
            }
        } else if (strcmp(cmd, "CHECKOUT") == 0) {
            if (scanf("%15s", arg1) == 1) {
                cmd_checkout(&store, arg1);
            }
        } else if (strcmp(cmd, "QUERY") == 0) {
            if (scanf("%15s", arg1) == 1) {
                cmd_query(&store, arg1);
            }
        } else if (strcmp(cmd, "REPORT") == 0) {
            cmd_report(&store);
        } else if (strcmp(cmd, "SAVE") == 0) {
            if (scanf("%255s", arg1) == 1) {
                cmd_save(&store, arg1);
            }
        } else if (strcmp(cmd, "LOAD") == 0) {
            if (scanf("%255s", arg1) == 1) {
                cmd_load(&store, arg1);
            }
        } else if (strcmp(cmd, "QUIT") == 0) {
            free_all_products(&store);
            printf("BYE\n");
            break;
        }
    }

    return 0;
}
