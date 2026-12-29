// potoo-reader <file> [folder]: prints what a file is and writes its pictures into the folder.
#include <cstdio>
#include <vector>

#include "potoo_engine.h"

int main(int argc, char **argv) {
	if (argc < 2 || argc > 3) {
		fprintf(stderr, "potoo-reader <file> [folder for its pictures]\n");
		return 2;
	}
	std::vector<char> text(64 * 1024);
	if (potoo_engine_read(argv[1], argc > 2 ? argv[2] : nullptr, text.data(), (int32_t)text.size()) >= (int32_t)text.size()) {
		return 1;
	}
	puts(text.data());
	return 0;
}
