#ifndef INVENTORY_H
#define INVENTORY_H

/* 1. 常數定義（全大寫避免與變數名稱衝突） */
#define ID_LEN 16         /* ID 最長 15 字元 + '\0' */
#define NAME_LEN 32       /* 商品名稱最長 31 字元 + '\0' */
#define MAX_PRODUCTS 100  /* 最多 100 種商品 */
#define MAX_CARTS 10      /* 同時最多 10 個未結帳購物車 */
#define LINE_LEN 256      /* 單行指令或檔案緩衝區長度 */

/* 2. 核心資料結構 */
typedef struct Batch {
    int batch_id;
    int qty;
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char id[ID_LEN];
    char name[NAME_LEN];
    int price;                /* 尚未設定售價時設為 -1 */
    struct Product *next;
    Batch *batch_head;
    Batch *batch_tail;
} Product;
    
typedef struct CartItem {
    char pid[ID_LEN];
    int qty;
} CartItem;

typedef struct Cart {
    int is_open;
    char cid[ID_LEN];
    CartItem items[MAX_PRODUCTS];
    int item_count;
} Cart;

typedef struct Store {
    Product *products;        /* 依商品 ID ASCII 順序排列的鏈結串列 */
    int next_batch_id;        /* 初始為 1 */

    int has_promo;            /* 0: 無促銷, 1: 有促銷 */
    char prod_a[ID_LEN];      /* 門檻商品 A */
    int min_qty;              /* 門檻數量 N */
    char prod_b[ID_LEN];      /* 折扣商品 B */
    int discount_pct;         /* 折扣百分比 P% */

    Cart carts[MAX_CARTS];

    int revenue;              /* 累計營收 */
    int cogs;                 /* 累計銷貨成本 */
    int gift_cost;            /* 累計贈品成本 */
} Store;

/* 3. 跨檔案函式宣告 */

/* 系統初始化與記憶體清理 (product.c) */
void init_store(Store *store);
void free_all_products(Store *store);
Product *find_product(Store *store, const char *pid);
Product *get_or_create_product(Store *store, const char *pid, const char *name);
void add_batch(Product *p, int batch_id, int qty, int unit_cost);

/* 庫存與查詢指令 (product.c) */
void cmd_import(Store *store, const char *filename);
void cmd_price(Store *store, const char *pid, int price);
void cmd_query(Store *store, const char *pid);
void cmd_report(const Store *store);
int get_product_stock(const Product *p);

/* 促銷與購物車結帳指令 (cart.c) */
void cmd_promo(Store *store, const char *a, int n, const char *b, int p);
void cmd_cart(Store *store, const char *cid);
void cmd_add(Store *store, const char *cid, const char *pid, int qty);
void cmd_checkout(Store *store, const char *cid);

/* 存檔與讀檔指令 (storage.c) */
void cmd_save(const Store *store, const char *filename);
void cmd_load(Store *store, const char *filename);

void trim_newline(char *s);

#endif