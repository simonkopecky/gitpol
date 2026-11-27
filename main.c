#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>

#define LOCAL_SHARE_DIR "/.local/share/gitpol/"
#define GIT_LIST_FILE "gitlist"
#define GIT_LIST_SEPARATOR '\0'

bool dir_exists(char *path) {
	if (path == NULL) return false;

	struct stat s;
	return stat(path, &s) == 0 && S_ISDIR(s.st_mode);
}

char *get_home_path() {
	return getpwuid(getuid())->pw_dir;
}

bool check_git() {
	return true;
}

bool add_git(char **paths, size_t len) {

}

bool remove_git(char **paths, size_t len) {
}

bool list_git() {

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

	if (strcmp(argv[1], "list") == 0) {
		if (argc > 2) {
			printf("Too many arguments: list takes zero arguments");
			return false;
		}

		return list_git();
	}

	printf("Usage: gitpol [check|add|rm|list] [PATH]\n");

	return false;
}

int main(int argc, char **argv) {
	if (!handle_args(argc, argv)) return 1;

	return 0;
}
