/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k;
    int v0, v1, v2, v3, v4, v5, v6, v7;
    int vbuf[16];

    /* 32x32: a row of A is 128 bytes, so one 8x8 block spans exactly one
       cache line per row and rows map to distinct sets.  Buffering a whole
       row of A in registers keeps the diagonal block from thrashing. */
    if (M == 32 && N == 32) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = 0; k < 8; k++) {
                    v0 = A[i + k][j + 0];
                    v1 = A[i + k][j + 1];
                    v2 = A[i + k][j + 2];
                    v3 = A[i + k][j + 3];
                    v4 = A[i + k][j + 4];
                    v5 = A[i + k][j + 5];
                    v6 = A[i + k][j + 6];
                    v7 = A[i + k][j + 7];
                    B[j + 0][i + k] = v0;
                    B[j + 1][i + k] = v1;
                    B[j + 2][i + k] = v2;
                    B[j + 3][i + k] = v3;
                    B[j + 4][i + k] = v4;
                    B[j + 5][i + k] = v5;
                    B[j + 6][i + k] = v6;
                    B[j + 7][i + k] = v7;
                }
            }
        }
        return;
    }

    /* 64x64: a row of A is 8 cache lines, so rows four apart share a set
       and an 8x8 block only occupies four sets.  Work on 4x4 halves and
       park the four values that have no register slot in B itself. */
    if (M == 64 && N == 64) {
        for (i = 0; i < N; i += 8) {
            for (j = 0; j < M; j += 8) {
                for (k = 0; k < 4; k++) {
                    v0 = A[i + k][j + 0];
                    v1 = A[i + k][j + 1];
                    v2 = A[i + k][j + 2];
                    v3 = A[i + k][j + 3];
                    v4 = A[i + k][j + 4];
                    v5 = A[i + k][j + 5];
                    v6 = A[i + k][j + 6];
                    v7 = A[i + k][j + 7];
                    B[j + 0][i + k] = v0;
                    B[j + 1][i + k] = v1;
                    B[j + 2][i + k] = v2;
                    B[j + 3][i + k] = v3;
                    /* Park the top-right values in the top-right cells of
                       the same four B lines; each line collects the four
                       values that belong to one row of the bottom half. */
                    B[j + 0][i + 4 + k] = v4;
                    B[j + 1][i + 4 + k] = v5;
                    B[j + 2][i + 4 + k] = v6;
                    B[j + 3][i + 4 + k] = v7;
                }
                for (k = 0; k < 4; k++) {
                    /* Stash row j+k holds the left half of B row j+4+k. */
                    v4 = B[j + k][i + 4];
                    v5 = B[j + k][i + 5];
                    v6 = B[j + k][i + 6];
                    v7 = B[j + k][i + 7];
                    v0 = A[i + 4][j + k];
                    v1 = A[i + 5][j + k];
                    v2 = A[i + 6][j + k];
                    v3 = A[i + 7][j + k];
                    B[j + k][i + 4] = v0;
                    B[j + k][i + 5] = v1;
                    B[j + k][i + 6] = v2;
                    B[j + k][i + 7] = v3;
                    B[j + 4 + k][i + 0] = v4;
                    B[j + 4 + k][i + 1] = v5;
                    B[j + 4 + k][i + 2] = v6;
                    B[j + 4 + k][i + 3] = v7;
                    /* Bottom-right block: complete the same B line. */
                    v0 = A[i + 4][j + 4 + k];
                    v1 = A[i + 5][j + 4 + k];
                    v2 = A[i + 6][j + 4 + k];
                    v3 = A[i + 7][j + 4 + k];
                    B[j + 4 + k][i + 4] = v0;
                    B[j + 4 + k][i + 5] = v1;
                    B[j + 4 + k][i + 6] = v2;
                    B[j + 4 + k][i + 7] = v3;
                }
            }
        }
        return;
    }

    /* Remaining sizes (including 61x67): a row of A is close to the whole
       cache, so walk the matrix as 16-column strips.  A 16-int piece of a
       row spans only two or three lines; buffer it and then scatter it, so
       each strip is read once and each row of B is swept in order. */
    for (j = 0; j < M; j += 16) {
        int width = M - j;
        if (width > 16)
            width = 16;
        for (i = 0; i < N; i++) {
            for (k = 0; k < width; k++)
                vbuf[k] = A[i][j + k];
            for (k = 0; k < width; k++)
                B[j + k][i] = vbuf[k];
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}


    return 1;
}

