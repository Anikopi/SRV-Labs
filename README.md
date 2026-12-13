<div align="center">

# Системы реального времени

### Лабораторные работы · Стефания Федчева

**C++20 / CMake / MinGW-w64**

</div>

> В этом репозитории собраны мои лабораторные работы. Для каждой программы есть отчёт, инструкция сборки в `CMakeLists.txt` и снимок фактического запуска.

## Список работ

| № | Название и содержание | Открыть |
|---|---|---|
| **1** | **Утренняя зарядка**<br>Исходный цикл, вычисление факториала и сравнение времени выполнения | [Проект](Lab1) · [Отчёт](Lab1/Отчёт.docx) · [Результат](Lab1/screenshots/original.png) |
| **2** | **What's going on**<br>Три потока, вывод результатов и сравнение работы с мьютексом и без него | [Проект](Lab2) · [Отчёт](Lab2/Отчёт.docx) · [Результат](Lab2/screenshots/release.png) |
| **3** | **100 и 1 монета**<br>Общий ресурс и очерёдность доступа потоков через мьютекс | [Проект](Lab3) · [Отчёт](Lab3/Отчёт.docx) · [Результат](Lab3/screenshots/run.png) |
| **4** | **Три толстяка**<br>Несколько рабочих потоков, общие данные и три варианта развития событий | [Проект](Lab4) · [Отчёт](Lab4/Отчёт.docx) · [Результат](Lab4/screenshots/run.png) |
| **5** | **Самодельный мьютекс**<br>Класс `SemaphoreMutex` на основе `std::counting_semaphore` | [Проект](Lab5) · [Отчёт](Lab5/Отчёт.docx) · [Результат](Lab5/screenshots/run.png) |
| **6** | **Корутины**<br>Приостановка и возобновление корутины, реализация прогресс-бара | [Проект](Lab6) · [Отчёт](Lab6/Отчёт.docx) · [Результат](Lab6/screenshots/run.png) |
| **7** | **UDP и TCP сокеты**<br>Сервер и клиент для каждого протокола | [Проект](Lab7) · [Отчёт](Lab7/Отчёт.docx) · UDP [сервер](Lab7/screenshots/udp.png) и [клиент](Lab7/screenshots/udp_client.png) · TCP [сервер](Lab7/screenshots/tcp.png) и [клиент](Lab7/screenshots/tcp_client.png) |
| **X** | **Версионный lock-free стек**<br>Один писатель, несколько читателей и проверка согласованности данных | [Проект](LabX) · [Отчёт](LabX/Отчёт.docx) · [Результат](LabX/screenshots/run.png) |

<details>
<summary><b>Пример запуска: обмен сообщениями по TCP</b></summary>
<br>
<p align="center">
  <img src="Lab7/screenshots/tcp.png" alt="TCP-сервер принимает две строки и #exit" width="47%">
  <img src="Lab7/screenshots/tcp_client.png" alt="TCP-клиент выводит два эха" width="47%">
</p>
</details>

## Как собрать проект

Использовались Windows 11, GCC 16.2.0 (MinGW-w64), CMake и Ninja. Все проекты рассчитаны на стандарт **C++20**.

В PowerShell из корня репозитория:

```powershell
# Вместо Lab1 можно указать любую другую папку
cmake -S Lab1 -B Lab1/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build Lab1/build

# Запуск программ из пунктов 1.2 и 1.3
.\Lab1\build\factorial.exe
.\Lab1\build\threads.exe
```

Для программы потоков введите `0` для обоих вариантов, `1` для последовательного или `2` для параллельного запуска. В [серии из 20 запусков](Lab1/screenshots/checks.log.txt) указаны медианы времени по `clock()` и полного времени процесса. Примеры на [снимках](Lab1/screenshots/console.log.txt) сняты отдельно. [Прежние измерения](Lab1/screenshots/whole-process.log.txt) сохранены для сравнения.

Безопасный вариант цикла из п. 1.1 можно запустить командой `.\Lab1\build\original_fixed.exe`.

В первой работе также собирается `original.exe`. Это исходный цикл из задания: после 0 индекс выходит за границы строки, поэтому программа может аварийно завершиться.

Для пункта 1.2 проверены сборки Debug и Release в **Visual Studio 2022 Build Tools (MSVC)**:

```powershell
cmake -S Lab1 -B Lab1/build-msvc -G "Visual Studio 17 2022" -A x64
cmake --build Lab1/build-msvc --config Debug
cmake --build Lab1/build-msvc --config Release
.\Lab1\build-msvc\Debug\factorial.exe
.\Lab1\build-msvc\Release\factorial.exe
```

Во второй работе после сборки `Lab2` запускаются два варианта: `main.exe` с мьютексом и `no_mutex.exe` без переменной `m`.

Для седьмой работы после сборки в `Lab7/build` появятся `udp_server`, `udp_client`, `tcp_server` и `tcp_client`. Сначала запустите сервер, затем соответствующий клиент в другом окне. Обмен идёт на 127.0.0.1 через порт 54000 для UDP и 54001 для TCP. Для завершения введите `#exit` отдельной строкой. В [журнале ЛР 7](Lab7/screenshots/checks.log.txt) есть ввод и вывод для 1500, 2048 и 2049 байт. Для проверки границ строк дополнительно использовалось локальное тестовое соединение.

### ЛРX

Команды из корня репозитория:

```powershell
cmake -S LabX -B LabX/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build LabX/build
.\LabX\build\main.exe
```

Через пять секунд программа выводит число версий, счётчики четырёх читателей, ошибки консистентности и расход памяти. [Первый](LabX/screenshots/run.log.txt) и [повторный](LabX/screenshots/run_repeat.log.txt) запуски выполнены в [одной сборке Release](LabX/screenshots/builds.log.txt). Различие в числе версий и рабочем наборе связано с планированием потоков и состоянием процесса; оба результата приведены в отчёте.

## Что находится в папках

- `CMakeLists.txt` — самостоятельная конфигурация сборки;
- `.cpp` — исходный код программы;
- `Отчёт.docx` — ход работы, пояснения и выводы;
- `screenshots` — изображения и текстовые журналы проверки.

---

<div align="center">
<sub>Системы реального времени · 2026</sub>
</div>
