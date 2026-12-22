#pragma once

// #define HELE_IMPLMENT

void helm_init();
void helm_add_file(const char* file_path);
void helm_add_dir(const char* dir);
void helm_link_lib(const char* lib_name);
void helm_add_lib_path(const char* lib_path);
void helm_add_incl(const char* incl_path);
void helm_set_exe_name(const char* exe_name);

#ifdef HELE_IMPLMENT

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>

#define LOG_INFO(fmt, ...)  fprintf(stderr, "[HELM][INFO] " fmt "\n", ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) fprintf(stderr, "[HLEM][ERROR] " fmt "\n", ##__VA_ARGS__)

#define LEN(a) (sizeof((a))/sizeof((a)[0]))


const char* DIR_BUILD = "build";

const char* FILE_CACHE = "helmcache";
const char* FILE_BUILD = "build.c";
const char* FILE_MAKE = "Makefile";

const char* CMD_BUILD = "make";


void conf();
bool exist(const char* file_path);
bool has_change(const char* file_path, const time_t old_mtime);
void* read_file(const char* file_path);
int run_cmd(const char* command);
bool need_refresh();
void generate();
void generate_cache();

typedef struct Collect {
    const char** buf;
    size_t len;
    size_t index;
} Collect;
void collect_init(Collect* collect)
{
    if(collect == NULL) 
        return;
    const size_t INIT_SIZE = 10;

    collect->buf = (const char**)malloc(sizeof(char*) * INIT_SIZE);
    collect->len = INIT_SIZE;
    collect->index = 0;
}
void collect_push(Collect* collect, const char* enty)
{
    if(collect == NULL) 
        return;
    if(collect->len == collect->index) {
        const char** old_buf = collect->buf;
        collect->buf = (const char**)malloc(sizeof(char*) * collect->len * 2);
        memcpy(collect->buf, old_buf, sizeof(char*) * collect->len);
        collect->len *= 2;
        free(old_buf);
    }
    collect->buf[collect->index] = enty;
    collect->index ++;
}
void collect_free(Collect* collect)
{
    free(collect->buf);
    collect->len = 0;
    collect->index = 0;
}

typedef struct Args {
    const char* exe_name;
    Collect files;
    Collect dirs;
    Collect libs;
    Collect lib_paths;
    Collect incls;        
} Args;
void args_init(Args *args)
{
    args->exe_name = NULL;
    collect_init(&args->files);
    collect_init(&args->dirs);
    collect_init(&args->incls);
    collect_init(&args->lib_paths);
    collect_init(&args->libs);
}
void args_free(Args *args)
{
    collect_free(&args->files);
    collect_free(&args->dirs);
    collect_free(&args->incls);
    collect_free(&args->lib_paths);
    collect_free(&args->libs);
}

Args args;

int main(int argc, char* argv[])
{
    if(strcmp(argv[0], "./helm_new") == 0) {
        LOG_INFO("need update, start to generate Makefile");
        if(!exist(FILE_BUILD)) {
            LOG_ERROR("file %s is not existed", FILE_BUILD);
            return 0;
        }
        conf();
        generate();
        generate_cache();
        args_free(&args);
        return 0;
    }
    if(need_refresh()) {
        int status = run_cmd("cc build.c -o helm_new");
        if(status != 0) {
            LOG_ERROR("compile failed\n");
            return -1;
        }
        if(exist("helm_new")) {
            run_cmd("./helm_new");
            rename("helm_new", "helm");
        }
    } else {
        LOG_INFO("nothing is changed, no need to update");
    }


    if(argc > 1) {
        if(strcmp(argv[1], "build") == 0) {
            LOG_INFO("run command: %s", CMD_BUILD);
            run_cmd(CMD_BUILD);
        }
    }
}


bool exist(const char *file_path)
{
    FILE *fp = fopen(file_path, "r");
    if(!fp) {
        if(errno == ENOENT)
            return false;
    }
    fclose(fp);
    return true;
}

bool has_change(const char* file_path, const __time_t old_mtime)
{
    struct stat st;
    if(stat(file_path, &st) != 0) return true;
    // LOG_INFO("new: %ld, old: %ld", st.st_mtime, old_mtime);
    return st.st_mtime != old_mtime;
}


bool need_refresh()
{
    if(!exist(FILE_CACHE))
        return true;
    void *content;
    if((content = read_file(FILE_CACHE))  == NULL)
        return true;
    time_t old = *(time_t*)content;
    free(content);   
    if(!exist(FILE_BUILD) || has_change(FILE_BUILD, old))
        return true;
    return false;
}

