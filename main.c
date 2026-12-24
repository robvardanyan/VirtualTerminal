#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct Folder {
    char *name;

    struct Folder *parent;
    struct Folder **children;

    int childCount;
    int capacity;
} Folder;


Folder *createFolder(const char *name, Folder *parent) {
    Folder *folder = malloc(sizeof(Folder));

    if (folder == NULL) {
        return NULL;
    }

    folder->name = malloc(strlen(name) + 1);

    if (folder->name == NULL) {
        free(folder);
        return NULL;
    }

    strcpy(folder->name, name);

    folder->parent = parent;
    folder->children = NULL;
    folder->childCount = 0;
    folder->capacity = 0;

    return folder;
}


int isValidName(const char *name) {
    if (name == NULL || name[0] == '\0') {
        return 0;
    }

    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return 0;
    }

    for (int i = 0; name[i] != '\0'; i++) {
        if (name[i] == '/' || isspace((unsigned char)name[i])) {
            return 0;
        }
    }

    return 1;
}


Folder *findChild(Folder *parent, const char *name) {
    if (parent == NULL || name == NULL) {
        return NULL;
    }

    for (int i = 0; i < parent->childCount; i++) {
        if (strcmp(parent->children[i]->name, name) == 0) {
            return parent->children[i];
        }
    }

    return NULL;
}


int push(Folder *parent, Folder *child) {
    if (parent == NULL || child == NULL || child->name == NULL) {
        return 0;
    }

    if (findChild(parent, child->name) != NULL) {
        return 0;
    }

    if (parent->childCount == parent->capacity) {
        int newCapacity;

        if (parent->capacity == 0) {
            newCapacity = 2;
        } else {
            newCapacity = parent->capacity * 2;
        }

        Folder **temp = realloc(
            parent->children,
            newCapacity * sizeof(Folder *)
        );

        if (temp == NULL) {
            return 0;
        }

        parent->children = temp;
        parent->capacity = newCapacity;
    }

    parent->children[parent->childCount] = child;

    parent->childCount++;
    child->parent = parent;

    return 1;
}


void freeFolder(Folder *folder) {
    if (folder == NULL) {
        return;
    }

    for (int i = 0; i < folder->childCount; i++) {
        freeFolder(folder->children[i]);
    }

    free(folder->children);
    free(folder->name);
    free(folder);
}


void mkdirFolder(Folder *current, const char *name) {
    if (!isValidName(name)) {
        printf("Error: invalid folder name.\n");
        return;
    }

    if (findChild(current, name) != NULL) {
        printf("Error: folder already exists.\n");
        return;
    }

    Folder *newFolder = createFolder(name, current);

    if (newFolder == NULL) {
        printf("Error: cannot create folder.\n");
        return;
    }

    if (!push(current, newFolder)) {
        freeFolder(newFolder);
        printf("Error: cannot add folder.\n");
        return;
    }

    printf("Folder created successfully.\n");
}


void listFolders(Folder *current) {
    if (current->childCount == 0) {
        printf("(empty)\n");
        return;
    }

    for (int i = 0; i < current->childCount; i++) {
        printf("%s\n", current->children[i]->name);
    }
}


void printPath(Folder *folder) {
    if (folder->parent == NULL) {
        printf("/");
        return;
    }

    printPath(folder->parent);

    if (folder->parent->parent != NULL) {
        printf("/");
    }

    printf("%s", folder->name);
}


int changeDirectory(Folder **current, Folder *root, const char *path) {
    char pathCopy[1024];

    if (strlen(path) >= sizeof(pathCopy)) {
        printf("Error: path is too long.\n");
        return 0;
    }

    strcpy(pathCopy, path);

    Folder *destination;

    if (pathCopy[0] == '/') {
        destination = root;
    } else {
        destination = *current;
    }

    char *part = strtok(pathCopy, "/");

    while (part != NULL) {
        if (strcmp(part, ".") == 0) {


        } else if (strcmp(part, "..") == 0) {

            if (destination->parent != NULL) {
                destination = destination->parent;
            }

        } else {
            Folder *next = findChild(destination, part);

            if (next == NULL) {
                printf("Error: folder '%s' not found.\n", part);
                return 0;
            }

            destination = next;
        }

        part = strtok(NULL, "/");
    }

    *current = destination;

    return 1;
}


