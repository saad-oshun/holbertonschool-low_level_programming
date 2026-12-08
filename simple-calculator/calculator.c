#include <stdio.h>

void show_menu(void)
{
    printf("1) Add\n");
    printf("2) Subtract\n");
    printf("3) Multiply\n");
    printf("4) Divide\n");
    printf("0) Quit\n");
    printf("Choice: ");
}

int main(void)
{
    int choice;
    double a, b;

    printf("Simple Calculator\n");

    while (1)
    {
        show_menu();

        if (scanf("%d", &choice) != 1)
            return (0);

        if (choice == 0)
        {
            printf("Bye!\n");
            break;
        }

        if (choice < 1 || choice > 4)
        {
            printf("Invalid choice\n");
            continue;
        }

        printf("A: ");
        if (scanf("%lf", &a) != 1)
            return (0);

        printf("B: ");
        if (scanf("%lf", &b) != 1)
            return (0);

        switch (choice)
        {
            case 1:
                printf("Result: %g\n", a + b);
                break;

            case 2:
                printf("Result: %g\n", a - b);
                break;

            case 3:
                printf("Result: %g\n", a * b);
                break;

            case 4:
                if (b == 0)
                    printf("Error: division by zero\n");
                else
                    printf("Result: %g\n", a / b);
                break;
        }
    }

    return (0);
}
