#include "Player.h"
#include <assert.h>
#include <time.h>
#include <sys/stat.h>

#define MAX_PLAYERS 50

Player* CreatePlayer(char* n, f32 firstBuyin, Method m)
{
    Player* new_player = (Player* ) malloc(sizeof(Player));
    for (int i = 0; i < NUM_METHODS; i++){
    for (int j = 0; j < MAX_NUM_BUY_INS; j++){
      new_player->money_paid[i][j] = 0.0;
    }
  }
    
    new_player->name = (char * ) malloc(MAX_NAME_LEN);
    strcpy( new_player->name, n);
    new_player->money_paid[m][0] = firstBuyin;
    new_player->total_paid = firstBuyin;
    new_player-> money_requesting_to_pay_out = 0.0f;
    
  return new_player;
}
f32 GetPlayerMethodTotal(Player *, Method m);
int SaveNewPlayer(Player *p , char* relpath)
{
    FILE *fpt = fopen(relpath, "w+");

    if (fpt == NULL) {
        perror("Error: Could not open file.\n");
        return -1;
    }


   fprintf(fpt, "Name,VenmoPaid,ZellePaid, CashPaid, CashAppPaid, AppleCashPaid , TotalPaid, TotalRequested \n");
    f32 venmo_total = GetPlayerMethodTotal(p, VENMO);
    f32 zelle_total = GetPlayerMethodTotal(p, ZELLE);
    f32 Cash_totla = GetPlayerMethodTotal(p, CASH);
    f32 cashapp_total = GetPlayerMethodTotal(p, CASHAPP);
    f32 apple_cash_total = GetPlayerMethodTotal(p, APPLECASH);
      
    assert( (venmo_total + zelle_total + cashapp_total + Cash_totla + apple_cash_total ) == p->total_paid);

    fprintf(fpt, "%s,%f,%f,%f, %f, %f, %f,%f\n", p->name, venmo_total, zelle_total, Cash_totla, cashapp_total, apple_cash_total, p->total_paid, p->money_requesting_to_pay_out);
 
  fclose(fpt);
  
    return 0;

}// end of save playesr

// -------------------------------------------------------------------------------------------
f32 GetPlayerMethodTotal(Player* p, Method m )
{
  f32 ans = 0.0;
  for (int i = 0; i < MAX_NUM_BUY_INS; i++){
      ans += p->money_paid[m][i];
  }
  return ans;
}


// -------------------------------------------------------------------------------------------
void DestroyPlayer(Player* p)
{
  free(p->name);
  free(p);
}// end of DestroyPlayer




// -------------------------------------------------------------------------------------------
int NewBuyIn(Player* p, f32 amount, Method m)
{
  //look for empty index
  b8 foundZero = 0;
  int i = 0;
  while (foundZero == 0 && i < MAX_NUM_BUY_INS){
      //check 
      if (   p->money_paid[m][i] ==   0.0 ){
            foundZero = 1;
            i++;
            
    }else{
      i++;
      continue;
    }
  }// end of fhilwe
  
  if (i == MAX_NUM_BUY_INS) return -1;

  p->money_paid[m][i] = amount;
  p->total_paid += amount;
  return 0;
}// end of NewBuyIn


// -------------------------------------------------------------------------------------------
Player* LoadPlayer(char* relpath) {
    FILE* fpt = fopen(relpath, "r");
    if (fpt == NULL) {
        perror("Error: Could not open file for reading.\n");
        return NULL;
    }

    char buffer[1024];
    
    if (fgets(buffer, sizeof(buffer), fpt) == NULL) {
        fclose(fpt);
        return NULL;
    }

    if (fgets(buffer, sizeof(buffer), fpt) == NULL) {
        fclose(fpt);
        return NULL;
    }

    char name[MAX_NAME_LEN];
    f32 v_tot, z_tot, c_tot, ca_tot, ac_tot, total_p, total_r;

    int assigned = sscanf(buffer, "%[^,],%f,%f,%f,%f,%f,%f,%f", 
                          name, &v_tot, &z_tot, &c_tot, &ca_tot, &ac_tot, &total_p, &total_r);

    if (assigned < 8) {
        fprintf(stderr, "Error: CSV format mismatch.\n");
        fclose(fpt);
        return NULL;
    }

    Player* p = CreatePlayer(name, v_tot, VENMO);
    
    p->money_paid[ZELLE][0]     = z_tot;
    p->money_paid[CASH][0]      = c_tot;
    p->money_paid[CASHAPP][0]   = ca_tot;
    p->money_paid[APPLECASH][0] = ac_tot;

    p->total_paid = total_p;
    p->money_requesting_to_pay_out = total_r;

    fclose(fpt);
    return p;
}// end of loadplayer



