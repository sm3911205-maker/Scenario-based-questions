#include <stdio.h>
int main() {
int n, i, j;
printf("Enter number of rows: ");
scanf("%d", &n);
for (i = 1; i <= n; i++) { /* picks the row */
for (j = 1; j <= i; j++) { /* row i gets i numbers */
printf("%d ", i % 2);
}
printf("\n");
}
return 0;
}
