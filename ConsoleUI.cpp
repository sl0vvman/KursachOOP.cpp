#include "ConsoleUI.h"

#include <cstdlib>
#include <iostream>
#include <sys/ioctl.h>
#include <unistd.h>

namespace //вспомогательные функции: длина utf8 и повтор строк
{
std::size_t utf8Length(const std::string& text) //длина строки в символах utf8
{
    std::size_t count = 0;

    for (unsigned char c : text)
    {
        if ((c & 0xC0) != 0x80)
        {
            ++count;
        }
    }

    return count;
}

std::string repeated(const std::string& text, int count) //повторить строку count раз
{
    std::string result;

    for (int i = 0; i < count; ++i)
    {
        result += text;
    }

    return result;
}
} // namespace

bool ConsoleUI::interactive() //проверка, что вывод и ввод идут в терминал
{
    static const bool value = isatty(STDOUT_FILENO) != 0 && isatty(STDIN_FILENO) != 0; //кешируем результат
    return value;
}

int ConsoleUI::terminalWidth() //ширина терминала
{
    struct winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0) //сначала спрашиваем у терминала
    {
        return size.ws_col;
    }

    const char* columns = std::getenv("COLUMNS"); //потом переменная окружения
    if (columns != nullptr)
    {
        const int value = std::atoi(columns);
        if (value > 0)
        {
            return value;
        }
    }

    return 80; //запасной вариант
}

int ConsoleUI::leftMargin(int contentWidth) //левый отступ для центрирования
{
    const int margin = (terminalWidth() - contentWidth) / 2;
    return margin > 0 ? margin : 0; //не даём отступу стать отрицательным
}

std::string ConsoleUI::centered(const std::string& text) //центрирование по ширине текста
{
    return std::string(leftMargin(static_cast<int>(utf8Length(text))), ' ') + text;
}

std::string ConsoleUI::center(const std::string& text, int width) //центрирование внутри рамки
{
    const int length = static_cast<int>(utf8Length(text));
    if (length >= width) //если текст шире блока — не обрезаем
    {
        return text;
    }

    const int left = (width - length) / 2;
    const int right = width - length - left;
    return std::string(left, ' ') + text + std::string(right, ' '); //добиваем пробелами с двух сторон
}

void ConsoleUI::clear() //очистка экрана только в терминале
{
    if (interactive())
    {
        //ANSI: очистить экран и прокрутку, курсор в начало
        std::cout << "\033[2J\033[3J\033[H" << std::flush;

    }
}

void ConsoleUI::header(const std::string& subtitle) //шапка программы
{
    int width = 64; //базовая ширина рамки
    const int terminal = terminalWidth(); //подстраиваем под терминал
    if (terminal < width + 6)
    {
        width = terminal - 6;
    }
    if (width < 30)
    {
        width = 30;
    }

    const std::string margin = indent(width + 2);

    std::cout << "\n";
    std::cout << margin << "╔" << repeated("═", width) << "╗\n";
    std::cout << margin << "║" << center("МОНИТОРИНГ ШУМА В ГОРОДЕ", width) << "║\n";

    if (!subtitle.empty())
    {
        std::cout << margin << "║" << center(subtitle, width) << "║\n";
    }

    std::cout << margin << "╚" << repeated("═", width) << "╝\n\n";
}

void ConsoleUI::section(const std::string& title) //заголовок раздела
{
    std::cout << "\n" << centered("── " + title + " ──") << "\n";
}

void ConsoleUI::menu(const std::vector<std::string>& items, const std::string& zeroLabel) //меню, 0 — назад/выход
{
    int blockWidth = 0; //ширина по самому длинному пункту

    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const int width = static_cast<int>(std::to_string(i + 1).size() + 2 + utf8Length(items[i]));
        if (width > blockWidth)
        {
            blockWidth = width;
        }
    }

    const int zeroWidth = static_cast<int>(3 + utf8Length(zeroLabel));
    if (zeroWidth > blockWidth)
    {
        blockWidth = zeroWidth;
    }

    const std::string margin = indent(blockWidth);

    for (std::size_t i = 0; i < items.size(); ++i)
    {
        std::cout << margin << (i + 1) << ". " << items[i] << "\n";
    }

    std::cout << margin << "0. " << zeroLabel << "\n";
}

void ConsoleUI::pause() //пауза только в терминале
{
    if (!interactive())
    {
        return;
    }

    std::cout << "\n" << centered("Нажмите Enter, чтобы продолжить...");
    std::string dummy;
    std::getline(std::cin, dummy);
}

void ConsoleUI::prompt(const std::string& text) //приглашение с отступом
{
    std::cout << indent(static_cast<int>(utf8Length(text))) << text;
}

std::string ConsoleUI::indent(int contentWidth) //строка пробелов нужной ширины
{
    return std::string(leftMargin(contentWidth), ' ');
}

std::string ConsoleUI::padRight(const std::string& text, int width) //добиваем пробелами справа
{
    const int length = static_cast<int>(utf8Length(text));
    if (length >= width)
    {
        return text;
    }

    return text + std::string(width - length, ' ');
}

std::string ConsoleUI::padLeft(const std::string& text, int width) //добиваем пробелами слева
{
    const int length = static_cast<int>(utf8Length(text));
    if (length >= width)
    {
        return text;
    }

    return std::string(width - length, ' ') + text;
}

void ConsoleUI::success(const std::string& message) //метка [OK]
{
    std::cout << centered("[OK] " + message) << "\n";
}

void ConsoleUI::warning(const std::string& message) //метка [!]
{
    std::cout << centered("[!] " + message) << "\n";
}

void ConsoleUI::error(const std::string& message) //метка [X]
{
    std::cout << centered("[X] " + message) << "\n";
}
