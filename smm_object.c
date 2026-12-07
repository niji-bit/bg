//
//  smm_object.c
//  SMMarble
//
//  The only place where the object structure is defined.
//  (no standard I/O here, no inclusion of smm_database.h)
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static char* smmNodeName[smmNode_count] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

static char* smmGradeName[smmGrade_count] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradeScore[smmGrade_count] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};

//one structure type for every kind of object
typedef struct smmObject {
    char name[MAX_CHARNAME];    //node name / food name / mission string / lecture name
    int type;                   //node type (smmNode_e) - only for nodes
    int credit;                 //credit - lecture node / grade history
    int energy;                 //energy - consume or charge amount
    smmGrade_e grade;           //grade - only for grade history
} smmObj_t;


//object generation
static smmObj_t* allocObj(char* name)
{
    smmObj_t* obj;

    if (name == NULL)
        return NULL;

    obj = (smmObj_t*)malloc(sizeof(smmObj_t));
    if (obj == NULL)
        return NULL;

    memset(obj, 0, sizeof(smmObj_t));
    strncpy(obj->name, name, MAX_CHARNAME - 1);
    obj->name[MAX_CHARNAME - 1] = '\0';
    obj->type = -1;
    obj->grade = smmGrade_count;    //"no grade"

    return obj;
}

void* smmObj_genNode(char* name, int type, int credit, int energy)
{
    smmObj_t* obj;

    if (type < 0 || type >= smmNode_count)
        return NULL;
    if ((obj = allocObj(name)) == NULL)
        return NULL;

    obj->type = type;
    obj->credit = credit;
    obj->energy = energy;
    return obj;
}

void* smmObj_genFood(char* name, int energy)
{
    smmObj_t* obj;

    if ((obj = allocObj(name)) == NULL)
        return NULL;

    obj->energy = energy;
    return obj;
}

void* smmObj_genFestival(char* mission)
{
    return allocObj(mission);
}

void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade)
{
    smmObj_t* obj;

    if (grade < 0 || grade >= smmGrade_count)
        return NULL;
    if ((obj = allocObj(lectureName)) == NULL)
        return NULL;

    obj->credit = credit;
    obj->grade = grade;
    return obj;
}


//member retrieving
char* smmObj_getName(void* obj)
{
    return ((smmObj_t*)obj)->name;
}

int smmObj_getType(void* obj)
{
    return ((smmObj_t*)obj)->type;
}

int smmObj_getCredit(void* obj)
{
    return ((smmObj_t*)obj)->credit;
}

int smmObj_getEnergy(void* obj)
{
    return ((smmObj_t*)obj)->energy;
}

smmGrade_e smmObj_getGrade(void* obj)
{
    return ((smmObj_t*)obj)->grade;
}


//element to string / value
char* smmObj_getNodeName(smmNode_e type)
{
    if (type < 0 || type >= smmNode_count)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= smmGrade_count)
        return "-";
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    if (grade < 0 || grade >= smmGrade_count)
        return 0.0f;
    return smmGradeScore[grade];
}
