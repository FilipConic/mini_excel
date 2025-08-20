#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "string_view.h"

#define UNREACHABLE() assert(0 && "unreachable")
#define TODO(str) assert(0 && str)
#define EPSILON 1e-10

typedef struct {
	int x, y;
} Vec2;

typedef struct Expression {
	union {
		int64_t n;
		double x;
		struct {
			Vec2 start;
			Vec2 end;
		} from_to;
		struct {
			void* values;
			int len;
			enum {
				FUNC_IF,
				FUNC_SUM,
				FUNC_POW,
				FUNC_SQRT,
				FUNC_AVG,
			} type;
		} func;
		struct {
			struct Expression *left, *right;
		} node;
	} as;
	enum {
		EXP_INT,
		EXP_DOUBLE,
		EXP_PLUS,
		EXP_MINUS,
		EXP_MULT,
		EXP_DIV,
		EXP_FROM_TO,
		EXP_FUNC,
	} type;
} Expression;

typedef struct {
	Vec2 pos;
	union {
		int64_t n;
		double x;
		String str;
		Expression exp;
	} as;
	enum {
		CELL_ERROR,
		CELL_EMPTY,
		CELL_INT,
		CELL_DOUBLE,
		CELL_STRING,
		CELL_EXP,
	} type;
} Cell;

typedef struct {
	Cell* cells;
	size_t width;
	size_t height;
	String str;
} Table;
const Table table_empty = { 0 };

void table_set_size(Table* table) {
	size_t j = 0;
	str_delim_foreach(line, &table->str, '\n') {
		size_t i = 0;
		str_delim_foreach(cell, &line, ',') {
			++i;
		}
		if (table->width < i) {
			table->width = i;
		}
		++j;
	}
	table->height = j;
	table->cells = malloc(sizeof(Cell) * table->width * table->height);
}
#define table_get(table, x, y) ((table)->cells[x + y * (table)->width])
int parse_cell_int(Cell* cell) {
	if (cell->type != CELL_STRING) {
		return -1;
	} 
	String* str = &cell->as.str;
	char is_neg = 0;
	if (str->buffer[0] == '-') {
		is_neg = 1;
	}
	int64_t res = 0;
	for (size_t i = (is_neg ? 1 : 0); i < str->len; ++i) {
		if (!isdigit(str->buffer[i])) {
			return -1;
		}
		if (i > (is_neg ? 1 : 0) && !res)  {
			return -1;
		}
		res = res * 10ULL + (int64_t)(str->buffer[i] - '0');
	}
	cell->type = CELL_INT;
	cell->as.n = (is_neg ? -1 : 1) * res;
	return 0;
}
int parse_cell_double(Cell* cell) {
	if (cell->type != CELL_STRING) {
		return -1;
	}
	double res = 0;
	String* str = &cell->as.str;

	char is_neg = 0;
	size_t curr = 0;
	if (str->buffer[0] == '-') {
		is_neg = 1;
		++curr;
	}

	for (; curr < str->len; ++curr) {
		if (!isdigit(str->buffer[curr])) {
			break;
		}
		res = res * 10.0 + (double)(str->buffer[curr] - '0');
	}
	if (str->buffer[curr] == 'e' || str->buffer[curr] == 'E') {
		++curr;
		goto exponential;
	}
	if (str->buffer[curr++] != '.') {
		return -1;
	}

	int comma_count = 0;
	for (; curr < str->len; ++curr) {
		if (!isdigit(str->buffer[curr])) {
			break;
		}
		res = res * 10.0 + (double)(str->buffer[curr] - '0');
		++comma_count;
	}
	if (comma_count == 0) {
		return -1;
	}
	for (int i = 0; i < comma_count; ++i) {
		res /= 10.0;
	}
	if (str->buffer[curr] != 'e' && str->buffer[curr] != 'E') {
		goto skip_exp;
	}
	++curr;

exponential: {
		if (-EPSILON < res && res < EPSILON) {
			return -1;
		}
		int exp_size = 0;
		char exp_neg = 0;
		if (str->buffer[curr] == '-') {
			exp_neg = 1;
			++curr;
		}
		for (; curr < str->len; ++curr) {
			if (!isdigit(str->buffer[curr])) {
				return -1;
			}
			exp_size = exp_size * 10 + (int)(str->buffer[curr] - '0');
		}

		if (!exp_neg) {
			for (; exp_size > 0; --exp_size) {
				res *= 10.0;
			}
		} else {
			for (; exp_size > 0; --exp_size) {
				res /= 10.0;
			}
		}
	}
skip_exp:
	cell->type = CELL_DOUBLE;
	cell->as.x = (is_neg ? -1 : 1) * res;

	return 0;
}
int table_create(const char* file_path, Table* table) {
	if (table->cells || str_read_file(file_path, &table->str) == -1) {
		goto error;
	}
	table_set_size(table);
	int j = 0;
	str_delim_foreach(line, &table->str, '\n') {
		int i = 0;
		str_delim_foreach(cell, &line, ',') {
			sv_trim(&cell);
			Cell new_cell = { .pos = (Vec2){ .x = i, .y = j }, };
			if (cell.len) {
				new_cell.type = CELL_STRING;
				new_cell.as.str.buffer = malloc(sizeof(char) * cell.len);
				strncpy(new_cell.as.str.buffer, cell.buffer, cell.len);
				new_cell.as.str.len = cell.len;
			} else {
				new_cell.type = CELL_EMPTY;
			}
			if (new_cell.type == CELL_EMPTY) {
				goto skip;
			}
			if (!parse_cell_int(&new_cell))  {
				goto skip;
			} 
			if (!parse_cell_double(&new_cell)) {
				goto skip;
			}
			if (new_cell.type == CELL_STRING) {
				printf("String: ");
				str_foreach(sv, &new_cell.as.str) {
					printf("\"" STR_FMT "\" ", STR_UNPACK(&sv));
				}
				printf("\n");
			}
		skip:
			table_get(table, i, j) = new_cell;
			++i;
		}
		++j;
	}
	return 0;
error:
	if (table->cells) {
		free(table->cells);
		table->cells = NULL;
	}
	return -1;
}

