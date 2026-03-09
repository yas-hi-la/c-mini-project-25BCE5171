/*
Project Title: Expense and Budget tracker
Student Name: M.YASHILA
Register No: 25BCE5171
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_NOTES      100
#define MAX_STR        64
#define MAX_LINE       256

#define CONFIG_FILE    "config.txt"
#define BUDGET_FILE    "budget.csv"
#define EXPENSES_FILE  "expenses.csv"

/* ── STRUCTS ── */
typedef struct {
    char   category[MAX_STR];
    char   note[MAX_STR];     /* empty string = category-pool row */
    double balance;
} BudgetEntry;

typedef struct {
    char   date[MAX_STR];
    char   category[MAX_STR];
    char   note[MAX_STR];
    double amount;
} Expense;

/* ── GLOBALS ── */
static double      g_income      = 0.0;
static int         g_month       = 0;
static BudgetEntry g_budget[MAX_NOTES];
static int         g_budgetCount = 0;

/* ── HELPERS ── */
void getCurrentDate(char *buf) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    sprintf(buf, "%02d/%02d/%04d",
            tm_info->tm_mday, tm_info->tm_mon + 1, tm_info->tm_year + 1900);
}

void getCurrentTime(char *buf) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    sprintf(buf, "%02d:%02d:%02d",
            tm_info->tm_hour, tm_info->tm_min, tm_info->tm_sec);
}

void trimStr(char *s) {
    int len = (int)strlen(s);
    while (len > 0 && (s[len-1]=='\n' || s[len-1]=='\r' || s[len-1]==' '))
        s[--len] = '\0';
}

/* Find index of category-pool row (note==""), or -1 */
int findCategoryPool(const char *cat) {
    for (int i = 0; i < g_budgetCount; i++)
        if (strcasecmp(g_budget[i].category, cat)==0 && strlen(g_budget[i].note)==0)
            return i;
    return -1;
}

/* Find index of a note-level row, or -1 */
int findNoteEntry(const char *cat, const char *note) {
    for (int i = 0; i < g_budgetCount; i++)
        if (strcasecmp(g_budget[i].category, cat)==0 &&
            strcasecmp(g_budget[i].note,     note)==0 &&
            strlen(g_budget[i].note) > 0)
            return i;
    return -1;
}

/* ── FUNCTION 1: Load / Save config.txt ── */
int loadConfig(void) {
    FILE *fp = fopen(CONFIG_FILE, "r");
    if (!fp) return 0;
    fscanf(fp, "income = %lf\n", &g_income);
    fscanf(fp, "month = %d\n",   &g_month);
    fclose(fp);
    return 1;
}

void saveConfig(void) {
    FILE *fp = fopen(CONFIG_FILE, "w");
    if (!fp) { printf("Error saving config!\n"); return; }
    fprintf(fp, "income = %.2f\n", g_income);
    fprintf(fp, "month = %d\n",    g_month);
    fclose(fp);
}

/* ── FUNCTION 2: Load / Save budget.csv ── */
void loadBudget(void) {
    g_budgetCount = 0;
    FILE *fp = fopen(BUDGET_FILE, "r");
    if (!fp) return;
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), fp)) {
        trimStr(line);
        if (strlen(line) == 0) continue;
        BudgetEntry e;
        /* Pool row: Category,,Balance */
        if (sscanf(line, "%63[^,],,%lf", e.category, &e.balance) == 2) {
            e.note[0] = '\0';
            g_budget[g_budgetCount++] = e;
            continue;
        }
        /* Note row: Category,Note,Balance */
        if (sscanf(line, "%63[^,],%63[^,],%lf",
                   e.category, e.note, &e.balance) == 3 && strlen(e.note) > 0)
            g_budget[g_budgetCount++] = e;
    }
    fclose(fp);
}

void saveBudget(void) {
    FILE *fp = fopen(BUDGET_FILE, "w");
    if (!fp) { printf("Error saving budget!\n"); return; }
    for (int i = 0; i < g_budgetCount; i++) {
        if (strlen(g_budget[i].note) == 0)
            fprintf(fp, "%s,,%.2f\n", g_budget[i].category, g_budget[i].balance);
        else
            fprintf(fp, "%s,%s,%.2f\n",
                    g_budget[i].category, g_budget[i].note, g_budget[i].balance);
    }
    fclose(fp);
}

