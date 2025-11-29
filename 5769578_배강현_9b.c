#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME_LEN 50
#define MAX_LINE_LEN 200
#define REPEATS 1000
#define MAX_STUDENTS 1000 // 학생 수 1000명으로 제한

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char gender;
    int korean;
    int english;
    int math;
} Student;

// ======================
// CSV 로드 (학생 수 제한 적용)
// ======================
Student* load_students(const char* filename, int* out_count) {
    FILE* fp = fopen(filename, "r");
    if (!fp) { perror("Failed to open file"); return NULL; }

    char line[MAX_LINE_LEN];
    int count = 0;
    Student* arr = malloc(sizeof(Student) * MAX_STUDENTS);
    if (!arr) { perror("Memory allocation failed"); fclose(fp); return NULL; }

    fgets(line, sizeof(line), fp); // 헤더 스킵

    while (fgets(line, sizeof(line), fp) && count < MAX_STUDENTS) {
        Student s;
        char* token = strtok(line, ","); s.id = atoi(token);

        token = strtok(NULL, ","); strncpy(s.name, token, MAX_NAME_LEN - 1); s.name[MAX_NAME_LEN - 1] = '\0';

        token = strtok(NULL, ","); s.gender = token[0];

        token = strtok(NULL, ","); s.korean = atoi(token);

        token = strtok(NULL, ","); s.english = atoi(token);

        token = strtok(NULL, ","); s.math = atoi(token);

        arr[count++] = s;
    }

    fclose(fp);

    *out_count = count;
    return arr;
}

// ======================
// 복사 및 스왑
// ======================
void swap_students(Student* a, Student* b) {
    Student tmp = *a; *a = *b; *b = tmp;
}

Student* copy_students(Student* arr, int n) {
    Student* copy = malloc(sizeof(Student) * n);
    if (!copy) { perror("Copy failed"); return NULL; }
    memcpy(copy, arr, sizeof(Student) * n);
    return copy;
}

// ======================
// 비교 함수 (ID 기준 오름차순)
// ======================
int cmp_id_asc(const Student* a, const Student* b) {
    return a->id - b->id;
}

// ======================
// 1. 개선된 Shell Sort (Knuth)
// ======================
long long shell_sort_improved(Student* arr, int n, size_t* aux_memory_usage) {
    long long comparisons = 0;
    *aux_memory_usage = 0;

    int gap = 1;
    while (gap < n / 3) gap = gap * 3 + 1;

    while (gap > 0) {
        for (int i = gap; i < n; i++) {
            Student temp = arr[i];
            int j = i;
            while (j >= gap) {
                comparisons++;
                if (cmp_id_asc(&arr[j - gap], &temp) > 0) {
                    arr[j] = arr[j - gap];
                    j -= gap;
                }
                else break;
            }
            arr[j] = temp;
        }
        gap /= 3;
    }
    return comparisons;
}

// ======================
// 2. 개선된 Quick Sort (Median-of-Three)
// ======================
int median_of_three(Student* arr, int low, int high) {
    int mid = low + (high - low) / 2;
    int a = arr[low].id, b = arr[mid].id, c = arr[high].id;
    if ((a <= b && b <= c) || (c <= b && b <= a)) return mid;
    if ((b <= a && a <= c) || (c <= a && a <= b)) return low;
    return high;
}

void quick_sort_rec_improved(Student* arr, int low, int high, long long* comp) {
    if (low >= high) return;

    int pivot_idx = median_of_three(arr, low, high);
    swap_students(&arr[pivot_idx], &arr[high]);
    Student pivot = arr[high];
    int i = low - 1;

    for (int j = low; j < high; j++) {
        (*comp)++;
        if (cmp_id_asc(&arr[j], &pivot) <= 0) {
            i++; swap_students(&arr[i], &arr[j]);
        }
    }
    swap_students(&arr[i + 1], &arr[high]);
    int pi = i + 1;

    quick_sort_rec_improved(arr, low, pi - 1, comp);
    quick_sort_rec_improved(arr, pi + 1, high, comp);
}

long long quick_sort_improved(Student* arr, int n, size_t* aux_memory_usage) {
    long long comp = 0;
    *aux_memory_usage = 0;
    quick_sort_rec_improved(arr, 0, n - 1, &comp);
    return comp;
}

// ======================
// 3. 개선된 Tree Sort (AVL)
// ======================
typedef struct AVLNode {
    Student data;
    struct AVLNode* left;
    struct AVLNode* right;
    int height;
} AVLNode;

int avl_height(AVLNode* node) { return node ? node->height : 0; }
int avl_get_balance(AVLNode* node) { return node ? avl_height(node->left) - avl_height(node->right) : 0; }

