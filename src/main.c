#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef unsigned int uint; typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32; typedef uint64_t uint64;
typedef size_t size; typedef int8_t int8; typedef int16_t int16; typedef int32_t int32; typedef int64_t int64;
typedef enum {
	QT_NAME = 0,
	QT_USE,
	QT_VAR,
	QT_FUNC,

	QT_INFO_OPEN, // (
	QT_INFO_CLOSE, // )
	QT_PLUS, // +
	QT_MINUS, // -
	QT_DOT, // .
	QT_COLON, // :
	QT_SEMI, // ;
	QT_EQUALS, // =
	QT_BOX_OPEN, // {
	QT_BOX_CLOSE, // }

	QT_EOF
} tokenType;
const char* getTokenType(const tokenType t) { switch (t) {
	case QT_NAME:       return "NAME";
	case QT_USE:        return "USE";
	case QT_VAR:        return "VAR";
	case QT_FUNC:       return "FUNC";

	case QT_INFO_OPEN:  return "INFO_OPEN";
	case QT_INFO_CLOSE: return "INFO_CLOSE";
	case QT_PLUS:        return "PLUS";
	case QT_MINUS:        return "MINUS";
	case QT_DOT:        return "DOT";
	case QT_COLON:      return "COLON";
	case QT_SEMI:       return "SEMI";
	case QT_EQUALS:     return "EQUALS";
	case QT_BOX_OPEN:   return "BOX_OPEN";
	case QT_BOX_CLOSE:  return "BOX_CLOSE";

	case QT_EOF:        return "EOF";
	}                   return "UNKOWN";
}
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
uint8 strSW(const char *a, uint64 len, const char *b) {
	if (!a || !b) return 0;
	for (uint64 i = 0; i < len; i++) if (b[i] == '\0' || a[i] != b[i]) return 0;
	return b[len] == '\0';
}
#define ST(s, qt) if (strSW(tokens[t].start, tokens[t].len, s)) tokens[t].type = qt;

uint8 tf = 0;
void _charToken(token* tkn, const char* s, const char c, const tokenType t) {
	if (tf || s[0] != c || !tkn) return;
	tkn->type = t;
	tkn->start = s;
	tkn->len = 1;
	tf = 1;
}
#define charToken(ic, it) _charToken(&tokens[t], in + s, ic, it);
int main(int argc, char **argv) {
	(void)argc; (void)argv;
	FILE* inf = fopen("program.qu", "rb");
	throwError(!inf, 1);
	fseek(inf, 0, SEEK_END);
	const uint64 ins = ftell(inf);
	fseek(inf, 0, SEEK_SET);
	char* in = malloc(ins + 1);
	const uint64 rb = fread(in, 1, ins, inf);
	in[ins] = '\0';
	fclose(inf);
	token* tokens = malloc(128 * sizeof(token));
	if (!tokens) {
		free(in);
		return 1;
	}
	uint64 t = 0, s = 0;
	uint8 tm = 0;
	while (s < rb) {
		const char c = in[s];
		tf = 0;
		if (c <= ' ') {
			s++;
			continue;
		}
		if (tm && ((c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~'))) {
			tokens[t].type = QT_NAME;
			ST("use", QT_USE)
			else ST("var", QT_VAR)
			else ST("func", QT_FUNC)
			t++;
			tm = 0;
		}
		charToken('(', QT_INFO_OPEN)
		charToken(')', QT_INFO_CLOSE)
		charToken('+', QT_PLUS)
		charToken('-', QT_MINUS)
		charToken('.', QT_DOT)
		charToken(':', QT_COLON)
		charToken(';', QT_SEMI)
		charToken('=', QT_EQUALS)
		charToken('{', QT_BOX_OPEN)
		charToken('}', QT_BOX_CLOSE)
		if (tf) {
			t++;
			s++;
			continue;
		}
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
			if (!tm) {
				tokens[t].start = in + s;
				tokens[t].len = 0;
				tm = 1;
			}
			tokens[t].len++;
		}
		s++;
	}
	for (uint64 i = 1; i <= t; i++) {
		printf("%s", getTokenType(tokens[i - 1].type));
		if (i < t) printf(", ");
		if (!(i % 5)) putchar(10);
	}
	putchar(10);
	free(tokens);
	free(in);
	return 0;
}
