#include <stdio.h>
#include <string.h>

bool checkGit() {

}

bool addGit(char **paths) {

}

bool removeGit(char **paths) {

}

bool handleArgs(int argc, char **argv) {
	if (argc <= 1 || strcmp(argv[1], "check") == 0) {
		return checkGit();
	}

	if (argc <= 2) {
		printf("Usage: gitpol add PATH\n");
		return false;
	}
	
	if (strcmp(argv[1], "add") == 0) {
		return addGit(argv + 2);
	}

	if (strcmp(argv[1], "rm") == 0) {
		return removeGit(argv + 2);
	}

	return false;
}

int main(int argc, char **argv) {
	if (!handleArgs(argc, argv)) return 1;

	return 0;
}
