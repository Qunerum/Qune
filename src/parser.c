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

	case QN_ADD:        return "ADD";
	case QN_SUB:        return "SUB";
	case QN_MUL:        return "MUL";
	case QN_DIV:        return "DIV";

	case QN_USE:        return "USE";
	case QN_VAR:        return "VAR";
	case QN_FUNC:       return "FUNC";
	}                   return "UNKOWN";
}
static uint64 t = 0;
static uint32 d = 0;
static node* ast = 0;
static void addNode(const nodeType t, const token* v, const uint8 pd) {
	if (!v) return;
	putchar('|');
	for (uint32 i = 0; i < d; i++) printf(pd ? "   |" : "---|");
	for (uint8 i = 0; i < pd; i++) printf(pd ? "    " : "----");
	if (flag(dev)) printf("%s %s: '", !pd ? "-" : "\\-", getNodeType(t));
	for (uint64 i = 0; i < v->len; i++) putchar(v->start[i]);
	printf("'\n");
}
static uint64 tcn = 0;
static const token* expectTkn(const token* tkns, const tokenType e, const char* a, const char* b) {
	t++;
	const state sa = !a[1], sb = !b[1];
	const char *za = sa ? "'" : "", *zb = sb ? "'" : "";
	throwError(tkns[t].type != e, "Expected %s%s%s after %s%s%s", za, a, za, zb, b, zb);
	return &tkns[t];
}
static state isTkn(const token* tkns, const tokenType e, const token** tv) {
	t++;
	const state i = tkns[t].type == e;
	if (!i) t--;
	if (tv) *tv = &tkns[t];
	return i;
}
state makeAST(const token* tv, const uint64 tc) {
	ast = malloc(QUN_JUMP * sizeof(node));
	if (!ast) return true;
	tcn = tc;
	printf("\nParser Tree:\n");
	while (t < tc) {
		switch (tv[t].type) {
			case QT_NAME: {
				const token* target = &tv[t];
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
					if (!isTkn(tv, QT_NUMBER, &v) && !isTkn(tv, QT_NAME, &v)) {
						throwError(1, "Expected number or name after '-='");
					}
					expectTkn(tv, QT_SEMI, ";", "value");
					addNode(QN_SUB, target, 0);
					addNode(QN_VALUE, v, 1);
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
				expectTkn(tv, QT_INFO_OPEN, "(", "func type");
				// obsługa argumentów
				expectTkn(tv, QT_INFO_CLOSE, ")", "func args");
				expectTkn(tv, QT_BOX_OPEN, "{", ")");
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
			case QT_BOX_CLOSE: break;

			case QT_EOF: break;
		}
		t++;
	}
	free(ast);
	return false;
}
