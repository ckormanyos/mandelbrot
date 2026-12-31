///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef MANDELBROT_MANDELBROT_GENERATOR_FUNCTION_H
  #define MANDELBROT_MANDELBROT_GENERATOR_FUNCTION_H

  #include <mandelbrot/cfg/mandelbrot_cfg_forward.h>
  #include <mandelbrot/mandelbrot_generator.h>

  #include <concurrency/parallel_for.h>

  #include <atomic>
  #include <complex>
  #include <cstddef>
  #include <cstdint>
  #include <iomanip>
  #include <sstream>
  #include <type_traits>
  #include <utility>
  #include <vector>

  namespace ckormanyos::mandelbrot {

  // This class generates the rows of the escape-time iteration of a general
  // map in double-precision complex arithmetic. The iteration starts at z = 0,
  // and c is the point of the pixel.
  //
  // The step callable has the signature
  //   bool(std::complex<double>& z, const std::complex<double>& c)
  // and replaces z with the next point of the orbit. It returns false if it
  // cannot evaluate the map, in which case the pixel is recorded as one that
  // has not escaped.
  //
  // The escaped callable has the signature
  //   bool(const std::complex<double>& z)
  // and holds the escape rule, which depends on the map.
  //
  // Both callables are invoked concurrently from several threads.
  template<typename CoordPntNumericType,
           typename IterateNumericType,
           typename StepFunctionType,
           typename EscapedFunctionType>
  class mandelbrot_generator_function final // NOLINT(cppcoreguidelines-special-member-functions,hicpp-special-member-functions)
    : public mandelbrot_generator<CoordPntNumericType, IterateNumericType>
  {
  private:
    static_assert(   std::is_same<CoordPntNumericType, double>::value
                  && std::is_same<IterateNumericType,  double>::value,
                  "Error: The function generator requires double coordinate and iteration types");

    using base_class_type = mandelbrot_generator<CoordPntNumericType, IterateNumericType>;

    using mandelbrot_config_type = typename base_class_type::mandelbrot_config_type;

  public:
    using my_iteration_numeric_type = typename base_class_type::my_iteration_numeric_type;

    explicit mandelbrot_generator_function(const mandelbrot_config_type& config,
                                           StepFunctionType              step_function,
                                           EscapedFunctionType           escaped_function)
      : base_class_type    (config),
        my_step_function   (std::move(step_function)),
        my_escaped_function(std::move(escaped_function)) { }

    mandelbrot_generator_function() = delete;

    mandelbrot_generator_function(const mandelbrot_generator_function&) = delete;
    mandelbrot_generator_function(mandelbrot_generator_function&&) noexcept = delete;

    ~mandelbrot_generator_function() override = default; // LCOV_EXCL_LINE

    auto operator=(const mandelbrot_generator_function&) -> mandelbrot_generator_function& = delete;
    auto operator=(mandelbrot_generator_function&&) noexcept -> mandelbrot_generator_function& = delete;

    auto generate_mandelbrot_image_engine(std::vector<my_iteration_numeric_type>& x_coord,
                                          std::vector<my_iteration_numeric_type>& y_coord,
                                          const mandelbrot_text_output_base& my_text_output) -> void override
    {
      // Initialize the x-y coordinates.
      {
        const auto& config_object { base_class_type::get_mandelbrot_config_object() };

        my_iteration_numeric_type x_val { config_object.x_lo() };
        my_iteration_numeric_type y_val { config_object.y_hi() };

        const my_iteration_numeric_type dx { config_object.step_x() };
        const my_iteration_numeric_type dy { config_object.step_y() };

        for(auto& x_pnt : x_coord) { x_pnt = x_val; x_val += dx; }
        for(auto& y_pnt : y_coord) { y_pnt = y_val; y_val -= dy; }
      }

      std::atomic_flag mandelbrot_iteration_lock { };

      std::size_t unordered_parallel_row_count { static_cast<std::size_t>(UINT8_C(0)) };

      my_concurrency::parallel_for
      (
        static_cast<std::size_t>(UINT8_C(0)),
        y_coord.size(),
        [&mandelbrot_iteration_lock, &unordered_parallel_row_count, &my_text_output, &x_coord, &y_coord, this](std::size_t j_row)
        {
          while(mandelbrot_iteration_lock.test_and_set())
          {
            // Wait to acquire the lock.
          }

          {
            ++unordered_parallel_row_count;

            const float
              percent
              {
                  (100.0F * static_cast<float>(unordered_parallel_row_count))
                / static_cast<float>(y_coord.size())
              };

            std::stringstream strm { };

            strm << "Calculating function image at row "
                 << unordered_parallel_row_count
                 << " of "
                 << y_coord.size()
                 << ". Total processed so far: "
                 << std::fixed
                 << std::setprecision(1)
                 << percent
                 << "%. Have patience.\r";

            const std::string str_calc { strm.str() };

            static_cast<void>(my_text_output.write(str_calc));
          }

          mandelbrot_iteration_lock.clear();

          auto& iteration_matrix = base_class_type::get_mandelbrot_iteration_matrix();

          auto& color_histogram = base_class_type::get_mandelbrot_color_histogram();

          for(auto   i_col = static_cast<std::size_t>(UINT8_C(0));
                     i_col < x_coord.size(); // NOLINT(altera-id-dependent-backward-branch)
                   ++i_col)
          {
            const std::complex<double> c { x_coord[i_col], y_coord[j_row] };

            std::complex<double> z { };

            auto iteration_result = static_cast<std::size_t>(UINT8_C(0));

            while((iteration_result < base_class_type::get_iterations()) && (!my_escaped_function(z))) // NOLINT(altera-id-dependent-backward-branch)
            {
              if(!my_step_function(z, c))
              {
                iteration_result = base_class_type::get_iterations();

                break;
              }

              ++iteration_result;
            }

            using local_matrix_value_type = typename base_class_type::my_iteration_matrix_value_type;

            iteration_matrix[i_col][j_row] = static_cast<local_matrix_value_type>(iteration_result);

            std::atomic<std::uint_fast32_t>*
              ptr_hist
              {
                static_cast<std::atomic<std::uint_fast32_t>*>
                (
                  static_cast<void*>(&color_histogram[iteration_result])
                )
              };

            std::atomic_fetch_add(ptr_hist, static_cast<std::uint_fast32_t>(UINT8_C(1)));
          }
        }
      );
    }

  private:
    const StepFunctionType    my_step_function;    // NOLINT(readability-identifier-naming)
    const EscapedFunctionType my_escaped_function; // NOLINT(readability-identifier-naming)
  };

  } // namespace ckormanyos::mandelbrot

#endif // MANDELBROT_MANDELBROT_GENERATOR_FUNCTION_H
