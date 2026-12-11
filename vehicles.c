#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#define MAX_WORD       30   /* brand, model, name*/
#define MAX_PLATE      10   /*license plate*/
#define CARD_DIGITS    16   /*card number length*/
#define START_CAPACITY  4   /*first malloc size of arrays*/

#define MIN_YEAR        1990 
#define CURRENT_YEAR    2026
#define MIN_PRICE       10.0f
#define MAX_PRICE       1000.0f
#define MAX_RENTAL_DAYS 30
#define LATE_FEE_FACTOR 1.5f

#define VEHICLES_FILE   "vehicles.txt" 
#define CUSTOMERS_FILE  "customers.txt"
#define RENTALS_FILE    "rentals.txt"

/* status codes returned by functions*/
#define OK              0
#define ERR_NOT_FOUND  -1
#define ERR_INVALID    -2
#define ERR_UNAVAILABLE -3
#define ERR_MEMORY     -4
#define ERR_FILE       -5

typedef struct{
    int id;
    char brand[MAX_WORD];
    char model[MAX_WORD];
    char plate[MAX_PLATE];
    char category;

    int   year;
    float price_per_day;
    bool available;
}Vehicle;

//Menus

int show_main_menu(const Vehicle*fleet,int count);
int show_vehicle_menu(void);

// VEHICLE MANAGEMENT

Vehicle *add_vehicle(Vehicle *fleet,int*count);
Vehicle *find_vehicle_by_id(Vehicle *fleet, int count, int id);
void print_vehicle(const Vehicle*v);
void list_vehicles(const Vehicle *fleet,int count,bool only_available);
int update_price(Vehicle*fleet,int count, int id);
int remove_vehicle(Vehicle *fleet,int *count,int id);
void swap_vehicles(Vehicle *a,Vehicle *b);
void sort_by_price(Vehicle *fleet,int count);
const char *category_name(char category);
float insurance_per_day(char category);

/*Clears buffer and removes in trailing characters*/
void clear_buffer(void){
    int c;
    while((c=getchar()) != '\n' && c!=EOF);
}

int main(void){
    int count=0;
    Vehicle *fleet= malloc(START_CAPACITY*sizeof(Vehicle));
    if (fleet==NULL){
        printf("Memory allocation Failed!!");
        return 1;
    }

    int main_choice;
    do{
        main_choice= show_main_menu(fleet, count);
        if(main_choice==1){
            int v_choice;
            do{
                v_choice=show_vehicle_menu();
                switch(v_choice){
                    case 1:
                    {/*Saves teh address reallocated memory in *temp the in fleet*/
                    Vehicle *temp= add_vehicle(fleet,&count);
                    if(temp!= NULL){
                        fleet=temp;
                    }
                    }
                    break;
                    case 2:
                      list_vehicle(fleet,count,false);
                      break;
                    case 3:
                      list_vehicles(fleet,count,true);
                      break;
                    case 4:
                    {
                        int id;
                        printf("Enter id: ");
                       ;
                        if( scanf("%d",&id)==1){
                        Vehicle *found=find_vehicle_by_id(fleet,count,id);
                        if(found !=NULL){
                            print_vehicle(found);
                        }else{
                            printf("Vehicle not found!!\n");
                        }


                        }else{
                            clear_buffer();
                            printf("Invalid ID.\n");

                        }
                    }
                    break;
                    case 5:
                    {
                        int id;
                        printf("Enter id: ");
                       ;
                        if( scanf("%d",&id)==1){
                           update_price(fleet,count,id);
                        }else{
                            clear_buffer();
                            printf("Invalid ID.\n");

                        }
                        break;
                    }   
                    case 6:
                    {
                        int id;
                        printf("Enter id: ");
                       ;
                        if( scanf("%d",&id)==1){
                           remove_vehicle(fleet,&count,id);
                        }else{
                            clear_buffer();
                            printf("Invalid ID.\n");

                        }
                        break;
                    }          
                    case 7:
                      sort_by_price(fleet,count);
                      break;
                    case 0:
                      break; 
                    default :
                     printf("Invalid choice. Please try again!");
                     break;  
                    
                }
            }while(v_choice!=0);
        }
    }while(main_choice!=0);

    free(fleet);
    return 0;

}


