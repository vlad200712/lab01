#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <locale.h>

extern int optind; 

char **paths_array = NULL;
size_t paths_count = 0;
size_t paths_capacity = 0;

//функ добавления пути в список (для сортировки)
void add_path(char *path) {
    if (paths_count >= paths_capacity) {
        paths_capacity = (paths_capacity == 0) ? 128 : paths_capacity * 2;
        paths_array = realloc(paths_array, paths_capacity * sizeof(char *));
        if (!paths_array) exit(errno);
    }
    paths_array[paths_count++] = path;
}

//функ сравнения для сортировки (учитывает локаль)
int compare_paths(const void *a, const void *b) {
    return strcoll(*(const char **)a, *(const char **)b);
}

void walk_dir(const char *dir_path, int opt_l, int opt_d, int opt_f, int opt_s) {
    DIR *dir = opendir(dir_path);
    if (!dir) {
        //печатаем ошибку в стандартный поток ошибок (stderr)
        fprintf(stderr, "dirwalk: '%s': %s\n", dir_path, strerror(errno));
        return;
    }

    struct dirent *entry;
    while (1) {
        errno = 0;
        entry = readdir(dir);

        if (entry == NULL) {
            if (errno != 0) {
                fprintf(stderr, "dirwalk: error reading '%s': %s\n", dir_path, strerror(errno));
                //вместо break можно использовать continue, если это ошибка конкретной записи
            }
            break;
        }

        //пропускаем . и ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        //склейка полного пути
        char full_path[4096];
        size_t dirlen = strlen(dir_path);
        strcpy(full_path, dir_path);
        
        //добавляем слеш, если его нет
        if (dirlen > 0 && full_path[dirlen - 1] != '/') {
            full_path[dirlen] = '/';
            full_path[dirlen + 1] = '\0';
        }
        strcat(full_path, entry->d_name);

        //получаем информацию о файле
        struct stat st;
        if (lstat(full_path, &st) == -1) {
            perror("lstat");
            continue;
        }

        //фильтрация по типам
        int should_print = 0;
        if (S_ISLNK(st.st_mode) && opt_l) should_print = 1;
        else if (S_ISDIR(st.st_mode) && opt_d) should_print = 1;
        else if (S_ISREG(st.st_mode) && opt_f) should_print = 1;

        if (should_print) {
            if (opt_s) {
                // Если нужна сортировка, сохраняем в память
                size_t path_len = strlen(full_path);
                char *path_copy = malloc(path_len + 1);
                if (path_copy) {
                    strcpy(path_copy, full_path);
                    add_path(path_copy);
                }
            } else {
                // Если сортировка не нужна, печатаем сразу
                printf("%s\n", full_path);
            }
        }

        //рекурсия ---- если это папка, заходим внутрь
        if (S_ISDIR(st.st_mode)) {
            walk_dir(full_path, opt_l, opt_d, opt_f, opt_s);
        }
    }

    closedir(dir);
}

int main(int argc, char *argv[]) {
    // Настройка локали для правильной сортировки
    setlocale(LC_COLLATE, "");

    int opt_l = 0, opt_d = 0, opt_f = 0, opt_s = 0;
    int opt;

    //парсинг аргументов командной строки
    while ((opt = getopt(argc, argv, "ldfs")) != -1) {
        switch (opt) {
            case 'l': opt_l = 1; break;
            case 'd': opt_d = 1; break;
            case 'f': opt_f = 1; break;
            case 's': opt_s = 1; break;
            default: exit(EXIT_FAILURE);
        }
    }

    //если фильтры не заданы, включаем всё
    if (!opt_l && !opt_d && !opt_f) {
        opt_l = opt_d = opt_f = 1;
    }

    const char *start_dir = ".";
    //optind - индекс первого аргумента, не являющегося флагом
    if (optind < argc) {
        start_dir = argv[optind];
    }

    //обработка самого стартового каталога (нужно ли его выводить?)
    struct stat start_st;
    if (lstat(start_dir, &start_st) != -1) {
        int print_start = 0;
        if (S_ISLNK(start_st.st_mode) && opt_l) print_start = 1;
        else if (S_ISDIR(start_st.st_mode) && opt_d) print_start = 1;
        else if (S_ISREG(start_st.st_mode) && opt_f) print_start = 1;

        if (print_start) {
            if (opt_s) {
                char *path_copy = malloc(strlen(start_dir) + 1);
                if (path_copy) {
                    strcpy(path_copy, start_dir);
                    add_path(path_copy);
                }
            } else {
                printf("%s\n", start_dir);
            }
        }
    }

    //запуск обхода
    walk_dir(start_dir, opt_l, opt_d, opt_f, opt_s);

    //вывод отсортированных путей (если был флаг -s)
    if (opt_s && paths_count > 0) {
        qsort(paths_array, paths_count, sizeof(char *), compare_paths);
        for (size_t i = 0; i < paths_count; i++) {
            printf("%s\n", paths_array[i]);
            free(paths_array[i]);
        }
        free(paths_array);
    }

    return 0;
}
