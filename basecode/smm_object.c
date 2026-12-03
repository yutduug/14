//
//  smm_object.c
//  SMMarble
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9

//one struct type represents node / food card / festival card / grade history
typedef struct {
    char name[MAX_CHARNAME];
    smmNode_e type;      //node only
    int credit;          //node(lecture) / grade history
    int energy;          //node / food card
    smmGrade_e grade;    //grade history only
} smmObj_t;

static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture", "restaurant", "laboratory", "home",
    "experiment", "foodChance", "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

static float smmGradeScore[MAX_GRADE] = {
    4.3f, 4.0f, 3.7f, 3.3f, 3.0f, 2.7f, 2.3f, 2.0f, 1.7f
};


//object generation
static smmObj_t* smmObj_alloc(char *name)
{
    smmObj_t *obj = (smmObj_t*)malloc(sizeof(smmObj_t));
    if (obj == NULL)
        return NULL;
    
    memset(obj, 0, sizeof(smmObj_t));
    strncpy(obj->name, name, MAX_CHARNAME - 1);
    obj->name[MAX_CHARNAME - 1] = '\0';
    return obj;
}

void* smmObj_genNode(char *name, smmNode_e type, int credit, int energy)
{
    smmObj_t *obj = smmObj_alloc(name);
    if (obj != NULL)
    {
        obj->type = type;
        obj->credit = credit;
        obj->energy = energy;
    }
    return obj;
}

void* smmObj_genFood(char *name, int energy)
{
    smmObj_t *obj = smmObj_alloc(name);
    if (obj != NULL)
        obj->energy = energy;
    return obj;
}

void* smmObj_genFest(char *mission)
{
    return smmObj_alloc(mission);
}

void* smmObj_genGrade(char *lectureName, int credit, smmGrade_e grade)
{
    smmObj_t *obj = smmObj_alloc(lectureName);
    if (obj != NULL)
    {
        obj->credit = credit;
        obj->grade = grade;
    }
    return obj;
}


//member retrieving
char* smmObj_getName(void *obj)
{
    return ((smmObj_t*)obj)->name;
}

smmNode_e smmObj_getNodeType(void *obj)
{
    return ((smmObj_t*)obj)->type;
}

int smmObj_getCredit(void *obj)
{
    return ((smmObj_t*)obj)->credit;
}

int smmObj_getEnergy(void *obj)
{
    return ((smmObj_t*)obj)->energy;
}

smmGrade_e smmObj_getGrade(void *obj)
{
    return ((smmObj_t*)obj)->grade;
}


//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    return smmGradeScore[grade];
}
