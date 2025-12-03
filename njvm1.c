#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "support.h"
#include "bigint.h"
//YENI
#include <assert.h>


typedef struct {
  unsigned int size;  
  unsigned char mark;//YENI 
  unsigned char data[1];    
}*ObjRef;

#define MSB  (1 << (8 * sizeof(unsigned int) - 1))
#define IS_PRIM(objRef) (((objRef)->size & MSB) == 0)
#define GET_SIZE(objRef) ((objRef)->size & ~MSB)
#define GET_REFS(objRef) ((ObjRef*)(objRef)->data)
#define halt 0
#define pushc 1
#define add 2
#define sub 3
#define mul 4
#define div 5
#define mod 6
#define rdint 7
#define wrint 8
#define rdchr 9
#define wrchr 10
#define pushg 11
#define popg 12
#define asf 13
#define rsf 14
#define pushl 15
#define popl 16
#define eq 17
#define ne 18
#define lt 19
#define le 20
#define gt 21
#define ge 22
#define jmp 23
#define brf 24
#define brt 25
#define call 26
#define ret 27
#define drop 28
#define pushr 29
#define popr 30
#define dup 31
#define new 32
#define getf 33
#define putf 34
#define newa 35
#define getfa 36
#define putfa 37
#define getsz 38
#define pushn 39
#define refeq 40
#define refne 41
#define IMMEDIATE(x) ((x) & 0x00FFFFFF)
#define SIGN_EXTEND(i) ((i) & 0x00800000 ? (i) | 0xFF000000 : (i))
void execute(int opcode);
void debugopcode(int op);


typedef struct{
  bool isObjRef; 
  union{
    ObjRef objRef;  
    int number;    
  }u;
}StackSlot;

void fatalError(char *msg) {
  printf("Fatal error: %s\n", msg);
  exit(1);
}
//YENI mark kullanarak objekt ve referanaslari isaret
void mark(ObjRef obj) {
    if (obj == NULL || obj->mark) {
        return; // Zaten isaretlenmis  veya null
    }
    obj->mark = 1;

    // Eğer nesne compound bir nesne ise, tüm referanslarını işaretle
    if (!IS_PRIM(obj)) {
        unsigned int size = GET_SIZE(obj);
        ObjRef *refs = GET_REFS(obj);
        for (unsigned int i = 0; i < size; i++) {
            mark(refs[i]);
        }
    }
}
//YENI  stack globalleri isaretleme
void markAll() {
    // Stack
    for (unsigned int i = 0; i < sp; i++) {
        if (stack[i].isObjRef) {
            mark(stack[i].u.objRef);
        }
    }

    // Global 
    for (unsigned int i = 0; i < anzvariablen; i++) {
        mark(sda[i]);
    }

    // registerlar
    mark(rv);
}
//YENI isaretlemnmis nesneleri temizleme
void sweep() {
    char *current = heap;
    while (current < heap + heapgrosse) {
        ObjRef obj = (ObjRef)current;
        if (obj->mark) {
            obj->mark = 0; 
        } else {
            // Nesneyi serbest bırak
            memset(obj, 0, sizeof(unsigned int) + GET_SIZE(obj) * sizeof(unsigned char));
        }
        current += sizeof(unsigned int) + GET_SIZE(obj) * sizeof(unsigned char);
    }
}
//YENI garbage collector icin hafiza doluluk kontrolu
void *newObject(unsigned int size) {
    if (heap_full_condition()) {
        markAll();
        sweep();
        if (heap_full_condition()) {
            fatalError("Out of memory after GC");
        }
    }
    // Yeni nesneyi düzenle 
    ObjRef obj = (ObjRef)(heap + hp);
    obj->size = size;
    obj->mark = 0;
    hp += sizeof(unsigned int) + size * sizeof(unsigned char);
    return obj;
}
//YENI 
ObjRef newCompoundObject(unsigned int size) {
    if (heap_full_condition()) {
        markAll();
        sweep();
        if (heap_full_condition()) {
            fatalError("Out of memory after GC");
        }
    }
    // Yeni birlesik nesneyi duzenle 
    ObjRef obj = (ObjRef)(heap + hp);
    obj->size = size | 0x80000000; // compound object isareti ekle
    obj->mark = 0;
    hp += sizeof(unsigned int) + size * sizeof(ObjRef);
    return obj;
}




