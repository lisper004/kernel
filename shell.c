#include "shell.h"
#include "commands.h"
#include "fs.h"

extern char *vidptr;
extern unsigned int current_loc;
extern void kprint(const char *str);
extern void kprint_newline(void);
extern void clear_screen(void);
extern void scroll_screen(void);
extern void putchar_at(unsigned int pos, char c);

#define MAX_COMMAND_LEN 256
#define HISTORY_SIZE 10
#define COLUMNS_IN_LINE 80
#define BYTES_FOR_EACH_ELEMENT 2

static char command_buffer[MAX_COMMAND_LEN];
static int buffer_pos = 0;
static int in_command = 1;
static unsigned long ticks = 0;

/* История команд */
static char history_storage[HISTORY_SIZE][MAX_COMMAND_LEN];
static int history_count = 0;
static int history_pos = -1;
static int history_loaded = 0;

/* Сравнение строк */
static int strcmp(const char *s1, const char *s2) {
    int i = 0;
    while(s1[i] != '\0' && s2[i] != '\0') {
        if(s1[i] != s2[i]) return 0;
        i++;
    }
    return (s1[i] == '\0' && s2[i] == '\0');
}

/* Поиск подстроки */
static char *strstr(const char *haystack, const char *needle) {
    int i, j;
    if(needle[0] == '\0') return (char*)haystack;
    
    for(i = 0; haystack[i] != '\0'; i++) {
        for(j = 0; needle[j] != '\0'; j++) {
            if(haystack[i+j] != needle[j]) break;
        }
        if(needle[j] == '\0') return (char*)&haystack[i];
    }
    return (char*)0;
}

