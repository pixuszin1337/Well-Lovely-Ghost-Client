#include "check.h"
#include "command_queue.h"

#include <atomic>
#include <thread>

static void test_runs_in_order_once() {
    command_queue queue;
    std::vector<int> order;
    for (int i = 0; i < 3; ++i) queue.post([&order, i] { order.push_back(i); });

    CHECK(order.empty());
    queue.drain();
    queue.drain();
    CHECK((order == std::vector<int>{ 0, 1, 2 }));
}

static void test_post_during_drain_waits_for_next() {
    command_queue queue;
    int runs = 0;
    queue.post([&] { queue.post([&] { ++runs; }); });

    queue.drain();
    CHECK(runs == 0);
    queue.drain();
    CHECK(runs == 1);
}

static void test_concurrent_producers() {
    constexpr int producers = 4;
    constexpr int per_producer = 20000;

    command_queue queue;
    std::vector<int> next(producers, 0);
    int total = 0;
    bool ordered = true;
    std::atomic<int> finished{ 0 };

    std::vector<std::thread> threads;
    for (int p = 0; p < producers; ++p)
        threads.emplace_back([&, p] {
            for (int i = 0; i < per_producer; ++i)
                queue.post([&, p, i] {
                    ordered = ordered && next[p] == i;
                    ++next[p];
                    ++total;
                });
            ++finished;
        });

    while (finished < producers) queue.drain();
    for (auto& t : threads) t.join();
    queue.drain();

    CHECK(total == producers * per_producer);
    CHECK(ordered);
}

int main() {
    test_runs_in_order_once();
    test_post_during_drain_waits_for_next();
    test_concurrent_producers();

    if (failures) return 1;
    std::cout << "all command queue tests passed\n";
    return 0;
}
