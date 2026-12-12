#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "struct.h"
#include <string.h>

/* Shows the rentals menu, asks for a choice until it is between 0 and 3,
   and returns it. Returns 0 (back) if input ends. */
int show_rental_menu()
{
    int choice;
    char[50] line;

    printf("\n--- RENTALS & RETURNS ---\n");
    printf("1. Rent a vehicle\n");
    printf("2. Return a vehicle\n");
    printf("3. List active rentals\n");
    printf("0. Back to main menu\n");

    do
    {
        printf("Enter Your Choice: ");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            return 0;
        }

        if (sscanf("%d", &choice) != 1 || choice >= 0 && choice <= 3)
        {
            printf("Error: Enter a number from 0 to 3.\n");
            choice = -1;
        }

    } while (choice >= 0 && choice <= 3);

    return choice;
}

/* Returns how many days a month has. February has 29 days in a leap year
   (divisible by 4 but not by 100, or divisible by 400), otherwise 28. */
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

/* Creates a new rental node with malloc, copies the data into it and puts
   it at the front of the list. Returns the new head, or NULL if there is
   no memory left (the old list is not changed). */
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

/* Goes through the rental list and returns the active rental for the given
   vehicle, or NULL if the vehicle is not rented at the moment. */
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

/* Calculates the rental price: daily price times days, plus insurance per
   day times days if the customer wants insurance. Returns the total. */
float calculate_rental_cost(const Vehicle *v, int days, bool insurance)
{
    float total = v->price_per_day * days;
    if (insurance)
    {
        total += insurance_per_day(v->category) * days;
    }
    return total;
}

/* Frees every node in the rental list. The next pointer is saved before
   each node is freed, because it can't be read after free. */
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

/* Asks for the payment method (card or cash), checks the details and saves
   them in the payment. Invalid input is asked again. Returns OK on success,
   or ERR_INVALID if input ends. */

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
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            return ERR_INVALID;
        }
        if (sscanf(line, " %c", &method) != 1)
        {
            method = ' ';
        }
        if (method == 'c')
            method = 'C';
        if (method == 'h')
            method = 'H';
        if (method != 'C' && method != 'H')
        {
            printf("Error: please enter C or H.\n");
        }
    } while (method != 'C' && method != 'H');

    p->method = method;

    switch (method)
    {
    case 'C':
    {
        // READ AS TEXT THEN CHECK IF DIGITS IS 16
        char card[50];

        // GET CARD DETAILS THEN REMPROMPT IF INPUT IS INVALID
        do
        {
            printf("Card number (16 digits): ");
            if (fgets(line, sizeof(line), stdin) == NULL)
            {
                printf("Invalid Input!");
                return ERR_INVALID;
            }
            if (sscanf(line, "%49s", card) != 1)
            {
                printf("Error: No card number entered.\n");
                printf("Please Try Again!");
                continue;
            }
            if (strlen(card) != CARD_DIGITS)
            {
                printf("Error: The card number Must have exactly %d digits.\n", CARD_DIGITS);
                printf("Please Try Again!");
                continue;
            }
            bool all_digits = true;
            for (int i = 0; i < CARD_DIGITS; i++)
            {
                if (card[i] < '0' || card[i] > '9')
                {
                    all_digits = false;
                }
            }

            if (!all_digits)
            {
                printf("Error: The card number may only contain digits.\n");
                printf("Please Try Again.\n");
                continue;
            }

            strcpy(p->details.card_number, card);
            printf("Card Payment Accepted.\n");
            return OK;
        } while (true)
    }
    case 'H':
    {
        // READ THE AMOUNT THEN CHECK IF IT IS ENOUGH THEN PRINT CHANGE
        // INVALID INPUTS ARE REMPROMPTED
        float cash;

        do
        {
            printf("Cash given (EUR): ");
            if (fgets(line, sizeof(line), stdin) == NULL)
            {
                printf("Error: Inalid Input");
                return ERR_INVALID;
            }
            if (sscanf(line, "%f", &cash) != 1)
            {
                printf("Error: the amount must be a number.\n");
                printf("Please Try Again!");
                continue;
            }
            if (cash < amount_due)
            {
                printf("Error: Not enough cash (%.2f EUR is due).\n", amount_due);
                printf("\nPlease Try Again!");
                continue;
            }
            p->details.cash_given = cash;
            printf("Change: %.2f EUR\n", cash - amount_due);
            return OK;

        } while (true)
    }
    default:
        return ERR_INVALID;
    }
}

/* Calculates the late fee: extra days times daily price times
   LATE_FEE_FACTOR. Returns 0 if the car came back on time or early. */
float calculate_late_fee(const Vehicle *v, int booked, int actual)
{
    // NO LATE FEE IF RENTAL IS RETURNED EARLY
    if (actual <= booked)
    {
        return 0.0f;
    }
    return (actual - booked) * v->price_per_day * LATE_FEE_FACTOR;
}

