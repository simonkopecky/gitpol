#include <stdio.h>
#include <string.h>

bool check_git() {

}

bool add_git(char **paths, size_t len) {

}

bool remove_git(char **paths, size_t len) {

}

bool handle_args(int argc, char **argv) {
	if (argc <= 1 || strcmp(argv[1], "check") == 0) {
		return check_git();
	}

	
	if (strcmp(argv[1], "add") == 0) {
		if (argc <= 2) {
			printf("Too few arguments: add requires at least one path\n");
			return false;
		}

		return add_git(argv + 2, argc - 2);
	}

	if (strcmp(argv[1], "rm") == 0) {
		if (argc <= 2) {
			printf("Too few arguments: rm requires at least one path\n");
			return false;
		}

		return remove_git(argv + 2, argc - 2);
	}

	printf("Usage: gitpol [check|add|rm] [PATH]\n");

	return false;
}

int main(int argc, char **argv) {
	if (!handle_args(argc, argv)) return 1;

	return 0;
}
