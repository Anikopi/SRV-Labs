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
| **7** | **UDP и TCP сокеты**<br>Четыре консольные программы: сервер и клиент для каждого протокола | [Проект](Lab7) · [Отчёт](Lab7/Отчёт.docx) · [UDP](Lab7/screenshots/udp.png) / [TCP](Lab7/screenshots/tcp.png) |
| **X** | **Версионный lock-free стек**<br>Один писатель, несколько читателей и проверка согласованности данных | [Проект](LabX) · [Отчёт](LabX/Отчёт.docx) · [Результат](LabX/screenshots/run.png) |

<details>
<summary><b>Пример запуска: обмен сообщениями по TCP</b></summary>
<br>
<p align="center">
  <img src="Lab7/screenshots/tcp.png" alt="Запуск TCP-сервера и клиента" width="90%">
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

В первой работе также собирается `original.exe`. Это исходный цикл из задания: после 0 индекс выходит за границы строки, поэтому программа может аварийно завершиться.

Для пункта 1.2 проверены сборки Debug и Release в **Visual Studio 2022 Build Tools (MSVC)**:

```powershell
cmake -S Lab1 -B Lab1/build-msvc -G "Visual Studio 17 2022" -A x64
cmake --build Lab1/build-msvc --config Debug
cmake --build Lab1/build-msvc --config Release
.\Lab1\build-msvc\Debug\factorial.exe
.\Lab1\build-msvc\Release\factorial.exe
```

Для седьмой работы после сборки в `Lab7/build` появятся `udp_server`, `udp_client`, `tcp_server` и `tcp_client`. Сначала запускается сервер, затем клиент в другом терминале.

## Что находится в папках

- `CMakeLists.txt` — самостоятельная конфигурация сборки;
- `.cpp` — исходный код программы;
- `Отчёт.docx` — ход работы, пояснения и выводы;
- `screenshots` — изображения и текстовые журналы проверки.

## Проверка лабораторных

Для последующих проверок в Claude Code оставлен один агент — [srv-reviewer](.claude/agents/srv-reviewer.md). Он сверяет код и отчёты с заданием и журналами, указывает, что стоит исправить или удалить. Файлы агент не изменяет.

Использованные модели, переписка и материалы запусков описаны в [AI_USAGE.md](AI_USAGE.md).

---

<div align="center">
<sub>Системы реального времени · 2026</sub>
</div>
