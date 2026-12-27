#ifndef PARSER_H
#define PARSER_H

#include "tokenizer.h"
#include "types.h"

typedef enum {
	QN_NAME = 0,
	QN_TYPE,
	QN_VALUE,
	QN_ARG,

	QN_ADD,
	QN_SUB,
	QN_MUL,
	QN_DIV,

	QN_USE,
	QN_VAR,
	QN_FUNC,
	QN_CALL
} nodeType;
typedef struct {
	nodeType type;
	uint32 depth;
	const char* value;
	uint64 len;
} node;

state makeAST(const token* t, const uint64 tc);

#endif
