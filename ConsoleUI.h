#pragma once

#include <string>
#include <vector>

// рамки, меню, паузы и центрирование вывода
class ConsoleUI
{
public:
    static void clear(); //очистка экрана в интерактивном режиме
    static void header(const std::string& subtitle = ""); //шапка программы
    static void section(const std::string& title); //заголовок раздела
    static void menu(const std::vector<std::string>& items, const std::string& zeroLabel = "Назад"); //меню, 0 — назад/выход
    static void pause(); //ожидание Enter
    static void prompt(const std::string& text); //приглашение к вводу
    static std::string indent(int contentWidth); //отступ слева для центрирования
    static std::string padRight(const std::string& text, int width); //выравнивание влево
    static std::string padLeft(const std::string& text, int width); //выравнивание вправо

    static void success(const std::string& message); //метка [OK]
    static void warning(const std::string& message); //метка [!]
    static void error(const std::string& message); //метка [X]

private:
    static bool interactive(); //проверка, что вывод и ввод идут в терминал
    static int terminalWidth(); //ширина терминала
    static int leftMargin(int contentWidth); //левый отступ блока
    static std::string centered(const std::string& text); //центрирование по терминалу
    static std::string center(const std::string& text, int width); //центрирование в рамке
};
