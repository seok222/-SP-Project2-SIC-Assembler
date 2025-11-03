#include "my_assembler.h"

/* 전역 변수 정의 */
char *input_data[MAX_LINES];
int line_num = 0;
token *token_table[MAX_LINES];
inst *inst_table[MAX_INST];
int inst_index = 0;
symbol *sym_table[MAX_SYMBOL];
int sym_index = 0;

/*
 * 함수: init_inst_table
 * 기능: inst.data 파일을 읽어서 instruction 테이블을 초기화
 * 매개변수: filename - inst.data 파일 경로
 * 반환값: 성공 시 0, 실패 시 -1
 */
int init_inst_table(const char *filename) {
    FILE *fp;
    char line[100];
    char inst_name[10], format_type[5];
    int format_size;
    unsigned int opcode;

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Error: Cannot open file %s\n", filename);
        return -1;
    }

    inst_index = 0;

    /* 파일에서 한 줄씩 읽어 instruction 테이블에 저장 */
    while (fgets(line, sizeof(line), fp) != NULL) {
        /* 주석이나 빈 줄 건너뛰기 */
        if (line[0] == '\n' || line[0] == '#') {
            continue;
        }

        /* 라인 파싱: [명령어] [포맷] [크기] [OPCODE] */
        if (sscanf(line, "%s %s %d %x", inst_name, format_type, &format_size, &opcode) == 4) {
            /* instruction 구조체 메모리 할당 */
            inst_table[inst_index] = (inst *)malloc(sizeof(inst));
            if (inst_table[inst_index] == NULL) {
                printf("Error: Memory allocation failed\n");
                fclose(fp);
                return -1;
            }

            /* 구조체에 데이터 저장 */
            strcpy(inst_table[inst_index]->str, inst_name);
            inst_table[inst_index]->op = (unsigned char)opcode;
            inst_table[inst_index]->format = format_size;

            /* operand 개수 설정 (포맷에 따라) */
            if (strcmp(format_type, "-") == 0) {
                inst_table[inst_index]->ops = 0;  /* operand 없음 */
            } else if (strcmp(format_type, "R") == 0 || strcmp(format_type, "RR") == 0 ||
                       strcmp(format_type, "RN") == 0 || strcmp(format_type, "N") == 0) {
                inst_table[inst_index]->ops = format_size - 1;  /* 레지스터 형식 */
            } else {
                inst_table[inst_index]->ops = 1;  /* 메모리 참조 형식 */
            }

            inst_index++;
        }
    }

    fclose(fp);
    printf("Instruction table initialized: %d instructions loaded\n", inst_index);
    return 0;
}

/*
 * 함수: init_input_file
 * 기능: 입력 소스 파일을 읽어서 input_data 배열에 저장
 * 매개변수: filename - 입력 소스 파일 경로
 * 반환값: 성공 시 0, 실패 시 -1
 */
int init_input_file(const char *filename) {
    FILE *fp;
    char line[200];

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Error: Cannot open file %s\n", filename);
        return -1;
    }

    line_num = 0;

    /* 파일에서 한 줄씩 읽어 input_data에 저장 */
    while (fgets(line, sizeof(line), fp) != NULL && line_num < MAX_LINES) {
        /* 줄바꿈 문자 제거 */
        line[strcspn(line, "\r\n")] = '\0';

        /* 메모리 할당 및 복사 */
        input_data[line_num] = (char *)malloc(strlen(line) + 1);
        if (input_data[line_num] == NULL) {
            printf("Error: Memory allocation failed\n");
            fclose(fp);
            return -1;
        }
        strcpy(input_data[line_num], line);
        line_num++;
    }

    fclose(fp);
    printf("Input file loaded: %d lines\n", line_num);
    return 0;
}

/*
 * 함수: search_opcode
 * 기능: instruction 테이블에서 명령어를 검색하여 인덱스 반환
 * 매개변수: str - 검색할 명령어
 * 반환값: 찾으면 인덱스, 못 찾으면 -1
 */
int search_opcode(const char *str) {
    int i;

    for (i = 0; i < inst_index; i++) {
        if (strcmp(inst_table[i]->str, str) == 0) {
            return i;
        }
    }

    return -1;  /* 못 찾음 */
}

