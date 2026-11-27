#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>

#define LOCAL_SHARE_DIR "/.local/share/gitpol/"
#define GIT_LIST_FILE_NAME "gitlist"
#define GIT_LIST_FILE_PATH LOCAL_SHARE_DIR GIT_LIST_FILE_NAME
#define GIT_LIST_SEPARATOR '\0'

bool dir_exists(char *path) {
	if (path == NULL) return false;

	struct stat s;
	return stat(path, &s) == 0 && S_ISDIR(s.st_mode);
}

char *get_home_path() {
	return getpwuid(getuid())->pw_dir;
}

char *append_to_home_path(char *path) {
	char *home_path = get_home_path();

	if (home_path == NULL) return NULL;

	char *result = malloc(strlen(path) + strlen(home_path) + 1);

	strcpy(result, home_path);
	strcat(result, path);

	return result;

}

char *get_gitpol_path() {
	return append_to_home_path(LOCAL_SHARE_DIR);
}

char *get_gitlist_path() {
	return append_to_home_path(GIT_LIST_FILE_PATH);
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