int removeFolder(Folder *parent, const char *name) {
    int index = -1;

    for (int i = 0; i < parent->childCount; i++) {
        if (strcmp(parent->children[i]->name, name) == 0) {
            index = i;
            break;
        }
    }

    if (index == -1) {
        printf("Error: folder '%s' not found.\n", name);
        return 0;
    }

    freeFolder(parent->children[index]);

    for (int i = index; i < parent->childCount - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }

    parent->childCount--;

    printf("Folder removed successfully.\n");

    return 1;
}


int renameFolder(Folder *parent, const char *oldName, const char *newName) {
    if (!isValidName(newName)) {
        printf("Error: invalid new name.\n");
        return 0;
    }

    Folder *folder = findChild(parent, oldName);

    if (folder == NULL) {
        printf("Error: folder '%s' not found.\n", oldName);
        return 0;
    }

    Folder *sameName = findChild(parent, newName);

    if (sameName != NULL && sameName != folder) {
        printf("Error: folder '%s' already exists.\n", newName);
        return 0;
    }

    char *copy = malloc(strlen(newName) + 1);

    if (copy == NULL) {
        printf("Error: not enough memory.\n");
        return 0;
    }

    strcpy(copy, newName);

    free(folder->name);
    folder->name = copy;

    printf("Folder renamed successfully.\n");

    return 1;
}


int main(void) {
    Folder *root = createFolder("/", NULL);

    if (root == NULL) {
        printf("Error: cannot create root.\n");
        return 1;
    }

    Folder *current = root;

    char input[1024];

    while (1) {
        printPath(current);
        printf(" $ ");

        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL) {
            printf("\n");
            break;
        }

        input[strcspn(input, "\r\n")] = '\0';

        char *command = strtok(input, " \t");

        if (command == NULL) {
            continue;
        }

        char *arg1 = strtok(NULL, " \t");
        char *arg2 = strtok(NULL, " \t");
        char *extra = strtok(NULL, " \t");


        if (strcmp(command, "exit") == 0) {
            if (arg1 != NULL) {
                printf("Usage: exit\n");
            } else {
                break;
            }
        }

        else if (strcmp(command, "pwd") == 0) {
            if (arg1 != NULL) {
                printf("Usage: pwd\n");
            } else {
                printPath(current);
                printf("\n");
            }
        }

        else if (strcmp(command, "ls") == 0) {
            if (arg1 != NULL) {
                printf("Usage: ls\n");
            } else {
                listFolders(current);
            }
        }

        else if (strcmp(command, "mkdir") == 0) {
            if (arg1 == NULL || arg2 != NULL) {
                printf("Usage: mkdir name\n");
            } else {
                mkdirFolder(current, arg1);
            }
        }

        else if (strcmp(command, "cd") == 0) {
            if (arg1 == NULL || arg2 != NULL) {
                printf("Usage: cd name\n");
            } else {
                changeDirectory(&current, root, arg1);
            }
        }

        else if (strcmp(command, "rmdir") == 0) {
            if (arg1 == NULL || arg2 != NULL) {
                printf("Usage: rmdir name\n");
            } else {
                removeFolder(current, arg1);
            }
        }

        else if (strcmp(command, "rename") == 0) {
            if (arg1 == NULL || arg2 == NULL || extra != NULL) {
                printf("Usage: rename old new\n");
            } else {
                renameFolder(current, arg1, arg2);
            }
        }

        else {
            printf("Error: unknown command '%s'.\n", command);
        }
    }

    freeFolder(root);

    return 0;
}