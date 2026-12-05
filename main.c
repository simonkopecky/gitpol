#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <pwd.h>
#include <dirent.h>
#include <ctype.h>

#define LOCAL_SHARE_DIR "/.local/share/gitpol/"
#define GIT_LIST_FILE_NAME "gitlist"
#define GIT_LIST_FILE_PATH LOCAL_SHARE_DIR GIT_LIST_FILE_NAME
#define GIT_LIST_SEPARATOR '\0'

#define INIT_CAP 128
#define GIT_HASH_LEN 40

bool is_dir(char *path) {
	if (path == NULL) return false;

	struct stat s;
	return stat(path, &s) == 0 && S_ISDIR(s.st_mode);
}

bool is_file(char *path) {
	if (path == NULL) return false;

	struct stat s;
	return stat(path, &s) == 0 && S_ISREG(s.st_mode);
}

char *get_home_path() {
	return getpwuid(getuid())->pw_dir;
}

char *add_str(char *s1, char *s2) {

	char *result = malloc(strlen(s1) + strlen(s2) + 1);
	if (result == NULL) return NULL;

	strcpy(result, s1);
	strcat(result, s2);

	return result;
}

char *cat_paths(char *p1, char *p2) {
	char *result = NULL;
	size_t l1 = strlen(p1);

	if (p1[l1 - 1] != '/' && p2[0] != '/') {
		result = add_str(p1, "/");
		result = add_str(result, p2);
	}
	else if (p1[l1 - 1] == '/' && p2[0] == '/') {
		result = add_str(p1, p2 + 1);
	}
	else {
		result = add_str(p1, p2);
	}

	return result;
}

char *append_to_home_path(char *path) {
	char *home_path = get_home_path();

	if (home_path == NULL) return NULL;

	char *result = cat_paths(home_path, path);

	return result;
}

char *get_gitpol_path() {
	return append_to_home_path(LOCAL_SHARE_DIR);
}

char *get_gitlist_path() {
	return append_to_home_path(GIT_LIST_FILE_PATH);
}

char *get_git_hash_from_file(char *file_path) {
	FILE *fptr = fopen(file_path, "r");
	if (fptr == NULL) return NULL;

	char *hash = malloc(GIT_HASH_LEN + 1);
	if (hash == NULL) return NULL;
	hash[GIT_HASH_LEN] = '\0';

	int i = 0;
	while (i < GIT_HASH_LEN && (hash[i] = fgetc(fptr)) != EOF) {
		if (!isalpha(hash[i]) && !isdigit(hash[i]) && hash[i] != '\n') {
			free(hash);
			return NULL;
		}

		i++;
	}

	if (i < GIT_HASH_LEN) {
		free(hash);
		return NULL;
	}

	return hash;
}

void compare_remotes(char *repo_path, char *remotes_path, char *branch, char* hash) {
	struct dirent *remotes_de;  
	DIR *remotes_dr = opendir(remotes_path);

	if (remotes_dr == NULL) {
		printf("Coundn't open %s\n", remotes_path);
		return;
	}


	while ((remotes_de = readdir(remotes_dr)) != NULL) {
		if (strcmp(remotes_de->d_name, ".") == 0 || strcmp(remotes_de->d_name, "..") == 0) continue;

		char *dir_path = cat_paths(remotes_path, remotes_de->d_name);
		if (dir_path == NULL || !is_dir(dir_path)) continue;

		struct dirent *de;  
		DIR *dr = opendir(dir_path);

		if (dr == NULL) {
			printf("Coundn't open %s\n", dir_path);
			return;
		}

		bool header_printed = false;

		while ((de = readdir(dr)) != NULL) {
			if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
			char *file_path = cat_paths(dir_path, de->d_name);
			if (file_path == NULL || !is_file(file_path)) continue;

			char *remote_hash = get_git_hash_from_file(file_path);

			if (remote_hash == NULL) continue;

			if (strcmp(hash, remote_hash) != 0) {
				if (!header_printed) {
					printf("\n%s\n", repo_path);
					header_printed = true;
				}

				printf("\tUnpushed changes to %s/%s\n", remotes_de->d_name, de->d_name);
			}
		}
		
	}
}

bool git_repo_status(char *path) {

	bool status = false;
	char *dotgit = add_str(path, "/.git");
	char *heads = NULL;
	char *remotes = NULL;

	if (!is_dir(dotgit)) {
		printf("\nDirectory %s doesn't exist.\n", dotgit);
		goto cleanup;
	}

	heads = add_str(dotgit, "/refs/heads");
	if (heads == NULL) {
		goto cleanup;
	}
	remotes = add_str(dotgit, "/refs/remotes");
	if (remotes == NULL) {
		goto cleanup;
	}

	if (!is_dir(heads)) {
		printf("\n%s\n", path);
		printf("\tCorrupted .git folder");
		goto cleanup;
	}

	if (!is_dir(remotes)) {
		printf("\n%s\n", path);
		printf("\tNo remote found\n");
		goto cleanup;
	}

	struct dirent *de;  
	
	DIR *dr = opendir(heads);

	if (dr == NULL) {
		printf("\nCoundn't open %s\n", heads);
		return false;
	}

	while ((de = readdir(dr)) != NULL) {
		char *file_path = cat_paths(heads, de->d_name);
		if (file_path == NULL || !is_file(file_path)) continue;

		char *hash = get_git_hash_from_file(file_path);

		if (hash == NULL) continue;

		compare_remotes(path, remotes, file_path, hash);
	}

	status = true;

cleanup:
	free(dotgit);
	free(heads);
	free(remotes);

	return status;
}