/*
 * 함수: token_parsing
 * 기능: input_data의 각 라인을 토큰으로 파싱하여 token_table에 저장
 * 반환값: 성공 시 0, 실패 시 -1
 */
int token_parsing(void) {
    int i, j;
    char *tok;
    char temp[200];
    char *comment_ptr;

    for (i = 0; i < line_num; i++) {
        /* token_table 메모리 할당 */
        token_table[i] = (token *)malloc(sizeof(token));
        if (token_table[i] == NULL) {
            printf("Error: Memory allocation failed\n");
            return -1;
        }

        /* 초기화 */
        token_table[i]->label = NULL;
        token_table[i]->operator = NULL;
        for (j = 0; j < MAX_OPERAND; j++) {
            token_table[i]->operand[j][0] = '\0';
        }
        token_table[i]->comment[0] = '\0';
        token_table[i]->loc = -1;
        token_table[i]->object_code[0] = '\0';

        /* 빈 줄 처리 */
        if (strlen(input_data[i]) == 0) {
            continue;
        }

        /* 임시 버퍼에 복사 */
        strcpy(temp, input_data[i]);

        /* 주석 처리 (. 으로 시작하는 경우) */
        if (temp[0] == '.') {
            strcpy(token_table[i]->comment, temp);
            continue;
        }

        /* 주석 분리 (라인 중간에 . 이 있는 경우) */
        comment_ptr = strchr(temp, '.');
        if (comment_ptr != NULL) {
            strcpy(token_table[i]->comment, comment_ptr);
            *comment_ptr = '\0';  /* 주석 부분 제거 */
        }

        /* 탭이나 공백으로 시작하지 않으면 label이 있는 것 */
        if (temp[0] != '\t' && temp[0] != ' ') {
            tok = strtok(temp, " \t");
            if (tok != NULL) {
                token_table[i]->label = (char *)malloc(strlen(tok) + 1);
                strcpy(token_table[i]->label, tok);

                /* operator 추출 */
                tok = strtok(NULL, " \t");
            }
        } else {
            /* label이 없으면 바로 operator 추출 */
            tok = strtok(temp, " \t");
        }

        /* operator 저장 */
        if (tok != NULL) {
            token_table[i]->operator = (char *)malloc(strlen(tok) + 1);
            strcpy(token_table[i]->operator, tok);
        }

        /* operand 추출 (쉼표로 구분) */
        tok = strtok(NULL, " \t");
        if (tok != NULL) {
            char operand_str[100];
            strcpy(operand_str, tok);

            /* 쉼표로 operand 분리 */
            char *op_token = strtok(operand_str, ",");
            j = 0;
            while (op_token != NULL && j < MAX_OPERAND) {
                strcpy(token_table[i]->operand[j], op_token);
                j++;
                op_token = strtok(NULL, ",");
            }
        }
    }

    printf("Token parsing completed\n");
    return 0;
}

/*
 * 함수: search_symbol
 * 기능: Symbol Table에서 심볼을 검색
 * 매개변수: name - 검색할 심볼 이름
 * 반환값: 찾으면 인덱스, 못 찾으면 -1
 */
int search_symbol(const char *name) {
    int i;

    for (i = 0; i < sym_index; i++) {
        if (strcmp(sym_table[i]->name, name) == 0) {
            return i;
        }
    }

    return -1;  /* 못 찾음 */
}

/*
 * 함수: add_symbol
 * 기능: Symbol Table에 심볼을 추가
 * 매개변수: name - 심볼 이름, addr - 심볼의 주소
 */
void add_symbol(const char *name, int addr) {
    if (sym_index >= MAX_SYMBOL) {
        printf("Error: Symbol table is full\n");
        return;
    }

    /* 중복 체크 */
    if (search_symbol(name) != -1) {
        printf("Warning: Duplicate symbol %s\n", name);
        return;
    }

    /* 메모리 할당 */
    sym_table[sym_index] = (symbol *)malloc(sizeof(symbol));
    if (sym_table[sym_index] == NULL) {
        printf("Error: Memory allocation failed\n");
        return;
    }

    /* 심볼 정보 저장 */
    strcpy(sym_table[sym_index]->name, name);
    sym_table[sym_index]->addr = addr;
    sym_index++;
}

/*
 * 함수: assem_pass1
 * 기능: Pass 1 - LOC 계산 및 Symbol Table 생성
 * 반환값: 성공 시 0, 실패 시 -1
 */