void * newPrimObject(int dataSize) {
  ObjRef bigObjRef;

  bigObjRef = malloc(sizeof(unsigned int) + dataSize * sizeof(unsigned char));
  if (bigObjRef == NULL) {
    fatalError("newPrimObject() got no memory");
  }
  bigObjRef->size = dataSize;
  return bigObjRef;
}

void * getPrimObjectDataPointer(void * obj){
    ObjRef oo = ((ObjRef)  (obj));
    return oo->data;
}

StackSlot *stack;
unsigned int *programm_speicher;
ObjRef *sda;
FILE *file1;
unsigned int pc = 0;
unsigned int sp = 0;
signed int fp = 0;
ObjRef rv;
int debug = 0;
int breakpoint = -1;
int opcode;
char *opcodestr;
int a;
int b;
unsigned int IR = 0;
char *heap;
char* quellspeicher;
char* zielspeicher;
int stackgrosse;
int heapgrosse;
int hp=0;


ObjRef newCompoundObject(unsigned int size){
  ObjRef object = (ObjRef)malloc(sizeof(unsigned int) + size*sizeof(ObjRef));
  object->size = size|MSB;
  for(int i=0;i<size;i++){
   GET_REFS(object)[i]=NULL;
  }
  return object;
}

int main(int argc, char *argv[])
{
    if (argc == 1)
    {
        printf("Error: no code file specified\n");
        exit(1);
    }
    else if ((strncmp(argv[1], "--", 2) == 0) && !((strcmp(argv[1], "--stack") == 0) || (strcmp(argv[1], "--heap") == 0 || (strcmp(argv[1], "--gcpurge") == 0))))
    {
        if (strcmp(argv[1], "--help") == 0)
        {
            printf("Usage: ./njvm [options] <code file> \n");
            printf("Options: \n");
            printf("--stack <n>      set stack size to n KBytes (default: n = 64)\n");
            printf("--heap <n>       set heap size to n KBytes (default: n = 8192)\n");
            printf("--gcstats        show garbage collection statistics\n");
            printf("--gcpurge        purge old objects after collection\n");
            printf("  --debug          start virtual machine in debug mode      \n");
            printf("  --version        show version and exit\n");
            printf("  --help           show this help and exit\n");
        }
        else if (strcmp(argv[1], "--version") == 0)
        {
            char *aktuellezeit = _TIME_;
            char *aktuellesdatum = _DATE_;
            printf("Ninja Virtual Mashine version 8 (compiled %s, %s)\n", aktuellesdatum, aktuellezeit);
        }else
        {
            printf("Error: unknown option '%s', try './njvm --help'\n", argv[1]);
        }
    }

    else
    {
        if(strcmp(argv[5],"--gcpurge")==0){
            //Garbage collector icin yer tutucu
            
        }
        if((strcmp(argv[1], "--stack") == 0) || (strcmp(argv[3], "--stack") == 0)){
            if(strcmp(argv[1], "--stack") == 0){
            stack= malloc(atoi(argv[2])*1024);
            stackgrosse=atoi(argv[2])*1024;
            }else if(strcmp(argv[3], "--stack") == 0){
               stack= malloc(atoi(argv[4])*1024);
               stackgrosse=atoi(argv[4])*1024;
            }   
        
        }else {
      stack = malloc(64 * 1024 * sizeof(unsigned char));
      stackgrosse = 64 * 1024;
    }
        //burda degiklik
        /*else if(!(strcmp(argv[1], "--stack") == 0) && !(strcmp(argv[3], "--stack") == 0)){
            stack = malloc(64*1024*sizeof(unsigned char));
            stackgrosse=64*1024;*/
        

        if((strcmp(argv[1],"--heap") == 0) || (strcmp(argv[3],"--heap") == 0)){
            if(strcmp(argv[1],"--heap") == 0){
                heap=malloc(atoi(argv[2])*1024);
                heapgrosse=atoi(argv[2])*1024;
                }
            else if(strcmp(argv[3],"--heap") == 0){
                heap=malloc(atoi(argv[4])*1024);
                heapgrosse=atoi(argv[4])*1024;
            }
            //quellspeicher->heap[0];
            //zielspeicher->heap[(heapgrosse/2)-1];    
        }else if(!(strcmp(argv[1],"--heap") == 0) && !(strcmp(argv[3],"--heap") == 0)){
            heap = malloc(8192*1024*sizeof(unsigned char));
            heapgrosse=8192*1024;
            //quellspeicher->heap[0];
            //zielspeicher->heap[(heapgrosse/2)-1]; 
        }

        printf("Ninja Virtual Machine started\n");
        file1 = fopen(argv[argc - 1], "r");
        if (file1 == NULL)
        {
            printf("Error: cannot open code file '%s' \n", argv[argc - 1]);
            exit(1);
        }
        /*
        if(argc==2){
          file1 = fopen(argv[1], "r");
          if (file1 == NULL){
            printf("Error: cannot open code file '%s' \n", argv[1]);
            exit(1);
            }
        }else if(argc==4){
           file1 = fopen(argv[3], "r");
            if (file1 == NULL){
            printf("Error: cannot open code file '%s' \n", argv[3]);
            exit(1);
            }
        }else if(argc==6){
            file1 = fopen(argv[5], "r");
            if (file1 == NULL){
            printf("Error: cannot open code file '%s' \n", argv[3]);
            exit(1);
            }
        }else if(argc==7){
            file1 = fopen(argv[6], "r");
            if (file1 == NULL){
                printf("Error: cannot open code file '%s' \n", argv[6]);
            }
            
            exit(1);
        }
        */
        char type[4];
        fread(type, sizeof(char), 4, file1);

        if (strcmp(type, "NJBF") != 0)

        {
            printf("File ist nicht wegen der Format geeignet. \n ");
            exit(1);
        }
        int version;
        fread(&version, sizeof(int), 1, file1);
        if (version > 8)
        {
            printf("Version ist nicht mit unser Machine geeignet.\n");
            exit(1);
        }

        int anzinstructions;
        fread(&anzinstructions, sizeof(int), 1, file1);
        programm_speicher = (unsigned int *)malloc(anzinstructions * sizeof(unsigned int));

        int anzvariablen;
        fread(&anzvariablen, sizeof(int), 1, file1);
        sda = malloc(anzvariablen * sizeof(ObjRef));

        fread(programm_speicher, sizeof(unsigned int), anzinstructions, file1);
        fclose(file1);
        
            while (!halt)
            {
                IR = programm_speicher[pc];
                pc++;
                opcode = IR >> 24;
                execute(opcode);
            }
        
        if ((strncmp(argv[2], "--", 2) == 0) & !((strcmp(argv[2], "--debug") == 0)) & (argc == 3))
        {
            printf("Error: unknown option '%s', try './njvm --help'\n", argv[1]);
        }
        else if ((strcmp(argv[2], "--debug") == 0))
        {
            debug = 1;
            IR = programm_speicher[pc];
            opcode = IR >> 24;
            debugopcode(opcode);
            if (debug == 1)
            {
                printf("DEBUG: file '%s' loaded (code size = %d data size = %d)\n", argv[1], anzinstructions, anzvariablen);
            }
            while (debug == 1)
            {

                printf("%04d: %s %d\n", pc, opcodestr, (SIGN_EXTEND(IMMEDIATE(IR))));
                printf("DEBUG: inspect, list, breakpoint, step, run, quit?\n");
                char *antwort = (char *)malloc(20 * sizeof(char));
                scanf("%s", antwort);

                if (strcmp(antwort, "inspect") == 0)
                {
                    printf("%s", "DEBUG [inspect]: stack, data?\n");
                    char *insantwort = (char *)malloc(20 * sizeof(char));
                    scanf("%s", insantwort);

                    if (strcmp(insantwort, "stack") == 0)
                    {
                

                        if (sp == fp)
                        {
                            if (stack[sp].isObjRef == true)
                            {
                                printf("sp, fp  --->    %04d:   %04d\n", sp, (int)stack[sp].u.objRef->data);
                                for (int i = sp - 1; i >= 0; i--)
                            {
                                printf("                %04d:   %04d", i, (int)stack[i].u.objRef->data);
                            }
                            }
                            else
                            {
                                printf("sp, fp  --->    %04d:   %04d\n", sp, stack[sp].u.number);
                                 for (int i = sp - 1; i >= 0; i--)
                            {
                                printf("                %04d:   %04d", i, stack[i].u.number);
                            }
                            }
                            
                            printf("%s\n", "                --- bottom of stack ---");
                        }
                        else
                        {
                            for (int i = sp; i >= 0; i--)
                            {
                                if (i == sp)
                                {
                                    printf("sp      --->    %04d:   xxxx\n", i);
                                }
                                else if (i == fp)
                                {
                                    if(stack[i].isObjRef==true){
                                        printf("fp      --->    %04d:   %04d\n", i, (int)stack[i].u.objRef->data);
                                    }
                                    else{
                                        printf("fp      --->    %04d:   (number)%04d\n", i, stack[i].u.number);
                                    }
                                }
                                else
                                {
                                    if(stack[i].isObjRef==true){
                                        printf("                %04d:   %04d\n", i, (int)stack[i].u.objRef->data);
                                    }
                                    else{
                                        printf("                %04d:   %04d\n", i, stack[i].u.number);
                                    }
                                }
                            }
                            printf("%s\n", "                --- bottom of stack ---");
                        }
                    }
                    else if (strcmp(insantwort, "data") == 0)
                    {
                        for (int i = 0; i < anzvariablen; i++)
                        {
                            printf("data[%04d]:     %04d\n", i, (int)sda[i]->data);
                        }
                        printf("%s\n", "        --- end of data ---");
                    }
                    else
                    {
                        printf("Error: unknown option '%s', try './njvm --help'\n", argv[2]);
                    }
                }
                else if (strcmp(antwort, "list") == 0)
                {
                    int listpc = 0;
                    while (listpc < anzinstructions)
                    {
                        IR = programm_speicher[listpc];
                        opcode = IR >> 24;
                        debugopcode(opcode);
                        printf("%04d: %s %d\n", listpc, opcodestr, (SIGN_EXTEND(IMMEDIATE(IR))));
                        listpc++;
                    }
                    printf("%s\n", "        --- end of code ---");
                    listpc = 0;
                    IR = programm_speicher[pc];
                    opcode = IR >> 24;
                    debugopcode(opcode);
                }
                else if (strcmp(antwort, "breakpoint") == 0)
                {

                    int insantwort;
                    if (breakpoint == -1)
                    {
                        printf("DEBUG [breakpoint]: cleared\n");
                    }
                    else
                    {
                        printf("DEBUG [breakpoint]: now set at %d\n", breakpoint);
                    }
                    printf("DEBUG [breakpoint]: address to set, -1 to clear, <ret> for no change?\n");
                    scanf("%d", &insantwort);
                    if (insantwort == -1)
                    {
                        breakpoint = -1;
                    }
                    else
                    {
                        breakpoint = insantwort;
                    }

                    if (breakpoint != -1)
                    {
                        printf("DEBUG [breakpoint]: now set at %d\n", breakpoint);
                    }
                    else
                    {
                        printf("DEBUG [breakpoint]: cleared\n");
                    }
                }
                else if (strcmp(antwort, "step") == 0)
                {

                    
                    IR = programm_speicher[pc];
                    pc++;
                    opcode = IR >> 24;
                    execute(opcode);
                    debugopcode(opcode);
                    
                }
                else if (strcmp(antwort, "run") == 0)
                {
                    while (!halt && (pc != (breakpoint)))
                    {

                        IR = programm_speicher[pc];
                        pc++;
                        opcode = IR >> 24;
                        execute(opcode);
                        debugopcode(opcode);
                    }
                    pc++;
                    debugopcode(opcode);
                }
                else if (strcmp(antwort, "quit") == 0)
                {
                    printf("Ninja Virtual Machine stopped\n");
                    exit(0);
                }
                else
                {
                    printf("Error: unknown option '%s', try './njvm --help'\n", argv[2]);
                }
            }
            return 0;
        }
    }
}

