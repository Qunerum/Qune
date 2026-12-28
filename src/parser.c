#include <stdlib.h>
#include <stdio.h>
#include "tokenizer.h"
#include "parser.h"
#include "types.h"
#include "main.h"

#define QUN_JUMP 32

static const char* getNodeType(const nodeType t) { switch (t) {
	case QN_NAME:       return "NAME";
	case QN_TYPE:       return "TYPE";
	case QN_VALUE:      return "VALUE";
	case QN_ARG:        return "ARG";

	case QN_ADD:        return "ADD";
	case QN_SUB:        return "SUB";
	case QN_MUL:        return "MUL";
	case QN_DIV:        return "DIV";

	case QN_USE:        return "USE";
	case QN_VAR:        return "VAR";
	case QN_FUNC:       return "FUNC";
	case QN_CALL:       return "CALL";
	}                   return "UNKOWN";
}
static uint64 t = 0;
static uint32 d = 0;
static node* ast = 0;
static void addNode(const nodeType nt, const token* v, const uint8 pd) {
	if (!v) return;
	putchar('|');
	for (uint32 i = 0; i < d; i++) printf(pd ? "   |" : "---|");
	for (uint8 i = 0; i < pd; i++) printf(pd ? "    " : "----");
	if (flag(dev)) printf("%s %s: '", !pd ? "-" : "\\-", getNodeType(nt));
	for (uint64 i = 0; i < v->len; i++) putchar(v->start[i]);
	printf("'\n");
}
static uint64 tc = 0;
static const token* expectTkn(const token* tkns, const tokenType e, const char* a, const char* b) {
	t++;
	if (t >= tc) return NULL;
	const state sa = !a[1], sb = !b[1];
	const char *za = sa ? "'" : "", *zb = sb ? "'" : "";
	throwError(tkns[t].type != e, "Expected %s%s%s after %s%s%s on line %u", za, a, za, zb, b, zb, tkns[t].line);
	return &tkns[t];
}
static state isTkn(const token* tkns, const tokenType e, const token** tv) {
	t++;
	if (t >= tc) return false;
	const state i = tkns[t].type == e;
	if (!i) t--;
	if (tv) *tv = &tkns[t];
	return i;
}
static void checkPairAt(const token* tkns, uint64 open_idx, tokenType open_t, tokenType close_t, char open_ch, char close_ch) {
	if (open_idx >= tc || tkns[open_idx].type != open_t) return;
	const uint64 open_line = tkns[open_idx].line;
	uint64 lt = open_idx + 1;
	int64 depth = 1;
	while (lt < tc && depth > 0) {
		if (tkns[lt].type == open_t) depth++;
		else if (tkns[lt].type == close_t) depth--;
		lt++;
	}
	throwError(depth > 0, "Please close '%c'! The '%c' is on line %llu, but no '%c' was found.", close_ch, open_ch, (unsigned long long)open_line, close_ch);
}
state makeAST(const token* tv, const uint64 mtc) {
	ast = malloc(QUN_JUMP * sizeof(node));
	if (!ast) return true;
	tc = mtc;
	printf("\nParser Tree:\n");
	while (t < tc) {
		switch (tv[t].type) {
			case QT_NAME: {
				const token *target = &tv[t];
				if (isTkn(tv, QT_PLUS, 0)) {
					expectTkn(tv, QT_EQUALS, "=", "+");
					const token* v = 0;
					throwError(!isTkn(tv, QT_NUMBER, &v) && !isTkn(tv, QT_NAME, &v), "Expected number or name after '+='");
					expectTkn(tv, QT_SEMI, ";", "value");
					addNode(QN_ADD, target, 0);
					addNode(QN_VALUE, v, 1);
				} else if (isTkn(tv, QT_MINUS, 0)) {
					expectTkn(tv, QT_EQUALS, "=", "-");
					const token* v = 0;
					throwError(!isTkn(tv, QT_NUMBER, &v) && !isTkn(tv, QT_NAME, &v), "Expected number or name after '-='");
					expectTkn(tv, QT_SEMI, ";", "value");
					addNode(QN_SUB, target, 0);
					addNode(QN_VALUE, v, 1);
				} else if (isTkn(tv, QT_INFO_OPEN, 0)) {
					checkPairAt(tv, t, QT_INFO_OPEN, QT_INFO_CLOSE, '(', ')');
					int64 depth = 1;
					while (t + 1 < tc && depth > 0) {
						t++;
						if (tv[t].type == QT_INFO_OPEN) depth++;
						else if (tv[t].type == QT_INFO_CLOSE) depth--;
					}
					expectTkn(tv, QT_SEMI, ";", ")");
					addNode(QN_CALL, target, 0);
				}
				break; }
			case QT_USE: {
				expectTkn(tv, QT_COLON, ":", "use");
				const token* n = expectTkn(tv, QT_NAME, "lib name", "colon");
				expectTkn(tv, QT_SEMI, ";", "name");
				addNode(QN_USE, n, 0);
				break; }
			case QT_VAR: {
				expectTkn(tv, QT_DOT, ".", "var");
				const token* vn = expectTkn(tv, QT_NAME, "var name", "dot");
				expectTkn(tv, QT_COLON, ":", "var name");
				const token* vt = expectTkn(tv, QT_NAME, "var type", ":");
				expectTkn(tv, QT_EQUALS, "=", "var type");
				const token* vv = expectTkn(tv, QT_NUMBER, "var value", "=");
				expectTkn(tv, QT_SEMI, ";", "var value");
				addNode(QN_VAR, vn, 0);
				addNode(QN_TYPE, vt, 1);
				addNode(QN_VALUE, vv, 1);
				break; }
			case QT_FUNC: {
				expectTkn(tv, QT_DOT, ".", "func");
				const token* vn = expectTkn(tv, QT_NAME, "func name", ".");
				expectTkn(tv, QT_COLON, ":", "func name");
				const token* vt = expectTkn(tv, QT_NAME, "func type", ":");
				const token* open_info = expectTkn(tv, QT_INFO_OPEN, "(", "func type");
				if (open_info) checkPairAt(tv, t, QT_INFO_OPEN, QT_INFO_CLOSE, '(', ')');
				// obsługa argumentów (na razie pusto)
				expectTkn(tv, QT_INFO_CLOSE, ")", "func args");
				const token* open_box = expectTkn(tv, QT_BOX_OPEN, "{", ")");
				if (open_box) checkPairAt(tv, t, QT_BOX_OPEN, QT_BOX_CLOSE, '{', '}');
				addNode(QN_FUNC, vn, 0);
				addNode(QN_TYPE, vt, 1);
				d++;
				break; }

			case QT_STRING: case QT_NUMBER: break;

			case QT_PERCENT: break;
			case QT_INFO_OPEN: break;
			case QT_INFO_CLOSE: break;
			case QT_STAR: break;
			case QT_PLUS: break;
			case QT_MINUS: break;
			case QT_DOT: break;
			case QT_SLASH: break;
			case QT_COLON: break;
			case QT_SEMI: break;
			case QT_EQUALS: break;
			case QT_BOX_OPEN: break;
			case QT_BOX_CLOSE: if (d > 0) d--; break;

			case QT_EOF: break;
		}
		t++;
	}
	free(ast);
	return false;
}
