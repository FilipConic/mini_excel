#include "string_view.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

const StringView sv_empty = { 0 };
const String str_empty = { 0 };

int str_read_file(const char* file_path, String* str) {
	FILE* file = NULL;

	file = fopen(file_path, "rb");
	if (!file) {
		goto error;
	}

	fseek(file, 0, SEEK_END);
	str->len = ftell(file);

	str->buffer = malloc(str->len * sizeof(char));
	if (!str->buffer) {
		goto error;
	}
	fseek(file, 0, SEEK_SET);
	size_t n = fread(str->buffer, sizeof(char), str->len, file);
	if (n != str->len) {
		goto error;
	}

	fclose(file);
	str->__token = -1;
	return 0;
error:
	if (file) {
		fclose(file);
	}
	if (str->buffer) {
		free(str->buffer);
		str->buffer = NULL;
		str->len = 0;
	}
	return -1;
}
StringView __delimiter(char* buffer, size_t len, int* __token, char delimiter) {
	if (!buffer) {
		return sv_empty;
	}
	++(*__token);
	if (*__token >= (int)len) {
		return sv_empty;
	}

	StringView ret = { .buffer = buffer + *__token, .len = 0, };
	for (; *__token < (int)len; ++(*__token)) {
		if (buffer[*__token] == delimiter) {
			break;
		}
		++ret.len;
	}

	return ret;
}
StringView __get_token(char* buffer, size_t len, int* __token) {
	if (!buffer) {
		return sv_empty;
	}
	if (*__token >= (int)len) {
		return sv_empty;
	}
	StringView ret = { .buffer = (buffer + *__token), .len = 0, };
	char is_blank = (isblank(ret.buffer[0]) ? 1 : 0);
	for (; *__token < (int)len; ++(*__token)) {
		if (is_blank && isblank(ret.buffer[0])) {
			ret.buffer += 1;
			continue;
		} else {
			is_blank = 0;
		}
		if (!isalnum(ret.buffer[ret.len]) && ret.buffer[ret.len] != '_') {
			if (!ret.len) {
				++ret.len;
				++(*__token);
			}
			return ret;
		}
		++ret.len;
	}
	if (is_blank) {
		return sv_empty;
	}

	return ret;
}
int sv_trim(StringView* sv) {
	if (!sv->buffer || !sv->len) {
		return -1;
	}

	for (size_t i = 0; sv->len; ++i) {
		if (isblank(sv->buffer[0])) {
			++sv->buffer;
			--sv->len;
		} else {
			break;
		}
	}
	for (size_t i = sv->len - 1; sv->len; --i) {
		if (isblank(sv->buffer[i])) {
			--sv->len;
		} else {
			break;
		}
	}
	
	return 0;
}

void str_free(String* str) {
	if (!str->buffer) {
		free(str->buffer);
	}
	memset(str, 0, sizeof(String));
}
