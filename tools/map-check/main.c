/* 地图体检：镇民站位、出入口和能点的东西走不走得到。用法：build/mapcheck */
#include "df_core.h"
#include <stdio.h>

static int n;
static void out(const char *m) { printf("%s\n", m); n++; }
static void nolog(const char *m) { (void)m; }

int main(void)
{
    df_platform pf = {nolog, NULL, NULL, NULL};
    df_init(&pf);
    df_debug_check_maps(out);
    printf("一共 %d 处\n", n);
    return n != 0;
}
