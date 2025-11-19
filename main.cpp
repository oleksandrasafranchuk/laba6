#include <iostream>
#include <coroutine>
#include <cstdlib>
#include <ctime>

struct Generator {
    struct promise_type {
        int value;
        Generator get_return_object() {
            return Generator(std::coroutine_handle<promise_type>::from_promise(*this));
        }
        std::suspend_always initial_suspend() { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        std::suspend_always yield_value(int v) {
            value = v;
            return {};
        }
        void unhandled_exception() {}
        void return_void() {}
    };

    std::coroutine_handle<promise_type> handle;

    Generator(std::coroutine_handle<promise_type> h) : handle(h) {}
    ~Generator() { if (handle) handle.destroy(); }

    bool next() {
        if (!handle.done()) {
            handle.resume();
            return !handle.done();
        }
        return false;
    }

    int current() {
        return handle.promise().value;
    }
};

Generator numberGenerator() {
    std::srand((unsigned)std::time(0));
    while (true) {
        int num = (std::rand() % 256) + 1;
        co_yield num;
    }
}

struct CoroutineA {
    void run(int v) {
        std::cout << "Even number: " << v << std::endl;
    }
};

struct CoroutineB {
    void run(int v) {
        std::cout << "Odd squared: " << v * v << std::endl;
    }
};

struct WaitingController {
    Generator& gen;
    CoroutineA& a;
    CoroutineB& b;

    WaitingController(Generator& g, CoroutineA& ca, CoroutineB& cb)
        : gen(g), a(ca), b(cb) {}

    void run(int count) {
        for (int i = 0; i < count; i++) {
            gen.next();
            int v = gen.current();
            if (v % 2 == 0) a.run(v);
            else b.run(v);
        }
    }
};

int main() {
    Generator gen = numberGenerator();
    CoroutineA a;
    CoroutineB b;
    WaitingController controller(gen, a, b);
    controller.run(10);
    return 0;
}
