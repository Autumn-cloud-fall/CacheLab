/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i0, j0, k;
    int a00, a01, a02, a03, a10, a11, a12, a13;
    int a20, a21, a22, a23, a30, a31, a32, a33;

    /* The tile code needs complete 4-row/4-column tiles; other shapes use
       the straightforward triple loop so every size stays correct. */
    if (N % 4 != 0) {
        int i, j, s;
        for (i = 0; i < N; i++) {
            for (j = 0; j < N; j++) {
                s = 0;
                for (k = 0; k < M; k++)
                    s += A[i][k] * B[k][j];
                C[i][j] = s;
            }
        }
        return;
    }

    /* Each 4x4 tile of C is produced from four rows of A and four columns
       of B.  Keeping the sixteen partial sums in registers means the tile
       is read once and written once, and the k sweep touches only five
       cache lines per step: one row of A and one row of B per iteration.
       The 4x4 shape keeps A and B lines from colliding with the tile. */
    for (i0 = 0; i0 < N; i0 += 4) {
        for (j0 = 0; j0 < N; j0 += 4) {
            a00 = a01 = a02 = a03 = 0;
            a10 = a11 = a12 = a13 = 0;
            a20 = a21 = a22 = a23 = 0;
            a30 = a31 = a32 = a33 = 0;
            for (k = 0; k < M; k++) {
                int b0 = B[k][j0 + 0];
                int b1 = B[k][j0 + 1];
                int b2 = B[k][j0 + 2];
                int b3 = B[k][j0 + 3];
                int x0 = A[i0 + 0][k];
                int x1 = A[i0 + 1][k];
                int x2 = A[i0 + 2][k];
                int x3 = A[i0 + 3][k];
                a00 += x0 * b0;
                a01 += x0 * b1;
                a02 += x0 * b2;
                a03 += x0 * b3;
                a10 += x1 * b0;
                a11 += x1 * b1;
                a12 += x1 * b2;
                a13 += x1 * b3;
                a20 += x2 * b0;
                a21 += x2 * b1;
                a22 += x2 * b2;
                a23 += x2 * b3;
                a30 += x3 * b0;
                a31 += x3 * b1;
                a32 += x3 * b2;
                a33 += x3 * b3;
            }
            C[i0 + 0][j0 + 0] = a00;
            C[i0 + 0][j0 + 1] = a01;
            C[i0 + 0][j0 + 2] = a02;
            C[i0 + 0][j0 + 3] = a03;
            C[i0 + 1][j0 + 0] = a10;
            C[i0 + 1][j0 + 1] = a11;
            C[i0 + 1][j0 + 2] = a12;
            C[i0 + 1][j0 + 3] = a13;
            C[i0 + 2][j0 + 0] = a20;
            C[i0 + 2][j0 + 1] = a21;
            C[i0 + 2][j0 + 2] = a22;
            C[i0 + 2][j0 + 3] = a23;
            C[i0 + 3][j0 + 0] = a30;
            C[i0 + 3][j0 + 1] = a31;
            C[i0 + 3][j0 + 2] = a32;
            C[i0 + 3][j0 + 3] = a33;
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
