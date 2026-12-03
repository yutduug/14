//
//  smm_object.h
//  SMMarble object definition (the struct itself is hidden in smm_object.c)
//

#ifndef smm_object_h
#define smm_object_h

typedef enum {
    lecture = 0,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
} smmNode_e;

typedef enum {
    A_PLUS = 0,
    A_ZERO,
    A_MINUS,
    B_PLUS,
    B_ZERO,
    B_MINUS,
    C_PLUS,
    C_ZERO,
    C_MINUS
} smmGrade_e;

//object generation (every object is returned as void*)
void* smmObj_genNode(char *name, smmNode_e type, int credit, int energy); //board node
void* smmObj_genFood(char *name, int energy);                             //food card
void* smmObj_genFest(char *mission);                                      //festival card
void* smmObj_genGrade(char *lectureName, int credit, smmGrade_e grade);   //grade history

//member retrieving
char*      smmObj_getName(void *obj);     //node / food / festival / lecture name
smmNode_e  smmObj_getNodeType(void *obj); //node only
int        smmObj_getCredit(void *obj);   //node(lecture) / grade history
int        smmObj_getEnergy(void *obj);   //node / food card
smmGrade_e smmObj_getGrade(void *obj);    //grade history only

//element to string / value
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade); //A+ = 4.3 ... C- = 1.7

#endif
