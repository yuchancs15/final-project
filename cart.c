#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "inventory.h"

typedef struct GiftRecord{
    char pid[ID_LEN];
    int unit_cost;
} GiftRecord;

void cmd_promo(Store *store, const char *a, int n, const char *b, int p){
    store->has_promo = 1;
    strcpy(store->prod_a, a);
    strcpy(store->prod_b, b);
    store->min_qty = n;
    store->discount_pct = p;
    printf("OK PROMO\n");
}

void cmd_cart(Store *store, const char *cid){
    int x = 0;
    for(; x < MAX_CARTS; x++){
        if(store->carts[x].is_open == 0){
            memset(&store->carts[x], 0, sizeof(Cart));
            break;
        }
    }
    if(x == MAX_CARTS) return;
    strcpy(store->carts[x].cid, cid);
    store->carts[x].is_open = 1;
    printf("OK CART %s\n", cid);
}

static Cart *find_cart( Store *store, const char *cid){
    for (int i = 0; i < MAX_CARTS; i++) {
        if (store->carts[i].is_open && strcmp(store->carts[i].cid, cid) == 0) {
            return &store->carts[i];
        }
    }
    return NULL;
}

void cmd_add(Store *store, const char *cid, const char *pid, int qty){
    Cart *cart = find_cart(store, cid);
    if(cart == NULL){
        printf("ERR NO_CART\n");
        return;
    }
    Product *product = find_product(store, pid);
    if(product == NULL){
        printf("ERR NO_PRODUCT\n");
        return;
    }
    for(int i = 0; i < cart->item_count; i++){
        if(strcmp(pid, cart->items[i].pid) == 0){
            cart->items[i].qty += qty;
            printf("OK ADD %s %s %d\n", cid, pid, cart->items[i].qty);
            return; 
        }
    }
    strcpy(cart->items[cart->item_count].pid, pid);
    cart->items[cart->item_count].qty = qty;
    cart->item_count++;
    printf("OK ADD %s %s %d\n", cid, pid, qty);
}

static int take_fifo(Product *product, int qty){
    int cost = 0;
    while(qty != 0){
        Batch *batch = product->batch_head;
        if(qty >= batch->qty){
            cost = cost + batch->qty * batch->unit_cost;
            qty = qty - batch->qty;
            product->batch_head = batch->next;
            if (product->batch_head == NULL) {
                product->batch_tail = NULL;
            }
            free(batch);
        }else {
            cost = cost + qty * batch->unit_cost;
            batch->qty -= qty;
            qty = 0;
        }
    }
    return cost;
}

static Product *pick_best_gift(Store *store){
    Product *best = NULL;
    int best_margin = 0;

    /* 若 store->products 是依 ID 排序的陣列或鏈結串列，請依實際資料結構走訪 */
    for (Product *cur = store->products; cur != NULL; cur = cur->next) {
        if (cur->price <= 0 || cur->batch_head == NULL) {
            continue;
        }
        int margin = cur->price - cur->batch_head->unit_cost;
        if (best == NULL || margin < best_margin) {
            best = cur;
            best_margin = margin;
        }
    }
    return best;
}

static void sort_cart_items(int count, Cart *cart){
    for(int i = 0; i < count - 1; i++){
        for(int j = i + 1; j < count; j++){
            if(strcmp(cart->items[i].pid, cart->items[j].pid) > 0){
                CartItem temp = cart->items[i];
                cart->items[i] = cart->items[j];
                cart->items[j] = temp;
            }
        }
    }
}

void cmd_checkout(Store *store, const char *cid){
    Cart *cart = find_cart(store, cid);
    if(cart == NULL){
        printf("ERR NO_CART\n");
        return;
    }
    cart->is_open = 0;
    //check
    //cart排序
    int count = cart->item_count;
    sort_cart_items(count, cart);
    
    Product *prods[MAX_PRODUCTS];
    for (int i = 0; i < count; i++) {
        prods[i] = find_product(store, cart->items[i].pid);
        if (prods[i]->price == -1) {
            printf("ERR NO_PRICE\n");
            return;
        }
        if (get_product_stock(prods[i]) < cart->items[i].qty) {
            printf("ERR INSUFFICIENT %s\n", cart->items[i].pid);
            return;
        }
    }
    //price
    int is_promo  = 0;
    if(store->has_promo == 1){
        for(int i = 0; i < count; i++){
            if(strcmp(cart->items[i].pid, store->prod_a) == 0 && cart->items[i].qty >= store->min_qty){
                is_promo = 1;
                break;
            }
        }
    }
    int subtotal[MAX_PRODUCTS];//避免空購物車結帳（count == 0）時產生長度為 0 的變長陣列（VLA）
    int discounts[MAX_PRODUCTS];
    int total = 0;
    for(int i = 0; i < count; i++){
        Product *product = prods[i];
        int P = 100;
        if(is_promo == 1 && strcmp(cart->items[i].pid, store->prod_b) == 0){
            P = store->discount_pct;
        }
        discounts[i] = P;
        subtotal[i] = (product->price * cart->items[i].qty * P + 50) / 100;
        total += subtotal[i];
    }
    //takestock
    int cost = 0;
    for(int i = 0; i < count; i++){
        cost += take_fifo(prods[i], cart->items[i].qty);
    }
    
    //gift
    int target_gifts = total / 1000;
    int gifts_given = 0;
    int gift_cost = 0;
    GiftRecord *gifts = NULL;

    if (target_gifts > 0) {
        gifts = malloc(sizeof(GiftRecord) * target_gifts);
        if (gifts == NULL) exit(1);
        for (int g = 0; g < target_gifts; g++) {
            Product *best = pick_best_gift(store);
            if (best == NULL) {
                break;
            }
            int unit_cost = take_fifo(best, 1);
            strcpy(gifts[gifts_given].pid, best->id);
            gifts[gifts_given].unit_cost = unit_cost;
            gift_cost += unit_cost;
            gifts_given++;
        }
    }
    //total&receipt
    int profit = total - cost - gift_cost;
    store->revenue += total;
    store->cogs += cost;
    store->gift_cost += gift_cost;
    printf("RECEIPT %s\n", cid);
    for (int i = 0; i < cart->item_count; i++) {
        Product *prod = prods[i];
        if (discounts[i] != 100) {
            printf("  %s x%d @%d *%d%% = %d\n",
                   prod->id, cart->items[i].qty, prod->price,
                   discounts[i], subtotal[i]);
        } else {
            printf("  %s x%d @%d = %d\n",
                   prod->id, cart->items[i].qty, prod->price, subtotal[i]);
        }
    }
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    if (gifts_given == 0) {
        printf("GIFT none\n");
    } else {
        for (int i = 0; i < gifts_given; i++) {
            printf("GIFT %s @%d\n", gifts[i].pid, gifts[i].unit_cost);
        }
    }
    if (gifts_given < target_gifts) {
        printf("GIFT_SHORT %d\n", target_gifts - gifts_given);
    }
    printf("PROFIT %d\n", profit);

    free(gifts);
}