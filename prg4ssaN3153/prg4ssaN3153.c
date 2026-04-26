#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>

#define STUDENT_INFO "Шидловский Степан Александрович, гр. N3153"
#define VARIANT      "2-8-19-5"

typedef struct node_t {
    char *data;
    size_t len;
    struct node_t *next;
    struct node_t *prev;
} node_t;

typedef struct list_t {
    node_t *head, *tail;
    size_t size;
    bool modified;
} list_t;

static void list_init(list_t *lst) {
    lst->head = lst->tail = NULL;
    lst->size = 0;
    lst->modified = false;
}

static node_t *node_create(const char *s, size_t len) {
    node_t *n = malloc(sizeof(*n));
    if (!n) return NULL;
    n->data = malloc(len + 1);
    if (!n->data) { 
        free(n); 
        return NULL; 
    }
    memcpy(n->data, s, len);
    n->data[len] = '\0';
    n->len = len;
    n->next = n->prev = NULL;
    return n;
}

static bool push_front(list_t *lst, const char *s, size_t len) {
    node_t *n = node_create(s, len);
    if (!n) return false;
    n->next = lst->head;
    if (lst->head) lst->head->prev = n;
    lst->head = n;
    if (!lst->tail) lst->tail = n;
    lst->size++;
    lst->modified = true;
    return true;
}

static bool push_back(list_t *lst, const char *s, size_t len) {
    node_t *n = node_create(s, len);
    if (!n) return false;
    n->prev = lst->tail;
    if (lst->tail) lst->tail->next = n;
    lst->tail = n;
    if (!lst->head) lst->head = n;
    lst->size++;
    lst->modified = true;
    return true;
}

static void pop_front(list_t *lst) {
    if (!lst->head) return;
    node_t *del = lst->head;
    lst->head = del->next;
    if (lst->head) lst->head->prev = NULL;
    else lst->tail = NULL;
    free(del->data);
    free(del);
    lst->size--;
    lst->modified = true;
}

static void pop_back(list_t *lst) {
    if (!lst->tail) return;
    node_t *del = lst->tail;
    lst->tail = del->prev;
    if (lst->tail) lst->tail->next = NULL;
    else lst->head = NULL;
    free(del->data);
    free(del);
    lst->size--;
    lst->modified = true;
}

static bool insert(list_t *lst, size_t pos, const char *s, size_t len) {
    if (pos > lst->size) {
        fprintf(stderr, "Ошибка: индекс %zu выходит за границы списка (размер %zu)\n", pos, lst->size);
        return false;
    }
    if (pos == 0) return push_front(lst, s, len);
    if (pos == lst->size) return push_back(lst, s, len);

    node_t *n = node_create(s, len);
    if (!n) return false;

    node_t *cur = lst->head;
    for (size_t i = 0; i < pos; i++) cur = cur->next;

    n->prev = cur->prev;
    n->next = cur;
    cur->prev->next = n;
    cur->prev = n;
    lst->size++;
    lst->modified = true;
    return true;
}

static void delete_list(list_t *lst) {
    node_t *cur = lst->head;
    while (cur) {
        node_t *tmp = cur->next;
        free(cur->data);
        free(cur);
        cur = tmp;
    }
    list_init(lst);
}


static inline bool is_dig(char c) { return c >= '0' && c <= '9'; }

static const char *find_date(const char *s, size_t len) {
    if (len < 19) return NULL;
    for (size_t i = 0; i <= len - 19; i++) {
        const char *p = s + i;
        if (is_dig(p[0]) && is_dig(p[1]) && p[2] == ':' &&
            is_dig(p[3]) && is_dig(p[4]) && p[5] == ':' &&
            is_dig(p[6]) && is_dig(p[7]) && p[8] == ' ' &&
            is_dig(p[9]) && is_dig(p[10]) && p[11] == '.' &&
            is_dig(p[12]) && is_dig(p[13]) && p[14] == '.' &&
            is_dig(p[15]) && is_dig(p[16]) && is_dig(p[17]) && is_dig(p[18])) {
            
            int hh = (p[0]-'0')*10 + (p[1]-'0');
            int mm = (p[3]-'0')*10 + (p[4]-'0');
            int ss = (p[6]-'0')*10 + (p[7]-'0');
            int dd = (p[9]-'0')*10 + (p[10]-'0');
            int mo = (p[12]-'0')*10 + (p[13]-'0');

            if (hh <= 23 && mm <= 59 && ss <= 59 && dd >= 1 && dd <= 31 && mo >= 1 && mo <= 12) {
                return p;
            }
        }
    }
    return NULL;
}

