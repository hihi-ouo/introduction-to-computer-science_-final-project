#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"



static Product *find_product(Store *s, const char *pid) {
    Product *p;
    for (p = s->products; p != NULL; p = p->next)
        if (strcmp(p->id, pid) == 0) return p;
    return NULL;
}


static Product *insert_product(Store *s, const char *pid,
                               const char *name, size_t name_len) {
    Product **pp = &s->products;
    Product *p;

    while (*pp != NULL && strcmp((*pp)->id, pid) < 0)
        pp = &(*pp)->next;

    p = calloc(1, sizeof *p);
    if (p == NULL) exit(1);
    strcpy(p->id, pid);
    memcpy(p->name, name, name_len);
    p->name[name_len] = '\0';
    p->price = -1;              

    p->next = *pp;
    *pp = p;
    return p;
}


static void append_batch_id(Product *p, int batch_id, int qty, int cost) {
    Batch *b = malloc(sizeof *b);
    if (b == NULL) exit(1);
    b->batch_id = batch_id;
    b->qty = qty;
    b->unit_cost = cost;
    b->next = NULL;

    if (p->tail == NULL) p->head = b;
    else                 p->tail->next = b;
    p->tail = b;
}


static void append_batch(Store *s, Product *p, int qty, int cost) {
    append_batch_id(p, s->next_batch_id++, qty, cost);
}


static void pop_batch(Product *p) {
    Batch *b = p->head;
    if (b == NULL) return;
    p->head = b->next;
    if (p->head == NULL) p->tail = NULL;
    free(b);
}

static int product_stock(const Product *p) {
    const Batch *b;
    int total = 0;
    for (b = p->head; b != NULL; b = b->next) total += b->qty;
    return total;
}


static int take_fifo(Product *p, int qty) {
    int cost = 0;
    while (qty > 0 && p->head != NULL) {
        Batch *b = p->head;
        int take = (b->qty < qty) ? b->qty : qty;
        cost += take * b->unit_cost;
        b->qty -= take;
        qty -= take;
        if (b->qty == 0) pop_batch(p);
    }
    return cost;
}



static Cart *find_cart(Store *s, const char *cid) {
    Cart *c;
    for (c = s->carts; c != NULL; c = c->next)
        if (strcmp(c->id, cid) == 0) return c;
    return NULL;
}

static void free_cart_items(Cart *c) {
    while (c->items != NULL) {
        CartItem *it = c->items;
        c->items = it->next;
        free(it);
    }
}


static void close_cart(Store *s, const char *cid) {
    Cart **pp = &s->carts;
    while (*pp != NULL && strcmp((*pp)->id, cid) != 0)
        pp = &(*pp)->next;
    if (*pp != NULL) {
        Cart *c = *pp;
        *pp = c->next;
        free_cart_items(c);
        free(c);
    }
}


static int cart_qty(const Cart *c, const char *pid) {
    const CartItem *it;
    for (it = c->items; it != NULL; it = it->next)
        if (strcmp(it->pid, pid) == 0) return it->qty;
    return 0;
}



void store_init(Store *s) {
    memset(s, 0, sizeof *s);
    s->next_batch_id = 1;
}


void store_free(Store *s) {
    while (s->products != NULL) {
        Product *p = s->products;
        s->products = p->next;
        while (p->head != NULL) pop_batch(p);
        free(p);
    }
    while (s->carts != NULL) {
        Cart *c = s->carts;
        s->carts = c->next;
        free_cart_items(c);
        free(c);
    }
}



int store_import(Store *s, const char *file, int *batches) {
    FILE *fp = fopen(file, "r");
    char line[256];
    int count = 0;

    *batches = 0;
    if (fp == NULL) return ST_FILE_OPEN;   

    while (fgets(line, sizeof line, fp) != NULL) {
        char *p1, *p2, *p3;
        char pid[ID_LEN];
        size_t pid_len, name_len;
        Product *prod;

        line[strcspn(line, "\r\n")] = '\0';

        p1 = strstr(line, "###");             
        if (p1 == NULL) continue;
        p2 = strstr(p1 + 3, "@@@");           
        if (p2 == NULL) continue;
        p3 = strstr(p2 + 3, "&&&");           
        if (p3 == NULL) continue;

        pid_len = (size_t)(p1 - line);
        name_len = (size_t)(p2 - (p1 + 3));
        if (pid_len >= ID_LEN || name_len >= NAME_LEN) continue;

        memcpy(pid, line, pid_len);
        pid[pid_len] = '\0';

        prod = find_product(s, pid);
        if (prod == NULL)
            prod = insert_product(s, pid, p1 + 3, name_len);

        append_batch(s, prod, atoi(p2 + 3), atoi(p3 + 3));
        count++;
    }

    fclose(fp);
    *batches = count;
    return ST_OK;
}



