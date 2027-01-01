///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2027.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef MANDELBROT_MANDELBROT_FUNCTION_MITTAG_LEFFLER_H
  #define MANDELBROT_MANDELBROT_FUNCTION_MITTAG_LEFFLER_H

  #include <array>
  #include <cmath>
  #include <complex>
  #include <cstddef>
  #include <limits>
  #include <vector>

  namespace ckormanyos::mandelbrot {

  namespace detail_mittag_leffler {

  constexpr double pi { 3.14159265358979323846 };

  // The logarithm of the gamma function with the Lanczos approximation (g = 7)
  // and the reflection formula for real parts below 1/2.
  inline auto log_gamma(std::complex<double> z) -> std::complex<double>
  {
    constexpr std::array<double, 9U> p
    {
        0.99999999999980993,     676.5203681218851,     -1259.1392167224028,
      771.32342877765313,       -176.61502916214059,       12.507343278686905,
       -0.13857109526572012,       9.9843695780195716e-6,   1.5056327351493116e-7
    };

    if(z.real() < 0.5)
    {
      const std::complex<double> i(0.0, 1.0);
      const double s { (z.imag() >= 0.0) ? 1.0 : -1.0 };
      const std::complex<double> w(z.real() - (2.0 * std::round(0.5 * z.real())), z.imag());

      const std::complex<double> log_sin_pi
      {
        (-s * i * pi * w) + std::log(0.5 * s * i) + std::log(1.0 - std::exp(2.0 * s * i * pi * w))
      };

      return std::log(pi) - log_sin_pi - log_gamma(1.0 - z);
    }

    z -= 1.0;

    std::complex<double> x { p[0U] };

    for(std::size_t k = 1U; k < p.size(); ++k)
    {
      x += p[k] / (z + static_cast<double>(k));
    }

    const std::complex<double> t { z + 7.5 };

    return 0.91893853320467274178 + ((z + 0.5) * std::log(t)) - t + std::log(x);
  }

  } // namespace detail_mittag_leffler

  // The step callable of the map E_alpha(z) + c, where E_alpha is the
  // Mittag-Leffler function and 0 < alpha <= 1, for use with
  // mandelbrot_generator_function.
  //
  // E_alpha is computed with one of three formulas, chosen by the argument:
  // the power series, the asymptotic expansion, or a Mellin-Barnes integral.
  // In that integral the gamma factors depend only on alpha and not on the
  // argument. They are computed once, in the constructor, and kept in a table.
  // After construction the object is not modified, so it can be called from
  // several threads.
  class mandelbrot_function_mittag_leffler_step
  {
  public:
    explicit mandelbrot_function_mittag_leffler_step(const double alpha)
      : my_alpha (alpha),
        my_series(series_terms),
        my_table (static_cast<std::size_t>((2 * table_top) + 1))
    {
      using detail_mittag_leffler::pi;

      for(std::size_t k = 0U; k < my_series.size(); ++k)
      {
        my_series[k] = std::exp(-std::lgamma((alpha * static_cast<double>(k)) + 1.0));
      }

      for(int j = -table_top; j <= table_top; ++j)
      {
        const double y { static_cast<double>(j) * table_step };

        const double abs_pi_y { std::fabs(pi * y) };

        const double log_cosh { (abs_pi_y > 20.0) ? abs_pi_y - std::log(2.0) : std::log(std::cosh(abs_pi_y)) };

        my_table[static_cast<std::size_t>(j + table_top)] =
          std::exp(std::log(pi) - log_cosh - detail_mittag_leffler::log_gamma(1.0 + (alpha * std::complex<double>(-0.5, y))));
      }
    }

    auto operator()(std::complex<double>& z, const std::complex<double>& c) const -> bool
    {
      const std::complex<double> value { evaluate(z) };

      if((!std::isfinite(value.real())) || (!std::isfinite(value.imag())))
      {
        return false;
      }

      z = value + c;

      return true;
    }

    // E_alpha(w). The result is not finite if it cannot be computed.
    auto evaluate(const std::complex<double>& w) const -> std::complex<double>
    {
      if(my_alpha == 1.0) { return std::exp(w); }

      const double r     { std::abs(w) };
      const double grown { std::pow(r, 1.0 / my_alpha) };

      if(grown <= 6.0) { return series(w); }

      // The error of the asymptotic expansion is about exp(-grown).
      if(grown > 36.0) { return asymptotic(w); }

      if(std::fabs(std::arg(-w)) < ((detail_mittag_leffler::pi * (1.0 - (my_alpha / 2.0))) - margin))
      {
        const std::complex<double> value { integral(-w) };

        if(std::isfinite(value.real()) && std::isfinite(value.imag())) { return value; }
      }

      return ((grown <= 18.0) ? series(w) : asymptotic(w));
    }

  private:
    static constexpr std::size_t series_terms { 2000U };
    static constexpr double      table_step   { 1.0 / 16.0 };
    static constexpr double      margin       { 0.15 };
    static constexpr int         table_top    { 4481 };

    double                            my_alpha;  // NOLINT(readability-identifier-naming)
    std::vector<double>               my_series; // NOLINT(readability-identifier-naming)
    std::vector<std::complex<double>> my_table;  // NOLINT(readability-identifier-naming)

    auto series(const std::complex<double>& w) const -> std::complex<double>
    {
      std::complex<double> sum   { 0.0 };
      std::complex<double> power { 1.0 };

      int small_terms { 0 };

      for(std::size_t k = 0U; (k < my_series.size()) && (small_terms < 3); ++k)
      {
        const std::complex<double> term { power * my_series[k] };

        sum += term;

        small_terms = ((std::norm(term) <= (1.0e-34 * std::norm(sum))) ? small_terms + 1 : 0);

        power *= w;
      }

      return ((small_terms < 3) ? std::complex<double>(std::numeric_limits<double>::quiet_NaN()) : sum);
    }

    auto asymptotic(const std::complex<double>& w) const -> std::complex<double>
    {
      std::complex<double> sum   { 0.0 };
      std::complex<double> power { 1.0 };

      // The terms are not monotonic, because 1/gamma(1 - alpha k) oscillates.
      // The sum is stopped by their envelope gamma(alpha k) / |w|^k instead.
      const double inverse_r { 1.0 / std::abs(w) };

      double inverse_r_k { 1.0 };
      double previous    { std::numeric_limits<double>::infinity() };

      for(int k = 1; k <= 150; ++k)
      {
        power /= w;

        inverse_r_k *= inverse_r;

        const double envelope { std::tgamma(my_alpha * static_cast<double>(k)) * inverse_r_k };

        if(envelope > previous) { break; }

        previous = envelope;

        const double x { 1.0 - (my_alpha * static_cast<double>(k)) };

        if((x <= 0.0) && (x == std::floor(x))) { continue; }

        sum -= power / std::tgamma(x);

        if(envelope < 1.0e-17) { break; }
      }

      if(std::fabs(std::arg(w)) < (0.75 * my_alpha * detail_mittag_leffler::pi))
      {
        sum += std::exp(std::pow(w, 1.0 / my_alpha)) / my_alpha;
      }

      return sum;
    }

    // E_alpha(-z) as the integral of the Mellin-Barnes representation along
    // the line with real part -1/2, with the trapezoidal rule.
    auto integral(const std::complex<double>& z) const -> std::complex<double>
    {
      const std::complex<double> log_z { std::log(z) };

      const double decay { (detail_mittag_leffler::pi * (1.0 - (0.5 * my_alpha))) - std::fabs(log_z.imag()) };

      const int count { static_cast<int>(std::ceil(42.0 / decay / table_step)) };

      const std::complex<double> up   { std::exp(std::complex<double>(0.0,  table_step) * log_z) };
      const std::complex<double> down { std::exp(std::complex<double>(0.0, -table_step) * log_z) };

      std::complex<double> sum { my_table[static_cast<std::size_t>(table_top)] };
      std::complex<double> p   { 1.0 };
      std::complex<double> q   { 1.0 };

      for(int j = 1; (j <= count) && (j <= table_top); ++j)
      {
        p *= up;
        q *= down;

        sum +=   (my_table[static_cast<std::size_t>(table_top + j)] * p)
               + (my_table[static_cast<std::size_t>(table_top - j)] * q);
      }

      return std::exp(-0.5 * log_z) * sum * (table_step / (2.0 * detail_mittag_leffler::pi));
    }
  };

  // The escape rule of the map E_alpha(z) + c. The orbit is taken to escape
  // when z lies in the sector |arg z| < alpha pi / 2, where E_alpha grows
  // exponentially, and the real part of z^(1/alpha) exceeds 50. This is a
  // rule of the picture, not a proof that the orbit never returns.
  class mandelbrot_function_mittag_leffler_escaped
  {
  public:
    explicit mandelbrot_function_mittag_leffler_escaped(const double alpha) : my_alpha(alpha) { }

    auto operator()(const std::complex<double>& z) const -> bool
    {
      const double angle { std::arg(z) };

      return (   (std::fabs(angle) < (0.5 * my_alpha * detail_mittag_leffler::pi))
              && ((std::pow(std::abs(z), 1.0 / my_alpha) * std::cos(angle / my_alpha)) > 50.0));
    }

  private:
    double my_alpha; // NOLINT(readability-identifier-naming)
  };

  } // namespace ckormanyos::mandelbrot

#endif // MANDELBROT_MANDELBROT_FUNCTION_MITTAG_LEFFLER_H
