#include <acul/thread.hpp>
#include <acul/time.hpp>
#include <acul/utility.hpp>
#include <acul/disposal_queue.hpp>

void test_disposal_queue()
{
    using namespace acul;
    disposal_queue queue;

    // Single
    bool b0 = false;
    queue.emplace([&]() { b0 = true; });

    bool b1 = false;
    disposal_queue::mem_data data;
    data.cache_list.push_back(alloc<mem_cache>([&]() { b1 = true; }));
    data.on_wait = [&]() { acul::this_thread::sleep_for(acul::chrono::milliseconds(1)); };
    queue.push(acul::move(data));

    // Shared
    shared_ptr<int> i0 = make_shared<int>(42);
    queue.push(make_unique<shared_mem_cache<int>>(i0));

    bool b2 = false;
    queue.emplace([&]() { b2 = true; });

    ACUL_ASSERT(!queue.is_main_queue_empty());
    queue.flush();

    ACUL_ASSERT(b0);
    ACUL_ASSERT(b1);
    ACUL_ASSERT(b2);

    // Regular commands remain reentrant, while forced commands are executed
    // only after the callback that enqueued them has returned.
    acul::vector<int> order;
    queue.emplace([&]() {
        order.push_back(1);
        queue.emplace([&]() { order.push_back(2); });
        queue.emplace(
            [&]() {
                order.push_back(4);
                queue.emplace([&]() { order.push_back(6); }, true);
            },
            true);
        order.push_back(3);
    });
    queue.emplace([&]() { order.push_back(5); });
    queue.flush();

    ACUL_ASSERT(order.size() == 6);
    ACUL_ASSERT(order[0] == 1);
    ACUL_ASSERT(order[1] == 2);
    ACUL_ASSERT(order[2] == 3);
    ACUL_ASSERT(order[3] == 5);
    ACUL_ASSERT(order[4] == 4);
    ACUL_ASSERT(order[5] == 6);

    // Commands emitted while consuming the MT queue are main-thread dependencies
    // and execute synchronously, just like regular commands emitted by a main queue callback.
    queue.enable_mt();
    order.clear();
    queue.emplace_mt([&]() {
        order.push_back(1);
        queue.emplace([&]() { order.push_back(2); });
        order.push_back(3);
    });
    queue.flush();

    ACUL_ASSERT(queue.is_empty());
    ACUL_ASSERT(order.size() == 3);
    ACUL_ASSERT(order[0] == 1);
    ACUL_ASSERT(order[1] == 2);
    ACUL_ASSERT(order[2] == 3);
}
