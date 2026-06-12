#ifndef FS_H
#define FS_H

#define MAX_FILENAME 32
#define MAX_FILES 64
#define MAX_PATH 256
#define MAX_DIRS 16
#define MAX_OPEN_FILES 16

/* Типы файлов */
#define FT_REGULAR 1
#define FT_DIRECTORY 2

/* Структура файла */
typedef struct {
    char name[MAX_FILENAME];
    int type;
    int size;
    char *data;
    int parent_dir;
    int created;
} file_t;

/* Инициализация ФС */
void fs_init(void);

/* Создание файла/директории */
int fs_create(const char *path, int type);

/* Листинг директории */
void fs_ls(const char *path);

/* Получение текущей директории */
const char *fs_getcwd(void);

/* Смена директории */
int fs_chdir(const char *path);

/* Открытие файла */
int fs_open(const char *path, int mode);

/* Закрытие файла */
void fs_close(int fd);

/* Чтение из файла */
int fs_read(int fd, char *buffer, int size);

/* Запись в файл */
int fs_write(int fd, const char *data, int size);

/* Разбор пути */
int fs_resolve_path(const char *path, char *full_path);

#endif
