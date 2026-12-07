// SPDX-License-Identifier: AGPL-3.0-or-later
#include "loudness/Realtime.hpp"

#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <thread>

TEST_CASE("TripleBuffer delivers the latest value", "[realtime]")
{
    loudness::TripleBuffer<int> tb;
    int out = -1;
    CHECK_FALSE(tb.read(out));
    tb.publish(1);
    tb.publish(2);
    CHECK(tb.read(out));
    CHECK(out == 2);
    CHECK_FALSE(tb.read(out));
}

TEST_CASE("TripleBuffer is consistent under concurrency", "[realtime]")
{
    struct Pair {
        long long a, b;
    };
    loudness::TripleBuffer<Pair> tb;
    std::atomic<bool> done{false};
    std::thread producer([&] {
        for (long long i = 1; i <= 200000; ++i)
            tb.publish({i, -i});
        done = true;
    });
    long long last = 0;
    bool consistent = true;
    bool monotonic = true;
    while (!done) {
        Pair p{};
        if (tb.read(p)) {
            consistent = consistent && (p.a == -p.b);
            monotonic = monotonic && (p.a >= last);
            last = p.a;
        }
    }
    producer.join();
    CHECK(consistent);
    CHECK(monotonic);
}

TEST_CASE("SpscQueue preserves order and refuses when full", "[realtime]")
{
    loudness::SpscQueue<int, 4> q;
    for (int i = 0; i < 4; ++i)
        CHECK(q.push(i));
    CHECK_FALSE(q.push(99));
    for (int i = 0; i < 4; ++i)
        CHECK(q.pop().value() == i);
    CHECK_FALSE(q.pop().has_value());
}