int assem_pass1(void) {
    int i, opcode_idx;
    int locctr = 0;  /* Location Counter */
    int start_addr = 0;

    printf("\n=== Pass 1: LOC calculation and Symbol Table generation ===\n");

    for (i = 0; i < line_num; i++) {
        /* 주석이나 빈 줄 건너뛰기 (라인 전체가 주석인 경우만) */
        if ((token_table[i]->operator == NULL && token_table[i]->label == NULL) ||
            (input_data[i][0] == '.')) {
            continue;
        }

        /* START 지시어 처리 */
        if (token_table[i]->operator != NULL && strcmp(token_table[i]->operator, "START") == 0) {
            if (token_table[i]->operand[0][0] != '\0') {
                sscanf(token_table[i]->operand[0], "%x", &start_addr);
                locctr = start_addr;
            }
            token_table[i]->loc = locctr;

            /* START의 label을 Symbol Table에 추가 */
            if (token_table[i]->label != NULL) {
                add_symbol(token_table[i]->label, locctr);
            }
            continue;
        }

        /* END 지시어 처리 */
        if (token_table[i]->operator != NULL && strcmp(token_table[i]->operator, "END") == 0) {
            token_table[i]->loc = locctr;
            break;
        }

        /* LOC 저장 */
        token_table[i]->loc = locctr;

        /* label이 있으면 Symbol Table에 추가 */
        if (token_table[i]->label != NULL) {
            add_symbol(token_table[i]->label, locctr);
        }

        /* operator가 있으면 LOC 증가 */
        if (token_table[i]->operator != NULL) {
            /* WORD 지시어 */
            if (strcmp(token_table[i]->operator, "WORD") == 0) {
                locctr += 3;
            }
            /* RESW 지시어 */
            else if (strcmp(token_table[i]->operator, "RESW") == 0) {
                int count = 0;
                if (token_table[i]->operand[0][0] != '\0') {
                    sscanf(token_table[i]->operand[0], "%d", &count);
                }
                locctr += (3 * count);
            }
            /* RESB 지시어 */
            else if (strcmp(token_table[i]->operator, "RESB") == 0) {
                int count = 0;
                if (token_table[i]->operand[0][0] != '\0') {
                    sscanf(token_table[i]->operand[0], "%d", &count);
                }
                locctr += count;
            }
            /* BYTE 지시어 */
            else if (strcmp(token_table[i]->operator, "BYTE") == 0) {
                if (token_table[i]->operand[0][0] == 'C') {
                    /* C'EOF' 형식 - 문자 개수만큼 */
                    int len = strlen(token_table[i]->operand[0]) - 3;  /* C'' 제외 */
                    locctr += len;
                } else if (token_table[i]->operand[0][0] == 'X') {
                    /* X'F1' 형식 - 16진수 2자리당 1바이트 */
                    int len = (strlen(token_table[i]->operand[0]) - 3) / 2;  /* X'' 제외 */
                    locctr += len;
                }
            }
            /* 일반 명령어 */
            else {
                opcode_idx = search_opcode(token_table[i]->operator);
                if (opcode_idx != -1) {
                    locctr += inst_table[opcode_idx]->format;
                }
            }
        }
    }

    /* Symbol Table 출력 */
    printf("\nSymbol Table:\n");
    printf("%-10s %s\n", "Symbol", "Address");
    printf("------------------------\n");
    for (i = 0; i < sym_index; i++) {
        printf("%-10s %04X\n", sym_table[i]->name, sym_table[i]->addr);
    }

    printf("\nPass 1 completed. Program length: %04X\n", locctr - start_addr);
    return 0;
}

/*
 * 함수: assem_pass2
 * 기능: Pass 2 - Object Code 생성
 * 반환값: 성공 시 0, 실패 시 -1
 */
