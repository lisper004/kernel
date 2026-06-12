#include "fs.h"
#include "shell.h"

extern void kprint(const char *str);
extern void kprint_newline(void);
extern void print_dec(int num);

/* Определение структуры открытого файла */
typedef struct {
    int file_index;
    int position;
    int mode;           /* 0 - read, 1 - write, 2 - append */
} file_handle_t;

/* Файловая система в памяти */
static file_t files[MAX_FILES];
static int file_count = 0;
static char current_path[MAX_PATH] = "/";
static file_handle_t open_files[MAX_OPEN_FILES];
static int open_count = 0;

/* Вспомогательные функции */
static int strcmp(const char *s1, const char *s2) {
    int i = 0;
    while(s1[i] != '\0' && s2[i] != '\0') {
        if(s1[i] != s2[i]) return 0;
        i++;
    }
    return (s1[i] == '\0' && s2[i] == '\0');
}

static int strlen(const char *s) {
    int len = 0;
    while(s[len]) len++;
    return len;
}

static void strcpy(char *dest, const char *src) {
    int i = 0;
    while(src[i]) {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

static void strcat(char *dest, const char *src) {
    int i = strlen(dest);
    int j = 0;
    while(src[j]) {
        dest[i++] = src[j++];
    }
    dest[i] = '\0';
}

/* Собственная реализация strstr */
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

/* Поиск файла по пути */
static int find_file(const char *path) {
    for(int i = 0; i < file_count; i++) {
        if(files[i].created && strcmp(files[i].name, path)) {
            return i;
        }
    }
    return -1;
}

/* Нормализация пути */
static void normalize_path(const char *path, char *output) {
    char temp[MAX_PATH];
    strcpy(temp, path);
    
    output[0] = '\0';
    
    char *token = temp;
    char *slash;
    
    while((slash = strstr(token, "/")) != 0) {
        *slash = '\0';
        if(strlen(token) > 0 && strcmp(token, ".") == 0) {
            /* Пропускаем */
        } else if(strcmp(token, "..") == 0) {
            int len = strlen(output);
            while(len > 0 && output[len] != '/') len--;
            output[len] = '\0';
        } else if(strlen(token) > 0) {
            if(strlen(output) > 0) strcat(output, "/");
            strcat(output, token);
        }
        token = slash + 1;
    }
    
    if(strlen(token) > 0) {
        if(strlen(output) > 0) strcat(output, "/");
        strcat(output, token);
    }
    
    if(output[0] == '\0') {
        strcpy(output, "/");
    }
}

/* Разбор пути */
int fs_resolve_path(const char *path, char *full_path) {
    char normalized[MAX_PATH];
    
    if(path[0] == '/') {
        normalize_path(path, normalized);
        strcpy(full_path, normalized);
    } else {
        char temp[MAX_PATH];
        strcpy(temp, current_path);
        if(temp[strlen(temp)-1] != '/') strcat(temp, "/");
        strcat(temp, path);
        normalize_path(temp, normalized);
        strcpy(full_path, normalized);
    }
    
    return 0;
}

/* Инициализация ФС */
void fs_init(void) {
    /* Очищаем все файлы */
    for(int i = 0; i < MAX_FILES; i++) {
        files[i].created = 0;
        files[i].data = (char*)0;
    }
    
    /* Создаем корневую директорию */
    strcpy(files[0].name, "/");
    files[0].type = FT_DIRECTORY;
    files[0].parent_dir = -1;
    files[0].created = 1;
    files[0].size = 0;
    files[0].data = (char*)0;
    file_count = 1;
    
    kprint("Filesystem initialized");
    kprint_newline();
}

/* Создание файла или директории */
int fs_create(const char *path, int type) {
    char full_path[MAX_PATH];
    fs_resolve_path(path, full_path);
    
    /* Проверяем, не существует ли уже */
    if(find_file(full_path) >= 0) {
        kprint("File already exists: ");
        kprint(full_path);
        return -1;
    }
    
    if(file_count >= MAX_FILES) {
        kprint("No free file slots");
        return -1;
    }
    
    /* Создаем новый файл */
    int index = file_count++;
    strcpy(files[index].name, full_path);
    files[index].type = type;
    files[index].size = 0;
    files[index].created = 1;
    files[index].data = (char*)0;
    
    /* Находим родительскую директорию */
    char parent_path[MAX_PATH];
    strcpy(parent_path, full_path);
    int last_slash = -1;
    for(int i = 0; parent_path[i]; i++) {
        if(parent_path[i] == '/') last_slash = i;
    }
    if(last_slash >= 0) {
        parent_path[last_slash] = '\0';
        if(parent_path[0] == '\0') strcpy(parent_path, "/");
        files[index].parent_dir = find_file(parent_path);
    } else {
        files[index].parent_dir = -1;
    }
    
    return index;
}

/* Листинг директории */
void fs_ls(const char *path) {
    char full_path[MAX_PATH];
    fs_resolve_path(path, full_path);
    
    /* Находим директорию */
    int dir_index = find_file(full_path);
    if(dir_index < 0 || files[dir_index].type != FT_DIRECTORY) {
        kprint("Directory not found: ");
        kprint(full_path);
        kprint_newline();
        return;
    }
    
    kprint("Contents of ");
    kprint(full_path);
    kprint(":");
    kprint_newline();
    
    int found = 0;
    for(int i = 0; i < file_count; i++) {
        if(files[i].created && files[i].parent_dir == dir_index) {
            const char *name = files[i].name;
            int last_slash = 0;
            for(int j = 0; name[j]; j++) {
                if(name[j] == '/') last_slash = j + 1;
            }
            kprint("  ");
            kprint(&name[last_slash]);
            
            if(files[i].type == FT_DIRECTORY) {
                kprint("/");
            }
            kprint_newline();
            found++;
        }
    }
    
    if(!found) {
        kprint("  (empty)");
        kprint_newline();
    }
}

/* Получение текущей директории */
const char *fs_getcwd(void) {
    return current_path;
}

/* Смена директории */
int fs_chdir(const char *path) {
    char full_path[MAX_PATH];
    fs_resolve_path(path, full_path);
    
    int dir_index = find_file(full_path);
    if(dir_index < 0 || files[dir_index].type != FT_DIRECTORY) {
        kprint("Directory not found: ");
        kprint(full_path);
        return -1;
    }
    
    strcpy(current_path, full_path);
    return 0;
}

/* Открытие файла */
int fs_open(const char *path, int mode) {
    char full_path[MAX_PATH];
    fs_resolve_path(path, full_path);
    
    int file_index = find_file(full_path);
    if(file_index < 0) {
        if(mode == 1 || mode == 2) {
            file_index = fs_create(full_path, FT_REGULAR);
            if(file_index < 0) return -1;
        } else {
            return -1;
        }
    }
    
    if(open_count >= MAX_OPEN_FILES) return -1;
    
    open_files[open_count].file_index = file_index;
    open_files[open_count].position = (mode == 2) ? files[file_index].size : 0;
    open_files[open_count].mode = mode;
    
    return open_count++;
}

/* Закрытие файла */
void fs_close(int fd) {
    if(fd >= 0 && fd < open_count) {
        for(int i = fd; i < open_count - 1; i++) {
            open_files[i] = open_files[i + 1];
        }
        open_count--;
    }
}

/* Чтение из файла */
int fs_read(int fd, char *buffer, int size) {
    if(fd < 0 || fd >= open_count) return -1;
    
    file_handle_t *handle = &open_files[fd];
    file_t *file = &files[handle->file_index];
    
    if(file->type != FT_REGULAR) return -1;
    if(handle->position >= file->size) return 0;
    if(file->data == 0) return 0;
    
    int bytes_to_read = size;
    if(handle->position + bytes_to_read > file->size) {
        bytes_to_read = file->size - handle->position;
    }
    
    for(int i = 0; i < bytes_to_read; i++) {
        buffer[i] = file->data[handle->position + i];
    }
    
    handle->position += bytes_to_read;
    return bytes_to_read;
}

/* Запись в файл */
int fs_write(int fd, const char *data, int size) {
    if(fd < 0 || fd >= open_count) return -1;
    
    file_handle_t *handle = &open_files[fd];
    file_t *file = &files[handle->file_index];
    
    if(file->type != FT_REGULAR) return -1;
    
    /* Выделяем память для данных */
    if(file->data == 0) {
        /* Используем область памяти после ядра (0x200000) */
        static unsigned int next_addr = 0x200000;
        file->data = (char*)next_addr;
        next_addr += 4096; /* Выделяем 4KB на файл */
    }
    
    for(int i = 0; i < size; i++) {
        file->data[handle->position + i] = data[i];
    }
    
    handle->position += size;
    if(handle->position > file->size) {
        file->size = handle->position;
    }
    
    return size;
}