int store_price(Store *s, const char *pid, int price) {
    Product *p = find_product(s, pid);
    if (p == NULL) return ST_NO_PRODUCT;
    p->price = price;
    return ST_OK;
}

void store_promo(Store *s, const char *a, int n, const char *b, int p) {
    s->promo.active = 1;
    strcpy(s->promo.a, a);
    s->promo.n = n;
    strcpy(s->promo.b, b);
    s->promo.p = p;
}

void store_cart(Store *s, const char *cid) {
    Cart *c = calloc(1, sizeof *c);
    if (c == NULL) exit(1);
    strcpy(c->id, cid);
    c->next = s->carts;        
    s->carts = c;
}


int store_add(Store *s, const char *cid, const char *pid, int qty, int *total) {
    Cart *c = find_cart(s, cid);
    CartItem **pp;
    CartItem *it;

    *total = 0;
    if (c == NULL) return ST_NO_CART;
    if (find_product(s, pid) == NULL) return ST_NO_PRODUCT;

    pp = &c->items;
    while (*pp != NULL && strcmp((*pp)->pid, pid) < 0)
        pp = &(*pp)->next;

    if (*pp != NULL && strcmp((*pp)->pid, pid) == 0) {
        it = *pp;                       
        it->qty += qty;
    } else {
        it = calloc(1, sizeof *it);    
        if (it == NULL) exit(1);
        strcpy(it->pid, pid);
        it->qty = qty;
        it->next = *pp;
        *pp = it;
    }
    *total = it->qty;
    return ST_OK;
}



int store_checkout(Store *s, const char *cid, char *bad_pid) {
    Cart *cart = find_cart(s, cid);
    CartItem *it;
    int rc = ST_OK;
    int total = 0, cost = 0, gift_cost = 0;
    int gifts_owed, given = 0;

    if (cart == NULL) return ST_NO_CART;


    for (it = cart->items; it != NULL; it = it->next) {
        Product *p = find_product(s, it->pid);
        if (p == NULL || p->price < 0) {
            rc = ST_NO_PRICE;
            break;
        }
        if (product_stock(p) < it->qty) {
            rc = ST_INSUFFICIENT;
            strcpy(bad_pid, it->pid);
            break;
        }
    }
    if (rc != ST_OK) {
        close_cart(s, cid);
        return rc;
    }


    printf("RECEIPT %s\n", cart->id);
    for (it = cart->items; it != NULL; it = it->next) {
        Product *p = find_product(s, it->pid);
        int pct = 100;
        int subtotal;

        if (s->promo.active && strcmp(it->pid, s->promo.b) == 0 &&
            cart_qty(cart, s->promo.a) >= s->promo.n)
            pct = s->promo.p;

        subtotal = (p->price * it->qty * pct + 50) / 100;
        total += subtotal;
        cost += take_fifo(p, it->qty);

        if (pct != 100)
            printf("  %s x%d @%d *%d%% = %d\n", it->pid, it->qty, p->price, pct, subtotal);
        else
            printf("  %s x%d @%d = %d\n", it->pid, it->qty, p->price, subtotal);
    }
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);


    gifts_owed = total / 1000;
    while (given < gifts_owed) {
        Product *best = NULL, *p;
        int best_diff = 0;

        for (p = s->products; p != NULL; p = p->next) {
            int diff;
            if (p->price < 0 || p->head == NULL) continue;
            diff = p->price - p->head->unit_cost;
            if (best == NULL || diff < best_diff) { 
                best = p;
                best_diff = diff;
            }
        }
        if (best == NULL) break;

        printf("GIFT %s @%d\n", best->id, best->head->unit_cost);
        gift_cost += take_fifo(best, 1);
        given++;
    }
    if (given == 0) printf("GIFT none\n");
    if (given < gifts_owed) printf("GIFT_SHORT %d\n", gifts_owed - given);


    s->revenue += total;
    s->cogs += cost;
    s->gift_cost += gift_cost;
    printf("PROFIT %d\n", total - cost - gift_cost);

    close_cart(s, cid);
    return ST_OK;
}