// --------------------------------------------------------------------------------
void SaveAllPlayers(Player** players, int count, const char* filename) {
    FILE* fpt = fopen(filename, "w");
    if (!fpt) {
        perror("Failed to save ledger");
        return;
    }

    fprintf(fpt, "Name,Venmo,Zelle,Cash,CashApp,AppleCash,TotalPaid,Requested\n");
    for (int i = 0; i < count; i++) {
        Player* p = players[i];
        fprintf(fpt, "%s,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f,%.2f\n",
                p->name, 
                GetPlayerMethodTotal(p, VENMO),
                GetPlayerMethodTotal(p, ZELLE),
                GetPlayerMethodTotal(p, CASH),
                GetPlayerMethodTotal(p, CASHAPP),
                GetPlayerMethodTotal(p, APPLECASH),
                p->total_paid,
                p->money_requesting_to_pay_out);
    }
    fclose(fpt);
    printf("[System] Ledger autosaved to %s\n", filename);
}// end of SaveAllPlayers



// --------------------------------------------------------------------------------
void GetLedgerName(char* buffer, time_t t) {
    struct tm *info = localtime(&t);
    strftime(buffer, 40, "%m-%d-%Y_poker_ledger.csv", info);
}


// --------------------------------------------------------------------------------
int LoadAllPlayers(Player** players, int* count, const char* filename) {
    FILE* fpt = fopen(filename, "r");
    if (fpt == NULL) {
        // first time the game is being run today.
        *count = 0;
        return 0; 
    }

    char buffer[1024];
    int internalCount = 0;

    if (fgets(buffer, sizeof(buffer), fpt) == NULL) {
        fclose(fpt);
        return 0;
    }

    while (fgets(buffer, sizeof(buffer), fpt) != NULL && internalCount < MAX_PLAYERS) {
        char name[MAX_NAME_LEN];
        f32 v_tot, z_tot, c_tot, ca_tot, ac_tot, total_p, total_r;

        int assigned = sscanf(buffer, "%[^,],%f,%f,%f,%f,%f,%f,%f", 
                              name, &v_tot, &z_tot, &c_tot, &ca_tot, &ac_tot, &total_p, &total_r);

        if (assigned == 8) {
            Player* p = CreatePlayer(name, v_tot, VENMO);
            
            p->money_paid[ZELLE][0]     = z_tot;
            p->money_paid[CASH][0]      = c_tot;
            p->money_paid[CASHAPP][0]   = ca_tot;
            p->money_paid[APPLECASH][0] = ac_tot;

            p->total_paid = total_p;
            p->money_requesting_to_pay_out = total_r;

            players[internalCount] = p;
            internalCount++;
        }
    }

    fclose(fpt);
    *count = internalCount;
    return 1; // Success
}


// --------------------------------------------------------------------------------
int LoadMostRecentSession(Player** players, int* count, char* activeFilename) {
    time_t now = time(NULL);
    time_t diffs[] = {0, -86400, 86400}; 
    char testName[60];

    for (int i = 0; i < 3; i++) {
        GetLedgerName(testName, now + diffs[i]);
        FILE* f = fopen(testName, "r");
        if (f) {
            fclose(f);
            strcpy(activeFilename, testName);
            return LoadAllPlayers(players, count, activeFilename); 
        }
    }
    // if none found, default to today's date for name
    GetLedgerName(activeFilename, now);
    return 0;
}

