#pragma once
// ============================================================================
// ВАРИАНТ 9: учёт средств материнского капитала.
//
// По начальной сумме и сумме использованных средств находит остаток
// и возвращает три строки: остаток, использовано, начальная сумма.
//
// Имя namespace остаётся TaskVariant — так работает task.hpp.
// ============================================================================

#include <string>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include "../../json.hpp"

namespace TaskVariant {

    // Верхняя граница начальной суммы из задания, руб.
    constexpr double MAX_AMOUNT = 1000000.0;

    // ------------------------------------------------------------------------
    // Входные данные. Поля has_* показывают, что значение найдено в запросе
    // и прочитано как число. Без них нельзя отличить пропущенное поле от нуля.
    // ------------------------------------------------------------------------
    struct Input {
        double initial_amount = 0.0;   // начальная_сумма
        double used_funds     = 0.0;   // использовано_средств
        bool   has_initial    = false;
        bool   has_used       = false;
    };

    // ------------------------------------------------------------------------
    // Выходные данные: три суммы, округлённые до копеек.
    // ------------------------------------------------------------------------
    struct Output {
        double remainder = 0.0;        // остаток
        double used      = 0.0;        // использовано
        double initial   = 0.0;        // начальная
    };

    // ------------------------------------------------------------------------
    // Чтение одного числа по ключу. Возвращает false, если поля нет,
    // после него не число или число не конечное (nan, inf).
    // ------------------------------------------------------------------------
    inline bool read_number(const std::string& body, const std::string& key, double& value) {
        auto p = body.find("\"" + key + "\"");
        if (p == std::string::npos) return false;
        p = body.find(':', p);
        if (p == std::string::npos) return false;
        try {
            value = std::stod(body.substr(p + 1));
        } catch (...) {
            return false;
        }
        return std::isfinite(value);
    }

    // ------------------------------------------------------------------------
    // Разбор JSON-тела запроса в Input. Ошибок не выдаёт: только отмечает,
    // что нашла. Решение об ошибке принимает validate().
    // ------------------------------------------------------------------------
    inline Input parse(const std::string& body) {
        Input in{};
        in.has_initial = read_number(body, "initial_amount", in.initial_amount);
        in.has_used    = read_number(body, "used_funds",     in.used_funds);
        return in;
    }

    // ------------------------------------------------------------------------
    // Проверка данных. Возвращает "" если всё верно, иначе текст ошибки.
    // ------------------------------------------------------------------------
    inline std::string validate(const Input& in) {
        if (!in.has_initial)
            return "initial_amount must be a number";
        if (!in.has_used)
            return "used_funds must be a number";
        if (in.initial_amount < 0.0 || in.initial_amount > MAX_AMOUNT)
            return "initial_amount must be in [0, 1000000]";
        if (in.used_funds < 0.0)
            return "used_funds must be >= 0";
        if (in.used_funds > in.initial_amount)
            return "used_funds must not exceed initial_amount";
        return "";
    }

    // Округление до копеек.
    inline double round_kop(double v) {
        return std::round(v * 100.0) / 100.0;
    }

    // ------------------------------------------------------------------------
    // Расчёт: остаток = начальная сумма - использованные средства.
    // ------------------------------------------------------------------------
    inline Output calculate(const Input& in) {
        Output out{};
        out.initial   = round_kop(in.initial_amount);
        out.used      = round_kop(in.used_funds);
        out.remainder = round_kop(out.initial - out.used);

        // Шаг 3 алгоритма. После validate() не срабатывает; task.hpp не
        // предусматривает ошибку из calculate, поэтому сбой - исключение.
        if (out.remainder < 0.0)
            throw std::logic_error("remainder must not be negative");
        return out;
    }

    // Сумма в строку: целая без дроби, иначе с двумя знаками.
    inline std::string money(double v) {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(v == std::floor(v) ? 0 : 2) << v;
        return ss.str();
    }

    // ------------------------------------------------------------------------
    // Формирование JSON-ответа: три строки по шаблонам из задания.
    // ------------------------------------------------------------------------
    inline std::string to_json(const Output& out) {
        JObj o;
        o.str("remainder", "Остаток средств: " + money(out.remainder) + " руб.");
        o.str("used",      "Использовано: "    + money(out.used)      + " руб.");
        o.str("initial",   "Начальная сумма: " + money(out.initial)   + " руб.");
        return o.str();
    }

} // namespace TaskVariant
