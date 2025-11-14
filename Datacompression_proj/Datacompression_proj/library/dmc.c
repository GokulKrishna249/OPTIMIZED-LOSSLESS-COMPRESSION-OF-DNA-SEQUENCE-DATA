#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ----------------------------
   Dynamic Markov Compression
   Simplified educational version
   ---------------------------- */

#define MAX_MEM 0x1000000

typedef struct node {
    float p;
    struct node *next[2];
} NODE;

NODE *table;
NODE *current;
int memsize = MAX_MEM;
int nodes_used = 0;

// ---------- Predictor Initialization ----------
void pinit(int memsize) {
    table = (NODE *) malloc(memsize * sizeof(NODE));
    if (!table) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }

    table[0].p = 0.5f;
    table[0].next[0] = table;
    table[0].next[1] = table;
    current = table;
    nodes_used = 1;
}

// ---------- Predictor Update ----------
void pupdate(int b) {
    NODE *new_node;

    if (nodes_used + 1 >= memsize) {
        fprintf(stderr, "Out of memory. Resetting model.\n");
        nodes_used = 1;
        current = table;
        return;
    }

    new_node = &table[nodes_used++];
    new_node->p = 0.5f;
    new_node->next[0] = current->next[0];
    new_node->next[1] = current->next[1];
    current->next[b] = new_node;

    if (b)
        current->p += (1.0f - current->p) / 32.0f;
    else
        current->p -= current->p / 32.0f;

    current = new_node;
}

// ---------- Predictor Flush ----------
void pflush(void) {
    if (table) free(table);
    table = NULL;
    current = NULL;
}

// ---------- Predictor Reset ----------
void preset(void) {
    current = table;
}

// ---------- Predictor Predict ----------
float predict(void) {
    return current->p;
}

// ---------- Compression ----------
void comp(void) {
    int c;
    float x = 0.0f, y = 1.0f, p, mid;

    while ((c = getchar()) != EOF) {
        for (int i = 7; i >= 0; i--) {
            int bit = (c >> i) & 1;
            p = predict();
            mid = x + (y - x) * p;

            if (bit)
                x = mid;
            else
                y = mid;

            while ((x >= 0.5f) || (y <= 0.5f)) {
                if (y <= 0.5f) {
                    putchar('0');
                    x *= 2.0f;
                    y *= 2.0f;
                } else {
                    putchar('1');
                    x = 2.0f * (x - 0.5f);
                    y = 2.0f * (y - 0.5f);
                }
            }

            pupdate(bit);
        }
    }
    putchar('\n');
}

// ---------- Decompression ----------
void decomp(void) {
    float x = 0.0f, y = 1.0f, v = 0.0f, p, mid;
    int bit, c = 0;

    for (int j = 0; j < 8; j++) {
        int ch = getchar();
        if (ch == EOF) return;
        bit = (ch == '1');
        v = 2.0f * v + bit;
    }
    v /= 256.0f;

    while (1) {
        for (int i = 0, c = 0; i < 8; i++) {
            p = predict();
            mid = x + (y - x) * p;
            bit = (v >= mid);
            if (bit)
                x = mid;
            else
                y = mid;

            while ((x >= 0.5f) || (y <= 0.5f)) {
                int ch = getchar();
                if (ch == EOF) return;
                bit = (ch == '1');
                v = 2.0f * v + bit;
                if (y <= 0.5f) {
                    x *= 2.0f;
                    y *= 2.0f;
                } else {
                    x = 2.0f * (x - 0.5f);
                    y = 2.0f * (y - 0.5f);
                }
                v -= (int)v;
            }

            pupdate(bit);
            c = (c << 1) | bit;
        }

        putchar(c);
    }
}

// ---------- Main ----------
int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s [c|d]\n", argv[0]);
        return 1;
    }

    pinit(memsize);

    if (argv[1][0] == 'c') {
        comp();   // Compress
    } else if (argv[1][0] == 'd') {
        decomp(); // Decompress
    } else {
        fprintf(stderr, "Invalid mode. Use 'c' for compress or 'd' for decompress.\n");
    }

    pflush();
    return 0;
}
