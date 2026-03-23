#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct proc {
    char parent[256];
    char name[256];
    int priority;
    int memory;
} proc;

typedef struct proc_tree {
    proc data;
    struct proc_tree *left;
    struct proc_tree *right;
} proc_tree;

proc_tree *create_node(const char *parent, const char *name, int priority, int memory) {
    proc_tree *node = malloc(sizeof(proc_tree));
    if (!node) {
        perror("malloc");
        exit(1);
    }

    strncpy(node->data.parent, parent, 255);
    node->data.parent[255] = '\0';

    strncpy(node->data.name, name, 255);
    node->data.name[255] = '\0';

    node->data.priority = priority;
    node->data.memory = memory;
    node->left = NULL;
    node->right = NULL;
    return node;
}

proc_tree *find_node(proc_tree *root, const char *name) {
    if (root == NULL) return NULL;
    if (strcmp(root->data.name, name) == 0) return root;

    proc_tree *found = find_node(root->left, name);
    if (found != NULL) return found;

    return find_node(root->right, name);
}

void insert_child(proc_tree *parent, proc_tree *child) {
    if (parent->left == NULL) {
        parent->left = child;
    } else if (parent->right == NULL) {
        parent->right = child;
    } else {
        printf("Parent %s already has two children.\n", parent->data.name);
    }
}

void print_tree(proc_tree *root, int level) {
    if (root == NULL) return;

    for (int i = 0; i < level; i++) {
        printf("  ");
    }

    printf("Name: %s, Parent: %s, Priority: %d, Memory: %d MB\n",
           root->data.name, root->data.parent,
           root->data.priority, root->data.memory);

    print_tree(root->left, level + 1);
    print_tree(root->right, level + 1);
}

void free_tree(proc_tree *root) {
    if (root == NULL) return;
    free_tree(root->left);
    free_tree(root->right);
    free(root);
}

int main(void) {
    FILE *fp = fopen("processes_tree.txt", "r");
    if (!fp) {
        perror("fopen");
        return 1;
    }

    char line[512];
    char parent[256], name[256];
    int priority, memory;

    proc_tree *root = NULL;

    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, " %255[^,], %255[^,], %d, %d",
                   parent, name, &priority, &memory) == 4) {

            proc_tree *node = create_node(parent, name, priority, memory);

            if (strcmp(parent, "NULL") == 0) {
                root = node;
            } else {
                proc_tree *parent_node = find_node(root, parent);
                if (parent_node != NULL) {
                    insert_child(parent_node, node);
                } else {
                    printf("Parent %s not found for child %s\n", parent, name);
                    free(node);
                }
            }
        }
    }

    fclose(fp);

    printf("Process Tree:\n");
    print_tree(root, 0);

    free_tree(root);
    return 0;
}