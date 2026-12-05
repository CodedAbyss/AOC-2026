#include <stdio.h>
#include "util.h"

MAKE_BRSORT(brsort_i32_i32, i32, i32)

#define CNT 1000
i32 main() {
    char line[16];
    FILE *fp = fopen("input.txt", "rb");
    i32 cnt[CNT] = { 0 }, idx[CNT] = { 0 }, num;
    for(i32 i = 0; i < CNT; i++) idx[i] = i;
    while(fgets(line, sizeof(line), fp)) {
        if(sscanf(line, "%d", &num) != 1) continue;
        cnt[num]++;
    }
    brsort_i32_i32(cnt, 1 << (32 - LZCNT(CNT - 1)), idx, CNT);
    i32 p1 = idx[CNT - 1] * idx[CNT - 2] * idx[CNT - 3];
    for(num = 0; cnt[num] < 1; num++);
    i32 p2 = idx[num] * idx[num + 1] * idx[num + 2];
    printf("P1: %d\n", p1);
    printf("P2: %d\n", p2);
}