int assem_pass2(void) {
    int i, opcode_idx, sym_idx;

    printf("\n=== Pass 2: Object Code generation ===\n");

    for (i = 0; i < line_num; i++) {
        /* 주석이나 빈 줄 건너뛰기 (라인 전체가 주석인 경우만) */
        if (token_table[i]->loc == -1 || (input_data[i][0] == '.')) {
            continue;
        }

        /* operator가 없으면 건너뛰기 */
        if (token_table[i]->operator == NULL) {
            continue;
        }

        /* START, END, RESW, RESB는 Object Code 없음 */
        if (strcmp(token_table[i]->operator, "START") == 0 ||
            strcmp(token_table[i]->operator, "END") == 0 ||
            strcmp(token_table[i]->operator, "RESW") == 0 ||
            strcmp(token_table[i]->operator, "RESB") == 0) {
            continue;
        }

        /* WORD 지시어 */
        if (strcmp(token_table[i]->operator, "WORD") == 0) {
            int value = 0;
            if (token_table[i]->operand[0][0] != '\0') {
                sscanf(token_table[i]->operand[0], "%d", &value);
            }
            sprintf(token_table[i]->object_code, "%06X", value);
        }
        /* BYTE 지시어 */
        else if (strcmp(token_table[i]->operator, "BYTE") == 0) {
            if (token_table[i]->operand[0][0] == 'C') {
                /* C'EOF' 형식 */
                int j, len;
                char temp[100] = "";
                len = strlen(token_table[i]->operand[0]);
                for (j = 2; j < len - 1; j++) {  /* C' 와 ' 제외 */
                    sprintf(temp + strlen(temp), "%02X", (unsigned char)token_table[i]->operand[0][j]);
                }
                strcpy(token_table[i]->object_code, temp);
            } else if (token_table[i]->operand[0][0] == 'X') {
                /* X'F1' 형식 */
                int j, len;
                char temp[100] = "";
                len = strlen(token_table[i]->operand[0]);
                for (j = 2; j < len - 1; j++) {  /* X' 와 ' 제외 */
                    temp[j - 2] = token_table[i]->operand[0][j];
                }
                temp[len - 3] = '\0';
                strcpy(token_table[i]->object_code, temp);
            }
        }
        /* 일반 명령어 */
        else {
            opcode_idx = search_opcode(token_table[i]->operator);
            if (opcode_idx != -1) {
                unsigned int object_code = 0;

                /* OPCODE 설정 (상위 8비트) */
                object_code = inst_table[opcode_idx]->op << 16;

                /* operand가 있으면 주소 필드 설정 */
                if (token_table[i]->operand[0][0] != '\0') {
                    /* 인덱싱 모드 처리 (BUFFER,X) */
                    char operand_name[20];
                    int indexed = 0;
                    strcpy(operand_name, token_table[i]->operand[0]);

                    /* operand[1]이 "X"인지 확인 (인덱싱 모드) */
                    if (token_table[i]->operand[1][0] != '\0' &&
                        (strcmp(token_table[i]->operand[1], "X") == 0 ||
                         strcmp(token_table[i]->operand[1], "x") == 0)) {
                        indexed = 1;
                    }

                    /* Symbol Table에서 operand의 주소 찾기 */
                    sym_idx = search_symbol(operand_name);
                    if (sym_idx != -1) {
                        int addr = sym_table[sym_idx]->addr;

                        /* 인덱싱 모드면 x 비트(bit 15) 설정 */
                        if (indexed) {
                            addr |= 0x8000;  /* x bit = 1 */
                        }

                        object_code |= (addr & 0xFFFF);
                    }
                }

                /* Format에 맞게 출력 */
                if (inst_table[opcode_idx]->format == 3) {
                    sprintf(token_table[i]->object_code, "%06X", object_code);
                } else if (inst_table[opcode_idx]->format == 2) {
                    sprintf(token_table[i]->object_code, "%04X", object_code >> 8);
                } else if (inst_table[opcode_idx]->format == 1) {
                    sprintf(token_table[i]->object_code, "%02X", inst_table[opcode_idx]->op);
                }
            }
        }
    }

    printf("Pass 2 completed. Object code generated.\n");
    return 0;
}

/*
 * 함수: make_output
 * 기능: Fig 2.2 형식으로 출력 (LOC + Object Code 포함)
 * 매개변수: filename - 출력 파일 이름
 */
