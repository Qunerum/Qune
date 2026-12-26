#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "types.h"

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
typedef struct {
	tokenType type;
	const char* start;
	uint64 len;
} token;

state initTokenizer();
void endTokenizer();
token* tokenize(char* in, const uint64 rb, uint64* tc);

#endif
