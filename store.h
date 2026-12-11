#ifndef STORE_H
#define STORE_H

#define ID_LEN    16   
#define NAME_LEN  32   


enum {
    ST_OK = 0,
    ST_NO_PRODUCT,
    ST_NO_CART,
    ST_NO_PRICE,
    ST_INSUFFICIENT,   
    ST_FILE_OPEN
};



typedef struct Batch {
    int batch_id;
    int qty; 
    int unit_cost;
    struct Batch *next;
} Batch;

typedef struct Product {
    char id[ID_LEN];
    char name[NAME_LEN];   
    int price;            
    Batch *head, *tail;    
    struct Product *next; 
} Product;

typedef struct CartItem {
    char pid[ID_LEN];
    int qty;
    struct CartItem *next;
} CartItem;

typedef struct Cart {
    char id[ID_LEN];
    CartItem *items;
    struct Cart *next;
} Cart;

typedef struct Promo {
    int active;            
    char a[ID_LEN];
    int n;
    char b[ID_LEN];
    int p;
} Promo;

typedef struct Store {
    Product *products;
    Cart *carts;
    Promo promo;
    int revenue, cogs, gift_cost;
    int next_batch_id;     
} Store;


void store_init(Store *s);
void store_free(Store *s);
int  store_import(Store *s, const char *file, int *batches);
int  store_price(Store *s, const char *pid, int price);
void store_promo(Store *s, const char *a, int n, const char *b, int p);
void store_cart(Store *s, const char *cid);
int  store_add(Store *s, const char *cid, const char *pid, int qty, int *total);
int  store_checkout(Store *s, const char *cid, char *bad_pid);
int  store_query(Store *s, const char *pid);
void store_report(Store *s);
int  store_save(Store *s, const char *file);
int  store_load(Store *s, const char *file);

#endif