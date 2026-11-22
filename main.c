#include <stdio.h>
#include <string.h>

bool checkGit() {

}

bool addGit(char **paths, size_t len) {

}

bool removeGit(char **paths, size_t len) {

}

bool handleArgs(int argc, char **argv) {
	if (argc <= 1 || strcmp(argv[1], "check") == 0) {
		return checkGit();
	}

	
	if (strcmp(argv[1], "add") == 0) {
		if (argc <= 2) {
			printf("Too few arguments: add requires at least one path\n");
			return false;
		}

		return addGit(argv + 2, argc - 2);
	}

	if (strcmp(argv[1], "rm") == 0) {
		if (argc <= 2) {
			printf("Too few arguments: rm requires at least one path\n");
			return false;
		}

		return removeGit(argv + 2, argc - 2);
	}

	printf("Usage: gitpol [check|add|rm] [PATH]\n");

	return false;
}

int main(int argc, char **argv) {
	if (!handleArgs(argc, argv)) return 1;

	return 0;
}
