#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LENGTH 4096

int* fill_first_row(const char *buffer);
static char facing_to_char(const char *word);
static int read_next_int(const char *q, int *out);
void parse_facing_and_bag(const char *buffer, int map[]);
static int get_last_int(const char *buffer, int *out);
static int read_int_at(const char *s, int idx, int *val, int *start, int *end);
static int *find_column_centers(const char *buffer, int X, int *centers_out);
static void append_line(char **out, size_t *cap, size_t *len, const char *line);
int beeper_corner(const char *buffer);
static const char* skip_to_next_int(const char *q);
char *build_all_map(const char *buffer, int X, int Y);

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <file>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) { perror("fopen"); return 1; }

    char buffer[MAX_LENGTH];
    size_t i = 0;
    for (; i < MAX_LENGTH - 1; ++i) {
        int ch = fgetc(file); 
        if (ch == EOF) break;
        buffer[i] = (char)ch;
    }
    buffer[i-4] = '\0';
    fclose(file);

    printf("Your map:\n%s\n", buffer);

    int *first_row = fill_first_row(buffer);
    if (!first_row) {
        fprintf(stderr, "Parse error\n");
        return 1;
    }

    printf("first_row (x y xk yk facing bip): ");
    printf("%d %d %d %d %c %d\n",
           first_row[0], first_row[1], first_row[2], first_row[3],
           (char)first_row[4], first_row[5]);
    
    int X = first_row[0], Y = first_row[1];

    char *all_map = build_all_map(buffer, X, Y);
    if (!all_map) {
        fprintf(stderr, "Failed to build map\n");
        return 1;
    }

    printf("all_map:\n%s", all_map);

   if (argc < 3) {
    fprintf(stderr, "Usage: %s <input.map> <output.map>\n", argv[0]);
    free(all_map);
    free(first_row);
    return 1;
    }

    FILE *file2 = fopen(argv[2], "w");
    if (!file2) { perror("fopen output"); free(all_map); free(first_row); return 1; }

    fprintf(file2, "%d %d %d %d %c %d\n\n",
            first_row[0],   // x
            first_row[1],   // y
            first_row[2],   // xkarel
            first_row[3],   // ykarel
            (char)first_row[4], // facing ('E','W','N','S')
            first_row[5]);  
    fputs(all_map, file2);

    int bep = beeper_corner(buffer);
    printf("BEEP-CORNER : %d\n", bep);
    if (bep > 0) {
        fprintf(file2, "B %d %d %d\n", first_row[2], first_row[3], bep);
    }
    fclose(file2);

    free(all_map);
    free(first_row);
    return 0;
}

static const char* skip_to_next_int(const char *q) {
    while (*q && isspace((unsigned char)*q)) q++;                 // пропустити пробіли
    while (*q && !isdigit((unsigned char)*q) && *q != '-') q++;   // до наступної цифри/мінуса
    return q;
}

int beeper_corner(const char *buffer) {
    if (!buffer) return 0;

    size_t len = strlen(buffer);
    for (size_t i = 0; i < len; ++i) {
        int dirlen = 0;
        if (i + 4 <= len && memcmp(&buffer[i], "EAST", 4) == 0)  dirlen = 4;
        else if (i + 4 <= len && memcmp(&buffer[i], "WEST", 4) == 0) dirlen = 4;
        else if (i + 5 <= len && memcmp(&buffer[i], "NORTH", 5) == 0) dirlen = 5;
        else if (i + 5 <= len && memcmp(&buffer[i], "SOUTH", 5) == 0) dirlen = 5;

        if (dirlen) {
            const char *q = buffer + i + dirlen;
            char *end = NULL;
            q = skip_to_next_int(q);
            if (!*q) return 0;
            (void)strtol(q, &end, 10);
            if (q == end) return 0;  
            q = end;
            q = skip_to_next_int(q);
            if (!*q) return 0;
            long v = strtol(q, &end, 10);
            if (q == end) return 0;
            return (int)v;
        }
    }
    return 0;
}

static int read_int_at(const char *s, int idx, int *val, int *start, int *end) {

    int L = idx, R = idx;
    size_t n = strlen(s);
    if (L < 0 || (size_t)R >= n) return 0;

    while (L > 0 && isdigit((unsigned char)s[L-1])) L--;
    while ((size_t)R < n && isdigit((unsigned char)s[R])) R++;

    if (R <= L) return 0;
    char buf[32];
    int len = R - L;
    if (len >= (int)sizeof(buf)) len = (int)sizeof(buf)-1;
    memcpy(buf, s + L, len);
    buf[len] = '\0';
    *val = atoi(buf);
    if (start) *start = L;
    if (end) *end = R;
    return 1;
}

