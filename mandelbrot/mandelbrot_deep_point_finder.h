///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef MANDELBROT_MANDELBROT_DEEP_POINT_FINDER_H
  #define MANDELBROT_MANDELBROT_DEEP_POINT_FINDER_H

  #include <boost/multiprecision/cpp_bin_float.hpp>
  #if defined(MANDELBROT_USE_GMP_FLOAT)
  #include <boost/multiprecision/gmp.hpp>
  #endif

  #include <algorithm>
  #include <cmath>
  #include <cstddef>
  #include <limits>
  #include <optional>
  #include <vector>

  namespace ckormanyos::mandelbrot {

  namespace detail {

  template<const unsigned Digits10>
  struct finder_number
  {
    #if defined(MANDELBROT_USE_GMP_FLOAT)
    using type = boost::multiprecision::number<boost::multiprecision::gmp_float<Digits10>, boost::multiprecision::et_off>;
    #else
    using type = boost::multiprecision::number<boost::multiprecision::cpp_bin_float<Digits10>, boost::multiprecision::et_off>;
    #endif
  };

  template<typename NumericType>
  struct finder_complex
  {
    NumericType re { };
    NumericType im { };

    template<typename OtherType>
    auto to() const -> finder_complex<OtherType>
    {
      return { static_cast<OtherType>(re), static_cast<OtherType>(im) };
    }
  };

  template<typename T>
  auto operator+(const finder_complex<T>& a, const finder_complex<T>& b) -> finder_complex<T> { return { a.re + b.re, a.im + b.im }; }

  template<typename T>
  auto operator-(const finder_complex<T>& a, const finder_complex<T>& b) -> finder_complex<T> { return { a.re - b.re, a.im - b.im }; }

  template<typename T>
  auto operator*(const finder_complex<T>& a, const finder_complex<T>& b) -> finder_complex<T>
  {
    return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re };
  }

  template<typename T>
  auto norm(const finder_complex<T>& a) -> T { return a.re * a.re + a.im * a.im; }

  template<typename T>
  auto operator/(const finder_complex<T>& a, const finder_complex<T>& b) -> finder_complex<T>
  {
    const T d { norm(b) };

    return { (a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d };
  }

  template<typename T>
  auto next_orbit_point(finder_complex<T>& z, const finder_complex<T>& c) -> void
  {
    const T rr { z.re * z.re };
    const T ii { z.im * z.im };
    const T sum { z.re + z.im };

    z.im  = sum * sum;
    z.im -= rr;
    z.im -= ii;
    z.im += c.im;
    z.re  = rr - ii;
    z.re += c.re;
  }

  } // namespace detail

  template<const unsigned MaxDigits10 = 3200U>
  class deep_point_finder
  {
  public:
    using small_type = typename detail::finder_number<50U>::type;
    using point_type = typename detail::finder_number<MaxDigits10>::type;

    struct deep_point
    {
      std::size_t                        period { };
      unsigned                           digits10 { };
      double                             log10_size { };
      detail::finder_complex<point_type> center { };
      detail::finder_complex<small_type> size { };
    };

    static auto find_nucleus(const detail::finder_complex<point_type>& guess,
                             const small_type& radius,
                             const std::size_t max_period) -> std::optional<deep_point>
    {
      const double depth { -log10_abs(radius) };

      const unsigned start_digits { static_cast<unsigned>(depth) + 20U };

      if(start_digits > MaxDigits10) { return std::nullopt; }

      const std::size_t period { period_in_ball(guess, radius, start_digits, max_period) };

      if(period == 0U) { return std::nullopt; }

      deep_point result;

      result.period = period;
      result.center = guess;

      if(!newton(result.center, period, start_digits, start_digits, -depth - 8.0)) { return std::nullopt; }

      if(!size_and_minimal_period(result, start_digits)) { return std::nullopt; }

      const double wanted { -2.0 * result.log10_size + 30.0 };

      if(wanted > static_cast<double>(MaxDigits10)) { return std::nullopt; }

      result.digits10 = static_cast<unsigned>(wanted);

      if(!newton(result.center, period, start_digits, result.digits10, 2.0 * result.log10_size - 5.0)) { return std::nullopt; }

      if(!size_and_minimal_period(result, result.digits10)) { return std::nullopt; }

      return result;
    }

    static auto find_child(const deep_point& parent,
                           const double log10_outer,
                           const std::size_t max_period) -> std::optional<deep_point>
    {
      using std::cos;
      using std::pow;
      using std::sin;

      constexpr int directions { 32 };

      const small_type base { pow(small_type(10), small_type((parent.log10_size + log10_outer) / 2.0)) };
      const small_type two_pi { 8 * atan(small_type(1)) };

      for(int turn { 0 }; turn < directions; ++turn)
      {
        for(const char* stretch : { "1", "3", "0.3" })
        {
          const small_type radius { base * small_type(stretch) };
          const small_type angle { two_pi * turn / directions };

          const detail::finder_complex<point_type> guess
          {
            parent.center.re + static_cast<point_type>(radius * cos(angle)),
            parent.center.im + static_cast<point_type>(radius * sin(angle))
          };

          const auto child = find_nucleus(guess, radius / 20, max_period);

          if(child && (child->log10_size < parent.log10_size - 1.0)) { return child; }
        }
      }

      return std::nullopt;
    }

    template<typename ObserverType>
    static auto descend(const detail::finder_complex<point_type>& start,
                        const double target_depth,
                        ObserverType observer,
                        const std::size_t max_period = 400000U) -> std::vector<deep_point>
    {
      std::vector<deep_point> levels;

      double log10_outer { -3.0 };

      auto current = find_nucleus(start, small_type("0.001"), max_period);

      while(current)
      {
        levels.push_back(*current);

        observer(levels.size(), levels.back());

        if(-levels.back().log10_size >= target_depth) { break; }

        current = find_child(levels.back(), log10_outer, max_period);

        log10_outer = levels.back().log10_size;
      }

      return levels;
    }

    static auto find_spiral_child(const deep_point& parent,
                                  const std::size_t level,
                                  const std::size_t max_period) -> std::optional<deep_point>
    {
      using std::cos;
      using std::pow;
      using std::sin;

      constexpr int directions { 16 };

      const small_type reach  { pow(small_type(10), small_type(parent.log10_size * 0.875)) };
      const small_type two_pi { 8 * atan(small_type(1)) };

      const int first  { static_cast<int>(level % 4U) };
      const int second { (first + 2) % 4 };

      for(int index { 0 }; index < 8; ++index)
      {
        const int turn { ((index < 4) ? first : second) + (4 * (index % 4)) };

        for(const char* stretch : { "0.45", "0.3", "0.7" })
        {
          const small_type distance { reach * small_type(stretch) };
          const small_type angle    { two_pi * turn / directions };

          const detail::finder_complex<point_type> guess
          {
            parent.center.re + static_cast<point_type>(distance * cos(angle)),
            parent.center.im + static_cast<point_type>(distance * sin(angle))
          };

          const auto child = find_nucleus(guess, distance / 20, max_period);

          if(child && (child->log10_size < parent.log10_size - 2.0)) { return child; }
        }
      }

      return std::nullopt;
    }

    template<typename ObserverType>
    static auto descend_spirals(const double target_depth,
                                ObserverType observer,
                                const std::size_t max_period = 400000U) -> std::vector<deep_point>
    {
      const detail::finder_complex<point_type> seahorse_valley
      {
        point_type("-0.7453983606667815"),
        point_type("0.1125046349959942")
      };

      std::vector<deep_point> levels;

      auto current = find_nucleus(seahorse_valley, small_type("1.76e-12"), max_period);

      while(current)
      {
        levels.push_back(*current);

        observer(levels.size(), levels.back());

        if(-levels.back().log10_size >= target_depth) { break; }

        current = find_spiral_child(levels.back(), levels.size(), max_period);
      }

      return levels;
    }

  private:
    static auto log10_abs(const small_type& x) -> double
    {
      using std::abs;
      using std::log10;

      if(x == 0) { return -(std::numeric_limits<double>::infinity)(); }

      return static_cast<double>(log10(abs(x)));
    }

    template<const unsigned Digits10, typename FunctionType>
    static auto with_digits(const unsigned digits10, FunctionType function)
    {
      if constexpr((Digits10 / 2U) >= 50U)
      {
        if(digits10 <= (Digits10 / 2U)) { return with_digits<Digits10 / 2U>(digits10, function); }
      }

      return function(typename detail::finder_number<Digits10>::type { });
    }

    static auto period_in_ball(const detail::finder_complex<point_type>& center,
                               const small_type& radius,
                               const unsigned digits10,
                               const std::size_t max_period) -> std::size_t
    {
      return with_digits<MaxDigits10>(digits10, [&](auto tag) -> std::size_t
      {
        using number_type = decltype(tag);

        const auto c = center.template to<number_type>();

        detail::finder_complex<number_type> z { };
        detail::finder_complex<small_type> derivative { };

        const small_type radius_squared { radius * radius };

        for(std::size_t n { 1U }; n <= max_period; ++n)
        {
          const auto zs = z.template to<small_type>();

          derivative = zs * derivative;
          derivative.re = 2 * derivative.re + 1;
          derivative.im = 2 * derivative.im;

          detail::next_orbit_point(z, c);

          const small_type z_squared { norm(z.template to<small_type>()) };

          if(z_squared < norm(derivative) * radius_squared) { return n; }

          if(z_squared > 16) { break; }
        }

        return 0U;
      });
    }

    static auto newton_step(detail::finder_complex<point_type>& center,
                            const std::size_t period,
                            const unsigned digits10) -> double
    {
      return with_digits<MaxDigits10>(digits10, [&](auto tag) -> double
      {
        using number_type = decltype(tag);

        constexpr unsigned half_digits10 { (std::max)(50U, static_cast<unsigned>(std::numeric_limits<number_type>::digits10) / 2U) };

        using half_type = typename detail::finder_number<half_digits10>::type;

        const auto c = center.template to<number_type>();

        detail::finder_complex<number_type> z { };
        detail::finder_complex<half_type> derivative { };

        for(std::size_t n { 0U }; n < period; ++n)
        {
          derivative = z.template to<half_type>() * derivative;
          derivative.re = 2 * derivative.re + 1;
          derivative.im = 2 * derivative.im;

          detail::next_orbit_point(z, c);
        }

        const auto step = z / derivative.template to<number_type>();

        center = (c - step).template to<point_type>();

        const auto small_step = step.template to<small_type>();

        return (std::max)(log10_abs(small_step.re), log10_abs(small_step.im));
      });
    }

    static auto newton(detail::finder_complex<point_type>& center,
                       const std::size_t period,
                       const unsigned start_digits10,
                       const unsigned final_digits10,
                       const double goal) -> bool
    {
      unsigned digits10 { start_digits10 };

      for(int count { 0 }; count < 80; ++count)
      {
        const double log10_step { newton_step(center, period, digits10) };

        if((digits10 >= final_digits10) && (log10_step < goal)) { return true; }

        if(log10_step < -static_cast<double>(digits10) / 3.0) { digits10 = (std::min)(final_digits10, 2U * digits10); }
      }

      return false;
    }

    static auto size_and_minimal_period(deep_point& point, const unsigned digits10) -> bool
    {
      std::vector<double> magnitudes;

      magnitudes.reserve(point.period);

      with_digits<MaxDigits10>(digits10, [&](auto tag) -> bool
      {
        using number_type = decltype(tag);

        const auto c = point.center.template to<number_type>();

        detail::finder_complex<number_type> z { };

        const detail::finder_complex<small_type> one { small_type(1), small_type(0) };

        detail::finder_complex<small_type> l { one };
        detail::finder_complex<small_type> b { one };

        for(std::size_t n { 1U }; n <= point.period; ++n)
        {
          detail::next_orbit_point(z, c);

          const auto zs = z.template to<small_type>();

          magnitudes.push_back(log10_abs(norm(zs)) / 2.0);

          if(n < point.period)
          {
            l = (zs + zs) * l;
            b = b + one / l;
          }
        }

        point.size = one / (b * l * l);

        return true;
      });

      point.log10_size = log10_abs(norm(point.size)) / 2.0;

      const double tolerance { point.log10_size - 3.0 };

      const auto first = std::find_if(magnitudes.cbegin(), magnitudes.cend(), [tolerance](const double m) { return m < tolerance; });

      return (first == magnitudes.cend()) || (first == (magnitudes.cend() - 1));
    }
  };

  } // namespace ckormanyos::mandelbrot

#endif // MANDELBROT_MANDELBROT_DEEP_POINT_FINDER_H
