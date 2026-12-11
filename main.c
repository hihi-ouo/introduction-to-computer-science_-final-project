#include <stdio.h>
#include <string.h>
#include "store.h"

#define LINE_BUF 256

int main(void) {
    Store store;
    char line[LINE_BUF];

    store_init(&store);

    while (fgets(line, sizeof line, stdin) != NULL) {
        char cmd[32];
        char a1[130], a2[130];
        int n1, n2, st;

        line[strcspn(line, "\r\n")] = '\0';
        if (sscanf(line, "%31s", cmd) != 1) continue;

        if (strcmp(cmd, "IMPORT") == 0) {
            int batches = 0;
            sscanf(line, "%*s %129s", a1);
            st = store_import(&store, a1, &batches);
            if (st == ST_OK) printf("OK IMPORT %d\n", batches);
            else             printf("ERR FILE_OPEN\n");

        } else if (strcmp(cmd, "PRICE") == 0) {
            sscanf(line, "%*s %15s %d", a1, &n1);
            st = store_price(&store, a1, n1);
            if (st == ST_OK) printf("OK PRICE %s %d\n", a1, n1);
            else             printf("ERR NO_PRODUCT\n");

        } else if (strcmp(cmd, "PROMO") == 0) {
            sscanf(line, "%*s %15s %d %15s %d", a1, &n1, a2, &n2);
            store_promo(&store, a1, n1, a2, n2);
            printf("OK PROMO\n");

        } else if (strcmp(cmd, "CART") == 0) {
            sscanf(line, "%*s %15s", a1);
            store_cart(&store, a1);
            printf("OK CART %s\n", a1);

        } else if (strcmp(cmd, "ADD") == 0) {
            int total = 0;
            sscanf(line, "%*s %15s %15s %d", a1, a2, &n1);
            st = store_add(&store, a1, a2, n1, &total);
            if (st == ST_OK)              printf("OK ADD %s %s %d\n", a1, a2, total);
            else if (st == ST_NO_CART)    printf("ERR NO_CART\n");
            else                          printf("ERR NO_PRODUCT\n");

        } else if (strcmp(cmd, "CHECKOUT") == 0) {
            char bad[ID_LEN] = "";
            sscanf(line, "%*s %15s", a1);
            st = store_checkout(&store, a1, bad);
            if (st == ST_NO_CART)           printf("ERR NO_CART\n");
            else if (st == ST_NO_PRICE)     printf("ERR NO_PRICE\n");
            else if (st == ST_INSUFFICIENT) printf("ERR INSUFFICIENT %s\n", bad);
            /* ST_OK:收據已由 store_checkout 印出 */

        } else if (strcmp(cmd, "QUERY") == 0) {
            sscanf(line, "%*s %15s", a1);
            st = store_query(&store, a1);
            if (st != ST_OK) printf("ERR NO_PRODUCT\n");

        } else if (strcmp(cmd, "REPORT") == 0) {
            store_report(&store);

        } else if (strcmp(cmd, "SAVE") == 0) {
            sscanf(line, "%*s %129s", a1);
            st = store_save(&store, a1);
            if (st == ST_OK) printf("OK SAVE\n");
            else             printf("ERR FILE_OPEN\n");

        } else if (strcmp(cmd, "LOAD") == 0) {
            sscanf(line, "%*s %129s", a1);
            st = store_load(&store, a1);
            if (st == ST_OK) printf("OK LOAD\n");
            else             printf("ERR FILE_OPEN\n");

        } else if (strcmp(cmd, "QUIT") == 0) {
            break;
        }
    }

    store_free(&store);
    printf("BYE\n");
    return 0;
}

