#pragma once
// ДЗ №3: заявка в техподдержку и ее (де)сериализация.
// Формат: каждое поле записывается как "<длина>:<данные>", поля идут подряд:
//   имя, описание, приоритет, время решения (часы).
// Благодаря длине в описании можно использовать любые символы.
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

enum class Priority { Low = 1, Medium = 2, High = 3 };

inline std::string priorityToString(Priority p)
{
    switch (p)
    {
        case Priority::Low:    return "Low";
        case Priority::Medium: return "Medium";
        default:               return "High";
    }
}

struct Ticket
{
    std::string applicant;
    std::string description;
    Priority priority = Priority::Low;
    double hours = 0.0;

    std::string serialize() const
    {
        std::ostringstream hoursText;
        hoursText << std::setprecision(17) << hours;

        std::string out;
        auto put = [&out](const std::string& field)
        {
            out += std::to_string(field.size()) + ":" + field;
        };
        put(applicant);
        put(description);
        put(std::to_string(static_cast<int>(priority)));
        put(hoursText.str());
        return out;
    }

    static Ticket deserialize(const std::string& data)
    {
        std::size_t pos = 0;
        auto get = [&]() -> std::string
        {
            std::size_t colon = data.find(':', pos);
            if (colon == std::string::npos)
                throw std::runtime_error("Bad ticket format");
            std::size_t len = std::stoul(data.substr(pos, colon - pos));
            if (colon + 1 + len > data.size())
                throw std::runtime_error("Ticket data is truncated");
            std::string field = data.substr(colon + 1, len);
            pos = colon + 1 + len;
            return field;
        };

        Ticket t;
        t.applicant = get();
        t.description = get();
        int p = std::stoi(get());
        if (p < 1 || p > 3)
            throw std::runtime_error("Bad priority value");
        t.priority = static_cast<Priority>(p);
        t.hours = std::stod(get());
        return t;
    }

    std::string toText() const
    {
        std::ostringstream os;
        os << "Applicant:   " << applicant << "\n"
           << "Problem:     " << description << "\n"
           << "Priority:    " << priorityToString(priority) << "\n"
           << "Time to fix: " << hours << " h\n";
        return os.str();
    }
};
