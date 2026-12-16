#include <benchmark/benchmark.h>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <string>

// ---------------------------------------------------------------------------
// Вариант 1: std::string, полный жизненный цикл (create + assign + destroy).
//   ForceHeap = false -> SSO
//   ForceHeap = true  -> принудительная heap-аллокация через reserve(cap + 1)
// ---------------------------------------------------------------------------
template <bool ForceHeap>
void BM_StdString_Full(benchmark::State& state) {
    using String = std::string;
    constexpr std::size_t batch_size = 4096;

    std::allocator<String> allocator;
    String* strings = allocator.allocate(batch_size);

    while (state.KeepRunningBatch(batch_size)) {
        for (std::size_t i = 0; i < batch_size; ++i) {
            String* s = new (strings + i) String;
            if constexpr (ForceHeap)
                s->reserve(s->capacity() + 1);
            s->assign("hello");
        }
        benchmark::DoNotOptimize(strings);
        benchmark::ClobberMemory();

        // destroy — теперь ВНУТРИ таймера
        for (std::size_t i = 0; i < batch_size; ++i)
            strings[i].~String();
    }

    allocator.deallocate(strings, batch_size);
}

BENCHMARK_TEMPLATE(BM_StdString_Full, false)->Name("std::string/SSO");
BENCHMARK_TEMPLATE(BM_StdString_Full, true) ->Name("std::string/ForcedHeap");

// ---------------------------------------------------------------------------
// Вариант 2: честная эмуляция "строки без SSO".
// Всегда аллоцирует внешний буфер минимально нужного размера.
// ---------------------------------------------------------------------------
class HeapOnlyString {
    char* data_ = nullptr;
    std::size_t capacity_ = 0;

public:
    HeapOnlyString() = default;
    ~HeapOnlyString() { std::free(data_); }

    HeapOnlyString(const HeapOnlyString&) = delete;
    HeapOnlyString& operator=(const HeapOnlyString&) = delete;

    void assign(const char* s) {
        const std::size_t len = std::strlen(s);

        if (data_ == nullptr || len > capacity_) {
            char* p = static_cast<char*>(std::malloc(len + 1));
            if (p == nullptr)
                throw std::bad_alloc{};

            std::free(data_);
            data_ = p;
            capacity_ = len;
        }

        std::memcpy(data_, s, len + 1);
    }
};

void BM_HeapOnly_Full(benchmark::State& state) {
    constexpr std::size_t batch_size = 4096;

    std::allocator<HeapOnlyString> allocator;
    HeapOnlyString* strings = allocator.allocate(batch_size);

    while (state.KeepRunningBatch(batch_size)) {
        for (std::size_t i = 0; i < batch_size; ++i) {
            HeapOnlyString* s = new (strings + i) HeapOnlyString;
            s->assign("hello");
        }
        benchmark::DoNotOptimize(strings);
        benchmark::ClobberMemory();

        for (std::size_t i = 0; i < batch_size; ++i)
            strings[i].~HeapOnlyString();
    }

    allocator.deallocate(strings, batch_size);
}

BENCHMARK(BM_HeapOnly_Full)->Name("HeapOnlyString/NoSSO");

BENCHMARK_MAIN();