/*
 * Rents a vehicle to a customer. It asks for the customer, the vehicle,
 * the start date, the number of days and whether the customer wants
 * insurance. Then it shows the price breakdown, takes the payment, adds
 * the new rental to the list and marks the vehicle as rented.
 *
 * Parameters:
 *   fleet          - the array of all vehicles
 *   vehicle_count  - how many vehicles are in the fleet
 *   customers      - the array of all customers
 *   customer_count - how many customers there are
 *   head           - the first rental in the linked list (can be NULL)
 *
 * Returns: the new head of the rental list. If the rental is cancelled,
 * the payment fails or memory runs out, it returns the old head and
 * nothing is changed.
 *
 * Assumption: when the user types something invalid, they see an error
 * and are asked again instead of being sent back to the menu. This way
 * they don't lose what they already typed. They can type 0 at the
 * customer or vehicle ID to cancel, which is safe because IDs start at 1.
 */

Rental *rent_vehicle(Vehicle *fleet, int vehicle_count,
                     Customer *customers, int customer_count,
                     Rental *head)
{
    char line[50];

    // R1: ASK FOR CUSTOMER ID THEN REMPROMPT IF INPUT IS INVALID
    int customer_id;
    Customer *customer = NULL;

    do
    {
        printf("Enter customer ID (0 to cancel):");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            printf("Customer Id should not be empty!");
            return head;
        }
        if (sscanf(line, "%d", &customer_id) != 1)
        {
            printf("Error: the ID must be a number.\n");
            continue;
        }
        if (customer_id == 0)
        {
            printf("Rental cancelled.\n");
            return head;
        }

        // THE CUSTOMER MUST EXIST
        customer = find_customer_by_id(customers, customer_count, customer_id);
        if (customer == NULL)
        {
            printf("Error: customer not found.\n");
            continue;
        }

        break;
    } while (true);

    // R1: ASK FOR VEHICLE ID
    int vehicle_id;
    Vehicle *vehicle = NULL;

    do
    {
        printf("Enter vehicle ID (0 to cancel): ");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            printf("Input Ended. Vehicle Id should not be empty!");
            return head;
        }
        if (sscanf(line, "%d", &vehicle_id) != 1)
        {
            printf("Error: the ID must be a number.\n");
            continue;
        }
        if (vehicle_id == 0)
        {
            printf("Input Ended. Rental Cancelled! \n");
            return head;
        }

        // THE VEHICLE MUST EXIST AND BE AVAILABLE
        vehicle = find_vehicle_by_id(fleet, vehicle_count, vehicle_id);
        if (vehicle == NULL)
        {
            printf("Error: vehicle not found.\n");
            continue;
        }
        if (!vehicle->available)
        {
            printf("Error: this vehicle is already rented.\n");
            continue;
        }

        break;
    } while (true);

    // R2: START DATE (DD MM YYYY, ASKED ONE PART AT A TIME)
    Date starting_date;
    bool date_ok;

    do
    {
        do
        {
            printf("Enter day: ");
            fgets(line, sizeof(line), stdin);
            if (sscanf(line, "%d", &starting_date.day) != 1 || starting_date.day < 1 || starting_date.day > 31)
            {
                printf("Error: Days must be between 1 to 31\n");
                starting_date.day = 0;
            }
        } while (starting_date.day < 1 || starting_date.day > 31);

        do
        {
            printf("Enter month: ");
            fgets(line, sizeof(line), stdin);
            if (sscanf(line, "%d", &starting_date.month) != 1 ||
                starting_date.month < 1 || starting_date.month > 12)
            {
                printf("Error: Month must be between 1 to 12\n");
                starting_date.month = 0;
            }
        } while (starting_date.month < 1 || starting_date.month > 12);

        do
        {
            printf("Enter year (%d-%d): ", CURRENT_YEAR, CURRENT_YEAR + 5);
            fgets(line, sizeof(line), stdin);
            if (sscanf(line, "%d", &starting_date.year) != 1 ||
                starting_date.year < CURRENT_YEAR ||
                starting_date.year > CURRENT_YEAR + 5)
            {
                printf("Error: The year must be between %d and %d\n", CURRENT_YEAR, CURRENT_YEAR + 5);
                starting_date.year = 0;
            }
        } while (starting_date.year < CURRENT_YEAR ||
                 starting_date.year > CURRENT_YEAR + 5);

        date_ok = starting_date.day <=
                  days_in_month(starting_date.month, starting_date.year);
        if (!date_ok)
        {
            printf("Error: That month does not have %d days. "
                   "Enter the date again.\n",
                   starting_date.day);
        }
    } while (!date_ok);

    // R3: HOW MANY DAYS DO THEY WANT TO RENT THE VEHICLE FOR
    int days;
    do
    {
        printf("Enter the number of days (1-%d): ", MAX_RENTAL_DAYS);
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, "%d", &days) != 1 || days < 1 || days > MAX_RENTAL_DAYS)
        {
            printf("Error: Number of days must be between 1 and %d\n", MAX_RENTAL_DAYS);
            days = 0;
        }
    } while (days < 1 || days > MAX_RENTAL_DAYS);

    // R3: ASK THE CUSTOMER IF THEY WANT INSURANCE
    char answer;
    do
    {
        printf("Does the customer want insurance? (y/n): ");
        fgets(line, sizeof(line), stdin);
        if (sscanf(line, " %c", &answer) != 1 ||
            (answer != 'y' && answer != 'Y' && answer != 'n' && answer != 'N'))
        {
            printf("Error: enter either y or n!\n");
            answer = ' ';
        }
    } while (answer != 'y' && answer != 'Y' &&
             answer != 'n' && answer != 'N');

    bool insurance = (answer == 'y' || answer == 'Y');

    // R4: CALCULATE THE COST AND INLUDE INSURANCE IF THE CUSTOMER WANTS IT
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

    // PAYMENT
    Payment payment;
    if (process_payment(&payment, total_cost) != OK)
    {
        printf("Payment failed. The rental was not created.\n");
        return head;
    }

    // R5: NEW RENTAL ID SHOULD BE EQUAL TO LARGEST EXISTING ID + 1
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

    // R5: ASSIGN THE DETAILS TO THE RENTAL STRUCT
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

    // R5: MARK THE VEHICLE AS RENTED
    vehicle->available = false;
    printf("Rental %d created.\n", newRental.id);
    return new_head;
}