Vehicle *add_vehicle(Vehicle *fleet,int*count){
    Vehicle v; /*tempory struct to store new struct*/

    /*BRAND*/
    printf("Enter Brand(without space): ");
    if(scanf(" %29s",v.brand)!=1){
        clear_buffer();
    /*Stops the addition of the new vehicle if the input in model is a wrong inout type including EOF*/
        return fleet;  
    } 
    /*Make sure there are no extra trailing characters*/
        clear_buffer();  
 


    /*MODEL*/
    printf("Enter model (without space): ");
    if(scanf(" %29s",v.model)!=1){
        clear_buffer();
    /*Stops the addition of the new vehicle if the input in model is a wrong inout type including EOF*/
        return fleet;  
    } 
    /*Make sure there are no extra trailing characters*/
    clear_buffer();
    

    /*PLATE*/
    bool plate_exists;

    /*A do-while that re-prompts user to input plate number again if it already exists.*/
    do{
        plate_exists= false;
        printf("Enter plate: ");
        /*A loop to make sure plate doesn't already exist.(is unique)*/
        scanf(" %9s",v.plate);
       /*Make sure there are no extra trailing characters*/
        clear_buffer();
            for (int i=0;i<*count;i++){
                if (strcmp(v.plate,fleet[i].plate)==0){
                    plate_exists = true;
                    printf("Plate number already exists. ");
                    break;
                }

    }}while(plate_exists);

    /*CATEGORY*/
    printf("Enter category: (E/S/L/V): ");
    scanf(" %c",&v.category);
    /*Make sure there are no extra trailing characters*/
    clear_buffer();
    /*Validating input*/
    while(v.category!= 'E' && v.category!= 'e' && v.category!= 'S'&& v.category!= 's' && v.category!= 'L' && v.category!= 'l' && v.category!= 'V' && v.category!= 'v'){
     printf("Invalid category. Enter (E/S/L/V)\n");
     printf("Enter category: ");
     scanf(" %c",&v.category);
    /*Make sure there are no extra trailing characters*/
    clear_buffer();
     
    }

    /*YEAR*/
    printf("Year: (%d - %d)", MIN_YEAR,CURRENT_YEAR);
    while(scanf("%d", &v.year)!=1 || v.year<MIN_YEAR || v.year>CURRENT_YEAR){
        clear_buffer();
        printf("Year must be within %d-%d\n",MIN_YEAR,CURRENT_YEAR);
        printf("Year: ");      
    }
    /*Make sure there are no extra trailing characters*/
    clear_buffer();


    /*PRICE_PER_DAY*/
    printf("Enter price per day between %.2f - %.2f: ",MIN_PRICE,MAX_PRICE);

    /*Validates user's input making sure it isn't a letter or out of range.*/ 
    while(scanf("%f", &v.price_per_day)!=1 ||v.price_per_day< MIN_PRICE || v.price_per_day>MAX_PRICE){
     clear_buffer();
     printf("Price must be within %.2f - %.2f\n",MIN_PRICE,MAX_PRICE);
     printf("Enter price per day between %.2f - %.2f: ",MIN_PRICE,MAX_PRICE);
    }
    /*Make sure there are no extra trailing characters*/
    clear_buffer();

    /*ID*/ //
    int max=0;
    for(int i=0;i<*count;i++){
        if(fleet[i].id >max){
            max = fleet[i].id;
        }
    } 
    v.id=max+1;

    /*AVAILABLE*/
    v.available=true;
    

    /*MEMORY REALLOCATION*/
   /*Makes sure that current capacity is always multiplied by 2,making sure capacity > *count.*/
    int capacity = START_CAPACITY;
    while (capacity < *count){
        capacity *=2;
    }
    if (capacity==*count){
        Vehicle *tmp= realloc(fleet,capacity*2*sizeof(Vehicle));
        if (tmp == NULL){
            printf("Memory allocation Failed!!\n");
            /*Old struct/array is being protexted in the main()*/
            return NULL;
        }
        if(tmp!=NULL){
        fleet=tmp;
        }
    }

    /*ASSIGNING V TO END OF FLEET*/
     
     /*stores new vehicle in the count's number*/
    fleet[*count]=v;
    /*Increases count*/
    (*count)++;
    printf("Vehicle with ID %d added successfully\n",v.id);
    return fleet;
    }

