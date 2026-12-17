#define USE_RND_AS_BEFORE_087
#include "testlib.h"
#include <cassert>
#include <limits>
#include <numeric>
#include <type_traits>

// Constants calculated with Python hashlib.shake_256 and arbitrary-precision integers.
// Absorb b"testlib.rnd.v2\0", then I + LE64(seed), D, or A + LE64(argc-1)
// followed by LE64(len(arg)) + arg for each argument after the executable name.
static uint64_t mixWord(uint64_t acc, uint64_t word) {
    return ((acc << 7) | (acc >> 57)) ^ word;
}

static uint64_t words(random_t r) {
    uint64_t acc = 0;
    for (int i = 0; i < 34; ++i)
        acc = mixWord(acc, r.next(0ULL, ~0ULL));
    return acc;
}

static void checkSeeds() {
    assert(words(rnd) == 0xf49663eaba3254abULL);
    random_t local;
    assert(words(local) == 0xc584b5cac3102a85ULL);
    const long long seeds[] = {0, -1, LLONG_MIN, LLONG_MAX, 123456789, 123456789 + (1LL << 48)};
    const uint64_t expected[] = {0x29e93f0f475acda9ULL, 0x883ae83824d13731ULL,
                                 0xda03a3bd7e33ed13ULL, 0x661f9a5dde245b90ULL,
                                 0xcf0fcc30f0008990ULL, 0x465df9d66d3863d5ULL};
    for (int i = 0; i < 6; ++i) {
        rnd.setSeed(seeds[i]);
        assert(words(rnd) == expected[i]);
        rnd.next();
    }

    char name[] = "other", empty[] = "", high[] = "\xc3\xa9", a[] = "a", ab[] = "ab", bc[] = "bc", c[] = "c";
    char *args[] = {name, empty, bc, NULL};
    rnd.setSeed(2, args);
    assert(words(rnd) == 0xd25ded021a19fd8cULL);
    args[1] = high;
    rnd.setSeed(2, args);
    assert(words(rnd) == 0x8870b33ad30bb970ULL);
    args[1] = a;
    rnd.setSeed(3, args);
    assert(words(rnd) == 0xe0890250ac759e07ULL);
    args[1] = ab;
    args[2] = c;
    rnd.setSeed(3, args);
    assert(words(rnd) == 0xc2e312405d15b035ULL);

    // Input lengths 135, 136, 137 and 271, 272, 273 including the framing.
    const uint64_t blocks[] = {0x3710136a68669a49ULL, 0x39f47b6af256e7a0ULL, 0x2473d37113485b81ULL,
                               0x04e405ac28b5ba3dULL, 0x54557c3af0612061ULL, 0xac5d3c1246292c82ULL};
    for (int i = 0; i < 6; ++i) {
        std::string s(103 + (i / 3) * 136 + i % 3, 'x');
        args[1] = &s[0];
        rnd.setSeed(2, args);
        assert(rnd.next(0ULL, ~0ULL) == blocks[i]);
    }
}

static void checkPatterns() {
    // #130: first sample after each of 50 adjacent seeds.
    for (int j = 0; j < 2; ++j) {
        uint64_t acc = 0;
        for (int k = 0; k < 50; ++k) {
            rnd.setSeed(1000000000LL * j + k);
            acc = mixWord(acc, rnd.next(1000000000000000000LL));
        }
        assert(acc == (j ? 0x09d37db3dd590a1aULL : 0x74ce7d14b99e9b76ULL));
    }

    char name[] = "gen", prefix[] = "abc", arg[] = "10";
    char *args[] = {name, arg, arg, NULL};
    uint64_t acc = 0;
    for (int k = 10; k < 50; ++k) {
        arg[0] = char('0' + k / 10);
        arg[1] = char('0' + k % 10);
        rnd.setSeed(2, args);
        acc = mixWord(acc, rnd.next(1LL, 1000000000000000000LL));
    }
    assert(acc == 0xb954c5d6096efe95ULL);

    // #167: changing only the final character used to give 10 eights and 24 tens.
    args[1] = prefix;
    arg[1] = 0;
    const int first[] = {1, 7, 8, 4, 6, 12, 7, 1, 13, 2, 11, 2, 6, 12, 1, 0, 8,
                         15, 1, 11, 12, 5, 5, 8, 13, 8, 3, 9, 8, 13, 4, 1, 7, 14};
    for (int k = 0; k < 34; ++k) {
        arg[0] = char(k < 10 ? '0' + k : 'a' + k - 10);
        rnd.setSeed(3, args);
        assert(rnd.next(0, 15) == first[k]);
    }

    // #165: two consecutive blocks of 32768*n values used to be identical.
    const uint64_t hashes[] = {0x49ca4c1e0533bc86ULL, 0xaca5bc1b1c3a4126ULL, 0x6da0ac4f219e447bULL};
    for (int i = 0; i < 3; ++i) {
        rnd.setSeed(1, args);
        long long n = 2LL << i;
        std::string s, t;
        acc = 0;
        for (int k = 0; k < 2 * 32768 * n; ++k) {
            long long x = rnd.next(n);
            (k < 32768 * n ? s : t) += char('0' + x);
            acc = mixWord(acc, x);
        }
        assert(s != t && acc == hashes[i]);
    }
}