void cell_print(Cell* cell) {
	switch (cell->type) {
	case CELL_EMPTY:
		printf(" ");
		break;
	case CELL_INT:
		printf("%ld", cell->as.n);
		break;
	case CELL_DOUBLE:
		printf("%lf", cell->as.x);
		break;
	case CELL_EXP: {
			Expression* exp = &cell->as.exp;
			switch (exp->type) {
			default:
				TODO("Implement the rest for expression printing");
			};
		} break;
	case CELL_STRING:
		printf(STR_FMT, STR_UNPACK(&cell->as.str));
		break;
	case CELL_ERROR:
		UNREACHABLE();
	}
}
void table_print(Table* table) {
	for (size_t j = 0; j < table->height; ++j) {
		for (size_t i = 0; i < table->width; ++i) {
			printf("|");
			cell_print(&table_get(table, i, j));
		}
		printf("|\n");
	}
}
void expression_free(Expression* exp) {
	switch (exp->type) {
		default: TODO("implement the rest of cell expression freeing!");
	}
}
void cell_free(Cell* cell) {
	switch (cell->type) {
	case CELL_STRING:
		free(cell->as.str.buffer);
		break;
	case CELL_EXP:
		expression_free(&cell->as.exp);
		break;
	case CELL_INT:
	case CELL_DOUBLE:
	case CELL_EMPTY:
		break;
	case CELL_ERROR:
		UNREACHABLE();
	}
}
void table_free(Table* table) {
	if (table->cells) {
		for (size_t j = 0; j < table->height; ++j) {
			for (size_t i = 0; i < table->width; ++i) {
				cell_free(&table_get(table, i, j));
			}
		}
		free(table->cells);
	}
	str_free(&table->str);
	memset(table, 0, sizeof(Table));
}

int main(int argc, char** argv) {
	if (argc != 2) {
		fprintf(stderr, "ERROR: you need to provide a <input.csv> file to parse!\n");
		return 1;
	}

	Table table = { 0 };
	if (table_create(argv[1], &table) == -1) {
		fprintf(stderr, "ERROR: couldn't read the provided file [%s]\n", argv[1]);
		return 1;
	}
	table_print(&table);
	
	table_free(&table);

	printf("sizeof(Cell): %zu\n", sizeof(Cell));
	printf("sizeof(Expression): %zu\n", sizeof(Expression));
	return 0;
}