Vehicle *find_vehicle_by_id(Vehicle *fleet, int count, int id){
    for (int i=0;i<(count);i++){
        if(fleet[i].id==id){
            return &fleet[i];
        }
    }
    return NULL;
}

void print_vehicle(const Vehicle*v){
    if (v==NULL){
        printf("Vehicle doesn't exist!\n");
        return;
    }
    printf(" Vehicle info:\nID: %d\nBrand: %s\nModel: %s\nPlate: %s\nCategory: %s\nYear: %d\nPrice_per_day: %.2f\nAvailable: %s\n", v->id,v->brand,v->model,v->plate,category_name(v->category),v->year,v->price_per_day,v->available ? "Available" : "Rented");
}

void list_vehicles(const Vehicle *fleet,int count,bool only_available){
    if (count==0){
        printf("The fleet is empty.No vehicles available!\n");
        return;
    }

    printf("%-4s %-15s %-15s %-11s %-11s %-6s %-8s %-10s\n",
         "ID", "Brand", "Model","Plate", "Category","Year", "Eur/day", "Status");
     
    int show=0;
    for(int i=0;i<count;i++){
        /*Skips rented vehicles.*/
        if(only_available && fleet[i].available==false){
            continue;
        }
    printf("%-4d %-15s %-15s %-11s %-11s %-6d %-8.2f %-10s\n",
      fleet[i].id,
      fleet[i].brand,
      fleet[i].model,
     fleet[i].plate,
     category_name(fleet[i].category),
     fleet[i].year,
     fleet[i].price_per_day,
     fleet[i].available ? "Available" : "Rented");
    
    show++;/*Counts number of available cars.*/
}
if(show==0){
    printf("No vehicles are available!!\n");
}
}

int update_price(Vehicle*fleet,int count, int id){
    for(int i=0;i<count;i++){
        if(id==fleet[i].id){
            /*making a temporary variable for fleet[i].price_per_day so we don't lose the original incase of wrong input*/
            float new_price=0;
            printf("Input price.(Price must be within %.2f - %.2f): \n",MIN_PRICE,MAX_PRICE);
            if(scanf("%f", &new_price)!=1 ||new_price< MIN_PRICE || new_price>MAX_PRICE){
                /*Make sure there are no extra trailing characters*/
                clear_buffer();  
                printf("Wrong price\n");
                return ERR_INVALID;
            }
            fleet[i].price_per_day=new_price;
            return OK;
        }
    }
    /*If id doesn/t exist*/
    printf("Vehicle with ID %d doesn't exist.\n",id);
    return ERR_NOT_FOUND;
}

int remove_vehicle(Vehicle *fleet,int *count,int id){
    for (int i=0;i<*count;i++){
        if(fleet[i].id==id){
            if(!fleet[i].available){
                printf("This vehicle has been rented so you can't remove it!!\n");
                return ERR_UNAVAILABLE;
            }
            char confirm;
            printf("Are you sure you want to remove %s with ID %d",fleet[i].brand,fleet[i].id);
            while(scanf(" %c",&confirm)!=1 ||(confirm != 'Y' && confirm != 'y' && confirm != 'N' && confirm!='n')){
            /*Make sure there are no extra trailing characters*/
                clear_buffer();  
                printf("Invalid input!!(Enter Y/y or N/n)\n");
                printf("Are you sure you want to remove %s with ID %d",fleet[i].brand,fleet[i].id);
            }
            /*Make sure there are no extra trailing characters*/
             clear_buffer();  

            if(confirm !='Y' && confirm !='y'){
                printf("Removal camcelled\n");
                return OK;
            }
            /*Replaces each index with the index before it and reduces *count afterwards*/
            for(int j=i;j<*count-1;j++){
                fleet[j]=fleet[j+1];
            }
            (*count)--;
            return OK;
        
    }
    }
    printf("Vehicle with ID %d doesn't exist.\n",id);
    return ERR_NOT_FOUND;
}

