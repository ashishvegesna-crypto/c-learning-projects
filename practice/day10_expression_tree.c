/* Day 10: an expression tree built by a recursive descent parser
 *
 * day08_postfix.c turned a sum into postfix with two stacks. Here the
 * sum becomes a TREE instead. Every number is a leaf, and every sign is
 * a node with a left and a right branch, so 2 + 3 * 4 is:
 *
 *         +
 *        / \
 *       2   *
 *          / \
 *         3   4
 *
 * The tree is built by functions that call each other, one for each
 * level of the rules of arithmetic:
 *
 *   expression = term   { (+ | -) term }      the weakest signs
 *   term       = factor { (* | /) factor }    bind tighter
 *   factor     = number | ( expression ) | - factor
 *
 * Because parse_term() is called from inside parse_expression(), a * or
 * / is always grouped before a + or -, and brackets start the whole
 * thing again. Nothing needs a table of priorities.
 *
 * Once the tree exists, walking it in different orders gives different
 * things: left, node, right gives the sum with brackets (infix), left,
 * right, node gives postfix, and node, left, right gives prefix. The
 * value is found by evaluating the two branches first and then the sign.
 *
 * Shows: a struct with two pointers to itself, recursion in three
 *        different walks, malloc and free for every node, and a parser
 *        that reports where the mistake is.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free, strtod */
#include <string.h>   /* strchr, strcspn, strlen */
#include <ctype.h>    /* isdigit, isspace */

#define MAX_LINE 200
#define MAX_DEPTH 50      /* brackets and minus signs inside each other */

typedef struct Node {
    char op;               /* '+', '-', '*', '/' for a sign, 'n' for a number */
    double value;          /* used when op is 'n' */
    struct Node *left, *right;
} Node;

typedef struct {
    const char *text;
    int pos;               /* the place in text that is being read */
    int depth;
    char error[100];       /* empty if all is well */
} Parser;

/* Read one line. Stops the program if the input has ended. */
void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(1);
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
}

Node *make_node(char op, double value, Node *left, Node *right)
{
    Node *n = malloc(sizeof *n);
    if (n == NULL) {
        return NULL;
    }
    n->op = op;
    n->value = value;
    n->left = left;
    n->right = right;
    return n;
}

void free_tree(Node *n)
{
    if (n == NULL) {
        return;
    }
    free_tree(n->left);      /* free both branches before the node itself */
    free_tree(n->right);
    free(n);
}

void fail(Parser *p, const char *message)
{
    if (p->error[0] == '\0') {            /* keep the first mistake */
        snprintf(p->error, sizeof p->error, "%s (at place %d)", message, p->pos + 1);
    }
}

void skip_spaces(Parser *p)
{
    while (isspace((unsigned char)p->text[p->pos])) {
        p->pos++;
    }
}

Node *parse_expression(Parser *p);

Node *parse_factor(Parser *p)
{
    skip_spaces(p);
    char ch = p->text[p->pos];

    if (p->depth >= MAX_DEPTH) {
        fail(p, "too many brackets or minus signs inside each other");
        return NULL;
    }
    if (ch == '(') {
        p->pos++;
        p->depth++;
        Node *inside = parse_expression(p);
        p->depth--;
        skip_spaces(p);
        if (p->error[0] == '\0' && p->text[p->pos] != ')') {
            fail(p, "a bracket is not closed");
        }
        if (p->error[0] != '\0') {
            free_tree(inside);
            return NULL;
        }
        p->pos++;
        return inside;
    }
    if (ch == '-') {
        /* A minus sign in front: 0 - factor. */
        p->pos++;
        p->depth++;
        Node *right = parse_factor(p);
        p->depth--;
        if (right == NULL) {
            return NULL;
        }
        Node *zero = make_node('n', 0.0, NULL, NULL);
        Node *minus = zero ? make_node('-', 0.0, zero, right) : NULL;
        if (minus == NULL) {
            free(zero);
            free_tree(right);
            fail(p, "not enough memory");
        }
        return minus;
    }
    if (isdigit((unsigned char)ch) || ch == '.') {
        char *end;
        double value = strtod(p->text + p->pos, &end);
        if (end == p->text + p->pos) {
            fail(p, "a number was expected");
            return NULL;
        }
        p->pos = (int)(end - p->text);
        Node *leaf = make_node('n', value, NULL, NULL);
        if (leaf == NULL) {
            fail(p, "not enough memory");
        }
        return leaf;
    }
    fail(p, ch == '\0' ? "the sum ends too soon, a number was expected" : "a number or ( was expected");
    return NULL;
}

Node *parse_term(Parser *p)
{
    Node *left = parse_factor(p);
    while (left != NULL) {
        skip_spaces(p);
        char op = p->text[p->pos];
        if (op != '*' && op != '/') {
            break;
        }
        p->pos++;
        Node *right = parse_factor(p);
        Node *joined = right ? make_node(op, 0.0, left, right) : NULL;
        if (joined == NULL) {
            if (right != NULL) {
                fail(p, "not enough memory");
            }
            free_tree(left);
            free_tree(right);
            return NULL;
        }
        left = joined;
    }
    return left;
}