static void checkLegacy(int version) {
    assert(random_t::version == version);
    rnd.setSeed(123456789LL);
    int expected[] = {65, 0, 83, 44, 90};
    for (int i = 0; i < 5; ++i)
        assert(rnd.next(100) == expected[i]);
    assert(rnd.next(1000000000) == 465137554);
    rnd.setSeed(123456789LL);
    int wide[][5] = {{40, 12, 94, 75, 99}, {41, 56, 48, 83, 87}};
    for (int i = 0; i < 5; ++i)
        assert(rnd.next(100LL) == wide[version][i]);
    assert(rnd.next(1000000000) == 771983441);
}

static void checkNumbers() {
    rnd.setSeed(123456789LL);
    assert(rnd.next() * 9007199254740992.0 == 5904117318602771.0);
    rnd.setSeed(123456789LL);
    const uint64_t rejected[] = {2868260231643700790ULL, 8401136010427485054ULL,
                                 2155138256608445391ULL, 5391405970138685890ULL,
                                 7257938262943021134ULL};
    for (int i = 0; i < 5; ++i)
        assert(rnd.next((1ULL << 63) + 1) == rejected[i]);
    assert(rnd.next(0ULL, ~0ULL) == 14420585216702035014ULL);

    rnd.setSeed(123456789LL);
    random_t copy = rnd;
    int expected[] = {99, 20, 60, 35, 63};
    for (int i = 0; i < 5; ++i)
        assert(rnd.next(100) == expected[i]);
    assert(rnd.next(1000000000) == 463221200);
    assert(copy.next(0ULL, ~0ULL) == 0xa7ce1b7be6809e37ULL);
    copy.setSeed(123456789LL);
    for (int i = 0; i < 5; ++i)
        assert(copy.next(std::size_t(100)) == std::size_t(expected[i]));
    assert(copy.next(1000000000) == 463221200);

    for (int n = 1; n <= 127; ++n) {
        random_t start = rnd;
        int x = rnd.next(n);
        assert(x >= 0 && x < n);
        assert(random_t(start).next(char(n)) == x);
        assert(random_t(start).next(static_cast<unsigned char>(n)) == x);
        assert(random_t(start).next(short(n)) == x);
        assert(random_t(start).next(long(n)) == x);
        assert(random_t(start).next((long long)n) == x);
        assert(random_t(start).next((unsigned long)n) == (unsigned long)x);
        assert(random_t(start).next((unsigned long long)n) == (unsigned long long)x);
        assert(random_t(start).next(0, n - 1) == x);
        assert(random_t(start).wnext(n, 0) == x);
        assert(start.next(std::size_t(n)) == std::size_t(x));
        assert(words(start) == words(rnd));
    }
    const unsigned int bounds[] = {1U << 30, INT_MAX, 1U << 31, UINT_MAX};
    for (int i = 0; i < 4; ++i) {
        random_t other = rnd;
        assert(rnd.next(bounds[i]) == other.next((unsigned long long)bounds[i]));
        assert(words(rnd) == words(other));
    }

    static_assert(std::is_same<decltype(rnd.wnext(0U, 0U, 0)), unsigned int>::value, "unsigned result");
    const int weights[] = {INT_MIN, -25, -24, -1, 0, 1, 24, 25, INT_MAX};
    const double big = (std::numeric_limits<double>::max)();
    for (int i = 0; i < 9; ++i) {
        int w = weights[i];
        assert(rnd.wnext(~0ULL, ~0ULL, w) == ~0ULL);
        assert(rnd.wnext(UINT_MAX, UINT_MAX, w) == UINT_MAX);
        assert(rnd.wnext(LLONG_MIN, LLONG_MIN, w) == LLONG_MIN);
        assert(rnd.wnext(LONG_MAX, LONG_MAX, w) == LONG_MAX);
        assert(rnd.wnext(ULONG_MAX, ULONG_MAX, w) == ULONG_MAX);
        assert(rnd.wnext(~0ULL, w) < ~0ULL);
        random_t other = rnd;
        long long signedValue = rnd.wnext(LLONG_MIN, LLONG_MAX, w);
        assert((uint64_t(signedValue) ^ (1ULL << 63)) == other.wnext(0ULL, ~0ULL, w));
        assert(rnd.wnext(INT_MIN, INT_MAX, w) == other.wnext((long long)INT_MIN, (long long)INT_MAX, w));
        assert(rnd.wnext(0U, UINT_MAX, w) == other.wnext(0ULL, (unsigned long long)UINT_MAX, w));
        double y = rnd.wnext(-big, big, w);
        assert(y >= -big && y < big);
        assert(rnd.wnext(1.0, std::nextafter(1.0, 2.0), w) == 1.0);
    }
    // Keep an x87 intermediate from being rounded to the exclusive end on return.
    for (int i = 0; i < 128; ++i) {
        assert(rnd.next(1.0, std::nextafter(1.0, 2.0)) == 1.0);
        assert(rnd.next(-big, std::nextafter(-big, 0.0)) == -big);
    }
    assert(rnd.next(LLONG_MAX, LLONG_MAX) == LLONG_MAX);
    assert(rnd.next(LLONG_MIN, LLONG_MIN) == LLONG_MIN);
    assert(rnd.next(~0ULL, ~0ULL) == ~0ULL);
    assert(rnd.next(ULONG_MAX, ULONG_MAX) == ULONG_MAX);
    assert(rnd.next(0.0, (std::numeric_limits<double>::denorm_min)()) == 0.0);
}

