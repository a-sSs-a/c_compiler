#include <stdio.h>

struct X{
    char a;
    char b;
    char c;
};
#define align_pow2(x, b) (((x) + (b) - 1) & (~((b) - 1)))
int main()
{
    struct X a[2];
    printf("%d\n", sizeof(a));
    char b;
    printf("%d\n", align_pow2(sizeof(a), 1));

}