static int *find_column_centers(const char *buffer, int X, int *centers_out) {
  
    const char *line = buffer, *last_num_line = NULL;
    while (line && *line) {
        const char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) : strlen(line);

        int has_digit = 0, bad = 0;
        for (size_t i = 0; i < len; ++i) {
            char c = line[i];
            if (isdigit((unsigned char)c)) has_digit = 1;
            if (c == '|' || c == '+' || c == '-' || isalpha((unsigned char)c)) { bad = 1; break; }
        }
        if (has_digit && !bad) last_num_line = line;

        if (!end) break;
        line = end + 1;
    }
    if (!last_num_line) return NULL;

    static int centers_local[256];
    int found = 0;

    const char *lnend = strchr(last_num_line, '\n');
    size_t L = lnend ? (size_t)(lnend - last_num_line) : strlen(last_num_line);

    for (int want = 1; want <= X; ++want) {
        char numbuf[16];
        snprintf(numbuf, sizeof(numbuf), "%d", want);
        const char *p = last_num_line;
        int bestPos = -1;
        while ((p = strstr(p, numbuf)) != NULL) {
            size_t idx = (size_t)(p - last_num_line);

            int start = 0, end = 0, v = 0;
            read_int_at(last_num_line, (int)idx, &v, &start, &end);
            if (v == want) {
                bestPos = (start + end - 1) / 2; 
                break; 
            }
            p += strlen(numbuf);
        }
        if (bestPos < 0) return NULL;
        centers_local[found++] = bestPos;
    }

    for (int i = 0; i < X; ++i) centers_out[i] = centers_local[i];
    return centers_out;
}

static void append_line(char **out, size_t *cap, size_t *len, const char *line) {
    size_t need = strlen(line);
    if (*len + need + 1 >= *cap) {
        size_t ncap = (*cap ? *cap * 2 : 1024);
        while (*len + need + 1 >= ncap) ncap *= 2;
        char *nptr = (char*)realloc(*out, ncap);
        if (!nptr) return;
        *out = nptr; *cap = ncap;
    }
    memcpy(*out + *len, line, need);
    *len += need;
    (*out)[*len] = '\n';
    (*out)[*len + 1] = '\0';
    (*len)++;
}

char *build_all_map(const char *buffer, int X, int Y) {
    if (!buffer || X <= 0 || Y <= 0) return NULL;

    int *centers = malloc(sizeof(int) * (size_t)X);
    if (!centers) return NULL;
    if (!find_column_centers(buffer, X, centers)) { free(centers); return NULL; }

    char *out = NULL;
    size_t cap = 0, len = 0;

    const char *line = buffer;
    while (line && *line) {
        const char *end = strchr(line, '\n');
        size_t lLen = end ? (size_t)(end - line) : strlen(line);

        char cur[1024];
        size_t cplen = lLen < sizeof(cur)-1 ? lLen : sizeof(cur)-1;
        memcpy(cur, line, cplen);
        cur[cplen] = '\0';

       
        int rowNum = -1;
        {
            const char *s = cur;
            while (*s == ' ') s++;
            if (isdigit((unsigned char)*s)) {
              
                char *q = (char*)s;
                while (isdigit((unsigned char)*q)) q++;
                if (*q == ' ' && q[1] == '|') {
                    rowNum = atoi(s);
                }
            }
        }

        if (rowNum > 0 && rowNum <= Y) {

            for (int x = 1; x <= X; ++x) {
                int cx = centers[x-1];
                if (cx < 0 || cx >= (int)lLen) continue;

                int start = 0, endi = 0, val = 0;
                if (isdigit((unsigned char)cur[cx]) &&
                    read_int_at(cur, cx, &val, &start, &endi) && val > 0)
                {
                    char buf[64];
                    snprintf(buf, sizeof(buf), "B %d %d %d", x, rowNum, val);
                    append_line(&out, &cap, &len, buf);
                }
            }

            for (int x = 1; x <= X - 1; ++x) {
                int c1 = centers[x-1], c2 = centers[x];
                int mid = (c1 + c2) / 2;

                if (mid >= 0 && mid < (int)lLen) {
                    if (cur[mid] == '|') {
                        char buf[64];
                        snprintf(buf, sizeof(buf), "W %d %d E", x, rowNum);
                        append_line(&out, &cap, &len, buf);
                    }
                }
            }

            if (rowNum > 1 && end) {
                const char *sep = end + 1; 
                const char *sepEnd = strchr(sep, '\n');
                size_t sLen = sepEnd ? (size_t)(sepEnd - sep) : strlen(sep);

                for (int x = 1; x <= X; ++x) {
                    int cx = centers[x-1];
                    if (cx < 0 || cx >= (int)sLen) continue;

                    int hasDash = 0;
                    for (int dx = -1; dx <= 1; ++dx) {
                        int idx = cx + dx;
                        if (idx >= 0 && idx < (int)sLen && sep[idx] == '-') {
                            hasDash = 1; break;
                        }
                    }
                    if (hasDash) {
                        char buf[64];

                        snprintf(buf, sizeof(buf), "W %d %d S", x, rowNum);
                        append_line(&out, &cap, &len, buf);
                    }
                }
            }
        }

        if (!end) break;
        line = end + 1;
    }

    free(centers);
    if (!out) {
        out = (char*)malloc(1);
        if (out) out[0] = '\0';
    }
    return out;
}

