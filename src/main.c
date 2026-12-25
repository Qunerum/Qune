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

	QT_STRING,
	QT_NUMBER,

	QT_PERCENT,   // %
	QT_INFO_OPEN, // (
	QT_INFO_CLOSE,// )
	QT_STAR,      // *
	QT_PLUS,      // +
	QT_MINUS,     // -
	QT_DOT,       // .
	QT_SLASH,     // /
	QT_COLON,     // :
	QT_SEMI,      // ;
	QT_EQUALS,    // =
	QT_BOX_OPEN,  // {
	QT_BOX_CLOSE, // }

	QT_EOF
} tokenType;
const char* getTokenType(const tokenType t) { switch (t) {
	case QT_NAME:       return "NAME";
	case QT_USE:        return "USE";
	case QT_VAR:        return "VAR";
	case QT_FUNC:       return "FUNC";

	case QT_STRING:     return "STRING";
	case QT_NUMBER:     return "NUMBER";

	case QT_PERCENT:    return "PERCENT";
	case QT_INFO_OPEN:  return "INFO_OPEN";
	case QT_INFO_CLOSE: return "INFO_CLOSE";
	case QT_STAR:       return "STAR";
	case QT_PLUS:       return "PLUS";
	case QT_MINUS:      return "MINUS";
	case QT_DOT:        return "DOT";
	case QT_SLASH:      return "SLASH";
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

uint8 tf = 0, flags = 0;
token* tokens = 0;
uint64 t = 0;

#define QUF_RDEV    0b00000001
#define QUF_NDEV    0b00000010
#define QUF_DEV (QUF_RDEV | QUF_NDEV)
#define QUF_DRLLF   0b00000100
#define QUF_DRLLFWC 0b00001000

#define KiB(v) (v * 1024)

void throwError(const int state, const uint code, const char* s) {
	if (!state || !code) return;
	printf("\n[Qune]{ERROR}: %s\n", s);
	exit(code);
}
uint8 strSW(const char *a, uint64 len, const char *b) {
	if (!a || !b) return 0;
	for (uint64 i = 0; i < len; i++) if (b[i] == '\0' || a[i] != b[i]) return 0;
	return b[len] == '\0';
}
#define ST(s, qt) if (strSW(tokens[t].start, tokens[t].len, s)) tokens[t].type = qt;
uint8 isNum(const char* s, const uint64 l) {
	uint8 hd = 0;
	for (uint64 i = 0; i < l; i++) {
		if (s[i] == '.') {
			if (hd) return 0;
			hd = 1;
			continue;
		}
		if ('0' > s[i] || s[i] > '9') return 0;
	}
	return 1;
}
void _charToken(token* tkn, const char* s, const char c, const tokenType t) {
	if (tf || s[0] != c || !tkn) return;
	tkn->type = t;
	tkn->start = s;
	tkn->len = 1;
	tf = 1;
}
#define charToken(ic, it) _charToken(&tokens[t], in + s, ic, it);

void addTkn() {
	if (flags & QUF_DEV) printf("%s%s", getTokenType(tokens[t].type), tokens[t].type == QT_EOF ? "" : ", ");
	t++;
}
uint8 strIs(const char *a, const char *b) {
	if (!a || !b) return 0;
	while (*a && *b) {
		if (*a != *b) return 0;
		a++;
		b++;
	}
	return *a == *b;
}
void getArg(char** out, const char* arg, const int argc, char** argv, char* def) {
	for (int i = 1; i < argc; i++) if (argv[i][0] == '-' && strIs(argv[i] + 1, arg) && i < argc - 1) {
		*out = argv[i + 1];
		if (flags & QUF_RDEV) printf("getArg: '-%s': '%s'\n", arg, argv[i + 1]);
		return;
	}
	*out = def;
}
void getFlag(const char* arg, const uint8 b, const int argc, char** argv) {
	for (int i = 1; i < argc; i++) if (argv[i][0] == '-' && strIs(argv[i] + 1, arg)) {
		flags |= b;
		if (flags & QUF_RDEV) printf("getFlag: '-%s'\n", arg);
	}
}
int main(int argc, char **argv) {
	getFlag("rdev", QUF_RDEV, argc, argv);
	getFlag("dev", QUF_NDEV, argc, argv);
	getFlag("drllf", QUF_DRLLF, argc, argv);
	getFlag("drllfwc", QUF_DRLLFWC, argc, argv);
	char *inFile, *outFile;
	getArg(&inFile, "i", argc, argv, "program.qu");
	getArg(&outFile, "o", argc, argv,
		#if defined(_WIN32) || defined(_WIN64)
			"program.exe"
		#else
			"program"
		#endif
	);

	FILE* inf = fopen(inFile, "rb");
	throwError(!inf, 1, "Cannot open file!");
	if (flags & QUF_DEV) printf("Flags: %08b\n\nTokens:\n", flags);
	fseek(inf, 0, SEEK_END);
	const uint64 ins = ftell(inf);
	fseek(inf, 0, SEEK_SET);
	char* in = malloc(ins + 1);
	const uint64 rb = fread(in, 1, ins, inf);
	in[ins] = '\0';
	fclose(inf);
	tokens = malloc(128 * sizeof(token));
	if (!tokens) {
		free(in);
		return 1;
	}
	uint64 s = 0, l = 1, ql = 0;
	uint8 tm = 0, iq = 0;
	if (flags & QUF_DEV) printf("%03lu. ", l++);
	while (s < rb) {
		const char c = in[s];
		tf = 0;
		if (c <= ' ') {
			s++;
			if (flags & QUF_DEV && c == '\n') printf("\n%03lu. ", l++);
			continue;
		}
		if (c == '"') {
			iq = !iq;
			if (!iq) {
				tokens[t].type = QT_STRING;
				tokens[t].len = ql;
				addTkn();
			} else tokens[t].start = in + s;
			s++;
			continue;
		}
		if (iq) {
			s++;
			continue;
		}
		if (!iq && tm && ((c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~'))) {
			tokens[t].type = QT_NAME;
			if (isNum(tokens[t].start, tokens[t].len)) tokens[t].type = QT_NUMBER;
			else ST("use", QT_USE)
			else ST("var", QT_VAR)
			else ST("func", QT_FUNC)
			tm = 0;
			addTkn();
		}
		charToken('%', QT_PERCENT)
		charToken('(', QT_INFO_OPEN)
		charToken(')', QT_INFO_CLOSE)
		charToken('*', QT_STAR)
		charToken('+', QT_PLUS)
		charToken('-', QT_MINUS)
		charToken('.', QT_DOT)
		charToken('/', QT_SLASH)
		charToken(':', QT_COLON)
		charToken(';', QT_SEMI)
		charToken('=', QT_EQUALS)
		charToken('{', QT_BOX_OPEN)
		charToken('}', QT_BOX_CLOSE)
		if (tf) {
			addTkn();
			s++;
			continue;
		}
		if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || ('0' <= c && c <= '9')) {
			if (!tm) {
				tokens[t].start = in + s;
				tokens[t].len = 0;
				tm = 1;
			}
			tokens[t].len++;
		}
		s++;
	}
	tokens[t].type = QT_EOF;
	tokens[t].start = 0;
	tokens[t].len = 0;
	addTkn();
	if (flags & QUF_DEV) putchar(10);
	free(tokens);
	free(in);
	return 0;
}