void make_output(const char *filename) {
    FILE *fp;
    int i, line_counter = 5;

    fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("Error: Cannot create output file %s\n", filename);
        return;
    }

    printf("\n========== Object Code of SIC Program (Fig 2.2) ==========\n");

    for (i = 0; i < line_num; i++) {
        /* '.'으로 시작하는 주석은 출력하지 않음 (선택사항) */
        if (input_data[i][0] == '.') {
            continue;
        }

        /* 빈 줄이나 LOC가 없는 줄 건너뛰기 */
        if (token_table[i]->loc == -1 && token_table[i]->operator == NULL) {
            continue;
        }

        /* 라인 번호 출력 (5씩 증가) */
        printf("%3d ", line_counter);
        fprintf(fp, "%3d ", line_counter);

        /* LOC 출력 (있으면) */
        if (token_table[i]->loc != -1) {
            printf("%04X ", token_table[i]->loc);
            fprintf(fp, "%04X ", token_table[i]->loc);
        } else {
            printf("     ");
            fprintf(fp, "     ");
        }

        /* LABEL 출력 (있으면) */
        if (token_table[i]->label != NULL) {
            printf("%-8s", token_table[i]->label);
            fprintf(fp, "%-8s", token_table[i]->label);
        } else {
            printf("        ");
            fprintf(fp, "        ");
        }

        /* OPERATOR 출력 (있으면) */
        if (token_table[i]->operator != NULL) {
            printf("%-6s ", token_table[i]->operator);
            fprintf(fp, "%-6s ", token_table[i]->operator);
        } else {
            printf("       ");
            fprintf(fp, "       ");
        }

        /* OPERAND 출력 (있으면) */
        if (token_table[i]->operand[0][0] != '\0') {
            int j;
            for (j = 0; j < MAX_OPERAND && token_table[i]->operand[j][0] != '\0'; j++) {
                if (j > 0) {
                    printf(",");
                    fprintf(fp, ",");
                }
                printf("%s", token_table[i]->operand[j]);
                fprintf(fp, "%s", token_table[i]->operand[j]);
            }
        }

        /* Object Code 출력 (있으면) */
        if (token_table[i]->object_code[0] != '\0') {
            printf(" %s", token_table[i]->object_code);
            fprintf(fp, " %s", token_table[i]->object_code);
        }

        printf("\n");
        fprintf(fp, "\n");

        line_counter += 5;
    }

    printf("===========================================================\n");
    fclose(fp);
    printf("Output saved to %s\n", filename);
}

/*
 * 함수: free_memory
 * 기능: 할당된 메모리 해제
 */
void free_memory(void) {
    int i;

    /* input_data 메모리 해제 */
    for (i = 0; i < line_num; i++) {
        if (input_data[i] != NULL) {
            free(input_data[i]);
        }
    }

    /* token_table 메모리 해제 */
    for (i = 0; i < line_num; i++) {
        if (token_table[i] != NULL) {
            if (token_table[i]->label != NULL) {
                free(token_table[i]->label);
            }
            if (token_table[i]->operator != NULL) {
                free(token_table[i]->operator);
            }
            free(token_table[i]);
        }
    }

    /* inst_table 메모리 해제 */
    for (i = 0; i < inst_index; i++) {
        if (inst_table[i] != NULL) {
            free(inst_table[i]);
        }
    }

    /* sym_table 메모리 해제 */
    for (i = 0; i < sym_index; i++) {
        if (sym_table[i] != NULL) {
            free(sym_table[i]);
        }
    }
}

/*
 * 메인 함수
 */
int main(int argc, char *argv[]) {
    char inst_file[100] = "inst.data.txt";
    char input_file[100];
    char output_file[100] = "output.txt";

    printf("=== SIC Assembler Parser ===\n\n");

    /* 명령행 인자로 입력 파일 지정 */
    if (argc < 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        printf("Enter input file name: ");
        scanf("%s", input_file);
    } else {
        strcpy(input_file, argv[1]);
    }

    /* 1. Instruction 테이블 초기화 */
    if (init_inst_table(inst_file) == -1) {
        return -1;
    }

    /* 2. 입력 파일 읽기 */
    if (init_input_file(input_file) == -1) {
        return -1;
    }

    /* 3. 토큰 파싱 */
    if (token_parsing() == -1) {
        return -1;
    }

    /* 4. Pass 1: LOC 계산 및 Symbol Table 생성 */
    if (assem_pass1() == -1) {
        return -1;
    }

    /* 5. Pass 2: Object Code 생성 */
    if (assem_pass2() == -1) {
        return -1;
    }

    /* 6. 결과 출력 */
    make_output(output_file);

    /* 7. 메모리 해제 */
    free_memory();

    printf("\nProgram completed successfully!\n");

    return 0;
}