static bool load_file(list_t *lst, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Файл '%s' не найден или пуст. Создан пустой список.\n", path);
        return true;
    }

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (fsize == 0) { 
        fclose(f); 
        fprintf(stderr, "Файл '%s' пуст.\n", path); 
        return true; 
    }

    uint32_t cnt;
    if (fread(&cnt, sizeof(cnt), 1, f) != 1) {
        fprintf(stderr, "Ошибка: некорректный формат файла (не удалось прочитать cnt)\n");
        fclose(f); 
        return false;
    }

    uint16_t *indices = malloc(cnt * sizeof(uint16_t));
    uint32_t *offsets = malloc(cnt * sizeof(uint32_t));
    if (!indices || !offsets) {
        fprintf(stderr, "Ошибка выделения памяти\n");
        free(indices); 
        free(offsets); 
        fclose(f); 
        return false;
    }

    for (uint32_t i = 0; i < cnt; i++) {
        if (fread(&indices[i], sizeof(uint16_t), 1, f) != 1 ||
            fread(&offsets[i], sizeof(uint32_t), 1, f) != 1) {
            fprintf(stderr, "Ошибка: некорректный формат файла (индексы/смещения)\n");
            free(indices); 
            free(offsets); 
            fclose(f); 
            return false;
        }
    }

    size_t loaded = 0;
    for (uint32_t i = 0; i < cnt; i++) {
        if (offsets[i] >= (uint32_t)fsize) {
            fprintf(stderr, "Ошибка: смещение %u выходит за пределы файла\n", offsets[i]);
            free(indices); 
            free(offsets); 
            fclose(f); 
            return false;
        }
        fseek(f, offsets[i], SEEK_SET);
        
        uint32_t slen;
        if (fread(&slen, sizeof(slen), 1, f) != 1) {
            fprintf(stderr, "Ошибка: не удалось прочитать длину строки %u\n", i);
            free(indices); 
            free(offsets); 
            fclose(f); 
            return false;
        }
        if (offsets[i] + 4 + slen > (uint32_t)fsize) {
            fprintf(stderr, "Ошибка: строка %u выходит за пределы файла\n", i);
            free(indices); 
            free(offsets); 
            fclose(f); 
            return false;
        }

        char *buf = malloc(slen);
        if (!buf) { 
            fprintf(stderr, "Ошибка выделения памяти\n"); 
            free(indices); 
            free(offsets); 
            fclose(f); 
            return false; 
        }
        if (fread(buf, 1, slen, f) != slen) {
            fprintf(stderr, "Ошибка: не удалось прочитать строку %u\n", i);
            free(buf); 
            free(indices); 
            free(offsets); 
            fclose(f); 
            return false;
        }

        const char *date_ptr = find_date(buf, slen);
        if (date_ptr) {
            push_back(lst, date_ptr, 19);
            loaded++;
        } else {
            fprintf(stderr, "Предупреждение: строка %u не содержит валидную дату, пропущена\n", i);
        }
        free(buf);
    }

    free(indices);
    free(offsets);
    fclose(f);
    lst->modified = false;
    fprintf(stderr, "Загружено %zu строк с датами из %u записей.\n", loaded, cnt);
    return true;
}

static bool save_file(list_t *lst, const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "Ошибка: не удалось создать файл '%s'\n", path);
        return false;
    }

    uint32_t cnt = (uint32_t)lst->size;
    if (fwrite(&cnt, sizeof(cnt), 1, f) != 1) { 
        fclose(f); 
        return false; 
    }
    if (cnt == 0) { 
        fclose(f); 
        return true; 
    }

    uint32_t header_size = 4 + cnt * 6;
    uint32_t *offs = malloc(cnt * sizeof(uint32_t));
    if (!offs) { 
        fclose(f); 
        return false; 
    }

    uint32_t cur = header_size;
    node_t *n = lst->head;
    for (uint32_t i = 0; i < cnt; i++) {
        offs[i] = cur;
        cur += 4 + (uint32_t)n->len;
        n = n->next;
    }

    n = lst->head;
    for (uint32_t i = 0; i < cnt; i++) {
        uint16_t idx = (uint16_t)i;
        if (fwrite(&idx, sizeof(idx), 1, f) != 1 ||
            fwrite(&offs[i], sizeof(offs[i]), 1, f) != 1) {
            free(offs); 
            fclose(f); 
            return false;
        }
    }

    n = lst->head;
    for (uint32_t i = 0; i < cnt; i++) {
        uint32_t len = (uint32_t)n->len;
        if (fwrite(&len, sizeof(len), 1, f) != 1 ||
            fwrite(n->data, 1, len, f) != len) {
            free(offs); 
            fclose(f); 
            return false;
        }
        n = n->next;
    }

    free(offs);
    fclose(f);
    lst->modified = false;
    return true;
}

static void dump_list(list_t *lst, const char *out_path) {
    if (lst->size == 0) {
        fprintf(stderr, "Предупреждение: список пуст. Файл '%s' будет создан пустым.\n", out_path ? out_path : "stdout");
    }

    FILE *out = stdout;
    if (out_path) {
        out = fopen(out_path, "w");
        if (!out) { 
            fprintf(stderr, "Ошибка: не удалось открыть файл '%s' для dump\n", out_path); 
            return; 
        }
    }

    node_t *cur = lst->head;
    while (cur) {
        fprintf(out, "%p %p %p %s\n",
                (void*)cur,
                (void*)cur->prev,
                (void*)cur->next,
                cur->data);
        cur = cur->next;
    }
    fflush(out);
    if (out_path) fclose(out);
}

