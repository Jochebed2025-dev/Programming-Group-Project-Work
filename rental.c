#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "struct.h"
#include <string.h>

int show_rental_menu(void)
{
    int choice;

    printf("\n--- RENTALS & RETURNS ---\n");
    printf("1. Rent a vehicle\n");
    printf("2. Return a vehicle\n");
    printf("3. List active rentals\n");
    printf("0. Back to main menu\n");

    if (read_int("Your choice: ", 0, 3, &choice) != OK)
    {
        return 0;
    }
    return choice;
}

int days_in_month(int month, int year)
{
    switch (month)
    {
    case 2:
        if ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)
        {
            return 29;
        }
        return 28;
    case 4:
    case 6:
    case 9:
    case 11:
        return 30;
    default:
        return 31;
    }
}

Rental *add_rental(Rental *head, Rental data)
{

    // ASSIGNMENT OF MEMORY
    Rental *node = malloc(sizeof(Rental));
    if (node == NULL)
    {
        return NULL;
    }

    *node = data;
    node->next = head;

    return node;
}

Rental *find_active_rental(Rental *head, int vehicle_id)
{
    Rental *current = head;

    while (current != NULL)
    {
        if (current->active && current->vehicle_id == vehicle_id)
        {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

float calculate_rental_cost(const Vehicle *v, int days, bool insurance)
{
    float total = v->price_per_day * days;
    if (insurance)
    {
        total += insurance_per_day(v->category) * days;
    }
    return total;
}

void free_rentals(Rental *head)
{
    Rental *current = head;

    while (current != NULL)
    {
        Rental *next = current->next;
        free(current);
        current = next;
    }
}

int process_payment(Payment *p, float amount_due)
{
    char line[50];
    char method = ' ';

    printf("\n--- PAYMENT ---\n");
    printf("Amount due: %.2f EUR\n", amount_due);

    // ASK FOR THE METHOD UNTIL IT IS C OR H
    do
    {
        printf("Payment method (C = card, H = cash): ");
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, " %c", &method) != 1)
        {
            method = ' ';
        }
        if (method == 'c')
        {
            method = 'C';
        }
        if (method == 'h')
        {
            method = 'H';
        }
    } while (method != 'C' && method != 'H');

    p->method = method;

    switch (method)
    {
    case 'C':
    {
        // CARD: READ AS TEXT, CHECK 16 DIGITS
        char card[50];
        printf("Card number (16 digits): ");
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, "%49s", card) != 1)
        {
            printf("Error: no card number entered.\n");
            return ERR_INVALID;
        }
        if (strlen(card) != CARD_DIGITS)
        {
            printf("Error: the card number must have exactly %d digits.\n", CARD_DIGITS);
            return ERR_INVALID;
        }
        for (int i = 0; i < CARD_DIGITS; i++)
        {
            if (card[i] < '0' || card[i] > '9')
            {
                printf("Error: the card number may only contain digits.\n");
                return ERR_INVALID;
            }
        }
        strcpy(p->details.card_number, card);
        printf("Card payment accepted.\n");
        return OK;
    }
    case 'H':
    {
        // CASH: READ THE AMOUNT, CHECK IT IS ENOUGH, PRINT CHANGE
        float cash;
        printf("Cash given (EUR): ");
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, "%f", &cash) != 1)
        {
            printf("Error: the amount must be a number.\n");
            return ERR_INVALID;
        }
        if (cash < amount_due)
        {
            printf("Error: not enough cash (%.2f EUR is due).\n", amount_due);
            return ERR_INVALID;
        }
        p->details.cash_given = cash;
        printf("Change: %.2f EUR\n", cash - amount_due);
        return OK;
    }
    default:
        return ERR_INVALID;
    }
}

float calculate_late_fee(const Vehicle *v, int booked, int actual)
{
    if (actual <= booked)
    {
        return 0.0f;
    }
    return (actual - booked) * v->price_per_day * LATE_FEE_FACTOR;
}

