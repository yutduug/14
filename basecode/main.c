//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player information (only used inside main.c)
typedef struct {
    char name[MAX_CHARNAME];
    int pos;              //index of the node where the player stays
    int credit;           //accumulated credit
    int energy;           //current energy
    int flag_experiment;  //1 : in experiment
    int exp_threshold;    //die value needed to finish the experiment
    int graduated;        //1 : graduated (game over)
} player_t;

static player_t players[MAX_PLAYER];
static int player_nr;



//function prototypes
int isGraduated(void);                 //returns index of the graduated player (-1 : nobody)
void generatePlayers(int n, int initEnergy); //generate players
void printGrades(int player);          //print all the grade history of the player
void goForward(int player, int step);  //make player go "step" steps on the board
void printPlayerStatus(void);          //print all player status at the beginning of each turn
float calcAverageGrade(int player);    //calculate average grade (credit-weighted) of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
static int findNodeByType(smmNode_e type);      //find the first node of the given type (-1 : none)




//discard the rest of the current input line
static void clearLine(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//read an integer between min and max (re-ask when invalid, returns min on EOF)
static int readInt(const char *msg, int min, int max)
{
    int v, ret;
    
    while (1)
    {
        printf("%s", msg);
        ret = scanf("%d", &v);
        if (ret == EOF)
            return min;
        clearLine();
        if (ret == 1 && v >= min && v <= max)
            return v;
        printf("  [!] Please enter a number between %i and %i.\n", min, max);
    }
}


int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    if (c != '\n' && c != EOF)
        clearLine();
    
    if (c == 'g' || c == 'G')
        printGrades(player);
    
    return (rand()%MAX_DIE + 1);
}


//find the first node of the given type
static int findNodeByType(smmNode_e type)
{
    int i;
    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getNodeType(smmdb_getData(LISTNO_NODE, i)) == type)
            return i;
    }
    return -1;
}


//check if any player is graduated
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (players[i].graduated)
            return i;
    }
    return -1;
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    
    for (i = 0; i < n; i++)
    {
        printf("Input player %i's name: ", i + 1);
        if (scanf("%199s", players[i].name) != 1)
            sprintf(players[i].name, "Player%i", i + 1);
        clearLine();
        
        players[i].pos = 0;
        players[i].credit = 0;
        players[i].energy = initEnergy;
        players[i].flag_experiment = 0;
        players[i].exp_threshold = 0;
        players[i].graduated = 0;
    }
}


void printPlayerStatus(void)
{
    int i;
    
    printf("\n=============================== PLAYER STATUS ===============================\n");
    for (i = 0; i < player_nr; i++)
    {
        printf(" %-12s | position : %-14s | %-13s | credit : %2i | energy : %3i\n",
               players[i].name,
               smmObj_getName(smmdb_getData(LISTNO_NODE, players[i].pos)),
               players[i].flag_experiment ? "in experiment" : "-",
               players[i].credit,
               players[i].energy);
    }
    printf("=============================================================================\n");
}


//find the grade (history object) of the lecture. NULL if the player has not taken it
void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    void *obj;
    
    for (i = 0; i < len; i++)
    {
        obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getName(obj), lectureName) == 0)
            return obj;
    }
    return NULL;
}


//take the lecture : random grade is generated and stored in the player's history list
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % (C_MINUS + 1));
    
    smmdb_addTail(LISTNO_OFFSET_GRADE + player, smmObj_genGrade(lectureName, credit, grade));
    return grade;
}


float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float sum = 0.0f;
    void *obj;
    
    for (i = 0; i < len; i++)
    {
        obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        sum += smmObj_getGradeScore(smmObj_getGrade(obj)) * smmObj_getCredit(obj);
        totalCredit += smmObj_getCredit(obj);
    }
    
    if (totalCredit == 0)
        return 0.0f;
    return sum / totalCredit;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    void *obj;
    
    printf("\n----------- Grade history of %s -----------\n", players[player].name);
    if (len == 0)
        printf(" (no lecture taken yet)\n");
    
    for (i = 0; i < len; i++)
    {
        obj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf(" %-14s | credit : %2i | grade : %s\n",
               smmObj_getName(obj),
               smmObj_getCredit(obj),
               smmObj_getGradeName(smmObj_getGrade(obj)));
    }
    printf(" Total credit : %i | Average grade : %.2f\n", players[player].credit, calcAverageGrade(player));
    printf("-------------------------------------------------\n");
}