/* Returns a rented vehicle. Asks for the vehicle ID (asks again if it is
   invalid, 0 cancels) and the number of days the car was actually kept.
   If the car is late, it charges a late fee, takes a payment and adds the
   fee to the rental's total. Then it closes the rental and makes the
   vehicle available again.
   Returns OK on success or when cancelled, ERR_INVALID if input ends or
   the payment fails.
   Assumption: returning early is allowed, but there is no refund for the
   unused days. */

int return_vehicle(Vehicle *fleet, int vehicle_count, Rental *head)
{
    char line[50];

    // T1: ASK FOR THE VEHICLE ID
    int vehicle_id;
    Vehicle *vehicle = NULL;
    Rental *rental = NULL;

    do
    {
        printf("Enter vehicle ID (0 to cancel): ");
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            printf("Input ended. Return cancelled.\n");
            return ERR_INVALID;
        }
        if (sscanf(line, "%d", &vehicle_id) != 1)
        {
            printf("Error: the ID must be a number.\n");
            continue;
        }
        if (vehicle_id == 0)
        {
            printf("Return cancelled.\n");
            return OK;
        }

        // T1: THE VEHICLE MUST EXIST AND MUST CURRENTLY BE RENTED
        vehicle = find_vehicle_by_id(fleet, vehicle_count, vehicle_id);
        if (vehicle == NULL)
        {
            printf("Error: vehicle not found.\n");
            continue;
        }
        rental = find_active_rental(head, vehicle_id);
        if (rental == NULL)
        {
            printf("Error: this vehicle is not rented at the moment.\n");
            continue;
        }
        break;
    } while (true);

    // T2: ASK FOR THE ACTUAL NUMBER OF DAYS
    int actual_days;
    do
    {
        printf("Booked days: %d. Actual days kept: ", rental->days);
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            printf("Input ended. Return cancelled.\n");
            return ERR_INVALID;
        }
        if (sscanf(line, "%d", &actual_days) != 1 || actual_days < 1)
        {
            printf("Error: the number of days must be at least 1.\n");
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

/* Returns the insurance price per day for a vehicle category:
   E = 5.00, S = 8.00, L = 15.00, V = 10.00 EUR. Returns 0.00 for an
   unknown category. */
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

/* Prints all rentals that are still active as a table: rental ID, vehicle,
   customer, start date, days, total cost and payment details. If a vehicle
   or customer can't be found, "unknown" is printed. If no rental is active,
   it prints a message instead. */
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

            // PAYMENT METHOD AND ITS DETAILS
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

    // NO ACTIVE RENTALS; IF EMPTY LISTOR ALL CARS RETURNED
    if (active_count == 0)
    {
        printf("There are no active rentals.\n");
    }
}

/* Runs the rentals menu in a loop until the user chooses 0. Each choice
   calls the matching function. Returns the head of the rental list,
   because renting a car adds a new node at the front. */
Rental *run_rental_menu(Vehicle *fleet, int vehicle_count,
                        Customer *customers, int customer_count,
                        Rental *head)
{
    int choice;

    // KEEP SHOWING THE MENU UNTIL THE USER CHOOSES 0
    do
    {
        choice = show_rental_menu();

        switch (choice)
        {
        case 1:
            head = rent_vehicle(fleet, vehicle_count, customers, customer_count, head);
            break;
        case 2:
            return_vehicle(fleet, vehicle_count, head);
            break;
        case 3:
            print_active_rentals(head, fleet, vehicle_count, customers, customer_count);
            break;
        case 0:
            break;
        default:
            printf("Error: unknown choice.\n");
            break;
        }

    } while (choice != 0);

    return head;
}