Rental *rent_vehicle(Vehicle *fleet, int vehicle_count,
                     Customer *customers, int customer_count,
                     Rental *head)
{
    char line[50];

    // R1: ASK FOR CUSTOMER ID
    int customer_id;
    printf("Enter customer ID: ");
    fgets(line, sizeof(line), stdin);
    if (sscanf(line, "%d", &customer_id) != 1)
    {
        printf("Error: the ID must be a number.\n");
        return head;
    }

    // R1: THE CUSTOMER MUST EXIST
    Customer *customer = find_customer_by_id(customers, customer_count, customer_id);
    if (customer == NULL)
    {
        printf("Error: customer not found.\n");
        return head;
    }

    // R1: ASK FOR VEHICLE ID
    int vehicle_id;
    printf("Enter vehicle ID: ");
    fgets(line, sizeof(line), stdin);
    if (sscanf(line, "%d", &vehicle_id) != 1)
    {
        printf("Error: the ID must be a number.\n");
        return head;
    }

    // R1: THE VEHICLE MUST EXIST AND BE AVAILABLE
    Vehicle *vehicle = find_vehicle_by_id(fleet, vehicle_count, vehicle_id);
    if (vehicle == NULL)
    {
        printf("Error: vehicle not found.\n");
        return head;
    }
    if (!vehicle->available)
    {
        printf("Error: this vehicle is already rented.\n");
        return head;
    }

    // R2: START DATE (DD MM YYYY, ASKED ONE PART AT A TIME)
    Date starting_date;
    bool date_ok;

    do
    {
        do
        {
            printf("Enter day: ");
            fgets(line, sizeof(line), stdin);
            if (sscanf(line, "%d", &starting_date.day) != 1)
            {
                starting_date.day = 0; /* forces the loop to ask again */
            }
        } while (starting_date.day < 1 || starting_date.day > 31);

        do
        {
            printf("Enter month: ");
            fgets(line, sizeof(line), stdin);
            if (sscanf(line, "%d", &starting_date.month) != 1)
            {
                starting_date.month = 0;
            }
        } while (starting_date.month < 1 || starting_date.month > 12);

        do
        {
            printf("Enter year (%d-%d): ", CURRENT_YEAR, CURRENT_YEAR + 5);
            fgets(line, sizeof(line), stdin);
            if (sscanf(line, "%d", &starting_date.year) != 1)
            {
                starting_date.year = 0;
            }
        } while (starting_date.year < CURRENT_YEAR ||
                 starting_date.year > CURRENT_YEAR + 5);

        date_ok = starting_date.day <=
                  days_in_month(starting_date.month, starting_date.year);
        if (!date_ok)
        {
            printf("Error: that month does not have %d days. "
                   "Enter the date again.\n",
                   starting_date.day);
        }
    } while (!date_ok);

    // R3: NUMBER OF DAYS
    int days;
    do
    {
        printf("Enter the number of days (1-%d): ", MAX_RENTAL_DAYS);
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, "%d", &days) != 1)
        {
            days = 0;
        }
    } while (days < 1 || days > MAX_RENTAL_DAYS);

    // R3: INSURANCE
    char answer;
    do
    {
        printf("Does the customer want insurance? (y/n): ");
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, " %c", &answer) != 1)
        {
            answer = ' ';
        }
    } while (answer != 'y' && answer != 'Y' &&
             answer != 'n' && answer != 'N');

    bool insurance = (answer == 'y' || answer == 'Y');

    // R4: CALCULATE THE COST
    float base = vehicle->price_per_day * days;
    float insurance_cost = 0.0f;
    if (insurance)
    {
        insurance_cost = insurance_per_day(vehicle->category) * days;
    }
    float total_cost = calculate_rental_cost(vehicle, days, insurance);

    // R4: PRINT THE PRICE BREAKDOWN
    printf("\n--- PRICE BREAKDOWN ---\n");
    printf("Customer:   %s %s\n", customer->first_name, customer->last_name);
    printf("Vehicle:    %s %s\n", vehicle->brand, vehicle->model);
    printf("Start date: %02d.%02d.%04d\n",
           starting_date.day, starting_date.month, starting_date.year);
    printf("Base price: %8.2f EUR  (%d days x %.2f)\n",
           base, days, vehicle->price_per_day);
    printf("Insurance:  %8.2f EUR\n", insurance_cost);
    printf("Total:      %8.2f EUR\n", total_cost);

    // PAYMENT (ASSUMPTION: PAID WHEN THE RENTAL IS CREATED)
    Payment payment;
    if (process_payment(&payment, total_cost) != OK)
    {
        printf("Payment failed. The rental was not created.\n");
        return head;
    }

    // R5: NEW RENTAL ID = LARGEST EXISTING ID + 1
    int max_id = 0;
    const Rental *current = head;
    while (current != NULL)
    {
        if (current->id > max_id)
        {
            max_id = current->id;
        }
        current = current->next;
    }

    // R5: FILL IN THE RENTAL
    Rental newRental;
    newRental.id = max_id + 1;
    newRental.vehicle_id = vehicle_id;
    newRental.customer_id = customer_id;
    newRental.start = starting_date;
    newRental.days = days;
    newRental.insurance = insurance;
    newRental.total_cost = total_cost;
    newRental.payment = payment;
    newRental.active = true;
    newRental.next = NULL;

    // R5: ADD IT TO THE LIST
    Rental *new_head = add_rental(head, newRental);
    if (new_head == NULL)
    {
        printf("Error: out of memory. The rental was not created.\n");
        return head;
    }

    // R5: MARK THE VEHICLE AS RENTED (ONLY AFTER EVERYTHING WORKED)
    vehicle->available = false;
    printf("Rental %d created.\n", newRental.id);
    return new_head;
}