AVLNode* avl_new_node(Student key) {
    AVLNode* node = malloc(sizeof(AVLNode));
    if (!node) { perror("AVLNode allocation failed"); exit(EXIT_FAILURE); }
    node->data = key; node->left = node->right = NULL; node->height = 1;
    return node;
}

AVLNode* avl_right_rotate(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;
    x->right = y;
    y->left = T2;
    y->height = 1 + (avl_height(y->left) > avl_height(y->right) ? avl_height(y->left) : avl_height(y->right));
    x->height = 1 + (avl_height(x->left) > avl_height(x->right) ? avl_height(x->left) : avl_height(x->right));
    return x;
}

AVLNode* avl_left_rotate(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;
    y->left = x;
    x->right = T2;
    x->height = 1 + (avl_height(x->left) > avl_height(x->right) ? avl_height(x->left) : avl_height(x->right));
    y->height = 1 + (avl_height(y->left) > avl_height(y->right) ? avl_height(y->left) : avl_height(y->right));
    return y;
}

AVLNode* avl_insert(AVLNode* node, Student key, long long* comp) {
    if (!node) return avl_new_node(key);

    (*comp)++;
    if (key.id < node->data.id) node->left = avl_insert(node->left, key, comp);
    else node->right = avl_insert(node->right, key, comp);

    node->height = 1 + (avl_height(node->left) > avl_height(node->right) ? avl_height(node->left) : avl_height(node->right));

    int balance = avl_get_balance(node);

    if (balance > 1 && key.id < node->left->data.id) return avl_right_rotate(node);
    if (balance<-1 && key.id > node->right->data.id) return avl_left_rotate(node);
    if (balance > 1 && key.id > node->left->data.id) { node->left = avl_left_rotate(node->left); return avl_right_rotate(node); }
    if (balance < -1 && key.id < node->right->data.id) { node->right = avl_right_rotate(node->right); return avl_left_rotate(node); }

    return node;
}

void avl_inorder(AVLNode* root, Student* arr, int* idx) {
    if (!root) return;
    avl_inorder(root->left, arr, idx);
    arr[(*idx)++] = root->data;
    avl_inorder(root->right, arr, idx);
}

void avl_free(AVLNode* root) {
    if (!root) return;
    avl_free(root->left);
    avl_free(root->right);
    free(root);
}

long long tree_sort_avl(Student* arr, int n, size_t* aux_memory_usage) {
    long long comp = 0;
    *aux_memory_usage = n * sizeof(AVLNode);
    AVLNode* root = NULL;
    for (int i = 0;i < n;i++) root = avl_insert(root, arr[i], &comp);
    int idx = 0;
    avl_inorder(root, arr, &idx);
    avl_free(root);
    return comp;
}

// ======================
// 반복 실행 후 평균 비교
// ======================
typedef struct {
    double avg_comp;
    double avg_mem;
} SortResult;

SortResult run_average(Student* arr, int n, long long (*sort_func)(Student*, int, size_t*)) {
    long long total_comp = 0;
    size_t total_mem = 0;
    for (int i = 0;i < REPEATS;i++) {
        Student* temp = copy_students(arr, n);
        if (!temp) { SortResult err = { -1,-1 }; return err; }
        size_t mem = 0;
        total_comp += sort_func(temp, n, &mem);
        total_mem += mem;
        free(temp);
    }
    SortResult res = { (double)total_comp / REPEATS,(double)total_mem / REPEATS };
    return res;
}

// ======================
// 메인
// ======================
int main() {
    int n;
    Student* students = load_students("C:\\Users\\stn04\\Downloads\\dataset_id_ascending.csv", &n);
    if (!students) return 1;

    if (n > MAX_STUDENTS) n = MAX_STUDENTS; // 안전 장치

    setvbuf(stdout, NULL, _IONBF, 0);

    SortResult results[3];
    const char* names[3] = { "Shell Sort Improved","Quick Sort Improved","AVL Tree Sort" };

    results[0] = run_average(students, n, shell_sort_improved);
    results[1] = run_average(students, n, quick_sort_improved);
    results[2] = run_average(students, n, tree_sort_avl);

    // 최소 비교자 찾기
    double min_comp = results[0].avg_comp;
    for (int i = 1;i < 3;i++) if (results[i].avg_comp < min_comp) min_comp = results[i].avg_comp;

    printf("--- 과제 B: 개선된 정렬 성능 측정 (1000회 반복) ---\n");
    for (int i = 0;i < 3;i++) {
        printf("%-20s : Avg Comp = %.2f, Avg Mem = %.0f Bytes %s\n",
            names[i],
            results[i].avg_comp,
            results[i].avg_mem,
            results[i].avg_comp == min_comp ? "고득점!" : "");
    }

    free(students);
    return 0;
}
