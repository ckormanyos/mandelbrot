///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

// Check the function generator against the trivial generator for z^2 + c,
// check its handling of a step that cannot be evaluated, and check the map
// exp(z) + c against facts that hold on the real axis and by symmetry.

#include <mandelbrot/mandelbrot_function_exp.h>
#include <mandelbrot/mandelbrot_function_mittag_leffler.h>
#include <mandelbrot/mandelbrot_generator_function.h>
#include <mandelbrot/mandelbrot_generator_trivial.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

using config_type =
  ::ckormanyos::mandelbrot::mandelbrot_config<double,
                                              double,
                                              static_cast<std::uint_fast32_t>(UINT32_C(256))>;

constexpr auto max_iterations = static_cast<std::uint_fast32_t>(UINT32_C(512));

class silent_text_output final : public ::ckormanyos::mandelbrot::mandelbrot_text_output_base
{
public:
  silent_text_output() = default;

  MANDELBROT_NODISCARD auto write(const std::string&) const -> bool override { return true; }
};

template<typename GeneratorType>
auto run(GeneratorType& generator, const config_type& config) -> void
{
  std::vector<double> x_coord(config.integral_width());
  std::vector<double> y_coord(config.integral_height());

  const silent_text_output text_output { };

  generator.generate_mandelbrot_image_engine(x_coord, y_coord, text_output);
}

// The squares are stored before they are combined, as in the trivial
// generator. This keeps the compiler from fusing them differently.
const auto square_plus_c =
  [](std::complex<double>& z, const std::complex<double>& c) -> bool
  {
    const double zr2 { z.real() * z.real() };
    const double zi2 { z.imag() * z.imag() };

    double zi { z.imag() };

    zi *= z.real();
    zi += (zi + c.imag());

    z = std::complex<double> { (zr2 - zi2) + c.real(), zi };

    return true;
  };

const auto outside_radius_two =
  [](const std::complex<double>& z) -> bool
  {
    const double zr2 { z.real() * z.real() };
    const double zi2 { z.imag() * z.imag() };

    return (!((zr2 + zi2) < 4.0));
  };

auto matches_trivial(const config_type& config) -> bool
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  mandelbrot_generator_trivial<double> trivial(config);

  mandelbrot_generator_function<double, double, decltype(square_plus_c), decltype(outside_radius_two)>
    function(config, square_plus_c, outside_radius_two);

  run(trivial,  config);
  run(function, config);

  return (   (trivial.get_mandelbrot_iteration_matrix() == function.get_mandelbrot_iteration_matrix())
          && (trivial.get_mandelbrot_color_histogram()  == function.get_mandelbrot_color_histogram()));
}

auto failed_step_is_not_escaped(const config_type& config) -> bool
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  const auto cannot_evaluate = [](std::complex<double>&, const std::complex<double>&) -> bool { return false; };

  mandelbrot_generator_function<double, double, decltype(cannot_evaluate), decltype(outside_radius_two)>
    function(config, cannot_evaluate, outside_radius_two);

  run(function, config);

  const auto pixels =
    static_cast<std::uint_fast32_t>(config.integral_width() * config.integral_height());

  return (function.get_mandelbrot_color_histogram().back() == pixels);
}

// For real c the orbit of 0 stays real. The map exp(x) + c has a fixed point
// exactly if c <= -1, and then the orbit of 0 stays bounded. If c > -1, each
// step adds at least 1 + c, so the orbit escapes.
auto exp_on_real_axis(const double x_lo, const double x_hi, const bool expect_escape) -> bool
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  const config_type config(x_lo, x_hi, -0.5 * (x_hi - x_lo), 0.5 * (x_hi - x_lo), max_iterations);

  mandelbrot_generator_function<double, double, mandelbrot_function_exp_step, mandelbrot_function_exp_escaped>
    function(config, mandelbrot_function_exp_step { }, mandelbrot_function_exp_escaped { });

  std::vector<double> x_coord(config.integral_width());
  std::vector<double> y_coord(config.integral_height());

  const silent_text_output text_output { };

  function.generate_mandelbrot_image_engine(x_coord, y_coord, text_output);

  const auto& matrix = function.get_mandelbrot_iteration_matrix();

  auto row_of_axis = static_cast<std::size_t>(UINT8_C(0));

  for(auto j_row = static_cast<std::size_t>(UINT8_C(1)); j_row < y_coord.size(); ++j_row)
  {
    if(std::fabs(y_coord[j_row]) < std::fabs(y_coord[row_of_axis])) { row_of_axis = j_row; }
  }

  if(std::fabs(y_coord[row_of_axis]) > 1.0E-12) { return false; }

  for(auto i_col = static_cast<std::size_t>(UINT8_C(0)); i_col < x_coord.size(); ++i_col)
  {
    const bool escaped { static_cast<std::uint_fast32_t>(matrix[i_col][row_of_axis]) < max_iterations };

    if(escaped != expect_escape) { return false; }
  }

  return true;
}

