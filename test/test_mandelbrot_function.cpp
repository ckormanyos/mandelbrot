///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

// Check the function generator against the trivial generator for z^2 + c,
// and check its handling of a step that cannot be evaluated.

#include <mandelbrot/mandelbrot_generator_function.h>
#include <mandelbrot/mandelbrot_generator_trivial.h>

#include <complex>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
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

} // namespace

auto main() -> int // NOLINT(bugprone-exception-escape)
{
  const config_type full_view(-2.0, 0.5, -1.25, 1.25, max_iterations);
  const config_type seahorses(-0.7533, -0.7433, 0.1057, 0.1157, max_iterations);

  const bool result_full     { matches_trivial(full_view) };
  const bool result_seahorse { matches_trivial(seahorses) };
  const bool result_failed   { failed_step_is_not_escaped(full_view) };

  std::cout << "result_full    : " << std::boolalpha << result_full     << std::endl;
  std::cout << "result_seahorse: " << std::boolalpha << result_seahorse << std::endl;
  std::cout << "result_failed  : " << std::boolalpha << result_failed   << std::endl;

  return ((result_full && result_seahorse && result_failed) ? 0 : 1);
}