Node *parse_expression(Parser *p)
{
    Node *left = parse_term(p);
    while (left != NULL) {
        skip_spaces(p);
        char op = p->text[p->pos];
        if (op != '+' && op != '-') {
            break;
        }
        p->pos++;
        Node *right = parse_term(p);
        Node *joined = right ? make_node(op, 0.0, left, right) : NULL;
        if (joined == NULL) {
            if (right != NULL) {
                fail(p, "not enough memory");
            }
            free_tree(left);
            free_tree(right);
            return NULL;
        }
        left = joined;
    }
    return left;
}

/* Parse the whole line. Returns NULL and fills p->error if it is wrong. */
Node *parse(const char *text, Parser *p)
{
    p->text = text;
    p->pos = 0;
    p->depth = 0;
    p->error[0] = '\0';
    Node *tree = parse_expression(p);
    if (tree != NULL) {
        skip_spaces(p);
        if (text[p->pos] != '\0') {
            fail(p, text[p->pos] == ')' ? "a ) has no ( before it" : "something is left over after the sum");
            free_tree(tree);
            return NULL;
        }
    }
    return tree;
}

/* Work out the value. Sets *ok to 0 on a division by zero. */
double evaluate(const Node *n, int *ok)
{
    if (n->op == 'n') {
        return n->value;
    }
    double a = evaluate(n->left, ok);
    double b = evaluate(n->right, ok);
    switch (n->op) {
    case '+': return a + b;
    case '-': return a - b;
    case '*': return a * b;
    default:
        if (b == 0.0) {
            *ok = 0;
            return 0.0;
        }
        return a / b;
    }
}

void print_infix(const Node *n, int top)
{
    if (n->op == 'n') {
        printf("%g", n->value);
        return;
    }
    if (!top) {
        printf("(");
    }
    print_infix(n->left, 0);              /* left, node, right */
    printf(" %c ", n->op);
    print_infix(n->right, 0);
    if (!top) {
        printf(")");
    }
}

void print_postfix(const Node *n)
{
    if (n->op == 'n') {
        printf("%g ", n->value);
        return;
    }
    print_postfix(n->left);               /* left, right, node */
    print_postfix(n->right);
    printf("%c ", n->op);
}

void print_prefix(const Node *n)
{
    if (n->op == 'n') {
        printf("%g ", n->value);
        return;
    }
    printf("%c ", n->op);                 /* node, left, right */
    print_prefix(n->left);
    print_prefix(n->right);
}

/* The tree on its side, like day07_bst.c: the right branch on top. */
void draw(const Node *n, int indent)
{
    if (n == NULL) {
        return;
    }
    draw(n->right, indent + 6);
    if (n->op == 'n') {
        printf("%*s%g\n", indent, "", n->value);
    } else {
        printf("%*s%c\n", indent, "", n->op);
    }
    draw(n->left, indent + 6);
}

int count_nodes(const Node *n)
{
    return n == NULL ? 0 : 1 + count_nodes(n->left) + count_nodes(n->right);
}

int height(const Node *n)
{
    if (n == NULL) {
        return 0;
    }
    int l = height(n->left), r = height(n->right);
    return 1 + (l > r ? l : r);
}

int main(void)
{
    char line[MAX_LINE];
    Parser parser;

    printf("Expression trees. Use numbers, + - * /, brackets and a minus sign in front.\n");
    while (1) {
        read_line("\nSum (Enter for 2 + 3 * (4 - 1), q to quit): ", line, sizeof line);
        if (strcmp(line, "q") == 0) {
            break;
        }
        if (line[0] == '\0') {
            strcpy(line, "2 + 3 * (4 - 1)");
            printf("  Using: %s\n", line);
        }
        Node *tree = parse(line, &parser);
        if (tree == NULL) {
            printf("  Problem: %s.\n", parser.error);
            continue;
        }

        int nodes = count_nodes(tree), levels = height(tree);
        printf("\n  Tree (right branch on top, %d node%s, %d level%s):\n",
               nodes, nodes == 1 ? "" : "s", levels, levels == 1 ? "" : "s");
        draw(tree, 4);
        printf("\n  Infix:   ");
        print_infix(tree, 1);
        printf("\n  Postfix: ");
        print_postfix(tree);
        printf("\n  Prefix:  ");
        print_prefix(tree);
        printf("\n");

        int ok = 1;
        double value = evaluate(tree, &ok);
        if (ok) {
            printf("  Value:   %g\n", value);
        } else {
            printf("  Value:   cannot be worked out, there is a division by zero.\n");
        }
        free_tree(tree);
    }
    printf("Bye!\n");
    return 0;
}
