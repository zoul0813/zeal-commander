#include <zos_errors.h>
#include <zos_vfs.h>
#include <core.h>

#include "path.h"


/**
 * Return a resolved path, parsing `../` markers up a directory
 *
 * @note This will call `opendir()` at the end
 *
 * @param path The path to resolve
 * @param root The root path to resolve against, must contain an `X:/` drive root
 * @param resolved The string pointer to return the resolved path to
 *
 * @returns ERR_SUCCESS on success, error code else.
 */
zos_err_t path_resolve(const char* path, const char* root, char *resolved) {
    char a, b, c;
    uint8_t i = 0;
    uint8_t l = str_len(root);
    uint16_t path_len = str_len(path);

    // root must contain an X:/ drive
    if(l < 3) return ERR_INVALID_PARAMETER;

    a = root[0];
    b = root[1];
    c = root[2];

    if(b != PATH_DRIVE || c != PATH_SEPARATOR) {
        return ERR_INVALID_PARAMETER;
    }

    // root is the current resolved path
    str_cpy(resolved, root);

    l = str_len(resolved);

    a = path_len > 0 ? path[0] : NULL_TERM;
    b = path_len > 1 ? path[1] : NULL_TERM;
    c = path_len > 2 ? path[2] : NULL_TERM;

    // path has a drive, use it as new root
    if(b == PATH_DRIVE && c == PATH_SEPARATOR) {
        resolved[0] = path[0];
        resolved[1] = path[1];
        resolved[2] = path[2];
        resolved[3] = NULL_TERM;
        i = 3;
        l = 3;
    }

    // if path starts with root, resolve to X:/
    if(a == PATH_SEPARATOR) {
        resolved[3] = NULL_TERM;
        i = 1; // skip the /
        l = 3; // start at X:/*
    }

    // resolve `..` parent markers
    for(;;) {
        a = path[i];
        if(a == NULL_TERM) break; // reached end of path
        b = i + 1 < path_len ? path[i+1] : NULL_TERM;
        c = i + 2 < path_len ? path[i+2] : NULL_TERM;

        // find `..`
        if(a == PATH_DOT && b == PATH_DOT && c == PATH_SEPARATOR) {
            // can't go above the drive root
            if(l < 4) return ERR_DISK_OFFSET;

            l--;
            if(resolved[l] == PATH_SEPARATOR) {
                if(l == 0) return ERR_INVALID_PATH;
                l--;
                resolved[l] = NULL_TERM;
            }

            for(;l > 0; l--) {
                if(resolved[l] == PATH_SEPARATOR) {
                    resolved[l] = NULL_TERM;
                    break;
                }
            }
            i += 2;
        } else if (a == PATH_DOT && (b == PATH_SEPARATOR || b == NULL_TERM)) {
            if(b == NULL_TERM) break;
            // resolve to current, so skip
            i += 2;
        } else {
            resolved[l] = a;
            l++;
            if(l >= PATH_MAX) {
                resolved[PATH_MAX - 1] = NULL_TERM; // make it printable
                return ERR_INVALID_PATH;
            }
            i++;
        }
    }

    resolved[l] = NULL_TERM;

    if(resolved[l-1] != PATH_SEPARATOR) {
        zos_dev_t dev = opendir(resolved);
        if(dev == -ERR_NOT_A_DIR || dev == -ERR_NO_SUCH_ENTRY) {
            return ERR_SUCCESS;
        }
        if(dev < 0) return -dev;

        zos_err_t err = close(dev);
        if(err != ERR_SUCCESS) return err;

        if(l >= PATH_MAX - 1) {
            return ERR_PATH_TOO_LONG;
        }
        resolved[l++] = PATH_SEPARATOR;
        resolved[l] = NULL_TERM;
    }

    return ERR_SUCCESS;
}

zos_err_t path_concat(const char* path, const char* root, char *resolved) {
    uint16_t root_len = str_len(root);
    uint16_t path_len = str_len(path);

    if(root_len >= PATH_MAX || path_len >= PATH_MAX ||
       root_len + path_len >= PATH_MAX) {
        return ERR_PATH_TOO_LONG;
    }

    str_cpy(resolved, root);
    str_cat(resolved, path);
    return ERR_SUCCESS;
}