/* ── FUNCTION 3: Initialise fresh month (no default notes) ── */
void initNewMonth(void) {
    g_budgetCount = 0;

    strcpy(g_budget[0].category, "Fundamentals"); g_budget[0].note[0]='\0'; g_budget[0].balance = g_income * 0.50;
    strcpy(g_budget[1].category, "Future");        g_budget[1].note[0]='\0'; g_budget[1].balance = g_income * 0.30;
    strcpy(g_budget[2].category, "Fun");            g_budget[2].note[0]='\0'; g_budget[2].balance = g_income * 0.20;
    g_budgetCount = 3;

    saveBudget();
    saveConfig();
}

/* ── FUNCTION 4: Add an expense ── */
void addExpense(void) {
    char   date[MAX_STR], category[MAX_STR], note[MAX_STR];
    double amount = 0.0;

    getCurrentDate(date);
    printf("\n--- Add Expense ---\n");
    printf("=> Date: %s\n", date);

    /* Category */
    while (1) {
        printf("=> Category (Fundamentals / Future / Fun): ");
        fgets(category, sizeof(category), stdin);
        trimStr(category);
        if      (strcasecmp(category,"Fundamentals")==0) { strcpy(category,"Fundamentals"); break; }
        else if (strcasecmp(category,"Future")==0)        { strcpy(category,"Future");        break; }
        else if (strcasecmp(category,"Fun")==0)            { strcpy(category,"Fun");            break; }
        printf("   Invalid category! Enter Fundamentals, Future, or Fun.\n");
    }

    /* Note */
    printf("=> Note: ");
    fgets(note, sizeof(note), stdin);
    trimStr(note);
    if (strlen(note) == 0) { printf("   Note cannot be empty.\n"); return; }

    /* Amount */
    while (1) {
        printf("=> Amount: Rs. ");
        if (scanf("%lf", &amount) == 1 && amount > 0) {
            while(getchar() != '\n') {}
            break;
        }
        printf("   Invalid amount! Enter a positive number.\n");
        while (getchar() != '\n');
    }

    int poolIdx = findCategoryPool(category);
    int noteIdx = findNoteEntry(category, note);

    if (noteIdx == -1) {
        /* Brand-new note */
        if (poolIdx != -1 && amount > g_budget[poolIdx].balance)
            printf("   *** WARNING: Rs. %.2f exceeds remaining pool for %s (Rs. %.2f)! ***\n",
                   amount, category, g_budget[poolIdx].balance);

        strcpy(g_budget[g_budgetCount].category, category);
        strcpy(g_budget[g_budgetCount].note,     note);
        g_budget[g_budgetCount].balance = -amount;
        g_budgetCount++;
    } else {
        if (amount > g_budget[noteIdx].balance)
            printf("   *** WARNING: Rs. %.2f exceeds remaining for %s > %s (Rs. %.2f)! ***\n",
                   amount, category, note, g_budget[noteIdx].balance);
        g_budget[noteIdx].balance -= amount;
    }

    /* Deduct from category pool */
    if (poolIdx != -1) g_budget[poolIdx].balance -= amount;

    saveBudget();

    FILE *fp = fopen(EXPENSES_FILE, "a");
    if (!fp) { printf("   Error opening expenses file!\n"); return; }
    fprintf(fp, "%s,%s,%s,%.2f\n", date, category, note, amount);
    fclose(fp);

    printf("   Expense recorded successfully!\n");
}

