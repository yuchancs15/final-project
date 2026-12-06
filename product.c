#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"

void trim_newline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

Product *get_or_create_product(Store *store, const char *pid, const char *name) {
    Product *cur = store->products;
    Product *prev = NULL;

    /* 串列已按 ID 排序，邊找邊記錄插入點 */
    while (cur != NULL) {
        int cmp = strcmp(cur->id, pid);
        if (cmp == 0) {
            return cur; /* 商品已存在，直接回傳 */
        }
        if (cmp > 0) {
            break; /* 找到插入位置（在 cur 之前） */
        }
        prev = cur;
        cur = cur->next;
    }

    Product *new_prod = (Product *)malloc(sizeof(Product));
    if (new_prod == NULL) {
        exit(1); /* 比照作業 Appendix B 處理記憶體配置失敗 */
    }
    strcpy(new_prod->id, pid);
    strcpy(new_prod->name, name);
    new_prod->price = -1;
    new_prod->batch_head = NULL;
    new_prod->batch_tail = NULL;
    new_prod->next = cur;

    if (prev == NULL) {
        store->products = new_prod;
    } else {
        prev->next = new_prod;
    }
    return new_prod;
}

void add_batch(Product *p, int batch_id, int qty, int unit_cost) {
    Batch *batch = (Batch *)malloc(sizeof(Batch));
    if (batch == NULL) {
        exit(1);
    }
    batch->batch_id = batch_id;
    batch->qty = qty;
    batch->unit_cost = unit_cost;
    batch->next = NULL;

    if (p->batch_tail == NULL) {
        p->batch_head = batch;
        p->batch_tail = batch;
    } else {
        p->batch_tail->next = batch;
        p->batch_tail = batch;
    }
}

static int parse_stock_line(char *line, char *pid_out, size_t pid_cap,
                            char *name_out, size_t name_cap, int *qty_out, int *cost_out) {
    /* 去除行尾的 '\n' 或 '\r'（最後一行可能沒有換行符號） */
    trim_newline(line);
    if (strlen(line) == 0) {
        return 0;
    }

    const char *sep1 = "###";
    const char *sep2 = "@@@";
    const char *sep3 = "&&&";

    char *p_pid_end = strstr(line, sep1);
    if (!p_pid_end) return 0;

    char *p_name_start = p_pid_end + 3;
    char *p_name_end = strstr(p_name_start, sep2);
    if (!p_name_end) return 0;

    char *p_qty_start = p_name_end + 3;
    char *p_qty_end = strstr(p_qty_start, sep3);
    if (!p_qty_end) return 0;

    char *p_cost_start = p_qty_end + 3;

    /* 1. 擷取 pid */
    size_t pid_len = (size_t)(p_pid_end - line);
    if (pid_len == 0 || pid_len >= pid_cap) return 0;
    memcpy(pid_out, line, pid_len);
    pid_out[pid_len] = '\0';

    /* 2. 擷取 name（完整保留前後空格與全空格） */
    size_t name_len = (size_t)(p_name_end - p_name_start);
    if (name_len == 0 || name_len >= name_cap) return 0;
    memcpy(name_out, p_name_start, name_len);
    name_out[name_len] = '\0';

    /* 3. 擷取 qty 與 unit_cost */
    *p_qty_end = '\0';
    int qty = atoi(p_qty_start);
    int cost = atoi(p_cost_start);
    if (qty <= 0 || cost <= 0) return 0;

    *qty_out = qty;
    *cost_out = cost;
    return 1;
}

void cmd_import(Store *store, const char *filename) {
    FILE *fin = fopen(filename, "r");
    if (fin == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    char line[LINE_LEN];
    int imported_batches = 0;

    while (fgets(line, sizeof(line), fin) != NULL) {
        char pid[ID_LEN];
        char name[NAME_LEN];
        int qty = 0;
        int unit_cost = 0;

        if (!parse_stock_line(line, pid, sizeof(pid), name, sizeof(name), &qty, &unit_cost)) {
            continue;
        }

        Product *p = get_or_create_product(store, pid, name);
        add_batch(p, store->next_batch_id++, qty, unit_cost);
        imported_batches++;
    }

    fclose(fin);
    printf("OK IMPORT %d\n", imported_batches);
}

void init_store(Store *store) {
    /* 一次將 products(NULL)、carts、促銷字串與所有統計數值歸零 */
    memset(store, 0, sizeof(Store));//先全部歸零
    store->next_batch_id = 1;
}

void free_all_products(Store *store){
    Product *product = store->products;
    while(product != NULL){
        Batch *batch = product->batch_head;
        while(batch != NULL){
            Batch *b = batch->next;
            free(batch);
            batch = b;
        }
        Product *b = product->next;
        free(product);
        product = b;
    }
    store->products = NULL;
}

int get_product_stock(const Product *p){
    int stock = 0;
    for (const Batch *b = p->batch_head; b != NULL; b = b->next) {
        stock += b->qty;
    }
    return stock;
}

Product *find_product(Store *store, const char *pid){
    Product *product = store->products;
    while (product != NULL) {
        int cmp = strcmp(product->id, pid);
        if (cmp == 0) return product;
        if (cmp > 0) return NULL; /* 串列已按 ASCII 排序，後面不可能再找到了 */
        product = product->next;
    }
    return NULL;
}

void cmd_price(Store *store, const char *pid, int price){
    Product *product = find_product(store, pid);
    if(!product){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    product->price = price;
    printf("OK PRICE %s %d\n", pid, price);
}

void cmd_query(Store *store, const char *pid){
    Product *product = find_product(store, pid);
    if(!product){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    int stock = get_product_stock(product);
    if(product->price == -1){
        printf("QUERY %s %s price=%s stock=%d\n", product->id, product->name, "none", stock);
    }else{
        printf("QUERY %s %s price=%d stock=%d\n", product->id, product->name, product->price, stock);
    }
    for(Batch *batch = product->batch_head; batch != NULL; batch = batch->next){
        printf("  #%d qty=%d cost=%d\n", batch->batch_id, batch->qty, batch->unit_cost);
    }
}

void cmd_report(const Store *store){
    printf("REPORT\n");
    Product *product = store->products;
    while(product != NULL){
        int stock = 0;
        int value = 0;
        for (const Batch *b = product->batch_head; b != NULL; b = b->next) {
            stock += b->qty;
            value += b->qty * b->unit_cost;
        }
        if(stock > 0){
            printf("  %s stock=%d value=%d\n", product->id, stock, value);
        }
        product = product->next;
    }
    printf("REVENUE %d\n", store->revenue);
    printf("COGS %d\n", store->cogs);
    printf("GIFTCOST %d\n", store->gift_cost);
    printf("PROFIT %d\n", store->revenue - store->cogs - store->gift_cost);
}
