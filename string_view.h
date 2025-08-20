#include <stdlib.h>

typedef struct {
	char* buffer;
	size_t len;
	size_t __token;
} StringView;

typedef struct {
	char* buffer;
	size_t len;
	size_t __token;
} String;

int str_read_file(const char* file_path, String* str);
int sv_trim(StringView* sv);
StringView __delimiter(char* buffer, size_t len, size_t* __token, char delimiter);

void str_free(String* str);

#define sv_delimiter(sv, delim) __delimiter((sv)->buffer, (sv)->len, &((sv)->__token), delim)

#define str_delim_foreach(sv, str, delim) (str)->__token = -1; \
	for (StringView sv = sv_delimiter(str, delim); sv.buffer != NULL; sv = sv_delimiter(str, delim))

#define STR_FMT "%.*s"
#define STR_UNPACK(str) (int)(str)->len, (str)->buffer