StackSlot pop()
{
    if (sp <= 0)
    {
        printf("%s", "StackUnterlauf");
        exit(1);
    }
    sp--;
    return stack[sp];
}
void execute(int op)
{
    if(heapgrosse<=0){
      printf("Error: illegal heap size\n");
      exit(1);
    }
    if(stackgrosse<=0){
      printf("Error: illegal stack size\n");
      exit(1);
    }
    switch (op)
    {
    case halt:
    {
        printf("Ninja Virtual Machine stopped\n");
        exit(0);
        break;
    }
    //YENi
     case new:
        {
            unsigned int size = SIGN_EXTEND(IMMEDIATE(IR));
            stack[sp].isObjRef = true;
            stack[sp].u.objRef = newObject(size);
            sp++;
            break;
        }
        case newa:
        {
            unsigned int size = SIGN_EXTEND(IMMEDIATE(IR));
            stack[sp].isObjRef = true;
            stack[sp].u.objRef = newCompoundObject(size);
            sp++;
            break;
        }
    case pushc:
    {
        bigFromInt(SIGN_EXTEND(IMMEDIATE(IR)));
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=bip.res;
        sp++;

        if (sp > stackgrosse)
        {
            printf("%s", "Error: stack overflow");
            exit(0);
        }
        break;
    }
    case add:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=a.u.objRef;
        bip.op2=b.u.objRef;
        bigAdd();
        //ObjRef obj= newObject(sizeof(int), (int)a.u.objRef->data + (int)b.u.objRef->data);
        stack[sp].isObjRef=true;
        stack[sp].u.objRef =bip.res;
        sp++;
        break;
    }
    case sub:
    {
        StackSlot b = pop();
        StackSlot a = pop();
        bip.op1=a.u.objRef;
        bip.op2=b.u.objRef;
        bigSub();
        stack[sp].isObjRef=true;
        //ObjRef obj=newObject(sizeof(int), (int)a.u.objRef->data - (int)b.u.objRef->data);
        stack[sp].u.objRef=bip.res;
        sp++;
        break;
    }
    case mul:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=a.u.objRef;
        bip.op2=b.u.objRef;
        bigMul();
        stack[sp].isObjRef=true;
        //ObjRef obj=newObject(sizeof(int), ((int)a.u.objRef->data) * ((int)b.u.objRef->data));
        stack[sp].u.objRef=bip.res;
        sp++;
        break;
    }
    case div:
    {
        StackSlot b = pop();
        StackSlot a = pop();
        bip.op1=a.u.objRef;
        bip.op2=b.u.objRef;
        if (b.u.objRef->data == 0)
        {
            printf("%s", "Man kann nicht mit 0 teilen!");
            exit(0);
        }
        bigDiv();
        stack[sp].isObjRef=true;
        //ObjRef obj =newObject(sizeof(int), ((int)a.u.objRef->data) / ((int)b.u.objRef->data));
        stack[sp].u.objRef=bip.res;
        sp++;
        break;
    }
    case mod:
    {
        StackSlot b = pop();
        StackSlot a = pop();
        bip.op1=a.u.objRef;
        bip.op2=b.u.objRef;
        bigDiv();
        stack[sp].isObjRef=true;

        
        stack[sp].u.objRef=bip.rem;
        sp++;
        break;
    }
    case rdint:
    {
        bigRead(stdin);
        
        stack[sp].u.objRef=bip.res;
        stack[sp].isObjRef=true;
        sp++;
        break;
    }
    case wrint:
    {
        StackSlot wr = pop();
        bip.op1=wr.u.objRef;
        bigPrint(stdout);
        break;
    }
    case rdchr:
    {
        char scan;
        scanf("%c", &scan);
        stack[sp].isObjRef=true;
        bigFromInt(scan);
        stack[sp].u.objRef=bip.res;
        sp++;
        break;
    }
    case wrchr:
    {
        StackSlot wr = pop();
        bip.op1=wr.u.objRef;
        printf("%c",bigToInt());  //(int)wr.u.objRef->data
        break;
    }
    case pushg:
    {
        int adr = IMMEDIATE(IR);
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=sda[adr];
        sp++;
        break;
    }
    case popg:
    {
        int adr = SIGN_EXTEND(IMMEDIATE(IR));
        StackSlot sdaslt=pop();
        sda[adr]=sdaslt.u.objRef;
        break;
    }
    case asf:
    {
        stack[sp].isObjRef=false;
        stack[sp].u.number = fp;
        sp++;
        fp = sp;
        sp = sp + SIGN_EXTEND(IMMEDIATE(IR));
        for(int i=fp;i<sp;i++){
            stack[i].isObjRef=true;
            stack[i].u.objRef=NULL;
        }
        break;
    }
    case rsf:
    {
        sp = fp;
        StackSlot fpslt = pop();
        fp = fpslt.u.number;
        break;
    }
    case pushl:
    {
        int adr = SIGN_EXTEND(IMMEDIATE(IR));
        int neuadresse = fp + adr;
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=stack[neuadresse].u.objRef;
        sp++;
        break;
    }
    case popl:
    {
        int adr = SIGN_EXTEND(IMMEDIATE(IR));
        sp--;
        int neuadresse = fp + adr;
        stack[sp].isObjRef=true;
        stack[neuadresse].u.objRef=stack[sp].u.objRef;
        break;
    }
    case eq:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=b.u.objRef;
        bip.op2=a.u.objRef;
        int res=bigCmp();
        if (res==0){    //(int)a.u.objRef->data == (int)b.u.objRef->data
        
            stack[sp].isObjRef=true;
            bigFromInt(1);
            stack[sp].u.objRef=bip.res;
        }
        else
        {
            stack[sp].isObjRef=true;
            bigFromInt(0);
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case ne:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=b.u.objRef;
        bip.op2=a.u.objRef;
        int res=bigCmp();
        if (res!=0){    //(int)a.u.objRef->data == (int)b.u.objRef->data
        
            stack[sp].isObjRef=true;
            bigFromInt(1);
            stack[sp].u.objRef=bip.res;
        }
        else
        {
            stack[sp].isObjRef=true;
            bigFromInt(0);
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case lt:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=b.u.objRef;
        bip.op2=a.u.objRef;
        int res=bigCmp();
        if (res<0){    //(int)a.u.objRef->data == (int)b.u.objRef->data
        
            stack[sp].isObjRef=true;
            bigFromInt(1);
            stack[sp].u.objRef=bip.res;
        }
        else
        {
            stack[sp].isObjRef=true;
            bigFromInt(0);
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case le:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=b.u.objRef;
        bip.op2=a.u.objRef;
        int res=bigCmp();
        if (res<=0){    //(int)a.u.objRef->data == (int)b.u.objRef->data
        
            stack[sp].isObjRef=true;
            bigFromInt(1);
            stack[sp].u.objRef=bip.res;
        }
        else
        {
            stack[sp].isObjRef=true;
            bigFromInt(0);
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case gt:
    {
        StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=b.u.objRef;
        bip.op2=a.u.objRef;
        int res=bigCmp();
        if (res>0){    //(int)a.u.objRef->data == (int)b.u.objRef->data
        
            stack[sp].isObjRef=true;
            bigFromInt(1);
            stack[sp].u.objRef=bip.res;
        }
        else
        {
            stack[sp].isObjRef=true;
            bigFromInt(0);
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case ge:
    {
       StackSlot a = pop();
        StackSlot b = pop();
        bip.op1=b.u.objRef;
        bip.op2=a.u.objRef;
        int res=bigCmp();
        if (res>=0){    //(int)a.u.objRef->data == (int)b.u.objRef->data
        
            stack[sp].isObjRef=true;
            bigFromInt(1);
            stack[sp].u.objRef=bip.res;
        }
        else
        {
            stack[sp].isObjRef=true;
            bigFromInt(0);
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case jmp:
    {
        pc = IMMEDIATE(IR);
        break;
    }
    case brf:
    {
        bip.op1=pop().u.objRef;
        int res=bigToInt();
        if (res == 0)
        {
            pc = IMMEDIATE(IR);
        }
        break;
    }
    case brt:
    {
        bip.op1=pop().u.objRef;
        int res=bigToInt();
        if (res != 0)
        {
            pc = IMMEDIATE(IR);
        }
        break;
    }
    case call:
    {
        stack[sp].isObjRef=false;
        stack[sp].u.number = pc;
        sp++;
        pc = IMMEDIATE(IR);
        break;
    }
    case ret:
    {
        pc = pop().u.number;
        break;
    }
    case drop:
    {
        for (int i = 0; i < IMMEDIATE(IR); i++)
        {
            pop();
        }
        break;
    }
    case pushr:
    {
        stack[sp].isObjRef=true;
        stack[sp].u.objRef = rv;
        sp++;
        break;
    }
    case popr:
    {
        StackSlot rvslt = pop();
        rvslt.isObjRef=true;
        rv=rvslt.u.objRef;
        break;
    }
    case dup:
    {
        StackSlot dupslt = stack[sp - 1];
        stack[sp].isObjRef=dupslt.isObjRef;
        if(dupslt.isObjRef==true){
            stack[sp].u.objRef=dupslt.u.objRef;
        }
        else{
            stack[sp].u.number=dupslt.u.number;
        }
        sp++;
        break;
    }
    case new:
    {
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=newCompoundObject(SIGN_EXTEND(IMMEDIATE(IR)));
        sp++;
        break;
    }
    case getf:
    {
        StackSlot obj = pop();
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=GET_REFS(obj.u.objRef)[SIGN_EXTEND(IMMEDIATE(IR))];
        sp++;
        break;
    }
    case putf:
    {
        StackSlot value = pop();
        StackSlot obj = pop();
        GET_REFS(obj.u.objRef)[SIGN_EXTEND(IMMEDIATE(IR))] = value.u.objRef;
        break;
    }
    case newa:
    {
        StackSlot size = pop();
        bip.op1=size.u.objRef;
        int a=bigToInt();
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=newCompoundObject(a);
        sp++;
        break;
    }
    case getfa:
    {
       StackSlot index=pop();
       bip.op1=index.u.objRef;
       int a=bigToInt();
       StackSlot array=pop();
       stack[sp].isObjRef=true;
       stack[sp].u.objRef=GET_REFS(array.u.objRef)[a];
       sp++;
       break;
    }
    case putfa:
    {
        StackSlot value=pop();
        StackSlot index=pop();
        bip.op1=index.u.objRef;
        int a=bigToInt();

        StackSlot array=pop();
        GET_REFS(array.u.objRef)[a]=value.u.objRef;
        break;
    }
    case getsz:
    {
        StackSlot array=pop();
        stack[sp].isObjRef=true;
        
                
        if(IS_PRIM(array.u.objRef)){
            bigFromInt(-1);
            stack[sp].u.objRef=bip.res;
        }
        else{
            bigFromInt(GET_SIZE(array.u.objRef));
            stack[sp].u.objRef=bip.res;
        }
        sp++;
        break;
    }
    case pushn:
    {
        stack[sp].isObjRef=true;
        stack[sp].u.objRef=NULL;
        sp++;
        break;
    }
    case refeq:
    {
       StackSlot a=pop();
       StackSlot b=pop();
       if(a.u.objRef==b.u.objRef){
           stack[sp].isObjRef=true;
           bigFromInt(1);
           stack[sp].u.objRef=bip.res;
       }
       else{
           stack[sp].isObjRef=true;
           bigFromInt(0);
           stack[sp].u.objRef=bip.res;
       }
       sp++;
       break;
    }
    case refne:
    {
      StackSlot a=pop();
       StackSlot b=pop();
       if(a.u.objRef!=b.u.objRef){
           stack[sp].isObjRef=true;
           bigFromInt(1);
           stack[sp].u.objRef=bip.res;
       }
       else{
           stack[sp].isObjRef=true;
           bigFromInt(0);
           stack[sp].u.objRef=bip.res;
       }
       sp++;
       break;
    } 

    }
}
void debugopcode(int op)
{
    switch (op)
    {
    case halt:
        opcodestr = "halt";
        break;
    case pushc:
        opcodestr = "pushc";
        break;
    case add:
        opcodestr = "add";
        break;
    case sub:
        opcodestr = "sub";
        break;
    case mul:
        opcodestr = "mul";
        break;
    case div:
        opcodestr = "div";
        break;
    case mod:
        opcodestr = "mod";
        break;
    case rdint:
        opcodestr = "rdint";
        break;
    case wrint:
        opcodestr = "wrint";
        break;
    case rdchr:
        opcodestr = "rdchr";
        break;
    case wrchr:
        opcodestr = "wrchr";
        break;
    case pushg:
        opcodestr = "pushg";
        break;
    case popg:
        opcodestr = "popg";
        break;
    case asf:
        opcodestr = "asf";
        break;
    case rsf:
        opcodestr = "rsf";
        break;
    case pushl:
        opcodestr = "pushl";
        break;
    case popl:
        opcodestr = "popl";
        break;
    case eq:
        opcodestr = "eq";
        break;
    case ne:
        opcodestr = "ne";
        break;
    case lt:
        opcodestr = "lt";
        break;
    case le:
        opcodestr = "le";
        break;
    case gt:
        opcodestr = "gt";
        break;
    case ge:
        opcodestr = "ge";
        break;
    case jmp:
        opcodestr = "jmp";
        break;
    case brf:
        opcodestr = "brf";
        break;
    case brt:
        opcodestr = "brt";
        break;

    case call:
    {
        opcodestr = "call";
        break;
    }
    case ret:
    {
        opcodestr = "ret";
        break;
    }
    case drop:
    {
        opcodestr = "drop";
        break;
    }
    case pushr:
    {
        opcodestr = "pushr";
        break;
    }
    case popr:
    {
        opcodestr = "popr";
        break;
    }
    case dup:
    {
        opcodestr = "dup";
        break;
    }
    }
    //burdan sonrasi testler yeni
    void test_mark() {
    // Örnek nesne oluştur
    ObjRef obj = newObject(10);
    obj->mark = 0;

    // İşaretle ve kontrol et
    mark(obj);
    assert(obj->mark == 1);

    printf("test_mark passed\n");
}
void test_sweep() {
    // ornek nesne oluştur ve isaretle
    ObjRef obj1 = newObject(10);
    obj1->mark = 1;

    ObjRef obj2 = newObject(20);
    obj2->mark = 0;

    // temizleme yap
    sweep();

    // Kontroller
    assert(obj1->mark == 0); // isaret kaldırılmıs olmalı
    assert(memcmp(obj2, &null_obj, sizeof(null_obj)) == 0); // Temizlenmiş olmalı

    printf("test_sweep passed\n");
}
void test_newObject() {
    unsigned int initial_hp = hp;
    unsigned int size = 10;
    
    ObjRef obj = newObject(size);
    
    // Kontroller
    assert(obj != NULL);
    assert(obj->size == size);
    assert(hp == initial_hp + sizeof(unsigned int) + size * sizeof(unsigned char));

    printf("test_newObject passed\n");
}
void test_gc_integration() {
    // Virtual mashine başlangıc  durumu
    initializeVM();

    // Yeni nesneler 
    execute(new);
    execute(newa);

    //Diger durumları kontrol et
    markAll();
    sweep();

    // Bellek durumu ve nesnelerin durumu kontrol eder

    printf("test_gc_integration passed\n");
}

void test_gc_performance() {
    clock_t start, end;
    double cpu_time_used;

    start = clock();

    // Yüksek miktarda nesne olustur ve garbage  collector triggerla
    for (int i = 0; i < 10000; i++) {
        execute(new);
        if (i % 100 == 0) {
            merkAll();
            sweep();
        }
    }

    end = clock();
    cpu_time_used = ((double) (end - start)) / CLOCKS_PER_SEC;

    printf("test_gc_performance: %f seconds\n", cpu_time_used);
}
}