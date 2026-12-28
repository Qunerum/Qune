#include <stdlib.h>
#include <stdio.h>
#include "tokenizer.h"
#include "string.h"
#include "types.h"
#include "main.h"

#define QUT_JUMP 32

static const char* getTokenType(const tokenType t) { switch (t) {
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

static token* tokens = 0;
static state tknFound = false;
static uint32 t = 0, m = 0;
static uint64 line = 0;

state initTokenizer() {
	tokens = malloc(QUT_JUMP * sizeof(token));
	m = QUT_JUMP;
	return !tokens;
}
void endTokenizer() {
	free(tokens);
}

#define ST(s, qt) if (strStartWith(tokens[t].start, s)) tokens[t].type = qt;
static void _charToken(token* tkn, const char* s, const char c, const tokenType t) {
	if (tknFound || s[0] != c || !tkn) return;
	tkn->type = t;
	tkn->start = s;
	tkn->len = 1;
	tknFound = 1;
}
#define charToken(ic, it) _charToken(&tokens[t], in + s, ic, it);
static void addTkn() {
	tokens[t].line = line;
	if (flag(dev)) printf("%s%s", getTokenType(tokens[t].type), tokens[t].type == QT_EOF ? "" : ", ");
	t++;
	if (t >= m) {
		const uint32 om = m;
		token* nt = realloc(tokens, (m + QUT_JUMP) * sizeof(token));
		throwError(!nt, "Failed to reallocate token buffer (requested %llu bytes)", (unsigned long long)((m + QUT_JUMP) * sizeof(token)));
		tokens = nt;
		m += QUT_JUMP;
		log(rdev, "Tokenizer - realloc from %u Tkns to %u Tkns", om, m)
	}
}

token* tokenize(char* in, const uint64 rb, uint64* tc) {
	state inQuote = false, tknMaking = false, isSymbol = false;
	uint64 s = 0, quoteLen = 0;
	log(rdev, "Tokenizer step: %u", QUT_JUMP)
	if (flag(dev)) printf("%03llu. ", (unsigned long long)(line++) + 1);
	while (s < rb) {
		const char c = in[s];
		tknFound = 0;
		quoteLen++;
		if (c <= ' ') {
			s++;
			if (flag(dev) && c == '\n') printf("\n%03llu. ", (unsigned long long)(line++) + 1);
			continue;
		}
		if (isSymbol) {
			isSymbol = false;
			s++;
			continue;
		}
		if (c == '\\') {
			isSymbol = true;
			s++;
			continue;
		}
		if (c == '"') {
			inQuote = !inQuote;
			if (!inQuote) {
				tokens[t].type = QT_STRING;
				tokens[t].len = quoteLen - 1;
				addTkn();
			} else {
				tokens[t].start = in + s + 1;
				quoteLen = 0;
			}
			s++;
			continue;
		}
		if (inQuote) {
			s++;
			continue;
		}
		if (!inQuote && tknMaking && ((c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~'))) {
			tokens[t].type = QT_NAME;
			if (isNum(tokens[t].start, tokens[t].len)) tokens[t].type = QT_NUMBER;
			else ST("use", QT_USE)
			else ST("var", QT_VAR)
			else ST("func", QT_FUNC)
			tknMaking = false;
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
		if (tknFound) {
			addTkn();
			s++;
			continue;
		}
		if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || ('0' <= c && c <= '9')) {
			if (!tknMaking) {
				tokens[t].start = in + s;
				tokens[t].len = 0;
				tknMaking = 1;
			}
			tokens[t].len++;
		}
		s++;
	}
	tokens[t].type = QT_EOF;
	tokens[t].start = 0;
	tokens[t].len = 0;
	addTkn();
	if (flag(dev)) putchar(10);
	if (tc) *tc = t;
	return tokens;
}
