/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

#define MAX_E 16

/* Addresses 2^(b+9) apart always land in the same set: s never exceeds 9,
   so the low s set-index bits of such an address are all zero. */
static uint32_t far_stride(int b)
{
    return (uint32_t)1 << (b + 9);
}

/*
 * blocks_fit - Return 1 if k blocks that share one set all stay resident.
 *     Fill the set with k aliases, then walk them from newest to oldest.
 *     If the set can hold k lines every probe hits; otherwise at least one
 *     probe misses no matter what the replacement policy is.
 */
static int blocks_fit(int b, int k)
{
    uint32_t st = far_stride(b);
    int t;

    cache_flush();
    for (t = 0; t < k; t++)
        cache_load((uint32_t)t * st);
    for (t = k - 1; t >= 0; t--)
        if (!cache_load((uint32_t)t * st))
            return 0;
    return 1;
}

/*
 * aliases - Return 1 if the addresses t * 2^(b+s) hit the same set.
 *     Two E aliases per set fit exactly, so a smaller s (which spreads the
 *     probes over several sets) never evicts block 0.  A larger or equal s
 *     piles 2E blocks into set 0 and evicts it; with a random policy that
 *     needs a few attempts, so run the experiment several times.
 */
static int aliases(int b, int s, int E)
{
    uint32_t st = (uint32_t)1 << (b + s);
    int t, trial;

    for (trial = 0; trial < 12; trial++) {
        cache_flush();
        for (t = 0; t < 2 * E; t++)
            cache_load((uint32_t)t * st);
        if (!cache_load(0))
            return 1;
    }
    return 0;
}

/*
 * probe_policy - Tell LRU, FIFO and random apart.
 *     Fill set 0 with E blocks, touch block 0 again, then insert E-1 new
 *     blocks.  LRU refreshed block 0, so it survives; FIFO evicts it first;
 *     random keeps it with probability ((E-1)/E)^(E-1), so repeating the
 *     trial separates the three cases.
 */
static int probe_policy(int b, int s, int E)
{
    uint32_t st = (uint32_t)1 << (b + s);
    int trial, t, present = 0;

    for (trial = 0; trial < 24; trial++) {
        cache_flush();
        for (t = 0; t < E; t++)
            cache_load((uint32_t)t * st);
        cache_load(0);
        for (t = E; t < 2 * E - 1; t++)
            cache_load((uint32_t)t * st);
        if (cache_load(0))
            present++;
    }
    if (present == 24)
        return POLICY_LRU;
    if (present == 0)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* TODO: Find s, E, policy and write_allocate, then report them here. */
    int s, E, lo, hi, wa, policy;

    /* E is the largest number of one-set blocks that all stay resident. */
    lo = 1;
    hi = MAX_E;
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        if (blocks_fit(b, mid))
            lo = mid;
        else
            hi = mid - 1;
    }
    E = lo;

    /* The smallest s whose multiple-of-2^(b+s) aliases collide is the
       real number of set-index bits. */
    s = 9;
    for (lo = 1; lo <= 9; lo++) {
        if (aliases(b, lo, E)) {
            s = lo;
            break;
        }
    }

    /* Store then load one cold block: a load hit means the store brought
       the block in, i.e. write-allocate. */
    cache_flush();
    cache_store(0);
    wa = cache_load(0) ? 1 : 0;

    policy = (E == 1) ? POLICY_LRU : probe_policy(b, s, E);

    report(b, s, E, policy, wa);
}