// The map commutes with complex conjugation, so a view that is symmetric
// about the real axis has mirrored rows.
auto exp_is_mirrored() -> bool
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  const mandelbrot_function_exp_step    step    { };
  const mandelbrot_function_exp_escaped escaped { };

  for(int i = 0; i <= 200; ++i)
  {
    const std::complex<double> c { -3.0 + (0.02 * i), 0.015 * i };

    std::complex<double> z_up   { };
    std::complex<double> z_down { };

    for(int n = 0; n < 100; ++n)
    {
      if(escaped(z_up) || escaped(z_down)) { break; }

      static_cast<void>(step(z_up,   c));
      static_cast<void>(step(z_down, std::conj(c)));
    }

    if(!(z_down == std::conj(z_up))) { return false; }
  }

  return true;
}

// E_(1/2)(x) is exp(x^2) erfc(-x), which the standard library can evaluate.
auto mittag_leffler_half_matches_erfc() -> bool
{
  const ::ckormanyos::mandelbrot::mandelbrot_function_mittag_leffler_step step(0.5);

  for(int i = 0; i <= 160; ++i)
  {
    const double x { -5.0 + (0.05 * i) };

    const double control { std::exp(x * x) * std::erfc(-x) };

    const std::complex<double> value { step.evaluate(x) };

    if(std::abs(value - control) > (1.0E-9 * control)) { return false; }
  }

  return true;
}

// Values of E_0.8(z) computed with ball arithmetic (FLINT) from the power
// series. The points are chosen so that all the formulas are used.
auto mittag_leffler_matches_references() -> bool
{
  const ::ckormanyos::mandelbrot::mandelbrot_function_mittag_leffler_step step(0.8);

  const std::vector<std::pair<std::complex<double>, std::complex<double>>> table
  {
    { {   1.5,  1.0 }, {  0.92471206050062902047,      5.8302094434361552532      } },
    { {  -3.0,  2.0 }, {  0.060046335862149900624,     0.062990150252475732096    } },
    { {  -8.0,  4.0 }, {  0.023897589608045608597,     0.014180425857398790324    } },
    { {   2.5, -1.2 }, { -8.4194514160714798174,     -24.583089090202336520       } },
    { {  25.0,  3.0 }, { -1.0656868807620032674E+24,   1.7980244567073014772E+24  } },
    { { -40.0, -5.0 }, {  0.0055286756968814213928,   -0.00071337834520225948280  } }
  };

  for(const auto& entry : table)
  {
    if(std::abs(step.evaluate(entry.first) - entry.second) > (1.0E-9 * std::abs(entry.second))) { return false; }
  }

  return true;
}

// As for exp: E_alpha is positive and increasing on the real axis and
// E_alpha(0) = 1, so the orbit of 0 stays bounded if c <= -1 and escapes if
// c > -1.
auto mittag_leffler_on_real_axis(const double x_lo, const double x_hi, const bool expect_escape) -> bool
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  using small_config_type = mandelbrot_config<double, double, static_cast<std::uint_fast32_t>(UINT32_C(64))>;

  const small_config_type config(x_lo, x_hi, -0.5 * (x_hi - x_lo), 0.5 * (x_hi - x_lo), max_iterations);

  mandelbrot_generator_function<double, double, mandelbrot_function_mittag_leffler_step, mandelbrot_function_mittag_leffler_escaped>
    function(config, mandelbrot_function_mittag_leffler_step(0.5), mandelbrot_function_mittag_leffler_escaped(0.5));

  std::vector<double> x_coord(config.integral_width());
  std::vector<double> y_coord(config.integral_height());

  const silent_text_output text_output { };

  function.generate_mandelbrot_image_engine(x_coord, y_coord, text_output);

  const auto& matrix = function.get_mandelbrot_iteration_matrix();

  auto row_of_axis = static_cast<std::size_t>(UINT8_C(0));

  for(auto j_row = static_cast<std::size_t>(UINT8_C(1)); j_row < y_coord.size(); ++j_row)
  {
    if(std::fabs(y_coord[j_row]) < std::fabs(y_coord[row_of_axis])) { row_of_axis = j_row; }
  }

  if(std::fabs(y_coord[row_of_axis]) > 1.0E-12) { return false; }

  for(auto i_col = static_cast<std::size_t>(UINT8_C(0)); i_col < x_coord.size(); ++i_col)
  {
    const bool escaped { static_cast<std::uint_fast32_t>(matrix[i_col][row_of_axis]) < max_iterations };

    if(escaped != expect_escape) { return false; }
  }

  return true;
}