static void checkContainers() {
    rnd.setSeed(123456789LL);
    std::vector<int> v1 = rnd.perm(32, 1);
    rnd.setSeed(123456789LL);
    std::vector<int> v2 = rnd.perm(std::size_t(32), 1);
    assert(v1 == v2);
    rnd.setSeed(123456789LL);
    std::sort(v2.begin(), v2.end());
    shuffle(v2.begin(), v2.end());
    assert(v1 == v2);
    std::string alphabet = "abcdefghij";
    rnd.setSeed(123456789LL);
    assert(rnd.any(alphabet) == 'j');
    assert(rnd.wany(alphabet.begin(), alphabet.end(), 0) == 'a');
    assert(rnd.next("[a-j]{2}") == "fd");
    std::vector<long long> p = rnd.perm(4, LLONG_MAX - 3);
    std::sort(p.begin(), p.end());
    for (int i = 0; i < 4; ++i)
        assert(p[i] == LLONG_MAX - 3 + i);
    p = rnd.distinct(50, LLONG_MIN, LLONG_MAX);
    assert(std::set<long long>(p.begin(), p.end()).size() == 50);
    std::vector<unsigned long long> u = rnd.distinct(50, 0ULL, ~0ULL);
    assert(std::set<unsigned long long>(u.begin(), u.end()).size() == 50);
    u = rnd.distinct(10, ~0ULL - 9, ~0ULL);
    std::sort(u.begin(), u.end());
    for (unsigned i = 0; i < 10; ++i)
        assert(u[i] == ~0ULL - 9 + i);
    assert(rnd.partition(0, 0).empty());
    assert(rnd.partition(1, LLONG_MIN, LLONG_MIN)[0] == LLONG_MIN);
    for (int k = 2; k <= 16; ++k) {
        u = rnd.partition(k, ~0ULL, 0ULL);
        unsigned long long remaining = ~0ULL;
        for (int i = 0; i < k; ++i) {
            assert(u[i] <= remaining);
            remaining -= u[i];
        }
        assert(remaining == 0);
        std::vector<int> v = rnd.partition(k, INT_MIN, INT_MIN);
        assert(std::accumulate(v.begin(), v.end(), 0LL) == INT_MIN);
        v = rnd.partition(k, INT_MAX, -1);
        assert(std::accumulate(v.begin(), v.end(), 0LL) == INT_MAX);
        assert(*std::min_element(v.begin(), v.end()) >= -1);
        p = rnd.partition(k, LLONG_MAX, 1LL);
        assert(*std::min_element(p.begin(), p.end()) >= 1);
        assert(std::accumulate(p.begin(), p.end(), 0LL) == LLONG_MAX);
    }
}

int main(int argc, char **argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "default") {
        registerGen(argc, argv);
        checkLegacy(0);
    } else if (mode == "0" || mode == "1") {
        registerGen(argc, argv, mode[0] - '0');
        checkLegacy(mode[0] - '0');
    } else {
        registerGen(argc, argv, 2);
        if (mode == "10") {
            assert(words(rnd) == 0x627040cc977f2620ULL);
            return 0;
        }
        if (mode == "zero") rnd.next(0ULL);
        if (mode == "negative") rnd.next(LLONG_MIN);
        if (mode == "range") rnd.next(LLONG_MAX, LLONG_MIN);
        if (mode == "weight") rnd.wnext(1U, 0U, INT_MIN);
        if (mode == "perm") rnd.perm(2, LLONG_MAX);
        if (mode == "distinct") rnd.distinct(2, LLONG_MAX, LLONG_MAX);
        if (mode == "partition") rnd.partition(2, ~0ULL, ~0ULL);
        checkSeeds();
        checkNumbers();
        checkContainers();
        checkPatterns();
    }
}
