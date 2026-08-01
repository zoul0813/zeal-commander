#include <zos_errors.h>
#include <zos_sys.h>
#include <zos_vfs.h>
#include <zos_video.h>
#include <core.h>
#include <keyboard.h>
#include <windows.h>

#include "shared.h"

const char *ERROR_STRINGS[] = {
    "ERR_SUCCESS",
    "ERR_FAILURE",
    "ERR_NOT_IMPLEMENTED",
    "ERR_NOT_SUPPORTED",
    "ERR_NO_SUCH_ENTRY",
    "ERR_INVALID_SYSCALL",
    "ERR_INVALID_PARAMETER",
    "ERR_INVALID_VIRT_PAGE",
    "ERR_INVALID_PHYS_ADDRESS",
    "ERR_INVALID_OFFSET",
    "ERR_INVALID_NAME",
    "ERR_INVALID_PATH",
    "ERR_INVALID_FILESYSTEM",
    "ERR_INVALID_FILEDEV",
    "ERR_PATH_TOO_LONG",
    "ERR_ALREADY_EXIST",
    "ERR_ALREADY_OPENED",
    "ERR_ALREADY_MOUNTED",
    "ERR_READ_ONLY",
    "ERR_BAD_MODE",
    "ERR_CANNOT_REGISTER_MORE",
    "ERR_NO_MORE_ENTRIES",
    "ERR_NO_MORE_MEMORY",
    "ERR_NOT_A_DIR",
    "ERR_NOT_A_FILE",
    "ERR_ENTRY_CORRUPTED",
    "ERR_DIR_NOT_EMPTY",
};
const uint8_t ERROR_STRINGS_LEN = sizeof(ERROR_STRINGS) / sizeof(ERROR_STRINGS[0]);

char line[SCREEN_COL80_WIDTH];

static uint8_t line_append(uint8_t offset, const char* str) {
    while(*str != CH_NULL && offset < SCREEN_COL80_WIDTH) {
        line[offset++] = *str++;
    }
    return offset;
}

static void message_render(void) {
    uint8_t color = COLOR(FG_MESSAGE, BG_MESSAGE);

    text_map_vram();
    for(uint8_t i = 0; i < SCREEN_COL80_WIDTH; i++) {
        TEXT_WRITE(win_NonePtr, i, MESSAGE_Y, line[i]);
        COLOR_WRITE(win_NonePtr, i, MESSAGE_Y, color);
    }
    text_demap_vram();
}

int __exit(zos_err_t err) {
  if(err == ERR_SUCCESS) err = ioctl(DEV_STDOUT, CMD_RESET_SCREEN, NULL);
  exit(err);
  return err;
}

void handle_error(zos_err_t err, char *msg, uint8_t fatal) {
  if(err != ERR_SUCCESS) {
    put_s("failed to ");
    put_s(msg);
    put_s(", ($");
    put_hex8(err);
    put_s(")\n");
    if(fatal) __exit(err);
  }
}

void message(const char* str) {
    mem_set(line, 0, SCREEN_COL80_WIDTH);
    line_append(0, str);
    message_render();
}

void message_s(const char* prefix, const char* value, const char* suffix) {
    uint8_t offset;

    mem_set(line, 0, SCREEN_COL80_WIDTH);
    offset = line_append(0, prefix);
    offset = line_append(offset, value);
    line_append(offset, suffix);
    message_render();
}

void message_sd(const char* prefix, const char* value, const char* suffix, uint16_t number) {
    char number_str[6];
    uint8_t offset;

    itoa(number, number_str, 10, 'A');
    mem_set(line, 0, SCREEN_COL80_WIDTH);
    offset = line_append(0, prefix);
    offset = line_append(offset, value);
    offset = line_append(offset, suffix);
    line_append(offset, number_str);
    message_render();
}

uint16_t input(const char* prefix, char* buffer, uint16_t len) {
    uint16_t result = 0;

    message(prefix);
    SET_XY(8, MESSAGE_Y);
    SET_COLORS(FG_MESSAGE, BG_MESSAGE);
    SET_CURSOR_BLINK(DEFAULT_CURSOR_BLINK);
    zos_err_t err = kb_mode_default();
    if(err != ERR_SUCCESS) {
        error(err, "kb_mode_default");
        goto cleanup;
    }
    uint16_t size = str_len(buffer);
    err = write(DEV_STDIN, buffer, &size);
    if(err != ERR_SUCCESS) {
        error(err, "write stdin");
        goto cleanup;
    }
    if(len == 0) {
        error(ERR_INVALID_PARAMETER, "input length");
        goto cleanup;
    }
    size = len - 1;
    err = read(DEV_STDIN, buffer, &size);
    if(err != ERR_SUCCESS) {
        error(err, "read stdin");
        goto cleanup;
    }

    while(result < size && buffer[result] != '\n' && buffer[result] != 0) {
        result++;
    }
    buffer[result] = 0;

cleanup:
    SET_CURSOR_BLINK(0);
    kb_mode_non_block_raw();

    return result;
}

static uint8_t error_prefix(zos_err_t err) {
    uint8_t offset;
    char hex[3];

    mem_set(line, 0, SCREEN_COL80_WIDTH);
    offset = line_append(0, "ERROR: ");
    if(err < ERROR_STRINGS_LEN) {
        offset = line_append(offset, ERROR_STRINGS[err]);
    } else {
        u8tohex(err, hex, 'A');
        hex[2] = CH_NULL;
        offset = line_append(offset, hex);
    }
    return line_append(offset, " ");
}

static void error_render(uint8_t prefix_len) {
    uint8_t color = COLOR(FG_ERROR, BG_MESSAGE);
    uint8_t i = 0;

    text_map_vram();
    for(i = 0; i < prefix_len; i++) {
        TEXT_WRITE(win_NonePtr, i, MESSAGE_Y, line[i]);
        COLOR_WRITE(win_NonePtr, i, MESSAGE_Y, color);
    }
    text_demap_vram();

    color = COLOR(FG_MESSAGE, BG_MESSAGE);
    text_map_vram();
    for(; i < SCREEN_COL80_WIDTH; i++) {
        TEXT_WRITE(win_NonePtr, i, MESSAGE_Y, line[i]);
        COLOR_WRITE(win_NonePtr, i, MESSAGE_Y, color);
    }
    text_demap_vram();
}

void error(zos_err_t err, const char* str) {
    uint8_t offset = error_prefix(err);
    line_append(offset, str);
    error_render(offset);
}

void error_s(zos_err_t err, const char* prefix, const char* value) {
    uint8_t prefix_len = error_prefix(err);
    uint8_t offset = line_append(prefix_len, prefix);
    line_append(offset, value);
    error_render(prefix_len);
}