// E_alpha commutes with complex conjugation, so the orbits of c and of its
// conjugate escape at the same step.
auto mittag_leffler_is_mirrored() -> bool
{
  using namespace ::ckormanyos::mandelbrot; // NOLINT(google-build-using-namespace)

  const mandelbrot_function_mittag_leffler_step    step(0.8);
  const mandelbrot_function_mittag_leffler_escaped escaped(0.8);

  for(int i = 0; i <= 100; ++i)
  {
    const std::complex<double> c { -3.0 + (0.04 * i), 0.03 * i };

    std::complex<double> z_up   { };
    std::complex<double> z_down { };

    for(int n = 0; n < 40; ++n)
    {
      if(escaped(z_up) || escaped(z_down)) { break; }

      if(step(z_up, c) != step(z_down, std::conj(c))) { return false; }
    }

    if(escaped(z_up) != escaped(z_down)) { return false; }
  }

  return true;
}

} // namespace

auto main() -> int // NOLINT(bugprone-exception-escape)
{
  const config_type full_view(-2.0, 0.5, -1.25, 1.25, max_iterations);
  const config_type seahorses(-0.7533, -0.7433, 0.1057, 0.1157, max_iterations);

  const bool result_full     { matches_trivial(full_view) };
  const bool result_seahorse { matches_trivial(seahorses) };
  const bool result_failed   { failed_step_is_not_escaped(full_view) };
  const bool result_bounded  { exp_on_real_axis(-3.0, -1.01, false) };
  const bool result_escaped  { exp_on_real_axis(-0.9, 1.0, true) };
  const bool result_mirrored { exp_is_mirrored() };
  const bool result_ml_erfc  { mittag_leffler_half_matches_erfc() };
  const bool result_ml_table { mittag_leffler_matches_references() };
  const bool result_ml_low   { mittag_leffler_on_real_axis(-3.0, -1.01, false) };
  const bool result_ml_high  { mittag_leffler_on_real_axis(-0.9, 1.0, true) };
  const bool result_ml_conj  { mittag_leffler_is_mirrored() };

  std::cout << "result_full    : " << std::boolalpha << result_full     << std::endl;
  std::cout << "result_seahorse: " << std::boolalpha << result_seahorse << std::endl;
  std::cout << "result_failed  : " << std::boolalpha << result_failed   << std::endl;
  std::cout << "result_bounded : " << std::boolalpha << result_bounded  << std::endl;
  std::cout << "result_escaped : " << std::boolalpha << result_escaped  << std::endl;
  std::cout << "result_mirrored: " << std::boolalpha << result_mirrored << std::endl;
  std::cout << "result_ml_erfc : " << std::boolalpha << result_ml_erfc  << std::endl;
  std::cout << "result_ml_table: " << std::boolalpha << result_ml_table << std::endl;
  std::cout << "result_ml_low  : " << std::boolalpha << result_ml_low   << std::endl;
  std::cout << "result_ml_high : " << std::boolalpha << result_ml_high  << std::endl;
  std::cout << "result_ml_conj : " << std::boolalpha << result_ml_conj  << std::endl;

  const bool result_all
  {
       result_full && result_seahorse && result_failed
    && result_bounded && result_escaped && result_mirrored
    && result_ml_erfc && result_ml_table && result_ml_low && result_ml_high && result_ml_conj
  };

  return (result_all ? 0 : 1);
}