int store_query(Store *s, const char *pid) {
    Product *p = find_product(s, pid);
    Batch *b;

    if (p == NULL) return ST_NO_PRODUCT;

    printf("QUERY %s %s price=", p->id, p->name);
    if (p->price < 0) printf("none");
    else              printf("%d", p->price);
    printf(" stock=%d\n", product_stock(p));

    for (b = p->head; b != NULL; b = b->next)
        printf("  #%d qty=%d cost=%d\n", b->batch_id, b->qty, b->unit_cost);
    return ST_OK;
}

void store_report(Store *s) {
    Product *p;

    printf("REPORT\n");
    for (p = s->products; p != NULL; p = p->next) {
        int stock = product_stock(p);
        int value = 0;
        Batch *b;
        if (stock <= 0) continue;
        for (b = p->head; b != NULL; b = b->next) value += b->qty * b->unit_cost;
        printf("  %s stock=%d value=%d\n", p->id, stock, value);
    }
    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", s->revenue - s->cogs - s->gift_cost);
}



int store_save(Store *s, const char *file) {
    FILE *fp = fopen(file, "w");
    Product *p;
    Batch *b;
    int nproducts = 0, nbatches = 0;

    if (fp == NULL) return ST_FILE_OPEN;

    for (p = s->products; p != NULL; p = p->next) {
        nproducts++;
        for (b = p->head; b != NULL; b = b->next)
            if (b->qty > 0) nbatches++;
    }

    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);

    fprintf(fp, "PRODUCTS %d\n", nproducts);
    for (p = s->products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->id, p->price);
        fprintf(fp, "%s\n", p->name);             
    }

    fprintf(fp, "PROMO %d\n", s->promo.active ? 1 : 0);
    if (s->promo.active)
        fprintf(fp, "%s %d %s %d\n", s->promo.a, s->promo.n, s->promo.b, s->promo.p);

    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);

    fprintf(fp, "BATCHES %d\n", nbatches);
    for (p = s->products; p != NULL; p = p->next)
        for (b = p->head; b != NULL; b = b->next)
            if (b->qty > 0)
                fprintf(fp, "%s %d %d %d\n", p->id, b->batch_id, b->qty, b->unit_cost);

    fclose(fp);
    return ST_OK;
}


static int read_line(FILE *fp, char *buf, size_t size) {
    if (fgets(buf, (int)size, fp) == NULL) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}


int store_load(Store *s, const char *file) {
    FILE *fp = fopen(file, "r");
    Store fresh;
    char line[256];
    int i, n;

    if (fp == NULL) return ST_FILE_OPEN;     

    store_init(&fresh);

    if (read_line(fp, line, sizeof line))
        sscanf(line, "NEXT_BATCH %d", &fresh.next_batch_id);

    n = 0;
    if (read_line(fp, line, sizeof line)) sscanf(line, "PRODUCTS %d", &n);
    for (i = 0; i < n; i++) {
        char pid[ID_LEN];
        int price = -1;
        Product *p;
        if (!read_line(fp, line, sizeof line)) break;
        sscanf(line, "%15s %d", pid, &price);
        if (!read_line(fp, line, sizeof line)) break;     
        p = insert_product(&fresh, pid, line, strlen(line));
        p->price = price;
    }

    n = 0;
    if (read_line(fp, line, sizeof line)) sscanf(line, "PROMO %d", &n);
    if (n == 1 && read_line(fp, line, sizeof line)) {
        sscanf(line, "%15s %d %15s %d",
               fresh.promo.a, &fresh.promo.n, fresh.promo.b, &fresh.promo.p);
        fresh.promo.active = 1;
    }

    if (read_line(fp, line, sizeof line))
        sscanf(line, "TOTALS %d %d %d", &fresh.revenue, &fresh.cogs, &fresh.gift_cost);

    n = 0;
    if (read_line(fp, line, sizeof line)) sscanf(line, "BATCHES %d", &n);
    for (i = 0; i < n; i++) {
        char pid[ID_LEN];
        int bid, qty, cost;
        Product *p;
        if (!read_line(fp, line, sizeof line)) break;
        if (sscanf(line, "%15s %d %d %d", pid, &bid, &qty, &cost) != 4) continue;
        p = find_product(&fresh, pid);
        if (p != NULL) append_batch_id(p, bid, qty, cost);  /* 保留批次 ID 與 FIFO 順序 */
    }

    fclose(fp);

    store_free(s);        
    *s = fresh;           
    return ST_OK;
}