int return_vehicle(Vehicle *fleet, int vehicle_count, Rental *head)
{
    char line[50];

    // T1: ASK FOR THE VEHICLE ID
    int vehicle_id;
    printf("Enter vehicle ID: ");
    fgets(line, sizeof(line), stdin);
    if (sscanf(line, "%d", &vehicle_id) != 1)
    {
        printf("Error: the ID must be a number.\n");
        return ERR_INVALID;
    }

    // T1: THE VEHICLE MUST EXIST
    Vehicle *vehicle = find_vehicle_by_id(fleet, vehicle_count, vehicle_id);
    if (vehicle == NULL)
    {
        printf("Error: vehicle not found.\n");
        return ERR_NOT_FOUND;
    }

    // T1: THE VEHICLE MUST CURRENTLY BE RENTED
    Rental *rental = find_active_rental(head, vehicle_id);
    if (rental == NULL)
    {
        printf("Error: this vehicle is not rented at the moment.\n");
        return ERR_UNAVAILABLE;
    }

    // T2: ASK FOR THE ACTUAL NUMBER OF DAYS
    int actual_days;
    do
    {
        printf("Booked days: %d. Actual days kept: ", rental->days);
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, "%d", &actual_days) != 1)
        {
            actual_days = 0;
        }
    } while (actual_days < 1);

    // T3: LATE FEE
    float late_fee = calculate_late_fee(vehicle, rental->days, actual_days);

    // T4: IF LATE, TAKE A PAYMENT AND ADD THE FEE TO THE TOTAL
    if (late_fee > 0.0f)
    {
        printf("Late by %d day(s): late fee %.2f EUR\n",
               actual_days - rental->days, late_fee);

        Payment late_payment;
        if (process_payment(&late_payment, late_fee) != OK)
        {
            printf("Payment failed. The vehicle was not returned.\n");
            return ERR_INVALID;
        }
        rental->total_cost += late_fee;
    }
    else
    {
        printf("Returned on time. No late fee.\n");
    }

    // T5: CLOSE THE RENTAL AND FREE THE VEHICLE
    rental->active = false;
    vehicle->available = true;

    printf("Vehicle %d returned. Final cost of rental %d: %.2f EUR\n",
           vehicle->id, rental->id, rental->total_cost);
    return OK;
}

