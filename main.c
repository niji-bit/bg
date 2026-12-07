//
//  main.c
//  SMMarble
//
//  Player management and main game flow.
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

//player structure (player management is the job of main.c)
typedef struct player {
    char name[MAX_CHARNAME];
    int pos;                //index of the node where the player stays
    int credit;             //accumulated credit
    int energy;             //current energy
    int flag_graduated;     //1 if graduated
    int flag_experiment;    //1 if in experiment state
    int exp_threshold;      //success threshold of the experiment
} player_t;

static player_t players[MAX_PLAYER];
static int player_nr;


//function prototypes
int isGraduated(void);                      //check if any player is graduated (returns player index, -1 if nobody)
void generatePlayers(int n, int initEnergy);//generate players
void printPlayerStatus(void);               //print all player status at the beginning of each turn
void goForward(int player, int step);       //make player go "step" steps on the board
float calcAverageGrade(int player);         //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player);               //print all the grade history of the player
int rolldie(int player);
void actionNode(int player);


//read one line from the keyboard (newline removed). The program ends if the input is closed.
static void readLine(char *buf, int size)
{
    int len;

    fflush(stdout);
    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\n[INPUT CLOSED] Game ends.\n");
        exit(0);
    }

    len = (int)strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[--len] = '\0';
}

//find the first node of the given type (-1 if there is no such node)
static int findNodeByType(smmNode_e type)
{
    int i;

    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == (int)type)
            return i;
    }
    return -1;
}


int isGraduated(void)
{
    int i;

    for (i = 0; i < player_nr; i++)
    {
        if (players[i].flag_graduated)
            return i;
    }
    return -1;
}

void generatePlayers(int n, int initEnergy)
{
    int i;
    char buf[MAX_CHARNAME];

    for (i = 0; i < n; i++)
    {
        do
        {
            printf("Input player %i name : ", i);
            readLine(buf, sizeof(buf));
        }
        while (strlen(buf) == 0);

        strncpy(players[i].name, buf, MAX_CHARNAME - 1);
        players[i].name[MAX_CHARNAME - 1] = '\0';
        players[i].pos = 0;
        players[i].credit = 0;
        players[i].energy = initEnergy;
        players[i].flag_graduated = 0;
        players[i].flag_experiment = 0;
        players[i].exp_threshold = 0;
    }
}

void printPlayerStatus(void)
{
    int i;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* node = smmdb_getData(LISTNO_NODE, players[i].pos);

        printf("%s at %i.%s%s, credit: %i, energy: %i\n",
               players[i].name, players[i].pos, smmObj_getName(node),
               players[i].flag_experiment ? "(exp.)" : "",
               players[i].credit, players[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n");
}

float calcAverageGrade(int player)
{
    int i;
    int totalCredit = 0;
    float totalScore = 0.0f;

    for (i = 0; i < smmdb_len(LISTNO_OFFSET_GRADE + player); i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);

        totalScore += smmObj_getGradeScore(smmObj_getGrade(g)) * smmObj_getCredit(g);
        totalCredit += smmObj_getCredit(g);
    }

    if (totalCredit == 0)
        return 0.0f;
    return totalScore / totalCredit;
}

void* findGrade(int player, char *lectureName)
{
    int i;

    for (i = 0; i < smmdb_len(LISTNO_OFFSET_GRADE + player); i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);

        if (strcmp(smmObj_getName(g), lectureName) == 0)
            return g;
    }
    return NULL;
}

//take the lecture : a random grade is generated and stored in the grade history of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % smmGrade_count);
    void* g = smmObj_genGrade(lectureName, credit, grade);

    if (g == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + player, g) != 0)
    {
        printf("[ERROR] failed to store the grade of %s\n", lectureName);
        return smmGrade_count;
    }
    return grade;
}