/* ── FUNCTION 5: Show category-wise totals ── */
void showCategoryTotals(void) {
    printf("\n--- Category-Wise Budget Summary ---\n");
    const char *cats[]    = {"Fundamentals", "Future", "Fun"};
    double      planned[] = { g_income*0.50,  g_income*0.30, g_income*0.20 };

    for (int c = 0; c < 3; c++) {
        int    poolIdx = findCategoryPool(cats[c]);
        double poolBal = (poolIdx != -1) ? g_budget[poolIdx].balance : planned[c];

        printf("\n=> %-14s  Planned: Rs. %-10.2f  Remaining Pool: Rs. %.2f\n",
               cats[c], planned[c], poolBal);
        printf("   %-24s %s\n", "Note", "Remaining (Rs.)");
        printf("   ------------------------------------------\n");

        int any = 0;
        for (int i = 0; i < g_budgetCount; i++) {
            if (strlen(g_budget[i].note)==0) continue;
            if (strcasecmp(g_budget[i].category, cats[c])==0) {
                printf("   %-24s %.2f\n", g_budget[i].note, g_budget[i].balance);
                any = 1;
            }
        }
        if (!any) printf("   (no notes yet)\n");
    }
}

/* ── FUNCTION 6: Search by date ── */
void searchByDate(void) {
    char target[MAX_STR];
    printf("\nEnter date (dd/mm/yyyy): ");
    fgets(target, sizeof(target), stdin);
    trimStr(target);

    if (strlen(target)!=10 || target[2]!='/' || target[5]!='/') {
        printf("   Invalid date format! Use dd/mm/yyyy.\n"); return;
    }

    FILE *fp = fopen(EXPENSES_FILE, "r");
    if (!fp) { printf("   No expenses recorded yet.\n"); return; }

    char line[MAX_LINE]; int found = 0;
    printf("\n--- Expenses on %s ---\n", target);
    printf("%-14s %-16s %-24s %s\n", "Date","Category","Note","Amount (Rs.)");
    printf("------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp)) {
        trimStr(line);
        Expense e;
        if (sscanf(line,"%10[^,],%63[^,],%63[^,],%lf",
                   e.date,e.category,e.note,&e.amount)==4 && strcmp(e.date,target)==0) {
            printf("%-14s %-16s %-24s %.2f\n", e.date,e.category,e.note,e.amount);
            found = 1;
        }
    }
    fclose(fp);
    if (!found) printf("   There are no expenses on %s.\n", target);
}

/* ── FUNCTION 7: Search by category + note ── */
void searchByCategoryNote(void) {
    char category[MAX_STR], note[MAX_STR];

    while (1) {
        printf("\nEnter the category (Fundamentals / Future / Fun): ");
        fgets(category, sizeof(category), stdin);
        trimStr(category);
        if      (strcasecmp(category,"Fundamentals")==0) { strcpy(category,"Fundamentals"); break; }
        else if (strcasecmp(category,"Future")==0)        { strcpy(category,"Future");        break; }
        else if (strcasecmp(category,"Fun")==0)            { strcpy(category,"Fun");            break; }
        printf("   Invalid category!\n");
    }

    printf("Enter the note: ");
    fgets(note, sizeof(note), stdin);
    trimStr(note);
    if (strlen(note)==0) { printf("   Note cannot be empty.\n"); return; }

    FILE *fp = fopen(EXPENSES_FILE, "r");
    if (!fp) { printf("   No expenses recorded yet.\n"); return; }

    char line[MAX_LINE]; int found = 0;
    printf("\n--- Expenses for %s > %s ---\n", category, note);
    printf("%-14s %-16s %-24s %s\n", "Date","Category","Note","Amount (Rs.)");
    printf("------------------------------------------------------------\n");

    while (fgets(line, sizeof(line), fp)) {
        trimStr(line);
        Expense e;
        if (sscanf(line,"%10[^,],%63[^,],%63[^,],%lf",
                   e.date,e.category,e.note,&e.amount)==4 &&
            strcasecmp(e.category,category)==0 && strcasecmp(e.note,note)==0) {
            printf("%-14s %-16s %-24s %.2f\n", e.date,e.category,e.note,e.amount);
            found = 1;
        }
    }
    fclose(fp);
    if (!found) printf("   Invalid Input / No matching expenses found.\n");
}

