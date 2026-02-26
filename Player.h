#include "types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
  VENMO,
  ZELLE,
  CASH,
  CASHAPP,
  APPLECASH
} Method;


const char* MethodNames[] = {
  "Venmo",
  "Zelle",
  "Cash",
  "CashApp",
  "AppleCash"
};


const static i32 NUM_METHODS = 5;
const static i32 MAX_NUM_BUY_INS = 100;
const static i32 MAX_NAME_LEN = 30;


typedef struct  {
    char* name;
    f32 money_paid[NUM_METHODS][MAX_NUM_BUY_INS];
    f32 money_requesting_to_pay_out;
    f32 total_paid;
} Player;


Player* CreatePlayer(char* n, f32 firstBuyin, Method m);
void DestroyPlayer(Player* p);
int NewBuyIn(Player* p, f32 amount, Method m);



