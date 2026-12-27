#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include "tokenizer.h"
#include "parser.h"
#include "string.h"
#include "types.h"
#include "main.h"

void throwError(const int state, const char* s, ...) {
	if (!state) return;
	printf("\n[Qune ERROR]: ");
	va_list args;
	va_start(args, s);
	vprintf(s, args);
	va_end(args);
	putchar(10);
	exit(1);
}

uint8 flags = 0;
void getArg(char** out, const char* arg, const int argc, char** argv, char* def) {
	for (int i = 1; i < argc; i++) if (argv[i][0] == '-' && strIs(argv[i] + 1, arg) && i < argc - 1) {
		*out = argv[i + 1];
		if (flag(rdev)) printf("getArg: '-%s': '%s'\n", arg, argv[i + 1]);
		return;
	}
	*out = def;
}
void getFlag(const char* arg, const uint8 b, const int argc, char** argv) {
	for (int i = 1; i < argc; i++) if (argv[i][0] == '-' && strIs(argv[i] + 1, arg)) {
		flags |= b;
		if (flag(rdev)) printf("getFlag: '-%s'\n", arg);
		return;
	}
}
int main(int argc, char **argv) {
	getFlag("rdev", QUF_rdev, argc, argv);
	getFlag("dev", QUF_ndev, argc, argv);
	getFlag("drllf", QUF_drllf, argc, argv);
	getFlag("drllfwc", QUF_drllfwc, argc, argv);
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
	throwError(!inf, "Cannot open file!");
	if (flag(dev)) printf("Flags: %08b\n\nTokenized file:\n", flags);
	fseek(inf, 0, SEEK_END);
	const uint64 ins = ftell(inf);
	fseek(inf, 0, SEEK_SET);
	char* in = malloc(ins + 1);
	const uint64 rb = fread(in, 1, ins, inf);
	in[ins] = '\0';
	fclose(inf);
	if (initTokenizer()) {
		free(in);
		return 1;
	}
	uint64 tc = 0;
	token* t = tokenize(in, rb, &tc);
	if (makeAST(t, tc)) {
		free(in);
		free(t);
		return 1;
	}
	free(in);
	return 0;
}
