//
//  smm_object.h
//  SMMarble object
//
//  Object (node / food card / festival card / grade history) interface.
//  The structure itself is defined and used ONLY in smm_object.c.
//

#ifndef smm_object_h
#define smm_object_h

/* node type */
typedef enum smmNode {
    smmNode_lecture = 0,
    smmNode_restaurant,
    smmNode_laboratory,
    smmNode_home,
    smmNode_experiment,
    smmNode_foodChance,
    smmNode_festival,
    smmNode_count               /* number of node types */
} smmNode_e;

/* grade */
typedef enum smmGrade {
    smmGrade_Ap = 0,            /* A+ */
    smmGrade_A0,
    smmGrade_Am,                /* A- */
    smmGrade_Bp,
    smmGrade_B0,
    smmGrade_Bm,
    smmGrade_Cp,
    smmGrade_C0,
    smmGrade_Cm,
    smmGrade_count              /* number of grades */
} smmGrade_e;


//object generation (all of them return an opaque object pointer, NULL on failure)
void* smmObj_genNode(char* name, int type, int credit, int energy);   //board node
void* smmObj_genFood(char* name, int energy);                         //food card
void* smmObj_genFestival(char* mission);                              //festival card
void* smmObj_genGrade(char* lectureName, int credit, smmGrade_e grade); //grade history

//member retrieving
char* smmObj_getName(void* obj);
int smmObj_getType(void* obj);
int smmObj_getCredit(void* obj);
int smmObj_getEnergy(void* obj);
smmGrade_e smmObj_getGrade(void* obj);

//element to string / value
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade);

#endif /* smm_object_h */