void swap_vehicles(Vehicle *a,Vehicle *b){
    /*swapping values of a and b*/
    Vehicle t = *a;
    *a=*b;
    *b=t;
}

void sort_by_price(Vehicle *fleet,int count){
    for(int pass=0;pass<count-1;pass++){
        int swapped=0;
        for (int i=0;i<count-1-pass;i++){
            if(fleet[i].price_per_day>fleet[i+1].price_per_day){
              swap_vehicles(&fleet[i],&fleet[i+1]);
              swapped=1;
            }
        }
        if (swapped==0){
            break;
        }
    }
    /*prints all vehicles sorted from lowest price to highest*/
    list_vehicles(fleet,count,false);
    
    }

const char *category_name(char category){
    switch (category){
        case 'E':
        return "Economy";
        case 'e':
        return "Economy";

        case 'S':
        return "SUV";
        case 's':
        return "SUV";

        case 'L':
        return "Luxury";
        case 'l':
        return "Luxury";

        case 'V':
        return "Van";
        case 'v':
        return "Van";

        default:
        return "Unknown";
    }
}

float insurance_per_day(char category){
    switch(category){
        case 'E':
        return 5.00;
        case 'e':
        return 5.00;

        case 'S':
        return 8.00;
        case 's':
        return 8.00;

        case 'L':
        return 15.00;
        case 'l':
        return 15.00;

        case 'V':
        return 10.00;
        case 'v':
        return 10.00;

        default:
        return 0.00;
    }
}

int show_main_menu(const Vehicle*fleet,int count){
    int total_rented= 0;
    int total_available= 0;
    for(int i=0;i<count;i++){
        if(fleet[i].available==true){
            total_available+=1;
        }else if(fleet[i].available==false){
            total_rented+=1;
        }
    }

    printf("=========================================================\n");
    printf(    "Vehicles: %d  |  Available: %d  |  Rented: %d \n",count,total_available,total_rented);
    printf("---------------------------------------------------------\n");   
    printf(" 1. Vehicle management\n"
           "2. Customer management.\n"
           "3. Rentals & returns\n"
           "4. Save data\n"
           "5. Load data\n"
           "0.  Exit\n");
    printf("---------------------------------------------------------\n");  
    printf("Your choice: ");

    int choice;
    while(scanf("%d",&choice)!=1 || choice < 0 || choice >5 ){
        /*Make sure there are no extra trailing characters*/
        clear_buffer(); 
        printf("Choose number between 0-5!\n");
        printf("Your choice: ");
    }
    /*Make sure there are no extra trailing characters*/
    clear_buffer();
    return choice;

}

int show_vehicle_menu(void){
    printf("---   VEHICLE MANAGEMENT   ---");
    printf(" 1. Add a vehicle.\n"
            "2. List all vehicles\n"
            "3. List available vehicles\n"
            "4. Find vehicle by ID\n"
            "5. Update daily price\n"
            "6. Remove a vehicle\n"
            "7. Sort fleet by daily price\n"
            "8. Back to main menu\n"
    );
    int choice;
    while(scanf("%d",&choice)!=1 || choice < 0 || choice >7 ){
        /*Make sure there are no extra trailing characters*/
        clear_buffer(); 
        printf("Choose number between 0-7!\n");
        printf("Your choice: ");
    }
    /*Make sure there are no extra trailing characters*/
    clear_buffer();
    return choice;    
}