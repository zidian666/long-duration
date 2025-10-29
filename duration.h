#pragma once

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <type_traits>

namespace logsystem {

/**
 * @brief time_point 对象年/月/日计算
 * @note 允许年/月/日为负值
 */
template <typename Clock>
inline std::chrono::time_point<Clock> add_year_month_day(const std::chrono::time_point<Clock>& tp,
                                                         int years  = 0,
                                                         int months = 0,
                                                         int days   = 0)
{
    std::time_t time = Clock::to_time_t(tp);
    std::tm* tm      = std::localtime(&time);

    tm->tm_mday += days;
    tm->tm_mon += months;
    tm->tm_year += years;

    // 溢出被 mktime() 处理
    return Clock::from_time_t(std::mktime(tm));
}

/**
 * @brief 可表示年/月/日的时间长度类
 * @note 可提供年/月/日的计算。精度为秒。
 * @implements 此类对象的比较基于当前时间点，因为年/月的长度不是固定的。
 * 例如在8月时，Duration(1,month)==Duration(30,day) 为 false；9月时，该表达式为 true
 */
class Duration {
public:
    enum class Unit { second, minute, hour, day, month, year };

    Duration() : n(0), unit(Unit::second) {}
    Duration(int32_t n, Unit unit = Unit::second) : n(n), unit(unit) {}
    Duration(const Duration& other)      = default;
    Duration(Duration&&)                 = default;
    Duration& operator=(const Duration&) = default;
    Duration& operator=(Duration&&)      = default;

    explicit Duration(std::chrono::seconds std_duration) : n(std_duration.count()), unit(Unit::second) {}
    explicit Duration(std::chrono::minutes std_duration) : n(std_duration.count()), unit(Unit::minute) {}
    explicit Duration(std::chrono::hours std_duration) : n(std_duration.count()), unit(Unit::hour) {}

    template <typename Clock>
    std::chrono::time_point<Clock> operator+(const std::chrono::time_point<Clock>& tp) const
    {
        switch (unit) {
            case Unit::second:
                return tp + std::chrono::seconds(n);
            case Unit::minute:
                return tp + std::chrono::minutes(n);
            case Unit::hour:
                return tp + std::chrono::hours(n);
            case Unit::day:
                return add_year_month_day(tp, 0, 0, n);
            case Unit::month:
                return add_year_month_day(tp, 0, n);
            case Unit::year:
                return add_year_month_day(tp, n);
            default:
                throw std::runtime_error("invalid Unit value");
        }
    }

    template <typename Clock>
    std::chrono::time_point<Clock> operator-(const std::chrono::time_point<Clock>& tp) const
    {
        switch (unit) {
            case Unit::second:
                return tp - std::chrono::seconds(n);
            case Unit::minute:
                return tp - std::chrono::minutes(n);
            case Unit::hour:
                return tp - std::chrono::hours(n);
            case Unit::day:
                return add_year_month_day(tp, 0, 0, -n);
            case Unit::month:
                return add_year_month_day(tp, 0, -n);
            case Unit::year:
                return add_year_month_day(tp, -n);
            default:
                throw std::runtime_error("invalid Unit value");
        }
    }

    Duration operator*(int32_t num) const { return Duration(this->n * num, this->unit); }

    Duration& operator*=(int32_t num)
    {
        this->n *= num;
        return *this;
    }

    bool operator==(const Duration& other) const
    {
        auto now = std::chrono::system_clock::now();
        return *this + now == other + now;
    }
    bool operator<(const Duration& other) const
    {
        auto now = std::chrono::system_clock::now();
        return *this + now < other + now;
    }
    bool operator!=(const Duration& other) const { return !(*this == other); }
    bool operator>(const Duration& other) const { return other < *this; }
    bool operator<=(const Duration& other) const { return !(other < *this); }
    bool operator>=(const Duration& other) const { return !(*this < other); }

    int32_t count() const { return n; }

private:
    int32_t n;
    Unit unit;
};

template <typename Clock>
inline std::chrono::time_point<Clock> operator+(const std::chrono::time_point<Clock>& tp, const Duration& duration)
{
    return duration.operator+(tp);
}

template <typename Clock>
inline std::chrono::time_point<Clock>& operator+=(std::chrono::time_point<Clock>& tp, const Duration& duration)
{
    return tp = duration.operator+(tp);
}

template <typename Clock>
inline std::chrono::time_point<Clock> operator-(const std::chrono::time_point<Clock>& tp, const Duration& duration)
{
    return duration.operator-(tp);
}

template <typename Clock>
inline std::chrono::time_point<Clock>& operator-=(std::chrono::time_point<Clock>& tp, const Duration& duration)
{
    return tp = duration.operator-(tp);
}

}  // namespace logsystem