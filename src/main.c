#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef unsigned int uint; typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32; typedef uint64_t uint64;
typedef size_t size; typedef int8_t int8; typedef int16_t int16; typedef int32_t int32; typedef int64_t int64;
typedef enum {
	QT_USE = 0,
	QT_VAR,
	QT_FUNC,
	QT_NAME,

	QT_COLON, // :
	QT_INFO_OPEN, // (
	QT_INFO_CLOSE, // )
	QT_BOX_OPEN, // {
	QT_BOX_CLOSE, // }

	QT_EOF
} tokenType;
typedef struct {
	tokenType type;
	const char* start;
	uint len;
} token;
#define KiB(v) (v * 1024)

void throwError(const int state, const uint code) {
	if (!state || !code) return;
	printf("\n[Qune]{ERROR}: \n");
	exit(code);
}
uint8 strSW(const char* a, const char* b) {
	if (!a || !b) return 0;
	while (*a && *b) {
		if (*a != *b) return 0;
		a++;
		b++;
	}
	return 1;
}
int main(int argc, char **argv) {
	(void)argc; (void)argv;
	FILE* inf = fopen("program.qu", "rb");
	throwError(!inf, 1);
	fseek(inf, 0, SEEK_END);
	const uint64 ins = ftell(inf);
	fseek(inf, 0, SEEK_SET);
	char* in = malloc(ins);
	const uint64 rb = fread(in, 1, ins, inf);
	fclose(inf);
	token* tokens = malloc(128 * sizeof(token));
	uint64 t = 0, s = 0;
	uint8 tm = 0;
	while (s < rb) {
		const char c = in[s];
		putchar('\'');
		if (c < 32) printf("%i", (int8)c); else putchar(c);
		printf("':\n");
		if (c <= ' ') {
			tm = 0;
			//
		} else if ((c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~')) {
			tm = 0;
			//
		} else if (c >= '0' && c <= '9') {
			//
		} else if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
			if (!tm) {
				tokens[t].start = in + s;
				tm = 1;
			}
		}
		tokens[t].len++;
		s++;
	}
	free(tokens);
	free(in);
	return 0;
}