static int parse_args(char *line, char **argv, int max_args) {
    int argc = 0;
    char *p = line;
    while (*p && argc < max_args) {
        while (isspace((unsigned char)*p)) p++;
        if (!*p) break;

        if (*p == '"') {
            p++;
            argv[argc++] = p;
            while (*p && *p != '"') p++;
            if (*p == '"') *p++ = '\0';
        } else {
            argv[argc++] = p;
            while (*p && !isspace((unsigned char)*p)) p++;
            if (*p) *p++ = '\0';
        }
    }
    return argc;
}

static char *read_line_dynamic(FILE *stream) {
    size_t capacity = 64;
    size_t len = 0;
    char *buf = malloc(capacity);
    if (!buf) {
        fprintf(stderr, "Ошибка: нехватка памяти при чтении строки\n");
        exit(1);
    }

    int c;
    while ((c = fgetc(stream)) != EOF && c != '\n') {
        if (len + 1 >= capacity) {
            capacity *= 2;
            char *new_buf = realloc(buf, capacity);
            if (!new_buf) {
                fprintf(stderr, "Ошибка: нехватка памяти при чтении строки\n");
                free(buf);
                exit(1);
            }
            buf = new_buf;
        }
        buf[len++] = (char)c;
    }

    if (len == 0 && c == EOF) {
        free(buf);
        return NULL;
    }

    buf[len] = '\0';
    return buf;
}

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "-v") == 0) {
        printf("%s\nВариант: %s\n", STUDENT_INFO, VARIANT);
        return 0;
    }
    if (argc < 2) {
        fprintf(stderr, "Ошибка: не задано имя файла\n");
        return 1;
    }

    const char *file_path = argv[1];
    list_t lst;
    list_init(&lst);

    if (!load_file(&lst, file_path)) {
        delete_list(&lst);
        return 1;
    }

    char *argv_cmd[128];
    char *line = NULL;

    while ((line = read_line_dynamic(stdin)) != NULL) {
        int cmd_argc = parse_args(line, argv_cmd, 128);
        if (cmd_argc == 0) {
            free(line);
            continue;
        }

        if (strcmp(argv_cmd[0], "exit") == 0) {
            free(line);
            break;
        } else if (strcmp(argv_cmd[0], "dump") == 0) {
            dump_list(&lst, cmd_argc > 1 ? argv_cmd[1] : NULL);
        } else if (strcmp(argv_cmd[0], "push_front") == 0) {
            for (int i = cmd_argc - 1; i >= 1; i--) {
                const char *d = find_date(argv_cmd[i], strlen(argv_cmd[i]));
                if (!d) {
                    fprintf(stderr, "Ошибка: строка '%s' не содержит валидную дату/время\n", argv_cmd[i]);
                    continue;
                }
                if (!push_front(&lst, d, 19)) fprintf(stderr, "Ошибка выделения памяти\n");
            }
        } else if (strcmp(argv_cmd[0], "push_back") == 0) {
            for (int i = 1; i < cmd_argc; i++) {
                const char *d = find_date(argv_cmd[i], strlen(argv_cmd[i]));
                if (!d) {
                    fprintf(stderr, "Ошибка: строка '%s' не содержит валидную дату/время\n", argv_cmd[i]);
                    continue;
                }
                if (!push_back(&lst, d, 19)) fprintf(stderr, "Ошибка выделения памяти\n");
            }
        } else if (strcmp(argv_cmd[0], "pop_front") == 0) {
            pop_front(&lst);
        } else if (strcmp(argv_cmd[0], "pop_back") == 0) {
            pop_back(&lst);
        } else if (strcmp(argv_cmd[0], "insert") == 0) {
            if (cmd_argc < 3) {
                fprintf(stderr, "Ошибка: команда insert требует аргументы N и S\n");
            } else {
                char *endptr;
                long n = strtol(argv_cmd[1], &endptr, 10);
                if (*endptr != '\0' || n < 0) {
                    fprintf(stderr, "Ошибка: некорректный индекс N\n");
                } else {
                    const char *d = find_date(argv_cmd[2], strlen(argv_cmd[2]));
                    if (!d) {
                        fprintf(stderr, "Ошибка: строка '%s' не содержит валидную дату/время\n", argv_cmd[2]);
                    } else {
                        insert(&lst, (size_t)n, d, 19);
                    }
                }
            }
        } else {
            fprintf(stderr, "Ошибка: неподдерживаемая команда: '%s'\n", argv_cmd[0]);
        }
        free(line);
    }

    if (lst.modified) {
        if (!save_file(&lst, file_path)) {
            fprintf(stderr, "Ошибка: не удалось сохранить изменения в файл\n");
        } else {
            fprintf(stderr, "Изменения сохранены в '%s'\n", file_path);
        }
    }

    delete_list(&lst);
    return 0;
}