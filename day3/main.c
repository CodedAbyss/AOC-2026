#include <stdbool.h>
#include <stdio.h>
#include "util.h"
i32 main() {
    bool grid[141][141] = {0};
    int sz = 141;
    char line[200];
    FILE *fp = fopen("input.txt", "rb");
    for(i32 y = 0; fgets(line, sizeof(line), fp); y++) {
        for(i32 x = 0; line[x] == '.' || line[x] == '#'; x++) {
            if(line[x] == '.') continue;
            grid[x][y] = true;
        }
    }
    int p1 = 0;
    int p2 = 0;
    for(i32 y = 0; y < sz; y++) {
        for(i32 x = 0; x < sz; x++) {
            for(i32 j = 1; j < sz - x && j < sz - y; j++) {
                for(i32 k = 0; k < j; k++) {
                    if(grid[x+k][y] && grid[x+j][y+k] && grid[x][y+j-k] && grid[x+j-k][y+j]) {
                        p1 += k == 0;
                        p2++;
                    }
                }
            }
        }
    }
    printf("P1: %d\n", p1);
    printf("P2: %d\n", p2);
}