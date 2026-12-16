# SSO Benchmark
Небольшой доклад про Small String Optimization. Разбирается смысл этой оптимизации, детали реализации в различных библиотеках.
Также есть бенчмарк, который сравнивает обычный `std::string` на короткой строке, `std::string` с принудительным выделением памяти в куче и `HeapOnlyString` без SSO.
Материалы докалада лежат в `presentation/`.

## Сборка и запуск бенчмарка

Из корня репозитория:
```bash
cmake -S code -B code/build -DCMAKE_BUILD_TYPE=Release
cmake --build code/build -j
./code/build/sso_bench
```