bool check_git() {
	char *gitlist_path = get_gitlist_path();
	if (gitlist_path == NULL) return NULL;

	FILE *fptr = fopen(gitlist_path, "r");
	if (fptr == NULL) return NULL;

	size_t index = 0;
	size_t cap = INIT_CAP;
	char *path = malloc(cap);

	if (path == NULL) return false;

	char ch;
	while ((ch = fgetc(fptr)) != EOF) {
		if (index >= cap) {
			cap *= 2;
			char *tmp = realloc(path, cap);
			if (tmp == NULL) {
				free(path);
				return false;
			}

			path = tmp;
		}

		path[index] = ch;
		index++;

		if (ch == '\0') {
			git_repo_status(path);
			index = 0;
			continue;
		}
	}

	free(path);

	return true;
}

bool get_path_line_pos(char *path, FILE *fptr, size_t *start, size_t *end) {
	if (path == NULL || fptr == NULL) return false;

	size_t path_index = 0;
	size_t file_index = 0;
	size_t current_start = 0;
	bool start_found = false;

	bool paths_match = true;
	char ch;

	while ((ch = fgetc(fptr)) != EOF) {
		if (!start_found) {
			current_start = file_index; 
			start_found = true;
		}

		if (path[path_index] != ch) {
			paths_match = false;
		}

		if (ch == '\0') {
			if (paths_match) {
				if (start != NULL) *start = current_start;
				if (end != NULL) *end = file_index + 1;
				fseek(fptr, 0, SEEK_SET);
				return true;
			}

			current_start = 0;
			paths_match = true;
			start_found = false;
			path_index = 0;
		}
		else {
			path_index++;
		}

		file_index++;
	}

	fseek(fptr, 0, SEEK_SET);
	return false;
}

#define path_in_file(path, fptr) get_path_line_pos(path, fptr, NULL, NULL)

bool add_git(char **paths, size_t len) {
	char *gitlist_path = get_gitlist_path();

	char *local_share_path = append_to_home_path(LOCAL_SHARE_DIR);

	if (!is_dir(local_share_path)) {
		mkdir(local_share_path, S_IRWXU);
	}

	FILE *fptr = fopen(gitlist_path, "r+");

	if (fptr == NULL) {
		fptr = fopen(gitlist_path, "w");

		if (fptr == NULL) return false;
	}

	size_t *added_paths = malloc(len * sizeof(size_t));
	size_t added_count = 0;

	for (size_t i = 0; i < len; i++) {
		char *abs_path = realpath(paths[i], NULL);

		if (abs_path == NULL) {
			printf("Couldn't resolve path %s.\n", paths[i]);
			continue;
		}

		if (path_in_file(abs_path, fptr)) {
			free(abs_path);
			continue;
		}

		char *dotgit = cat_paths(abs_path, ".git");
		if (!is_dir(dotgit)) {
			printf("%s is not a git repository.\n", abs_path);
			free(dotgit);
			free(abs_path);
			continue;
		}

		fseek(fptr, 0, SEEK_END);

		fprintf(fptr, "%s%c", abs_path, '\0');

		fseek(fptr, 0, SEEK_SET);

		added_paths[added_count] = i;
		added_count++;
	}

	if (added_count != 0) {
		printf("\nAdded git repositories to list:\n");
	}

	for (size_t i = 0; i < added_count; i++) {
		printf("\t%s\n", realpath(paths[added_paths[i]], NULL));
	}

	fclose(fptr);
	return true;
}

size_t get_file_size(FILE* fptr) {
	fseek(fptr, 0, SEEK_END);
	size_t file_size = ftell(fptr);
	rewind(fptr);

	return file_size;
}

bool remove_from_file(char *file_name, size_t start, size_t end) {
	FILE *fptr = fopen(file_name, "r");

	if (fptr == NULL) return false;

	size_t file_size = get_file_size(fptr);

	char *buffer = malloc(file_size);

	if (buffer == NULL) return false;

	if (fread(buffer, sizeof(char), file_size, fptr) != file_size) {
		free(buffer);
		return false;
	}

	FILE *wfptr = fopen(file_name, "w");

	if (wfptr == NULL) {
		free(buffer);
		return false;
	}

	if (fwrite(buffer, sizeof(char), start, wfptr) != start) {
		fwrite(buffer, sizeof(char), file_size, wfptr);
		goto fail;
	}

	if (fwrite(buffer + end, sizeof(char), file_size - end, wfptr) != file_size - end) {
		fwrite(buffer + start, sizeof(char), file_size - start, wfptr);
		goto fail;
	}

	free(buffer);
	fclose(fptr);
	fclose(wfptr);
	return true;

fail:
	fclose(wfptr);
	fclose(fptr);
	free(buffer);
	return false;
}


bool remove_git(char **paths, size_t len) {
	char *gitlist_path = get_gitlist_path();

	for (size_t i = 0; i < len; i++) {
		char *abs_path = realpath(paths[i], NULL);
		if (abs_path == NULL) {
			printf("%s is not a path. Skipping...\n", paths[i]);
			continue;
		}

		size_t start = 0;
		size_t end = 0;

		FILE *fptr = fopen(gitlist_path, "r");
		if (fptr == NULL) return false;

		bool path_found = get_path_line_pos(abs_path, fptr, &start, &end);
		fclose(fptr);
		if (!path_found) {
			continue;
		}

		if(!remove_from_file(gitlist_path, start, end)) {
			return false;
		}

	}

	return true;
}

bool list_git() {
	char *gitlist_path = get_gitlist_path();
	FILE *fptr = fopen(gitlist_path, "r");

	if (fptr == NULL) return false;

	char ch;
	while ((ch = fgetc(fptr)) != EOF) {
		if (ch == '\0') {
			printf("\n");
			continue;
		}

		if (ch != '\n') {
			printf("%c", ch);
		}
	}

	return true;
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
			printf("Too many arguments: list takes zero arguments\n");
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