/* ── FUNCTION 8: Monthly overview ── */
void showMonthlyOverview(void) {
    int month;
    printf("\nEnter the month (1-12): ");
    if (scanf("%d",&month)!=1 || month<1 || month>12) {
        printf("   Invalid month given!\n");
        while(getchar() != '\n') {}
        return;
    }
    while (getchar()!='\n');

    if (month != g_month){
        printf("There are no records for month %d\n", month);
        return;
    }
    
    printf("\n--- Monthly Overview: Month %d ---\n", month);
    printf("Total Income for Month %d: Rs. %.2f\n\n", month, g_income);

    const char *cats[] = {"Fundamentals","Future","Fun"};
    for (int c = 0; c < 3; c++) {
        printf("=> %s\n", cats[c]);
        int any = 0;
        for (int i = 0; i < g_budgetCount; i++) {
            if (strlen(g_budget[i].note)==0) continue;
            if (strcasecmp(g_budget[i].category, cats[c])==0) {
                printf("   Note: %-24s  Remaining: Rs. %.2f\n",
                       g_budget[i].note, g_budget[i].balance);
                any = 1;
            }
        }
        if (!any) printf("   (no notes yet)\n");
        printf("\n");
    }
}

/* ── FUNCTION 9: Print banner ── */
void printBanner(void) {
    char d[MAX_STR], t[MAX_STR];
    getCurrentDate(d); getCurrentTime(t);
    printf("\n");
    printf("============================================================\n");
    printf("  %s    WELCOME TO EXPENSE AND BUDGET TRACKER    %s\n", d, t);
    printf("============================================================\n");
}

/* ── FUNCTION 10: Print menu ── */
void printMenu(void) {
    printf("\nWhat do you want to do today?\n");
    printf("  1. Add Expenses\n");
    printf("  2. Show Category-Wise Totals [Fundamentals, Future, Fun]\n");
    printf("  3. Search Expenses by Date\n");
    printf("  4. Search Expenses by Category\n");
    printf("  5. Show Monthly Overview\n");
    printf("  6. Exit\n");
    printf("Enter your choice: ");
}

/* ── MAIN ── */
int main(void) {
    printBanner();

    int hasConfig = loadConfig();
    loadBudget();

    if (!hasConfig || g_income <= 0) {
        printf("\nNo existing data found for this month.\n");

        time_t t = time(NULL);
        struct tm *tm_info = localtime(&t);
        g_month = tm_info->tm_mon + 1;

        while (1) {
            printf("Enter the income for this month: Rs. ");
            if (scanf("%lf",&g_income)==1 && g_income>0) {
            while(getchar() != '\n') {}
            break;
        }
            printf("   Invalid income! Enter a positive number.\n");
            while (getchar()!='\n');
        }

        printf("\nSplit Rs. %.2f as per 50/30/20 rule:-\n", g_income);
        printf("  * Fundamentals (Needs)  - 50%%  =  Rs. %.2f\n", g_income*0.50);
        printf("  * Future      (Savings) - 30%%  =  Rs. %.2f\n", g_income*0.30);
        printf("  * Fun         (Wants)   - 20%%  =  Rs. %.2f\n", g_income*0.20);
        printf("\nYour goal for this month:\n");
        printf("  Fundamentals = Rs. %.2f\n", g_income*0.50);
        printf("  Future       = Rs. %.2f\n", g_income*0.30);
        printf("  Fun          = Rs. %.2f\n", g_income*0.20);

        initNewMonth();
    }

    int choice;
    do {
        printMenu();
        if (scanf("%d",&choice)!=1) {
            printf("   Invalid Choice! Enter a number between 1 and 6.\n");
            while(getchar()!='\n'){}
            choice=0; continue;
        }
        while (getchar()!='\n');

        switch (choice) {
            case 1: addExpense();           break;
            case 2: showCategoryTotals();   break;
            case 3: searchByDate();         break;
            case 4: searchByCategoryNote(); break;
            case 5: showMonthlyOverview();  break;
            case 6:
                printf("\nThank you for using our program! :)\n");
                printf("Happy Budgeting!\n\n");
                break;
            default:
                printf("   Invalid Choice! Enter a number between 1 and 6.\n");
        }
    } while (choice != 6);

    return 0;
}