void* read_file(const char* file_path)
{
    FILE *fp = fopen(file_path, "r");
    if(!fp) {
        LOG_ERROR("failed to open %s", FILE_CACHE);
        return NULL;
    }
    
    if(fseek(fp, 0, SEEK_END) != 0) {
        perror("feek");
        fclose(fp);
        return NULL;
    }
    long size = ftell(fp);
    if(size < 0) {
        perror("ftell");
        fclose(fp);
        return NULL;
    }
    rewind(fp);

    void* buf = malloc((size_t)size);
    if(!buf) {
        fclose(fp);
        return NULL;
    }

    size_t n = fread(buf, 1, size, fp);
    if(n != (size_t)size) {
        if (ferror(fp)) {
            perror("fread");
            free(buf);
            fclose(fp);
            return NULL;
        }
    }

    fclose(fp);
    return buf;
}

int run_cmd(const char* command)
{
    FILE *fp = popen(command, "r");
    if(!fp) {
        perror("popen");
        return 1;
    }

    char line[256];
    while(fgets(line, sizeof(line), fp)) {
        printf("%s", line);
    }

    int status = pclose(fp);
    if(status == -1) perror("pclose");
    return status;
}

void helm_init()
{
    args_init(&args);
}

void helm_add_file(const char* file_path)
{
    collect_push(&args.files, file_path);
}

void helm_add_dir(const char* dir)
{    
    collect_push(&args.dirs, dir);
}

void helm_link_lib(const char* lib_name)
{
    collect_push(&args.libs, lib_name);
}

void helm_add_lib_path(const char* lib_path)
{
    collect_push(&args.lib_paths, lib_path);
}
void helm_add_incl(const char* incl_path)
{
    collect_push(&args.incls, incl_path);
}

void helm_set_exe_name(const char* exe_name)
{
    args.exe_name = exe_name;
}

void generate()
{
    FILE *fp = fopen(FILE_MAKE, "w");
    if(!fp) {
        LOG_ERROR("failed to open %s", FILE_MAKE);
        return;
    }

    char buf[2048];
    size_t off;

    Collect* collects[] = {&args.dirs, &args.files, &args.incls, &args.lib_paths, &args.libs};
    const char* prefixs[] = { "SRC_DIR", "SRC_FILE", "INCLS", "LDFLAGS", "LDLIBS" };
    const char* merge_fmts[] = { "%s ", "%s ", "-I%s ", "-L%s ", "-l%s " };
    for(int i=0; i < LEN(collects); i++) {
        off = 0;
        buf[0] = '\0';
        for(size_t j = 0; j < collects[i]->index; j++) {
            int n = snprintf(buf + off, sizeof(buf) - off, merge_fmts[i], collects[i]->buf[j]);
            if(n < 0 || n >= sizeof(buf) - off) {
                LOG_ERROR("failed to write %s", FILE_MAKE);
                break;
            }
            off += n;
        }
        fprintf(fp, "%s := %s\n", prefixs[i], buf);
    }

    const char* EXE = args.exe_name;

    fprintf(fp, 
        "\n"
        "CC := cc\n"
        "CFLAGS := -std=c11 -Wall -Wextra\n"
        "BUILD := %s\n"
        "TARGET = %s\n"
        "SRCS := $(foreach d, $(SRC_DIR), $(shell find $(d) -name '*.c'))\n"
        "SRCS += $(SRC_FILE)\n"
        "OBJS := $(patsubst %%.c, $(BUILD)/%%.o, $(SRCS))\n"
        "all : $(TARGET)\n"
        "$(TARGET) : $(OBJS)\n"
        "	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)\n"
        "$(BUILD)/%%.o : %%.c | $(BUILD)\n"
        "	@mkdir -p $(dir $@)\n"
        "	$(CC) $(CFLAGS) $(INCLS) -c $< -o $@\n"
        "$(BUILD):\n"
        "	mkdir -p $@\n"
        "clean:\n"
        "	rm -rf $(BUILD) $(TARGET)\n"
        ".PHONY: all clean\n"


        , DIR_BUILD, EXE
    );


    fclose(fp);
}

void generate_cache()
{
    FILE *fp = fopen(FILE_CACHE, "w");
    if(!fp) {
        LOG_ERROR("failed to write %s", FILE_CACHE);
        return;
    }

    struct stat st;
    if(stat(FILE_BUILD, &st) != 0) return;
    // LOG_INFO("write mtime: %ld", st.st_mtime);
    fwrite(&st.st_mtime, sizeof(st.st_mtime), 1, fp);

    fclose(fp);
}


#endif


