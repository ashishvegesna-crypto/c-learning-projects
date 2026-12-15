/* Day 4: a tiny bank account
 *
 * A menu program: check the balance, deposit, withdraw and see the
 * last transactions. Money is kept in paise (whole numbers), because
 * float cannot store amounts like 0.10 exactly.
 *     Rs 12.50 is stored as 1250 paise.
 *
 * Shows: a struct, passing a pointer to a struct (->), an array used
 *        as a history, and a menu loop with switch.
 *        Nothing is saved to a file: the account starts again each time.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strlen */

#define HISTORY_SIZE 5
#define MAX_AMOUNT 10000000LL      /* Rs 1,00,000 in paise */

typedef struct {
    long long balance;                      /* in paise            */
    char history[HISTORY_SIZE][40];         /* the last few entries */
    int history_count;                      /* how many are stored  */
} Account;

/* Ask for a whole number between min and max. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

/* Ask for an amount in rupees, like 250 or 99.50 (at most two decimals).
 * Returns it in paise. Asks again for anything else. */
long long ask_amount(const char *question)
{
    char line[100];

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }

        int rupees = 0, paise = 0, digits_after = 0, ok = 1, seen_digit = 0;
        int i = 0, in_paise = 0;
        for (; line[i] != '\0' && line[i] != '\n' && line[i] != '\r'; i++) {
            char ch = line[i];
            if (ch >= '0' && ch <= '9') {
                seen_digit = 1;
                if (!in_paise) {
                    rupees = rupees * 10 + (ch - '0');
                    if (rupees > 1000000) {      /* far too big, stop early */
                        ok = 0;
                        break;
                    }
                } else if (++digits_after <= 2) {
                    paise = paise * 10 + (ch - '0');
                } else {
                    ok = 0;
                }
            } else if (ch == '.' && !in_paise) {
                in_paise = 1;
            } else {
                ok = 0;
                break;
            }
        }
        if (digits_after == 1) {
            paise *= 10;                         /* "99.5" means 50 paise */
        }
        long long total = rupees * 100LL + paise;
        if (ok && seen_digit && total > 0 && total <= MAX_AMOUNT) {
            return total;
        }
        printf("  Please type an amount above 0 and up to 100000, with at most 2 decimals.\n");
    }
}

/* Write an amount in paise as rupees, like 1250 -> "12.50". */
void show_money(char *out, long long paise)
{
    sprintf(out, "%lld.%02lld", paise / 100, paise % 100);
}

/* Remember an entry. When the list is full, the oldest one is dropped. */
void add_history(Account *a, const char *kind, long long paise)
{
    if (a->history_count == HISTORY_SIZE) {
        for (int i = 1; i < HISTORY_SIZE; i++) {
            strcpy(a->history[i - 1], a->history[i]);
        }
        a->history_count--;
    }
    char money[30];
    show_money(money, paise);
    sprintf(a->history[a->history_count++], "%-10s Rs %s", kind, money);
}

int main(void)
{
    Account account = { 0 };       /* every field starts at zero */
    int choice;

    printf("Tiny bank account (amounts in rupees, up to 100000 per go)\n");
    do {
        printf("\n1. Balance  2. Deposit  3. Withdraw  4. Last transactions  0. Exit\n");
        choice = ask_whole("Choose: ", 0, 4);

        if (choice == 1) {
            char money[30];
            show_money(money, account.balance);
            printf("Balance: Rs %s\n", money);
        } else if (choice == 2) {
            long long amount = ask_amount("Deposit amount: Rs ");
            if (account.balance + amount > MAX_AMOUNT * 10) {
                printf("Sorry, that would make the balance too big for this program.\n");
            } else {
                account.balance += amount;
                add_history(&account, "Deposit", amount);
                printf("Deposited. ");
                char money[30];
                show_money(money, account.balance);
                printf("New balance: Rs %s\n", money);
            }
        } else if (choice == 3) {
            long long amount = ask_amount("Withdraw amount: Rs ");
            if (amount > account.balance) {
                printf("Not enough money. You cannot withdraw more than the balance.\n");
            } else {
                account.balance -= amount;
                add_history(&account, "Withdrawal", amount);
                printf("Withdrawn. ");
                char money[30];
                show_money(money, account.balance);
                printf("New balance: Rs %s\n", money);
            }
        } else if (choice == 4) {
            if (account.history_count == 0) {
                printf("No transactions yet.\n");
            }
            for (int i = 0; i < account.history_count; i++) {
                printf("  %d. %s\n", i + 1, account.history[i]);
            }
        }
    } while (choice != 0);

    printf("Goodbye!\n");
    return 0;
}
