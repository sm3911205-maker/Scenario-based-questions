
#include <stdio.h>
struct Point { int x, y; };
void swap(struct Point *a, struct Point *b) {
struct Point temp = *a;
*a = *b;
*b = temp;
}
void show(struct Point r[], int n) {
for (int i = 0; i < n; i++)
printf("Stop %d: (%d, %d)\n", i + 1, r[i].x, r[i].y);
}
int main() {
struct Point route[4] = {{2, 3}, {5, 7}, {8, 1}, {6, 4}};
int a, b;
printf("Planned route\n");
show(route, 4);
printf("Enter two stop numbers to swap: ");
if (scanf("%d %d", &a, &b) != 2 || a < 1 || a > 4 || b < 1 || b > 4) {
printf("Invalid stop number\n");
return 1;
}
swap(&route[a - 1], &route[b - 1]); /* done just before delivery */
printf("Final delivery route\n");
show(route, 4);
return 0;
}
