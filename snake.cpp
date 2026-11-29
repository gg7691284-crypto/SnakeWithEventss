/*
 * Файл: snake.cpp
 * Назначение: Реализация интерфейса командной строки (CLI) для игры "Змейка".
 * Содержит функции отрисовки игрового поля, обработки пользовательского ввода,
 * вывода результатов и запуска демонстрационного режима.
 * 
 * Ответственный за терминальный интерфейс: Никита Лецких.
 */

#include "events.hpp"

#include <iostream>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/**
 * Функция отрисовки игрового поля в консоли.
 * Формирует двумерный массив символов на основе текущего состояния игры,
 * расставляет препятствия, еду и саму змейку, после чего выводит всё в stdout.
 * 
 * @param game Ссылка на объект игры (содержит змейку, еду и счёт)
 * @param events Ссылка на объект событий (содержит камни и золотые яблоки)
 */
void draw(const SnakeGame& game, const Events& events) {
    std::vector<std::string> field(SnakeGame::height, std::string(SnakeGame::width, '.'));
    for (Point rock : events.obstacles()) {
        field[rock.y][rock.x] = 'X';
    }
    if (game.food) {
        field[game.food->y][game.food->x] = '@';
    }
    if (const auto apple = events.apple()) {
        field[apple->y][apple->x] = '*';
    }
    for (Point part : game.snake) {
        field[part.y][part.x] = 'o';
    }
    const Point head = game.snake.front();
    field[head.y][head.x] = 'O';

    std::cout << "\nЗМЕЙКА С СОБЫТИЯМИ   Счёт: " << game.score << "   Ход: " << game.turn << '\n';
    std::cout << '+' << std::string(SnakeGame::width, '-') << "+\n";
    for (const auto& row : field) {
        std::cout << '|' << row << "|\n";
    }
    std::cout << '+' << std::string(SnakeGame::width, '-') << "+\n";
    if (events.kind() != Events::Kind::none) {
        std::cout << (events.kind() == Events::Kind::gold ? "Золотое яблоко (*)" : "Камнепад (X)")
                  << " | Осталось ходов: " << events.remaining(game.turn) << '\n';
    }
}

/**
 * Обрабатывает ввод пользователя с клавиатуры.
 * Принимает строку (команду) и текущее направление.
 * Если введена одна из клавиш W/A/S/D (в любом регистре), возвращает новое направление.
 * Если введена пустая строка, сохраняет текущее направление.
 * В случае некорректного ввода возвращает std::nullopt.
 */
std::optional<Direction> readDirection(const std::string& command, Direction current) {
    if (command.empty()) {
        return current;
    }
    if (command.size() != 1) {
        return std::nullopt;
    }
    switch (command[0]) {
        case 'w': case 'W': return Direction::up;
        case 'a': case 'A': return Direction::left;
        case 's': case 'S': return Direction::down;
        case 'd': case 'D': return Direction::right;
        default: return std::nullopt;
    }
}

/**
 * Выводит сообщение о завершении игры в зависимости от состояния.
 * Обрабатывает такие состояния, как столкновение со стеной, телом или камнем,
 * а также ситуацию с победой.
 */
void showResult(const SnakeGame& game) {
    switch (game.state) {
        case State::wall: std::cout << "Игра окончена. Змейка врезалась в стену.\n"; break;
        case State::body: std::cout << "Игра окончена. Змейка врезалась в своё тело.\n"; break;
        case State::rock: std::cout << "Игра окончена. Змейка врезалась в камень.\n"; break;
        case State::won: std::cout << "Победа! Змейка заняла всё поле.\n"; break;
        case State::playing: break;
    }
}

/**
 * Запускает демонстрационный режим игры (флаг --demo).
 * Выполняет заранее заданную последовательность ходов змейки,
 * периодически вызывая функцию draw() для наглядного показа игрового процесса.
 * Используется для проверки работоспособности или на защите проекта.
 */
void demo() {
    SnakeGame game(7);
    Events events;
    game.food = Point{6, 4};
    const Direction right = Direction::right;
    const Direction down = Direction::down;
    const Direction left = Direction::left;
    const Direction moves[] = {right, right, right, right, right, right,
                               down, down, left, left, left, left};
    for (Direction move : moves) {
        events.play(game, move);
        if (game.turn == 1 || game.turn == 6 || game.turn == 10 || game.turn == 12) {
            draw(game, events);
        }
    }
}


/**
 * Основная точка входа в игровой цикл (без учета парсинга аргументов командной строки).
 * Здесь происходит инициализация игры, обработка ввода пользователя,
 * проверка условий завершения и запрос на перезапуск при проигрыше.
 * 
 * @return int Код возврата (0 при успешном завершении)
 */

int runGame(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--demo") {
        demo();
        return 0;
    }
    if (argc != 1) {
        std::cerr << "Запуск: snake [--demo]\n";
        return 1;
    }

    std::cout << "W/A/S/D + Enter — сделать ход, Enter без буквы — прямо, Q — выйти.\n"
              << "Команды вводятся латиницей.\n"
              << "@ — еда (+10 очков и рост), * — золотое яблоко (+30 очков), X — камень.\n";
    while (true) {
        SnakeGame game;
        Events events;
        draw(game, events);
        std::string command;

        while (game.state == State::playing) {
            std::cout << "Ваш ход > ";
            if (!std::getline(std::cin, command) || command == "q" || command == "Q") {
                return 0;
            }
            const auto direction = readDirection(command, game.direction);
            if (!direction) {
                std::cout << "Введите W, A, S, D или Q латиницей. Enter без буквы — ход прямо.\n";
                continue;
            }
            events.play(game, *direction);
            draw(game, events);
        }
        showResult(game);
        std::cout << "Итоговый счёт: " << game.score << ". R — начать заново, другой ввод — выйти > ";
        if (!std::getline(std::cin, command) || (command != "r" && command != "R")) {
            return 0;
        }
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Печатаем русский текст в UTF-8 и возвращаем настройку консоли после игры.
    const unsigned previousCodePage = GetConsoleOutputCP();
    const bool changedCodePage = previousCodePage != 0 && previousCodePage != CP_UTF8
        && SetConsoleOutputCP(CP_UTF8);
#endif

    const int result = runGame(argc, argv);

#ifdef _WIN32
    if (changedCodePage) {
        std::cout.flush();
        std::cerr.flush();
        SetConsoleOutputCP(previousCodePage);
    }
#endif

    return result;
}
