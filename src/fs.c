#include <zos_errors.h>
#include <zos_vfs.h>
#include <core.h>

#include "fs.h"
#include "path.h"
#include "shared.h"

zos_err_t list(const char* path, zc_entry_t* list, uint8_t* size) {
    zos_dev_t d = opendir(path);
    if(d < 0) {
        error_s(-d, "opendir err ", path);
        return -d;
    }

    zos_err_t err;
    zos_dir_entry_t dir_entry;
    zos_stat_t entry_stat;

    str_cpy(list[0].name, "..");
    list[0].flags = FileFlag_Directory;
    list[0].size = 0;

    uint8_t i;
    for(i = 1; i < MAX_FILE_ENTRIES; i++) {
        err = readdir(d, &dir_entry);
        if(err == ERR_NO_MORE_ENTRIES) break;
        if(err != ERR_SUCCESS) {
            error_s(err, "readdir ", path);
            close(d);
            return err;
        }

        zc_entry_t *entry = &list[i];
        mem_cpy(entry->name, dir_entry.d_name, FILENAME_LEN_MAX);
        entry->name[FILENAME_LEN_MAX - 1] = '\0';
        if(D_ISFILE(dir_entry.d_flags)) {
            char filename[PATH_MAX];
            err = path_concat(entry->name, path, filename);
            if(err != ERR_SUCCESS) {
                error_s(err, "path too long ", entry->name);
                close(d);
                return err;
            }
            err = stat(filename, &entry_stat);
            if(err == ERR_NO_SUCH_ENTRY) {
                // HostFS can expose truncated names that cannot be reopened.
                // Ignore those entries and reuse this list slot.
                i--;
                continue;
            }
            if(err != ERR_SUCCESS) {
                error_s(err, "stat ", filename);
                close(d);
                return err;
            }

            entry->flags = FileFlag_File;
            entry->size = entry_stat.s_size;
            // mem_cpy(&entry->date, &entry_stat.s_date, sizeof(zos_date_t));

            if(str_ends_with(entry->name, ".bin") || str_pos(entry->name, '.') < 0) {
                entry->flags |= FileFlag_Executable;
            }
        } else {
            entry->size = 0;
            entry->flags = FileFlag_Directory;
            // memset(&entry->date, 0, sizeof(zos_date_t));
        }
    }
    *size = i;

    err = close(d);
    if(err != ERR_SUCCESS) {
        error(err, "close");
        return err;
    }
    return ERR_SUCCESS;
}

zos_err_t remove(const char* path)
{
    zos_err_t err = rm(path);
    return err;
}

zos_err_t move(const char* src, const char* dst)
{
    zos_err_t err;
    err = copy(src, dst);
    if(err != ERR_SUCCESS) return err;
    err = remove(src);
    return err;
}

zos_err_t copy(const char* src, const char* dst)
{
    zos_err_t err;
    zos_dev_t s, d;

    if(str_cmp(src, dst) == 0) return ERR_ALREADY_EXIST;

    s = open(src, O_RDONLY);
    if(s < 0) return -s;

    d = open(dst, O_WRONLY | O_CREAT | O_TRUNC);
    if(d < 0) {
        zos_err_t open_err = -d;
        close(s);
        return open_err;
    }

    char buffer[1024];
    uint16_t read_size;

    do {
        uint16_t written = 0;

        read_size = sizeof(buffer);
        err = read(s, buffer, &read_size);
        if(err != ERR_SUCCESS || read_size == 0) break;

        while(written < read_size) {
            uint16_t write_size = read_size - written;
            err = write(d, &buffer[written], &write_size);
            if(err != ERR_SUCCESS) break;
            if(write_size == 0) {
                err = ERR_FAILURE;
                break;
            }
            written += write_size;
        }
    } while(err == ERR_SUCCESS && read_size > 0);

    zos_err_t io_err = err;
    zos_err_t close_s_err = close(s);
    zos_err_t close_d_err = close(d);

    if(io_err != ERR_SUCCESS) return io_err;
    if(close_s_err != ERR_SUCCESS) return close_s_err;
    return close_d_err;
}

zos_err_t rename(const char* src, const char* dst) {
    (void *)src;
    (void *)dst;
    return ERR_FAILURE;
}

zos_err_t exists(const char* src) {
    zos_err_t err;
    zos_dev_t dev;
    zos_stat_t zos_stat;

    dev = opendir(src);
    if(dev == -ERR_NOT_A_DIR) {
        // maybe a file?
        err = stat(src, &zos_stat);
        if(err == ERR_NOT_A_FILE || err == ERR_NO_SUCH_ENTRY) {
            // not a file, must be an invalid path
            return ERR_INVALID_PATH;
        }
        if(err != ERR_SUCCESS) return err;
        return ERR_SUCCESS;
    }

    // we had another error
    if (dev < 0) return -dev;

    // we opened a dir, close it
    return close(dev);
}

zos_err_t is_dir(const char* src) {
    zos_stat_t zos_stat;
    zos_err_t err = stat(src, &zos_stat);
    if(err) return err;
    return D_ISDIR(zos_stat.s_flags) ? ERR_SUCCESS : ERR_NOT_A_DIR;
}

zos_err_t is_disk(char letter) {
    char path[] = " :/";
    if(letter >= 'a' && letter <= 'z') letter -= ('a' - 'A'); // to upper
    path[0] = letter;
    return is_dir(path);
}
