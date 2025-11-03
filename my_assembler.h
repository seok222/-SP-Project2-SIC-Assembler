#ifndef MY_ASSEMBLER_H
#define MY_ASSEMBLER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* 상수 정의 */
#define MAX_LINES 5000
#define MAX_INST 256
#define MAX_OPERAND 3
#define MAX_SYMBOL 1000

/* 어셈블리 할 소스코드를 파일로부터 불러와 라인별로 관리하는 테이블 */
extern char *input_data[MAX_LINES];
extern int line_num;

/* 어셈블리 할 라인별 소스코드를 토큰 단위로 관리하기 위한 구조체 */
struct token_unit {
    char *label;                        /* 명령어 라인 중 label */
    char *operator;                     /* 명령어 라인 중 operator */
    char operand[MAX_OPERAND][20];      /* 명령어 라인 중 operand */
    char comment[100];                  /* 명령어 라인 중 comment */
    int loc;                            /* Location Counter */
    char object_code[10];               /* 생성된 Object Code (6자리 16진수) */
};

/* 어셈블리 할 소스코드를 5000라인까지 관리하는 테이블 */
typedef struct token_unit token;
extern token *token_table[MAX_LINES];

/* Instruction을 관리하기 위한 구조체 */
struct inst_unit {
    char str[10];           /* instruction의 이름 */
    unsigned char op;       /* 명령어의 OPCODE */
    int format;             /* instruction의 형식 (1, 2, 3) */
    int ops;                /* instruction의 operand 개수 */
};

/* Instruction의 정보를 가진 구조체를 관리하는 테이블 */
typedef struct inst_unit inst;
extern inst *inst_table[MAX_INST];
extern int inst_index;

/* Symbol Table을 관리하기 위한 구조체 */
struct symbol_unit {
    char name[10];          /* 심볼 이름 (label) */
    int addr;               /* 심볼의 주소 (LOC) */
};

/* Symbol Table */
typedef struct symbol_unit symbol;
extern symbol *sym_table[MAX_SYMBOL];
extern int sym_index;

/* 함수 선언 */
/* inst.data 파일을 읽어 instruction 테이블을 초기화하는 함수 */
int init_inst_table(const char *filename);

/* 입력 소스 파일을 읽어 input_data 배열에 저장하는 함수 */
int init_input_file(const char *filename);

/* 각 라인을 토큰으로 파싱하는 함수 */
int token_parsing(void);

/* instruction 테이블에서 OPCODE를 검색하는 함수 */
int search_opcode(const char *str);

/* Symbol Table에서 심볼을 검색하는 함수 */
int search_symbol(const char *name);

/* Symbol Table에 심볼을 추가하는 함수 */
void add_symbol(const char *name, int addr);

/* Pass 1: LOC 계산 및 Symbol Table 생성 */
int assem_pass1(void);

/* Pass 2: Object Code 생성 */
int assem_pass2(void);

/* 결과를 출력하는 함수 */
void make_output(const char *filename);

/* 메모리 해제 함수 */
void free_memory(void);

#endif /* MY_ASSEMBLER_H */
