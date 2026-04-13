#include<stdlib.h>
#include<stdio.h>
#include<string.h>
#include <assert.h>
#include <time.h>
#define START_SIZE 16

typedef struct node_t {
    void *data;
    struct node_t *next;
    struct node_t *prev;
} node_t;

typedef struct list_t {
    struct node_t *head, *tail;
} list_t;

void push_front(list_t *lst, char *date){
    node_t *new_node = malloc(sizeof(*new_node));
    if (!new_node) {
        printf("Error");
        exit(1);
    }
    new_node -> next = new_node -> prev = NULL;
    new_node -> data = date;

    if (lst -> head) {
        lst -> head -> prev = new_node;
        new_node -> next = lst->head;
        lst->head = new_node;
    } else {
        assert(!lst->tail);
        lst->head = lst->tail = new_node;
    }
}

void push_back(list_t *lst, char * date){
    node_t *new_node = malloc(sizeof(*new_node));
    if (!new_node) {
        printf("Memory allocation error");
        exit(1);
    } 
    new_node->next = new_node->prev = NULL;
    new_node->data = date;

    if (lst->tail) {
        lst->tail->next = new_node;
        new_node->prev = lst->tail;
        lst->tail = new_node;
    } else {
        assert(!lst->head);
        lst->head = lst->tail = new_node;
    }
}

void pop_front(list_t *lst) {
    if (!lst->head) return;
    node_t *del = lst->tail;

    if (lst->head == lst->tail) {
        lst->head = lst->tail = NULL;
    } else {
        lst->head = lst->head->next;
        lst->head->prev = NULL;
    }
    if (del->data) {
        free(del->data);
    }
    free(del);
}

void pop_back(list_t *lst) {
    if (!lst->tail) return;
    node_t *del = lst->tail;

    if (lst->head == lst->tail) {
        lst->head = lst->tail = NULL;
    } else {
        lst->tail = lst->tail->prev;
        lst->tail->next = NULL;
    }
    if (del->data){
        free(del->data);
    }
    free(del);
}

void print_list(list_t *lst) {
    if (!lst->head) {
        printf("Empty list\n");
        return;
    }

    int idx = 0;
    node_t *li = lst->head;
    while (li != NULL) {
        printf("%d \t %s\n", idx, (char*)li->data);
        li = li->next;
        idx++;
    }
    
}
void delete_list(list_t *lst) {
    if (!lst->head) return;
    
    node_t *li = lst->tail;
    node_t *prev;
    while (li) {
        prev = li->prev;
        if(li->data){
            free(li->data);
        }
        free(li);
        li = prev;
    }
    lst->head = lst->tail = NULL;
}

char* gen_random_ascii_string(size_t len) {
    char *s = malloc(len+1);
    if (s) {
        for (size_t i = 0; i < len; i++)
            s[i] = ' ' + rand() % 96;
        s[len] = 0;
    }
    return s;
}

int is_date(char *str1, char *str2){
    if (!len(str1) == 8 || !len(str2) == 10) {
        return 0;
    } else {
        if (!(str1[2] == str1[5] == ':' && str2[2] == str2[5] == '.') || !isdiget((unsigned char)str2[8]) || !isdiget((unsigned char)str2[9])){
            return 0;
        }
        for (int i = 0; i < 8; i++) {
            if (!isdiget((unsigned char)str1[i]) || !isdiget((unsigned char)str2[i])){
                return 0;
            }
        }
        
        int hh = (str1[0] - '0') * 10 + (str1[1] - '0');
        int mm = (str1[3] - '0') * 10 + (str1[4] - '0');
        int ss = (str1[6] - '0') * 10 + (str1[7] - '0');
        int day = (str2[0] - '0') * 10 + (str2[1] - '0');
        int mon = (str2[3] - '0') * 10 + (str2[4] - '0');
        int year = (str2[6] - '0') * 1000 + (str2[7] - '0') * 100 +
                    (str2[8] - '0') * 10 + (str2[8] - '0');

        if (!(hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59 && ss >= 0 && ss <= 59 && day >= 1 && mon >= 1 && mon <= 12 && year >= 0)) {
            return 0;
        }
        int day_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (day > day_in_month[mon-1]) {
            return 0;
        }
    }

    return 1;
}

int main(int argc, char *argv[]){
    list_t lst = {0};
    char *buffer = malloc(START_SIZE);
    long buffer_size = START_SIZE;
    if (!buffer) {
        printf("Memory allocation error");
        free(buffer);
        return 1;
    }
    if(argc == 0){
        return 1;
    } 
    if (argc == 2 && strcmp(argv[1], "-v") == 0 ){
        printf("Шидловский Степан Александрович, N3153\n");
        printf("Вариант: 2-8-19-5\n");
        return 0;
    } else if (argc == 2){
        FILE *f = fopen(argv[1], "r");
        if (!f) {
            printf("ERROR: can't open file %s", argv[1]);
            return 1;
        }
        long current_len = 0;
        char c;
        int space_count = 0;
        while ((c = fgetc(f)) != EOF) {
            if (current_len + 1 >= buffer_size) {
                char *new_buffer = realloc(buffer, buffer_size*2);
                if (!new_buffer) {
                    printf("Memory allocation error");
                    free(new_buffer);
                    free(buffer);
                    return 1;
                }
                buffer_size *= 2;
                buffer = new_buffer;
            } 
            buffer[current_len] = c;
            if (c == ' ') space_count++;
            current_len++;
            
        }
        char *new_buffer = malloc(current_len);
        for (long i = 0; i < current_len; i++) {
            if (buffer[i] != '\n'){
                new_buffer[i] = buffer[i];
            } else {
                new_buffer[i] = ' ';
            }
            putchar(buffer[i]);
        } 
        char *tokens[space_count+1];
        char *splited = strtok(new_buffer, ' ');
        int count = 0;
        while (splited != NULL) {
            tokens[count] = splited;
            *splited = strtok(NULL, ' ');
        }
        for (int i = 0; i < len(tokens)-1; i++) {
            if (is_date(tokens[i], tokens[i+1])) {
                char *string = strcat(tokens[i], ' ');
                string = strcat(string, tokens[i+1]);
                push_front(&lst, string);
            }
        }
        print_list(&lst);
    } else {
        printf("Вы неправильно ввели аргументы");
        return 0;
    }

    free(buffer);
    srand(time(NULL));

    while (1) {
        print_list(&lst);

        printf("Залипаем дальше? [y/n]");
        char buf[10] = {0};
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            break;
        }
        if (buf[0] == 'n') break;

        size_t len = 2 + rand() % 11;  // 2..12 включительно
        char *str = gen_random_ascii_string(len);
        char *str1 = gen_random_ascii_string(len);
        if (str) {
            push_front(&lst, str);
            push_back(&lst, str1);
        }
    }
    delete_list(&lst);


    return 0;
}