static char facing_to_char(const char *word) {
    if (!word) return '?';
    if (strstr(word, "NORTH")) return 'N';
    if (strstr(word, "SOUTH")) return 'S';
    if (strstr(word, "EAST"))  return 'E';
    if (strstr(word, "WEST"))  return 'W';
    return '?';
}

static int read_next_int(const char *q, int *out) {
    if (!q || !out) return 0;
    while (*q && isspace((unsigned char)*q)) q++;                 
    while (*q && !isdigit((unsigned char)*q) && *q != '-') q++;   
    if (!*q) return 0;
    char *end;
    long v = strtol(q, &end, 10);
    if (q == end) return 0;
    *out = (int)v;
    return 1;
}

void parse_facing_and_bag(const char *buffer, int map[]) {
    size_t len = strlen(buffer);

    for (size_t i = 0; i < len; ++i) {
        if (i + 4 <= len && memcmp(&buffer[i], "EAST", 4) == 0) {
            map[4] = 'E';
            (void)read_next_int(buffer + i + 4, &map[5]);
            break;
        }
        if (i + 4 <= len && memcmp(&buffer[i], "WEST", 4) == 0) {
            map[4] = 'W';
            (void)read_next_int(buffer + i + 4, &map[5]);
            break;
        }
        if (i + 5 <= len && memcmp(&buffer[i], "NORTH", 5) == 0) {
            map[4] = 'N';
            (void)read_next_int(buffer + i + 5, &map[5]);
            break;
        }
        if (i + 5 <= len && memcmp(&buffer[i], "SOUTH", 5) == 0) {
            map[4] = 'S';
            (void)read_next_int(buffer + i + 5, &map[5]);
            break;
        }
    }
}

static int get_last_int(const char *buffer, int *out) {
    if (!buffer || !out) return 0;

    size_t len = strlen(buffer);
    if (len == 0) return 0;

    const char *p = buffer + len;  
    while (p > buffer && !isdigit((unsigned char)p[-1])) p--;
    if (p == buffer) return 0;           
    const char *end = p;                
    const char *s = end - 1;
    while (s > buffer && isdigit((unsigned char)s[-1])) s--;
    if (s > buffer && s[-1] == '-') s--;

    char *ep = NULL;
    long v = strtol(s, &ep, 10);
    if (ep != end) {
        return 0;
    }

    *out = (int)v;
    return 1;
}

int* fill_first_row(const char *buffer) {
    if (!buffer) return NULL;

    int *map = (int*)calloc(6, sizeof *map);  // x,y,xk,yk,facing,bip
    if (!map) return NULL;


    const char *p = strstr(buffer, "CORNER");
    if (p) {
        const char *lb = strchr(p, '(');
        if (lb) {
            int a = 0, b = 0;
            if (sscanf(lb, " (%d , %d)", &a, &b) != 2)
                sscanf(lb, " (%d,%d)", &a, &b);
            map[2] = a; 
            map[3] = b;  
        }
    }

    parse_facing_and_bag(buffer, map);


    int max_row = 0;  

    const char *line = buffer;
    while (line && *line) {
        const char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) : strlen(line);

        char tmp[512];
        size_t cplen = len < sizeof(tmp)-1 ? len : sizeof(tmp)-1;
        memcpy(tmp, line, cplen);
        tmp[cplen] = '\0';

        {
            const char *s = tmp;
            while (*s == ' ') s++;
            if (isdigit((unsigned char)*s)) {
                const char *q = s;
                while (isdigit((unsigned char)*q)) q++;
                if (*q == ' ' && q[1] == '|') {
                    int v = atoi(s);
                    if (v > max_row) max_row = v;
                }
            }
        }

        if (!end) break;
        line = end + 1;
    }

    int last_num = 0;
    if (!get_last_int(buffer, &last_num)) {
        last_num = 0;
    }

    map[0] = last_num;  // x
    map[1] = max_row;   // y

    return map;
}