void printGrades(int player)
{
    int i;

    printf("--> Printing player %s's grade (average %f) ::::\n",
           players[player].name, calcAverageGrade(player));

    if (smmdb_len(LISTNO_OFFSET_GRADE + player) == 0)
        printf("  => (no lecture taken yet)\n");

    for (i = 0; i < smmdb_len(LISTNO_OFFSET_GRADE + player); i++)
    {
        void* g = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);

        printf("  => %s (credit:%i) : %s\n", smmObj_getName(g), smmObj_getCredit(g),
               smmObj_getGradeName(smmObj_getGrade(g)));
    }
}

//move step by step, printing every node that the player goes through
void goForward(int player, int step)
{
    int i;
    void* node;

    for (i = 0; i < step; i++)
    {
        players[player].pos = (players[player].pos + 1) % board_nr;
        node = smmdb_getData(LISTNO_NODE, players[player].pos);
        printf("  => Jump to %i.%s\n", players[player].pos, smmObj_getName(node));

        //passing (or arriving at) home : energy is charged
        if (smmObj_getType(node) == smmNode_home)
        {
            players[player].energy += smmObj_getEnergy(node);
            printf("   -> returned to HOME! energy charged by %i (total : %i)\n",
                   smmObj_getEnergy(node), players[player].energy);

            //enough credit + home => graduated (game ends immediately)
            if (players[player].credit >= GRADUATE_CREDIT)
            {
                players[player].flag_graduated = 1;
                return;
            }
        }
    }
}

int rolldie(int player)
{
    char buf[MAX_CHARNAME];

    printf(" Press enter to roll a die (type g to see grade): ");
    readLine(buf, sizeof(buf));

    if (buf[0] == 'g')
        printGrades(player);

    return (rand() % MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int player)
{
    player_t* p = &players[player];
    void* node = smmdb_getData(LISTNO_NODE, p->pos);
    char buf[MAX_CHARNAME];

    switch (smmObj_getType(node))
    {
        case smmNode_lecture:
        {
            char* lname = smmObj_getName(node);
            int credit = smmObj_getCredit(node);
            int need = smmObj_getEnergy(node);

            if (findGrade(player, lname) != NULL)
            {
                printf("   -> %s has already taken the lecture %s!!\n", p->name, lname);
            }
            else if (p->energy < need)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       p->name, lname, p->energy, need);
            }
            else
            {
                while (1)
                {
                    printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? : ",
                           lname, credit, need);
                    readLine(buf, sizeof(buf));

                    if (strcmp(buf, "join") == 0)
                    {
                        smmGrade_e grade = takeLecture(player, lname, credit);

                        if (grade != smmGrade_count)
                        {
                            p->credit += credit;
                            p->energy -= need;
                            printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                                   p->name, lname, smmObj_getGradeName(grade),
                                   calcAverageGrade(player), p->energy);
                        }
                        break;
                    }
                    else if (strcmp(buf, "drop") == 0)
                    {
                        printf("   -> Player %s drops the lecture %s!\n", p->name, lname);
                        break;
                    }
                    printf("   -> invalid input! input \"drop\" or \"join\"!\n");
                }
            }
            break;
        }

        case smmNode_restaurant:
            p->energy += smmObj_getEnergy(node);
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   smmObj_getName(node), smmObj_getEnergy(node), p->energy);
            break;

        case smmNode_laboratory:
            if (p->flag_experiment)
            {
                int result;

                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n",
                       p->exp_threshold);
                result = rolldie(player);
                p->energy -= smmObj_getEnergy(node);    //energy is consumed for every trial (can be negative)
                printf("   -> Experiment result : %i, ", result);

                if (result >= p->exp_threshold)
                {
                    p->flag_experiment = 0;
                    printf("success! %s finishes the experiment (consumed energy : %i, remained energy : %i)\n",
                           p->name, smmObj_getEnergy(node), p->energy);
                }
                else
                {
                    printf("fail T_T. %s needs more experiment...... (consumed energy : %i, remained energy : %i)\n",
                           p->name, smmObj_getEnergy(node), p->energy);
                }
            }
            else
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
            }
            break;

        case smmNode_experiment:
        {
            int lab = findNodeByType(smmNode_laboratory);

            if (lab < 0)
            {
                printf("   -> There is no laboratory on the board. Nothing happens.\n");
                break;
            }

            p->flag_experiment = 1;
            p->exp_threshold = rand() % MAX_DIE + 1;
            p->pos = lab;       //move to the laboratory
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab (threshold: %i).\n",
                   p->name, p->exp_threshold);
            break;
        }

        case smmNode_foodChance:
        {
            void* food;

            printf("   -> %s gets a food chance! press enter to pick a food card: ", p->name);
            readLine(buf, sizeof(buf));

            if (food_nr == 0)
            {
                printf("   -> There is no food card.\n");
                break;
            }

            food = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            p->energy += smmObj_getEnergy(food);
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   p->name, smmObj_getName(food), smmObj_getEnergy(food), p->energy);
            break;
        }

        case smmNode_festival:
        {
            void* fest;

            printf("   -> %s participates to Snow Festival! press enter to pick a festival card: ", p->name);
            readLine(buf, sizeof(buf));

            if (festival_nr == 0)
            {
                printf("   -> There is no festival card.\n");
                break;
            }

            fest = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s\n", smmObj_getName(fest));
            printf("   -> (%s, please do the mission! press enter when done) ", p->name);
            readLine(buf, sizeof(buf));
            break;
        }

        case smmNode_home:      //energy is already charged in goForward()
        default:
            break;
    }
}


