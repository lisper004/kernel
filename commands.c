#include "commands.h"
#include "fs.h"
#include "shell.h"

extern void kprint(const char *str);
extern void kprint_newline(void);
extern void print_dec(int num);

/* Собственный strstr */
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

static int strlen(const char *s) {
    int len = 0;
    while(s[len]) len++;
    return len;
}

/* Команда ls */
void cmd_ls(char *args) {
    if(args[0] == '\0') {
        fs_ls(fs_getcwd());
    } else {
        fs_ls(args);
    }
}

/* Команда cd */
void cmd_cd(char *args) {
    if(args[0] == '\0') {
        fs_chdir("/");
    } else {
        fs_chdir(args);
    }
}

/* Команда pwd */
void cmd_pwd(void) {
    kprint(fs_getcwd());
}

/* Команда cat */
void cmd_cat(char *filename) {
    if(filename[0] == '\0') {
        kprint("Usage: cat <filename>");
        return;
    }
    
    int fd = fs_open(filename, 0);
    if(fd < 0) {
        kprint("File not found: ");
        kprint(filename);
        return;
    }
    
    char buffer[256];
    int bytes_read;
    while((bytes_read = fs_read(fd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_read] = '\0';
        kprint(buffer);
    }
    
    fs_close(fd);
}

/* Команда touch */
void cmd_touch(char *filename) {
    if(filename[0] == '\0') {
        kprint("Usage: touch <filename>");
        return;
    }
    
    if(fs_create(filename, FT_REGULAR) >= 0) {
        kprint("Created: ");
        kprint(filename);
    }
}

/* Команда mkdir */
void cmd_mkdir(char *dirname) {
    if(dirname[0] == '\0') {
        kprint("Usage: mkdir <dirname>");
        return;
    }
    
    if(fs_create(dirname, FT_DIRECTORY) >= 0) {
        kprint("Created directory: ");
        kprint(dirname);
    }
}

/* Команда echo = file */
void cmd_echo_to_file(char *args) {
    char *redirect = strstr(args, "=");
    if(!redirect) {
        kprint("Usage: echo = <filename> <text>");
        return;
    }
    
    *redirect = '\0';
    char *filename = redirect + 1;
    
    while(*filename == ' ') filename++;
    
    char *text = filename;
    while(*text != ' ' && *text != '\0') text++;
    if(*text == ' ') {
        *text = '\0';
        text++;
        while(*text == ' ') text++;
    }
    
    if(filename[0] == '\0' || text[0] == '\0') {
        kprint("Usage: echo > <filename> <text>");
        return;
    }
    
    int fd = fs_open(filename, 1);
    if(fd < 0) {
        kprint("Failed to open file: ");
        kprint(filename);
        return;
    }
    
    fs_write(fd, text, strlen(text));
    fs_close(fd);
    
    kprint("Written to ");
    kprint(filename);
}