/* Копирование строки */
static void strcpy(char *dest, const char *src) {
    int i = 0;
    while(src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

/* Длина строки */
static int strlen(const char *str) {
    int len = 0;
    while(str[len] != '\0') len++;
    return len;
}

/* Преобразование строки в число */
static int atoi(const char *str) {
    int result = 0;
    int i = 0;
    while(str[i] >= '0' && str[i] <= '9') {
        result = result * 10 + (str[i] - '0');
        i++;
    }
    return result;
}

/* Добавление команды в историю */
static void add_to_history(const char *cmd) {
    if(cmd[0] == '\0') return;
    
    if(history_count > 0 && strcmp(history_storage[history_count-1], cmd)) {
        return;
    }
    
    if(history_count < HISTORY_SIZE) {
        history_count++;
    } else {
        for(int i = 0; i < HISTORY_SIZE-1; i++) {
            strcpy(history_storage[i], history_storage[i+1]);
        }
        history_count = HISTORY_SIZE;
    }
    
    strcpy(history_storage[history_count-1], cmd);
    history_pos = history_count;
}

/* Очистка текущей строки ввода */
static void clear_current_line(void) {
    unsigned int line_start = current_loc - (buffer_pos * 2);
    
    for(int i = 0; i < buffer_pos; i++) {
        putchar_at(line_start + i*2, ' ');
        putchar_at(line_start + i*2 + 1, 0x07);
    }
    
    current_loc = line_start;
    buffer_pos = 0;
}

/* Загрузка команды из истории */
static void load_from_history(int direction) {
    int new_pos;
    
    if(direction > 0) {
        if(history_pos > 0) {
            new_pos = history_pos - 1;
        } else {
            return;
        }
    } else {
        if(history_pos < history_count) {
            new_pos = history_pos + 1;
        } else {
            return;
        }
    }
    
    clear_current_line();
    
    if(new_pos < history_count) {
        strcpy(command_buffer, history_storage[new_pos]);
        buffer_pos = strlen(command_buffer);
        
        for(int i = 0; i < buffer_pos; i++) {
            vidptr[current_loc++] = command_buffer[i];
            vidptr[current_loc++] = 0x07;
        }
    } else {
        command_buffer[0] = '\0';
        buffer_pos = 0;
    }
    
    history_pos = new_pos;
    history_loaded = 1;
}

/* Обработка backspace */
static void backspace(void) {
    if(buffer_pos > 0) {
        buffer_pos--;
        current_loc -= 2;
        
        /* Убираем проверку current_loc >= 0, т.к. unsigned всегда >= 0 */
        putchar_at(current_loc, ' ');
        putchar_at(current_loc + 1, 0x07);
    }
}

/* Функции для чисел */
static void print_hex(unsigned int num) {
    char hex_chars[] = "0123456789ABCDEF";
    char buffer[9];
    int i;
    
    if(num == 0) {
        kprint("0");
        return;
    }
    
    for(i = 7; i >= 0; i--) {
        buffer[i] = hex_chars[num & 0xF];
        num >>= 4;
    }
    
    i = 0;
    while(i < 8 && buffer[i] == '0') i++;
    buffer[8] = '\0';
    kprint(&buffer[i]);
}

static void print_dec(unsigned int num) {
    char buffer[12];
    int i = 10;
    buffer[11] = '\0';
    
    if(num == 0) {
        kprint("0");
        return;
    }
    
    while(num > 0 && i >= 0) {
        buffer[i--] = '0' + (num % 10);
        num /= 10;
    }
    kprint(&buffer[i+1]);
}

/* Парсинг выражения для калькулятора */
static int parse_expression(const char *expr, int *a, int *b, char *op) {
    int i = 0;
    int num1 = 0, num2 = 0;
    char operation = 0;
    int stage = 0;
    
    while(expr[i] != '\0' && stage < 3) {
        char c = expr[i];
        
        if(c >= '0' && c <= '9') {
            if(stage == 0) {
                num1 = num1 * 10 + (c - '0');
            } else if(stage == 2) {
                num2 = num2 * 10 + (c - '0');
            }
        } else if(c == '+' || c == '-' || c == '*' || c == '/') {
            if(stage == 0) {
                operation = c;
                stage = 1;
            }
        }
        
        if(stage == 1 && (c < '0' || c > '9')) {
            stage = 2;
        }
        
        i++;
    }
    
    if(operation != 0) {
        *a = num1;
        *b = num2;
        *op = operation;
        return 1;
    }
    return 0;
}

/* Встроенные команды */
static void cmd_echo(char *args) {
    if(args[0] == '\0') {
        kprint("Usage: echo <text>");
    } else {
        if(args[0] == '"') args++;
        kprint(args);
    }
}

static void cmd_color(char *args) {
    if(args[0] == '\0') {
        kprint("Colors: 0-black,1-blue,2-green,3-cyan,4-red,5-magenta,6-brown,7-white");
    } else {
        int color = atoi(args);
        if(color >= 0 && color <= 7) {
            kprint("Color changed to ");
            print_dec(color);
        } else {
            kprint("Invalid color. Use 0-7");
        }
    }
}

static void cmd_calc(char *expr) {
    int a, b;
    char op;
    
    if(parse_expression(expr, &a, &b, &op)) {
        switch(op) {
            case '+': print_dec(a + b); break;
            case '-': print_dec(a - b); break;
            case '*': print_dec(a * b); break;
            case '/': 
                if(b != 0) print_dec(a / b);
                else kprint("Error: Division by zero");
                break;
            default: kprint("Unsupported operation");
        }
    } else {
        kprint("Usage: calc <num><op><num>");
    }
}

static void cmd_peek(char *addr_str) {
    unsigned int addr = atoi(addr_str);
    kprint("Value at address 0x");
    print_hex(addr);
    kprint(": 0x");
    print_hex(*(unsigned char*)addr);
}

static void cmd_uptime(void) {
    kprint("System uptime: ");
    print_dec(ticks / 18);
    kprint(" seconds");
}

static void cmd_history(void) {
    if(history_count == 0) {
        kprint("No commands in history");
        return;
    }
    
    for(int i = 0; i < history_count; i++) {
        print_dec(i + 1);
        kprint(": ");
        kprint(history_storage[i]);
        kprint_newline();
    }
}

static void cmd_help(void) {
    kprint("=== Available Commands ===");
    kprint_newline();
    kprint("  hello world  - Prints 'Hello!'");
    kprint_newline();
    kprint("  help         - Show this help");
    kprint_newline();
    kprint("  clear        - Clear screen");
    kprint_newline();
    kprint("  reboot       - Reboot system");
    kprint_newline();
    kprint("  echo <text>  - Print text");
    kprint_newline();
    kprint("  color <n>    - Change text color (0-7)");
    kprint_newline();
    kprint("  calc <expr>  - Simple calculator");
    kprint_newline();
    kprint("  uptime       - Show system uptime");
    kprint_newline();
    kprint("  peek <addr>  - Read memory address");
    kprint_newline();
    kprint("  info         - System information");
    kprint_newline();
    kprint("  history      - Show command history");
    kprint_newline();
    kprint("=== Filesystem Commands ===");
    kprint_newline();
    kprint("  ls [path]    - List directory");
    kprint_newline();
    kprint("  cd [path]    - Change directory");
    kprint_newline();
    kprint("  pwd          - Print working directory");
    kprint_newline();
    kprint("  cat <file>   - Display file content");
    kprint_newline();
    kprint("  touch <file> - Create empty file");
    kprint_newline();
    kprint("  mkdir <dir>  - Create directory");
    kprint_newline();
    kprint("  echo = <file> <text> - Write to file");
    kprint_newline();
}

static void cmd_info(void) {
    kprint("=== System Information ===");
    kprint_newline();
    kprint("OS: Kuding Kernel v0.0.3");
    kprint_newline();
    kprint("Architecture: x86 (32-bit)");
    kprint_newline();
    kprint("Video memory: 0xB8000");
    kprint_newline();
    kprint("Stack: 0x90000");
    kprint_newline();
    kprint("Screen: 80x25 with scrolling");
    kprint_newline();
    kprint("Filesystem: Virtual in-memory FS");
    kprint_newline();
}

/* Основная обработка команд */
void shell_process_command(char *cmd) {
    kprint_newline();
    
    if(cmd[0] == '\0') {
        kprint("# ");
        buffer_pos = 0;
        return;
    }
    
    add_to_history(cmd);
    
    if(strcmp(cmd, "hello world")) {
        kprint("Hello!");
    }
    else if(strcmp(cmd, "help")) {
        cmd_help();
    }
    else if(strcmp(cmd, "clear")) {
        clear_screen();
        current_loc = 0;
        kprint("# ");
        buffer_pos = 0;
        return;
    }
    else if(strcmp(cmd, "reboot")) {
        kprint("Rebooting...");
        asm volatile(
            "mov $0x64, %al\n"
            "out %al, $0x64\n"
            "mov $0xFE, %al\n"
            "out %al, $0x64\n"
        );
    }
    else if(strcmp(cmd, "history")) {
        cmd_history();
    }
    else if(strcmp(cmd, "pwd")) {
        cmd_pwd();
    }
    else if(strcmp(cmd, "ls")) {
        cmd_ls("");
    }
    else if(strcmp(cmd, "uptime")) {
        cmd_uptime();
    }
    else if(strcmp(cmd, "info")) {
        cmd_info();
    }
    else if(strstr(cmd, "ls ") == cmd) {
        cmd_ls(cmd + 3);
    }
    else if(strstr(cmd, "cd ") == cmd) {
        cmd_cd(cmd + 3);
    }
    else if(strcmp(cmd, "cd")) {
        cmd_cd("");
    }
    else if(strstr(cmd, "cat ") == cmd) {
        cmd_cat(cmd + 4);
    }
    else if(strstr(cmd, "touch ") == cmd) {
        cmd_touch(cmd + 6);
    }
    else if(strstr(cmd, "mkdir ") == cmd) {
        cmd_mkdir(cmd + 6);
    }
    else if(strstr(cmd, "echo =") == cmd) {
        cmd_echo_to_file(cmd + 5);
    }
    else if(strstr(cmd, "echo ") == cmd) {
        cmd_echo(cmd + 5);
    }
    else if(strstr(cmd, "color ") == cmd) {
        cmd_color(cmd + 6);
    }
    else if(strstr(cmd, "calc ") == cmd) {
        cmd_calc(cmd + 5);
    }
    else if(strstr(cmd, "peek ") == cmd) {
        cmd_peek(cmd + 5);
    }
    else {
        kprint("Unknown command: ");
        kprint(cmd);
        kprint_newline();
        kprint("Type 'help' for available commands");
    }
    
    kprint_newline();
    kprint("# ");
    buffer_pos = 0;
    command_buffer[0] = '\0';
    history_loaded = 0;
}

/* Обработка символов */
void shell_handle_char(char c) {
    if(!in_command) return;
    
    if(c == '\n') {
        command_buffer[buffer_pos] = '\0';
        shell_process_command(command_buffer);
    }
    else if(c == '\b') {
        backspace();
    }
    else if(c == 0x48) {  /* Стрелка вверх */
        load_from_history(1);
    }
    else if(c == 0x50) {  /* Стрелка вниз */
        load_from_history(-1);
    }
    else if(buffer_pos < MAX_COMMAND_LEN - 1 && c >= 32 && c <= 126) {
        command_buffer[buffer_pos] = c;
        buffer_pos++;
        vidptr[current_loc++] = c;
        vidptr[current_loc++] = 0x07;
    }
}

/* Инициализация */
void shell_init(void) {
    history_count = 0;
    history_pos = 0;
    
    kprint("=== Welcome to Kuding Kernel Shell v2.2 ===");
    kprint_newline();
    kprint("Type 'help' to see available commands");
    kprint_newline();
    kprint("Filesystem support enabled!");
    kprint_newline();
    kprint_newline();
    kprint("# ");
    buffer_pos = 0;
    command_buffer[0] = '\0';
    in_command = 1;
}

void shell_timer_tick(void) {
    ticks++;
}