//make player go "step" steps on the board (check if player is graduated)
void goForward(int player, int step)
{
    int i;
    void *node;
    
    printf("\n %s moves %i step(s) :\n", players[player].name, step);
    
    for (i = 0; i < step; i++)
    {
        players[player].pos = (players[player].pos + 1) % board_nr; //last node -> first node
        node = smmdb_getData(LISTNO_NODE, players[player].pos);
        printf("   -> %s (%s)\n", smmObj_getName(node), smmObj_getNodeName(smmObj_getNodeType(node)));
        
        if (smmObj_getNodeType(node) == home) //passing / arriving at home
        {
            players[player].energy += smmObj_getEnergy(node);
            printf("      [HOME] +%i energy (energy : %i)\n", smmObj_getEnergy(node), players[player].energy);
            
            if (players[player].credit >= GRADUATE_CREDIT)
            {
                players[player].graduated = 1;
                return; //game ends immediately
            }
        }
    }
}


//action code when a player stays at a node
void actionNode(int player)
{
    void *node = smmdb_getData(LISTNO_NODE, players[player].pos);
    smmNode_e type = smmObj_getNodeType(node);
    char *name = smmObj_getName(node);
    void *card;
    int lab;
    
    switch(type)
    {
        case lecture:
        {
            int needEnergy = smmObj_getEnergy(node);
            int credit = smmObj_getCredit(node);
            
            printf(" [LECTURE] %s (credit : %i, energy needed : %i)\n", name, credit, needEnergy);
            
            if (findGrade(player, name) != NULL)
            {
                printf("   You have already taken this lecture.\n");
            }
            else if (players[player].energy < needEnergy)
            {
                printf("   Not enough energy to take this lecture. (energy : %i)\n", players[player].energy);
            }
            else if (readInt("   Take this lecture? (1: take, 0: drop) : ", 0, 1) == 1)
            {
                smmGrade_e grade = takeLecture(player, name, credit);
                
                players[player].energy -= needEnergy;
                players[player].credit += credit;
                printf("   You took %s! Grade : %s (credit : %i, energy : %i)\n",
                       name, smmObj_getGradeName(grade), players[player].credit, players[player].energy);
            }
            else
            {
                printf("   You dropped %s.\n", name);
            }
            break;
        }
        
        case restaurant:
            players[player].energy += smmObj_getEnergy(node);
            printf(" [RESTAURANT] %s : +%i energy (energy : %i)\n", name, smmObj_getEnergy(node), players[player].energy);
            break;
        
        case laboratory:
            printf(" [LABORATORY] %s : no experiment in progress.\n", name);
            break;
        
        case home:
            //energy is already added in goForward()
            printf(" [HOME] %s\n", name);
            break;
        
        case experiment:
            lab = findNodeByType(laboratory);
            if (lab < 0)
            {
                printf(" [EXPERIMENT] There is no laboratory on the board.\n");
                break;
            }
            players[player].flag_experiment = 1;
            players[player].exp_threshold = rand() % MAX_DIE + 1;
            players[player].pos = lab;
            printf(" [EXPERIMENT] %s goes to the laboratory (%s)! Experiment succeeds with a die of %i or more.\n",
                   players[player].name,
                   smmObj_getName(smmdb_getData(LISTNO_NODE, lab)),
                   players[player].exp_threshold);
            break;
        
        case foodChance:
            if (food_nr <= 0)
                break;
            card = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            players[player].energy += smmObj_getEnergy(card);
            printf(" [FOOD CHANCE] You picked '%s' : %+i energy (energy : %i)\n",
                   smmObj_getName(card), smmObj_getEnergy(card), players[player].energy);
            break;
        
        case festival:
            if (festival_nr <= 0)
                break;
            card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf(" [FESTIVAL] Mission : %s\n", smmObj_getName(card));
            printf("   (Press Enter after completing the mission)");
            clearLine();
            break;
        
        default:
            break;
    }
}


