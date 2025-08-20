#include <stdlib.h>

typedef struct {
	char* buffer;
	size_t len;
	int __token;
} StringView;

typedef struct {
	char* buffer;
	size_t len;
	int __token;
} String;

int str_read_file(const char* file_path, String* str);
int sv_trim(StringView* sv);
StringView __delimiter(char* buffer, size_t len, int* __token, char delimiter);
StringView __get_token(char* buffer, size_t len, int* __token);

void str_free(String* str);

#define str_delimiter(sv, delim) __delimiter((sv)->buffer, (sv)->len, &((sv)->__token), delim)
#define str_get_token(sv) __get_token((sv)->buffer, (sv)->len, &((sv)->__token))

#define str_delim_foreach(sv, str, delim) (str)->__token = -1; \
	for (StringView sv = str_delimiter(str, delim); sv.buffer != NULL; sv = str_delimiter(str, delim))
#define str_foreach(sv, str) (str)->__token = 0; \
	for (StringView sv = str_get_token(str); sv.buffer != NULL; sv = str_get_token(str))

#define STR_FMT "%.*s"
#define STR_UNPACK(str) (int)(str)->len, (str)->buffer


