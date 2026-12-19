#ifndef _INTERPOLATION_HPP
#define _INTERPOLATION_HPP

#include <vector>

namespace Nilib
{
    template <typename Time = float, typename Temp = float>
    struct Interpolate
    {
        std::vector<Time> time;
        std::vector<Temp> temp;

        Temp interpolate(Time t) const
        {
            CORE_ASSERT(time.size() == temp.size());
            CORE_ASSERT(time.size() >= 1);
            // Return the first temperature.
            if (t <= time[0])
                return temp.front();
            for (size_t i = 1; i < time.size(); ++i)
            {
                // [8, 12] t = 10, prop = (10 - 8) / (12 - 8)
                // [20, 25] C = 20 * (prop) + 25 * (1 - prop)
                if (time[i - 1] <= t and t <= time[i])
                {
                    if (time[i] == time[i - 1])
                        return temp[i];
                    /// Completion of the interval.
                    Time const prop = (t - time[i - 1]) / (time[i] - time[i - 1]);
                    return temp[i] * prop + temp[i - 1] * (1.0f - prop);
                }
            }
            // Return last element.
            return temp.back();
        };

        void push(Time t, Temp c)
        {
            time.push_back(t);
            temp.push_back(c);
        };

        bool empty() const
        {
            return time.empty() or temp.empty();
        }

        void clear()
        {
            time.clear();
            temp.clear();
        }

        static Interpolate Constant(Temp ctemp)
        {
            return Interpolate{.time = {0.0f}, .temp = {ctemp}};
        };

        // Cosine temperature cycle.
        //
        // mean: Average temperature.
        // amplitude: Maximum deviation from mean.
        // period: Duration of one complete cycle.
        // phase: Phase shift in radians.
        static Interpolate Cosine(
            Time start,
            Time end,
            Temp mean,
            Temp amplitude,
            Time period,
            Time step,
            float phase = 0.0f)
        {
            CORE_ASSERT(end > start);
            CORE_ASSERT(period > 0);
            CORE_ASSERT(step > 0);

            Interpolate result;

            constexpr float pi = 3.14159265358979323846f;

            for (Time t = start; t < end; t += step)
            {
                float const angle = 2.0f * pi * static_cast<float>(t - start) / static_cast<float>(period) + phase;

                Temp const value = mean + amplitude * std::cos(angle);

                result.push(t, value);
            }

            float const angle = 2.0f * pi * static_cast<float>(end - start) / static_cast<float>(period) + phase;

            result.push(end, mean + amplitude * std::cos(angle));

            return result;
        }

        // Bounded random walk.
        //
        // Each step adds a random temperature change.
        // Temperature is clamped to [minimum, maximum].
        static Interpolate RandomWalk(
            Time start,
            Time end,
            Temp initial,
            Temp minimum,
            Temp maximum,
            Temp max_delta,
            Time step)
        {
            CORE_ASSERT(end > start);
            CORE_ASSERT(step > 0);
            CORE_ASSERT(minimum <= initial);
            CORE_ASSERT(initial <= maximum);
            CORE_ASSERT(max_delta >= 0);

            Interpolate result;

            Temp current = initial;

            result.push(start, current);

            for (Time t = start + step; t < end; t += step)
            {
                current += static_cast<Temp>(Nilib::RNG::uniform(-max_delta, max_delta));
                current = std::clamp(current, minimum, maximum);
                result.push(t, current);
            }

            if (result.time.back() != end)
            {
                current += static_cast<Temp>(Nilib::RNG::uniform(-max_delta, max_delta));
                current = std::clamp(current, minimum, maximum);
                result.push(end, current);
            }

            return result;
        }
    };
} // namespace Nilib

#endif