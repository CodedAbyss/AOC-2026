#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "util.h"


char tmp[] = {
    ['r'] = 0,
    ['o'] = 1,
    ['y'] = 2,
    ['g'] = 3,
    ['b'] = 4,
    ['v'] = 5,
};

i32 main() {
    i32 hist[6] = {0};
    FILE *fp = fopen("input.txt", "rb");
    fseek(fp, 0, SEEK_END);
    i32 size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *program = malloc(size + 1);
    fread(program, 1, size, fp);
    program[size] = '\0';
    fclose(fp);
    u32 p1 = 0, p2 = 0;
    char *inst = program;
    for(; *inst; inst++) {
        i32 id = tmp[*inst];
        hist[id]++;
        p1 += ((id - p1 % 6 + 11) % 6) + 1;    
    }
    printf("P1: %d\n", p1);
    for(u32 bits = 0, k = 0; bits != 0b111111; k = (k+5) % 6) {
        if(bits & (1 << k)) continue;
        bits |= (1 << k);
        if(hist[k] == 0) continue;
        p2 += hist[k] * 6 - 1;
    }
    printf("P2: %d\n", p2);
    return 0;
}