int main() {
    Player* players[MAX_PLAYERS];
    int playerCount = 0;
    char activeLedger[60];
    char choice;

    //  try to resume a session from yesterday or today
    if (LoadMostRecentSession(players, &playerCount, activeLedger)) {
        printf("[System] Resumed active session: %s\n", activeLedger);
    } else {
        printf("[System] Starting new session: %s\n", activeLedger);
    }

    while (1) {
printf("\n================ %s ================\n", activeLedger);
for (int i = 0; i < playerCount; i += 2) {
    printf("[%d] %-14s | ", i, players[i]->name);
    
    if (i + 1 < playerCount) {
        printf("[%d] %-14s", i + 1, players[i+1]->name);
    }
    
    printf("\nIn: $%-14.2f | In: $%-14.2f\n", 
           players[i]->total_paid, 
           (i + 1 < playerCount) ? players[i+1]->total_paid : 0.0);
           
    printf("--------------------- + ---------------------\n");
}
        printf("\n(A)dd Player  (B)uy-in  (I)nput Cashout  (V)erify (D)elete (Q)uit\nChoice: ");
        if (scanf(" %c", &choice) != 1) break;

        if (choice == 'q' || choice == 'Q') break;

        switch (choice) {
            case 'A': case 'a': {
                char n[30]; float amt; int m;
                printf("Name: "); scanf("%s", n);
                printf("Amt: "); scanf("%f", &amt);
                printf("Method:\n\tVenmo->0\n\tZelle->1\n\tCash->2\n\tCashApp->3\n\tAppleCash->4\n "); scanf("%d", &m);
                players[playerCount++] = CreatePlayer(n, amt, (Method)m);
                SaveAllPlayers(players, playerCount, activeLedger); // AUTO-SAVE
                break;
            }
            case 'B': case 'b': {
                int id; float amt; int m;
                printf("Player ID: "); scanf("%d", &id);
                if (id >= 0 && id < playerCount) {
                    printf("Amt: "); scanf("%f", &amt);
                    printf("Method:\n\tVenmo->0\n\tZelle->1\n\tCash->2\n\tCashApp->3\n\tAppleCash->4\n "); scanf("%d", &m);
                    
                    NewBuyIn(players[id], amt, (Method)m);
                    SaveAllPlayers(players, playerCount, activeLedger); // AUTO-SAVE
                }
                break;
            }
            case 'I': case 'i': {
                int id; float req;
                printf("Player ID: "); scanf("%d", &id);
                if (id >= 0 && id < playerCount) {
                    printf("Requested Out: "); scanf("%f", &req);
                    players[id]->money_requesting_to_pay_out = req;
                    SaveAllPlayers(players, playerCount, activeLedger); // AUTO-SAVE
                }
                break;
            }
            case 'V': case 'v': {
                f32 totalIn = 0, totalOut = 0;
                for(int i=0; i<playerCount; i++) {
                    totalIn += players[i]->total_paid;
                    totalOut += players[i]->money_requesting_to_pay_out;
                }
                printf("\n--- VERIFICATION ---\nTotal In:  $%.2f\nTotal Out: $%.2f\n", totalIn, totalOut);
                printf("Delta:     $%.2f (Should be 0)\n", totalIn - totalOut);
                break;
            }


            case 'D': case 'd': {
                int id;
                printf("Player ID to remove: "); 
                scanf("%d", &id);

                if (id >= 0 && id < playerCount) {
                    printf("Removing: %s from the game...\n", players[id]->name);

                    DestroyPlayer(players[id]);

                    for (int i = id; i < playerCount - 1; i++) {
                        players[i] = players[i + 1];
                    }

                    playerCount--;

                    SaveAllPlayers(players, playerCount, activeLedger);
                    
                    printf("Player removed and ledger updated successfully.\n");
                } else {
                    printf("Error: Invalid Player ID.\n");
                }
                break;
            }


        }
    }

    for (int i = 0; i < playerCount; i++) DestroyPlayer(players[i]);
    return 0;
}
