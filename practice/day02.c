/* Day 2: printing a star triangle with nested for loops */

#include <stdio.h>

int main (){
    int i,j;
    for(i=0;i<=6;i++){
        for(j=0;j<=i;j++){
            printf("*");

        }
        printf("\n");

    }

    return 0;
}
