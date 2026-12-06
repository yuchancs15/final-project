#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"

void cmd_save(const Store *store, const char *filename){
    FILE *fsave = fopen(filename, "w");
    if(fsave == NULL){
        printf("ERR FILE_OPEN\n");
        return;
    }
    fprintf(fsave, "NEXT_BATCH %d\n", store->next_batch_id);
    int product_count = 0;
    int batch_count = 0;
    for(Product *product = store->products; product != NULL; product = product->next, product_count++){
        Batch *batch = product->batch_head;
        for(;batch != NULL; batch = batch->next){
            batch_count++;
        }
    }
    fprintf(fsave, "PRODUCTS %d\n", product_count);
    for(Product *product = store->products; product != NULL; product = product->next){
        fprintf(fsave, "%s %d\n%s\n", product->id, product->price, product->name);
    }
    fprintf(fsave, "PROMO %d\n", store->has_promo);
    if(store->has_promo == 1){
        fprintf(fsave, "%s %d %s %d\n", store->prod_a, store->min_qty, store->prod_b, store->discount_pct);
    }
    fprintf(fsave, "TOTALS %d %d %d\n", store->revenue, store->cogs, store->gift_cost);

    fprintf(fsave, "BATCHES %d\n", batch_count);
    for(Product *product = store->products; product != NULL; product = product->next){
        Batch *batch = product->batch_head;
        for(;batch != NULL; batch = batch->next){
            fprintf(fsave, "%s %d %d %d\n", product->id, batch->batch_id, batch->qty, batch->unit_cost);
        }
    }
    fclose(fsave);
    printf("OK SAVE\n");
}

void cmd_load(Store *store, const char *filename) {
    FILE *fload = fopen(filename, "r");
    if (fload == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    /* 確認開檔成功後，才清空現有商品、批次與購物車狀態 */
    free_all_products(store);
    init_store(store);

    char line[LINE_LEN];

    /* 1. 讀取 NEXT_BATCH */
    if (fgets(line, sizeof(line), fload) != NULL) {
        sscanf(line, "NEXT_BATCH %d", &store->next_batch_id);
    }

    /* 2. 讀取 PRODUCTS 區塊 */
    int product_count = 0;
    if (fgets(line, sizeof(line), fload) != NULL) {
        sscanf(line, "PRODUCTS %d", &product_count);
    }
    for (int i = 0; i < product_count; i++) {
        char pid[ID_LEN];
        int price = -1;

        if (fgets(line, sizeof(line), fload) == NULL) break;
        sscanf(line, "%15s %d", pid, &price);

        if (fgets(line, sizeof(line), fload) == NULL) break;
        trim_newline(line);

        Product *p = get_or_create_product(store, pid, line);
        p->price = price;
    }

    /* 3. 讀取 PROMO 區塊 */
    if (fgets(line, sizeof(line), fload) != NULL) {
        sscanf(line, "PROMO %d", &store->has_promo);
    }
    if (store->has_promo == 1) {
        if (fgets(line, sizeof(line), fload) != NULL) {
            sscanf(line, "%15s %d %15s %d", store->prod_a, &store->min_qty, store->prod_b, &store->discount_pct);
        }
    }

    /* 4. 讀取 TOTALS 區塊 */
    if (fgets(line, sizeof(line), fload) != NULL) {
        sscanf(line, "TOTALS %d %d %d", &store->revenue, &store->cogs, &store->gift_cost);
    }

    /* 5. 讀取 BATCHES 區塊 */
    int batch_count = 0;
    if (fgets(line, sizeof(line), fload) != NULL) {
        sscanf(line, "BATCHES %d", &batch_count);
    }
    for (int i = 0; i < batch_count; i++) {
        char pid[ID_LEN];
        int batch_id = 0, qty = 0, unit_cost = 0;

        if (fgets(line, sizeof(line), fload) == NULL) break;
        sscanf(line, "%15s %d %d %d", pid, &batch_id, &qty, &unit_cost);

        Product *p = find_product(store, pid);
        if (p != NULL) {
            add_batch(p, batch_id, qty, unit_cost);
        }
    }

    fclose(fload);
    printf("OK LOAD\n");
}