int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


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
        void* node = smmObj_genNode(name, type, credit, energy);

        if (node == NULL || smmdb_addTail(LISTNO_NODE, node) != 0)
        {
            printf("[ERROR] invalid node setting : %s (type %i)\n", name, type);
            continue;
        }
        printf(" => %i. %s (%s), credit:%i, energy:%i\n", board_nr, name,
               smmObj_getNodeName((smmNode_e)type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0 || smmObj_getType(smmdb_getData(LISTNO_NODE, 0)) != smmNode_home)
    {
        printf("[ERROR] the first node of the board must exist and must be the home node!\n");
        getchar();
        return -1;
    }


    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        getchar();
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %d", name, &energy) == 2) //read a food parameter set
    {
        void* food = smmObj_genFood(name, energy);

        if (food == NULL || smmdb_addTail(LISTNO_FOODCARD, food) != 0)
        {
            printf("[ERROR] invalid food card : %s\n", name);
            continue;
        }
        printf(" => %i. %s, charge:%i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        getchar();
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1) //read a festival card string
    {
        void* fest = smmObj_genFestival(name);

        if (fest == NULL || smmdb_addTail(LISTNO_FESTCARD, fest) != 0)
        {
            printf("[ERROR] invalid festival card : %s\n", name);
            continue;
        }
        printf(" => %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);


    //2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n=============================================================================\n");
    printf("                Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("=============================================================================\n\n");

    do
    {
        char buf[MAX_CHARNAME];

        printf("Input No. of players (1 ~ %i) : ", MAX_PLAYER);
        readLine(buf, sizeof(buf));
        player_nr = atoi(buf);
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    //initial energy = energy of the home node (first node)
    generatePlayers(player_nr, smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n[%s's turn]\n", players[turn].name);

        //4-2. die rolling (if not in experiment)
        //4-3. go forward
        if (!players[turn].flag_experiment)
        {
            die_result = rolldie(turn);
            printf("   -> %s rolls %i\n", players[turn].name, die_result);
            goForward(turn, die_result);
        }

        if (isGraduated() >= 0)     //graduated by arriving home : the game ends immediately
            break;

        //4-4. take action at the destination node of the board
        actionNode(turn);

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //game over : print the graduate's result
    turn = isGraduated();
    printf("\n=============================================================================\n");
    printf("Congraturation!!!! %s graduates with credits %i (grade:%f)!\n",
           players[turn].name, players[turn].credit, calcAverageGrade(turn));
    printf("=============================================================================\n");
    printGrades(turn);

    printf("\nPress enter to exit.");
    readLine(name, sizeof(name));

    return 0;
}