//one experiment attempt (costs energy every try). returns 1 if the experiment is finished
static int tryExperiment(int player, int die)
{
    void *lab = smmdb_getData(LISTNO_NODE, players[player].pos);
    
    players[player].energy -= smmObj_getEnergy(lab); //energy can be negative
    printf(" [EXPERIMENT] die : %i (needed : %i) / energy -%i (energy : %i)\n",
           die, players[player].exp_threshold, smmObj_getEnergy(lab), players[player].energy);
    
    if (die >= players[player].exp_threshold)
    {
        players[player].flag_experiment = 0;
        printf("   Experiment succeeded! %s can move on.\n", players[player].name);
        return 1;
    }
    
    printf("   Experiment failed... %s stays in the laboratory.\n", players[player].name);
    return 0;
}



int main(int argc, const char * argv[]) {
    
    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int winner;
    
    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    
    srand(time(NULL));
    
    
    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig 
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }
    
    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        void *node;
        
        if (type < lecture || type > festival)
        {
            printf("[WARNING] node '%s' has an invalid type (%i). Skipped.\n", name, type);
            continue;
        }
        
        //store the parameter set
        node = smmObj_genNode(name, (smmNode_e)type, credit, energy);
        if (node == NULL || smmdb_addTail(LISTNO_NODE, node) < 0)
        {
            printf("[ERROR] failed to store node '%s'.\n", name);
            return -1;
        }
        printf("Node %2i : %-14s (%-10s) credit : %2i, energy : %2i\n",
               board_nr, smmObj_getName(node), smmObj_getNodeName(smmObj_getNodeType(node)),
               smmObj_getCredit(node), smmObj_getEnergy(node));
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);
    
    if (board_nr == 0 || smmObj_getNodeType(smmdb_getData(LISTNO_NODE, 0)) != home)
    {
        printf("[ERROR] the first node of %s must be a home node.\n", BOARDFILEPATH);
        return -1;
    }
    
    
    
    //2. food card config 
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }
    
    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %d", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void *food = smmObj_genFood(name, energy);
        if (food == NULL || smmdb_addTail(LISTNO_FOODCARD, food) < 0)
        {
            printf("[ERROR] failed to store food card '%s'.\n", name);
            return -1;
        }
        printf("Food %2i : %-10s energy : %i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);
    
    
    
    //3. festival card config 
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }
    
    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        //store the parameter set
        void *fest = smmObj_genFest(name);
        if (fest == NULL || smmdb_addTail(LISTNO_FESTCARD, fest) < 0)
        {
            printf("[ERROR] failed to store festival card '%s'.\n", name);
            return -1;
        }
        printf("Festival %2i : %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);
    
    
    
    //2. Player configuration ---------------------------------------------------------------------------------
    player_nr = readInt("\nInput the number of players : ", 1, MAX_PLAYER);
    generatePlayers(player_nr, smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0))); //initial energy = home energy
    
    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;
        int canMove = 1;
        
        //4-1. initial printing
        printPlayerStatus();
        printf("\n>>> %s's turn!\n", players[turn].name);
        
        //4-2. die rolling (if not in experiment)
        die_result = rolldie(turn);
        if (players[turn].flag_experiment) //in experiment : try the experiment instead of moving
            canMove = tryExperiment(turn, die_result);
        
        //4-3. go forward
        if (canMove)
        {
            goForward(turn, die_result);
            if (isGraduated() >= 0)
                break;
            
            //4-4. take action at the destination node of the board
            actionNode(turn);
        }
        
        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }
    
    //5. game over : print the graduate's lectures
    winner = isGraduated();
    printf("\n=============================================================================\n");
    printf(" Congratulations! %s graduated with %i credits!\n", players[winner].name, players[winner].credit);
    printf("=============================================================================\n");
    printGrades(winner);
    
    return 0;
}
