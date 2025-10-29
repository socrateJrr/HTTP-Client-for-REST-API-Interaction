#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char *read_line(void)
{
    char *line = malloc(256);
    fgets(line, 256, stdin);
    line[strcspn(line, "\n")] = 0;
    return line;
}

int is_number(const char *str)
{
    for (int i = 0; str[i]; ++i)
        if (!isdigit(str[i]))
            return 0;
    return 1;
}

void trim_newline(char *str)
{
    str[strcspn(str, "\n")] = 0;
}

int is_valid_number(const char *str) {
    if (str == NULL || *str == '\0') {
        return 0;
    }
    int dot_count = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == '.') {
            dot_count++;
            if (dot_count > 1) {
                return 0;
            }
        } else if (!isdigit(str[i])) {
            return 0;
        }
    }
    return 1;
}