float insurance_per_day(char category)
{
    switch (category)
    {
    case 'E':
        return 5.00f;
    case 'S':
        return 8.00f;
    case 'L':
        return 15.00f;
    case 'V':
        return 10.00f;
    default:
        return 0.0f;
    }
}

void print_active_rentals(const Rental *head, const Vehicle *fleet, int vc, const Customer *customers, int cc)
{
    const Rental *current = head;
    int active_count = 0;

    while (current != NULL)
    {
        if (current->active)
        {
            // FIND THE VEHICLE OF THIS RENTAL
            const Vehicle *vehicle = NULL;
            for (int i = 0; i < vc; i++)
            {
                if (current->vehicle_id == fleet[i].id)
                {
                    vehicle = &fleet[i];
                }
            }

            // FIND THE CUSTOMER OF THIS RENTAL
            const Customer *customer = NULL;
            for (int i = 0; i < cc; i++)
            {
                if (current->customer_id == customers[i].id)
                {
                    customer = &customers[i];
                }
            }

            // PRINT THE HEADER BEFORE THE FIRST ACTIVE RENTAL
            if (active_count == 0)
            {
                printf("%-4s %-12s %-12s %-12s %-12s %-10s %4s %10s  %s\n",
                       "ID", "Brand", "Model", "First name", "Last name",
                       "Start", "Days", "Total EUR", "Payment");
            }
            active_count++;

            // ROW: RENTAL ID, VEHICLE, CUSTOMER, DATE, DAYS, TOTAL
            printf("%-4d ", current->id);
            if (vehicle != NULL)
            {
                printf("%-12s %-12s ", vehicle->brand, vehicle->model);
            }
            else
            {
                printf("%-12s %-12s ", "unknown", "");
            }
            if (customer != NULL)
            {
                printf("%-12s %-12s ", customer->first_name, customer->last_name);
            }
            else
            {
                printf("%-12s %-12s ", "unknown", "");
            }
            printf("%02d.%02d.%04d %4d %10.2f  ",
                   current->start.day, current->start.month,
                   current->start.year, current->days,
                   current->total_cost);

            // PAYMENT METHOD AND ITS DETAIL (ONLY THE MATCHING UNION MEMBER)
            switch (current->payment.method)
            {
            case 'C':
                printf("Card %s\n", current->payment.details.card_number);
                break;
            case 'H':
                printf("Cash %.2f\n", current->payment.details.cash_given);
                break;
            default:
                printf("Unknown\n");
                break;
            }
        }

        current = current->next;
    }

    // NO ACTIVE RENTALS (EMPTY LIST, OR ALL CARS RETURNED)
    if (active_count == 0)
    {
        printf("There are no active rentals.\n");
    }
}

Rental *run_rental_menu(Vehicle *fleet, int vehicle_count,
                        Customer *customers, int customer_count,
                        Rental *head)
{
    int choice;

    // MENU: KEEP SHOWING THE MENU UNTIL THE USER CHOOSES 0
    do
    {
        choice = show_rental_menu();

        switch (choice)
        {
        case 1:
            // MENU: SAVE THE NEW HEAD SO THE NEW RENTAL IS NOT LOST
            head = rent_vehicle(fleet, vehicle_count, customers, customer_count, head);
            break;
        case 2:
            // MENU: THE FUNCTION PRINTS ITS OWN MESSAGES, SO THE RETURN CODE IS NOT NEEDED HERE
            return_vehicle(fleet, vehicle_count, head);
            break;
        case 3:
            print_active_rentals(head, fleet, vehicle_count, customers, customer_count);
            break;
        case 0:
            break;
        }
    } while (choice != 0);

    return head;
}
