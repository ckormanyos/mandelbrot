///////////////////////////////////////////////////////////////////////////////
// Copyright Salvatore Pennacchio 2026.
// Portions copyright Sebastian Streubel 2024.
// Portions copyright Christopher Kormanyos 2024 - 2025.
// Distributed under the Boost Software License,
// Version 1.0. (See accompanying file LICENSE_1_0.txt
// or copy at http://www.boost.org/LICENSE_1_0.txt)
//

#ifndef MANDELBROT_MANDELBROT_GENERATOR_PERTURBATIVE_SA_H
  #define MANDELBROT_MANDELBROT_GENERATOR_PERTURBATIVE_SA_H

  #include <mandelbrot/mandelbrot_generator.h>

  #include <algorithm>
  #include <atomic>
  #include <cmath>
  #include <cstddef>
  #include <cstdint>
  #include <limits>
  #include <sstream>
  #include <vector>

  #if (defined(MANDELBROT_CXX_VERSION) && (MANDELBROT_CXX_VERSION >= 201703L))
  namespace ckormanyos::mandelbrot {
  #else
  namespace ckormanyos { namespace mandelbrot { // NOLINT(modernize-concat-nested-namespaces)
  #endif

  namespace detail {

  struct float_exp
  {
    double       m { 0.0 }; // NOLINT(misc-non-private-member-variables-in-classes)
    std::int64_t e { INT64_C(0) }; // NOLINT(misc-non-private-member-variables-in-classes)

    float_exp() = default;

    float_exp(const double mant, const std::int64_t expo) : m(mant), e(expo) { normalize(); } // NOLINT(bugprone-easily-swappable-parameters)

    auto normalize() -> void
    {
      if(m == 0.0) { e = INT64_C(0); return; }

      int n { 0 };
      m  = std::frexp(m, &n);
      e += static_cast<std::int64_t>(n);
    }

    template<typename NumericType>
    static auto from(const NumericType& value) -> float_exp
    {
      using std::frexp;

      int n { 0 };
      const NumericType mant = frexp(value, &n);

      return { static_cast<double>(mant), static_cast<std::int64_t>(n) };
    }

    template<typename NumericType>
    auto to() const -> NumericType
    {
      using std::ldexp;

      return NumericType(ldexp(NumericType(m), static_cast<int>(e)));
    }

    MANDELBROT_NODISCARD auto to_double() const -> double { return std::ldexp(m, static_cast<int>(e)); }

    friend auto operator*(const float_exp& a, const float_exp& b) -> float_exp { return { a.m * b.m, a.e + b.e }; }

    friend auto operator+(const float_exp& a, const float_exp& b) -> float_exp
    {
      if(a.m == 0.0) { return b; }
      if(b.m == 0.0) { return a; }

      const std::int64_t diff { a.e - b.e };

      if(diff > INT64_C(60))  { return a; }
      if(diff < INT64_C(-60)) { return b; }

      return (diff >= INT64_C(0))
        ? float_exp(a.m + std::ldexp(b.m, static_cast<int>(-diff)), a.e)
        : float_exp(std::ldexp(a.m, static_cast<int>(diff)) + b.m, b.e);
    }

    friend auto operator-(const float_exp& a, const float_exp& b) -> float_exp { return a + float_exp(-b.m, b.e); }
  };

  struct complex_exp
  {
    float_exp re; // NOLINT(misc-non-private-member-variables-in-classes)
    float_exp im; // NOLINT(misc-non-private-member-variables-in-classes)

    complex_exp() = default;

    complex_exp(const float_exp& r, const float_exp& i) : re(r), im(i) { } // NOLINT(bugprone-easily-swappable-parameters)

    friend auto operator+(const complex_exp& a, const complex_exp& b) -> complex_exp { return { a.re + b.re, a.im + b.im }; }

    friend auto operator*(const complex_exp& a, const complex_exp& b) -> complex_exp
    {
      return { (a.re * b.re) - (a.im * b.im), (a.re * b.im) + (a.im * b.re) };
    }

    MANDELBROT_NODISCARD auto top() const -> std::int64_t
    {
      if((re.m == 0.0) && (im.m == 0.0)) { return (std::numeric_limits<std::int64_t>::min)() / INT64_C(2); }
      if(re.m == 0.0) { return im.e; }
      if(im.m == 0.0) { return re.e; }

      return (std::max)(re.e, im.e);
    }
  };

  } // namespace detail

  struct perturbative_sa_options
  {
    bool use_series_approximation { true };
    bool use_causal_cone          { false };
    bool use_periodicity_check    { false };
  };

  template<typename CoordPntNumericType,
           typename IterateNumericType = detail::iterate_numeric_default_type>
  class mandelbrot_generator_perturbative_sa final : public mandelbrot_generator<CoordPntNumericType, IterateNumericType> // NOLINT(cppcoreguidelines-special-member-functions,hicpp-special-member-functions)
  {
  private:
    using base_class_type = mandelbrot_generator<CoordPntNumericType, IterateNumericType>;

    using mandelbrot_config_type = typename base_class_type::mandelbrot_config_type;

    using my_coord_pnt_numeric_type = typename base_class_type::my_coord_pnt_numeric_type;

  public:
    using my_iteration_numeric_type = typename base_class_type::my_iteration_numeric_type;

    static_assert(std::numeric_limits<my_iteration_numeric_type>::digits10 <= std::numeric_limits<my_coord_pnt_numeric_type>::digits10,
                  "Error: The iteration digits10 must be less than or equal to the coordinate digits10. Check config.");

    explicit mandelbrot_generator_perturbative_sa(const mandelbrot_config_type& config)
      : base_class_type(config) { }

    mandelbrot_generator_perturbative_sa() = delete;

    mandelbrot_generator_perturbative_sa(const mandelbrot_generator_perturbative_sa&) = delete;
    mandelbrot_generator_perturbative_sa(mandelbrot_generator_perturbative_sa&&) noexcept = delete;

    ~mandelbrot_generator_perturbative_sa() override = default; // LCOV_EXCL_LINE

    auto operator=(const mandelbrot_generator_perturbative_sa&) -> mandelbrot_generator_perturbative_sa& = delete;
    auto operator=(mandelbrot_generator_perturbative_sa&&) noexcept -> mandelbrot_generator_perturbative_sa& = delete;

    auto set_options(const perturbative_sa_options& options) noexcept -> void { my_options = options; }

    MANDELBROT_NODISCARD auto skipped_iterations() const noexcept -> std::size_t { return my_skip; }
    MANDELBROT_NODISCARD auto series_rejected_pixels() const noexcept -> std::size_t { return my_rejected.load(); }
    MANDELBROT_NODISCARD auto periodic_pixels() const noexcept -> std::size_t { return my_periodic.load(); }

    auto generate_mandelbrot_image_engine(std::vector<my_iteration_numeric_type>& x_coord,
                                          std::vector<my_iteration_numeric_type>& y_coord,
                                          const mandelbrot_text_output_base& my_text_output) -> void override
    {
      const std::size_t max_iter { base_class_type::get_iterations() };

      reference_type ref { };

      ref.re.resize(max_iter + 1U, static_cast<my_iteration_numeric_type>(UINT8_C(0)));
      ref.im.resize(max_iter + 1U, static_cast<my_iteration_numeric_type>(UINT8_C(0)));
      ref.re_d.resize(max_iter + 1U, 0.0);
      ref.im_d.resize(max_iter + 1U, 0.0);

      const auto& config_object { base_class_type::get_mandelbrot_config_object() };

      const my_coord_pnt_numeric_type
        x_center
        {
          static_cast<my_coord_pnt_numeric_type>
          (
              (config_object.x_lo() + config_object.x_hi())
            / static_cast<my_coord_pnt_numeric_type>(UINT8_C(2))
          )
        };

      const my_coord_pnt_numeric_type
        y_center
        {
          static_cast<my_coord_pnt_numeric_type>
          (
              (config_object.y_lo() + config_object.y_hi())
            / static_cast<my_coord_pnt_numeric_type>(UINT8_C(2))
          )
        };

      std::size_t ref_length { 0U };

      {
        my_coord_pnt_numeric_type zr  { static_cast<unsigned>(UINT8_C(0)) };
        my_coord_pnt_numeric_type zi  { static_cast<unsigned>(UINT8_C(0)) };
        my_coord_pnt_numeric_type zr2 { static_cast<unsigned>(UINT8_C(0)) };
        my_coord_pnt_numeric_type zi2 { static_cast<unsigned>(UINT8_C(0)) };

        while((ref_length < max_iter) && ((zr2 + zi2) < base_class_type::four_coord_pnt())) // NOLINT(altera-id-dependent-backward-branch)
        {
          zi *= zr;

          zi += (zi + y_center);
          zr = (zr2 - zi2) + x_center;

          zr2 = zr * zr;
          zi2 = zi * zi;

          ++ref_length;

          ref.re[ref_length] = static_cast<my_iteration_numeric_type>(zr);
          ref.im[ref_length] = static_cast<my_iteration_numeric_type>(zi);
          ref.re_d[ref_length] = static_cast<double>(ref.re[ref_length]);
          ref.im_d[ref_length] = static_cast<double>(ref.im[ref_length]);
        }
      }

      {
        my_iteration_numeric_type x_val { config_object.x_lo() - x_center };
        my_iteration_numeric_type y_val { config_object.y_hi() - y_center };

        const my_iteration_numeric_type dx { static_cast<my_iteration_numeric_type>(config_object.step_x()) };
        const my_iteration_numeric_type dy { static_cast<my_iteration_numeric_type>(config_object.step_y()) };

        for(auto& x_pnt : x_coord) { x_pnt = x_val; x_val += dx; }
        for(auto& y_pnt : y_coord) { y_pnt = y_val; y_val -= dy; }
      }

      std::vector<detail::float_exp> x_exp(x_coord.size());
      std::vector<detail::float_exp> y_exp(y_coord.size());

      for(std::size_t i { 0U }; i < x_coord.size(); ++i) { x_exp[i] = detail::float_exp::from(x_coord[i]); }
      for(std::size_t j { 0U }; j < y_coord.size(); ++j) { y_exp[j] = detail::float_exp::from(y_coord[j]); }

      const bool is_deep { (!x_exp.empty()) && (!y_exp.empty()) && (delta_max_top(x_exp, y_exp) < deep_zoom_exponent()) };

      const series_type series { is_deep ? make_series(ref, x_exp, y_exp, ref_length) : series_type { } };

      my_skip = series.skip;
      my_rejected.store(0U);
      my_periodic.store(0U);

      std::atomic_flag mandelbrot_iteration_lock { };

      std::size_t unordered_parallel_row_count { static_cast<std::size_t>(UINT8_C(0)) };

      my_concurrency::parallel_for
      (
        static_cast<std::size_t>(UINT8_C(0)),
        y_coord.size(),
        [&mandelbrot_iteration_lock, &unordered_parallel_row_count, &my_text_output, &x_coord, &y_coord, &x_exp, &y_exp, &ref, &series, &is_deep, this](std::size_t j_row) -> void
        {
          while(mandelbrot_iteration_lock.test_and_set())
          {
          }

          {
            ++unordered_parallel_row_count;

            const float percent = (100.0F * static_cast<float>(unordered_parallel_row_count))
                                  / static_cast<float>(y_coord.size());

            std::stringstream strm { };

            strm << "Calculating Mandelbrot image at row "
                 << unordered_parallel_row_count
                 << " of "
                 << y_coord.size()
                 << ". Total processed so far: "
                 << std::fixed
                 << std::setprecision(1)
                 << percent
                 << "%. Have patience.\r";

            static_cast<void>(my_text_output.write(strm.str()));
          }

          mandelbrot_iteration_lock.clear();

          auto& iteration_matrix = base_class_type::get_mandelbrot_iteration_matrix();

          auto& color_histogram = base_class_type::get_mandelbrot_color_histogram();

          for(std::size_t i_col { 0U }; i_col < x_coord.size(); ++i_col)
          {
            const std::size_t iteration_result
            {
              is_deep
                ? iterate_pixel(ref, series, detail::complex_exp(x_exp[i_col], y_exp[j_row]), x_coord[i_col], y_coord[j_row])
                : iterate_tail(ref,
                               0U,
                               static_cast<my_iteration_numeric_type>(UINT8_C(0)),
                               static_cast<my_iteration_numeric_type>(UINT8_C(0)),
                               x_coord[i_col],
                               y_coord[j_row])
            };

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
    struct reference_type
    {
      std::vector<my_iteration_numeric_type> re   { };
      std::vector<my_iteration_numeric_type> im   { };
      std::vector<double>                    re_d { };
      std::vector<double>                    im_d { };
    };

    struct series_type
    {
      std::size_t         skip { 0U };
      detail::complex_exp a;
      detail::complex_exp b;
      detail::complex_exp c;
    };

    perturbative_sa_options  my_options  { }; // NOLINT(readability-identifier-naming)
    std::size_t              my_skip     { 0U }; // NOLINT(readability-identifier-naming)
    std::atomic<std::size_t> my_rejected { 0U }; // NOLINT(readability-identifier-naming)
    std::atomic<std::size_t> my_periodic { 0U }; // NOLINT(readability-identifier-naming)

    static constexpr auto deep_zoom_exponent() noexcept -> std::int64_t { return INT64_C(-500); }

    static auto delta_max_top(const std::vector<detail::float_exp>& x_exp,
                              const std::vector<detail::float_exp>& y_exp) -> std::int64_t
    {
      return
        (std::max)
        (
          (std::max)(detail::complex_exp(x_exp.front(), y_exp.front()).top(), detail::complex_exp(x_exp.back(), y_exp.back()).top()),
          (std::max)(detail::complex_exp(x_exp.front(), y_exp.back()).top(),  detail::complex_exp(x_exp.back(), y_exp.front()).top())
        ) + INT64_C(1);
    }

    auto make_series(const reference_type& ref,
                     const std::vector<detail::float_exp>& x_exp,
                     const std::vector<detail::float_exp>& y_exp,
                     const std::size_t ref_length) const -> series_type
    {
      series_type result { };

      if(!my_options.use_series_approximation) { return result; }

      const std::int64_t dmax_top { delta_max_top(x_exp, y_exp) };

      const detail::complex_exp one(detail::float_exp(1.0, INT64_C(0)), detail::float_exp());
      const detail::complex_exp two(detail::float_exp(2.0, INT64_C(0)), detail::float_exp());

      detail::complex_exp a { };
      detail::complex_exp b { };
      detail::complex_exp c { };

      for(std::size_t k { 0U }; (k + 1U) < ref_length; ++k)
      {
        const detail::complex_exp two_z
        {
          two * detail::complex_exp(detail::float_exp(ref.re_d[k], INT64_C(0)), detail::float_exp(ref.im_d[k], INT64_C(0)))
        };

        const detail::complex_exp next_a { (two_z * a) + one };
        const detail::complex_exp next_b { (two_z * b) + (a * a) };
        const detail::complex_exp next_c { (two_z * c) + (two * (a * b)) };

        a = next_a;
        b = next_b;
        c = next_c;

        const bool is_valid { (c.top() + (INT64_C(2) * dmax_top)) < (a.top() - INT64_C(18)) };

        if(!is_valid) { break; }

        result.skip = k + 1U;
        result.a    = a;
        result.b    = b;
        result.c    = c;
      }

      return result;
    }

    auto iterate_pixel(const reference_type& ref,
                       const series_type& series,
                       const detail::complex_exp& d_exp,
                       const my_iteration_numeric_type& dx,
                       const my_iteration_numeric_type& dy) -> std::size_t
    {
      const std::size_t max_iter { base_class_type::get_iterations() };

      detail::complex_exp e { };

      std::size_t k { 0U };

      if(series.skip > 0U)
      {
        const detail::complex_exp d2 { d_exp * d_exp };
        const detail::complex_exp d3 { d2 * d_exp };

        const detail::complex_exp e_series { (series.a * d_exp) + (series.b * d2) + (series.c * d3) };

        if(my_options.use_causal_cone && is_outside_cone(e_series.re.to_double(), e_series.im.to_double(), ref.re_d[series.skip], ref.im_d[series.skip]))
        {
          ++my_rejected;
        }
        else
        {
          e = e_series;
          k = series.skip;
        }
      }

      const detail::float_exp two(2.0, INT64_C(0));

      double      saved_re    { 0.0 };
      double      saved_im    { 0.0 };
      double      saved_er    { 0.0 };
      double      saved_ei    { 0.0 };
      std::size_t period      { 1U };
      std::size_t period_step { 0U };

      while(k < max_iter) // NOLINT(altera-id-dependent-backward-branch)
      {
        const detail::float_exp zr(ref.re_d[k], INT64_C(0));
        const detail::float_exp zi(ref.im_d[k], INT64_C(0));

        const detail::float_exp next_re { ((((two * zr) + e.re) * e.re) - (((two * zi) + e.im) * e.im)) + d_exp.re };
        const detail::float_exp next_im { (two * (((zr * e.im) + (zi * e.re)) + (e.re * e.im))) + d_exp.im };

        e.re = next_re;
        e.im = next_im;

        ++k;

        const double er { e.re.to_double() };
        const double ei { e.im.to_double() };

        const double total_re { ref.re_d[k] + er };
        const double total_im { ref.im_d[k] + ei };

        if(((total_re * total_re) + (total_im * total_im)) >= escape_radius_squared()) { return k; }

        if(my_options.use_causal_cone && is_outside_cone(er, ei, ref.re_d[k], ref.im_d[k]))
        {
          return iterate_tail(ref, k, e.re.template to<my_iteration_numeric_type>(), e.im.template to<my_iteration_numeric_type>(), dx, dy);
        }

        if(my_options.use_periodicity_check)
        {
          const double diff_re { (ref.re_d[k] - saved_re) + (er - saved_er) };
          const double diff_im { (ref.im_d[k] - saved_im) + (ei - saved_ei) };

          if(((diff_re * diff_re) + (diff_im * diff_im)) < periodicity_tolerance_squared())
          {
            ++my_periodic;

            return max_iter;
          }

          if(++period_step == period)
          {
            saved_re    = ref.re_d[k];
            saved_im    = ref.im_d[k];
            saved_er    = er;
            saved_ei    = ei;
            period     *= 2U;
            period_step = 0U;
          }
        }
      }

      return max_iter;
    }

    static constexpr auto escape_radius_squared() noexcept -> double { return 4.0; } // NOLINT(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
    static constexpr auto periodicity_tolerance_squared() noexcept -> double { return 1.0E-26; } // NOLINT(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)
    static constexpr auto cone_ratio_squared() noexcept -> double { return 0.25; } // NOLINT(cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers)

    static auto is_outside_cone(const double er, const double ei, const double zr, const double zi) noexcept -> bool
    {
      return (((er * er) + (ei * ei)) > (cone_ratio_squared() * ((zr * zr) + (zi * zi))));
    }

    auto iterate_tail(const reference_type& ref,
                      std::size_t k,
                      my_iteration_numeric_type er, // NOLINT(bugprone-easily-swappable-parameters)
                      my_iteration_numeric_type ei, // NOLINT(bugprone-easily-swappable-parameters)
                      const my_iteration_numeric_type& dx, // NOLINT(bugprone-easily-swappable-parameters)
                      const my_iteration_numeric_type& dy) const -> std::size_t
    {
      const std::size_t max_iter { base_class_type::get_iterations() };

      my_iteration_numeric_type zer { er };
      my_iteration_numeric_type zei { ei };

      zer *= (ref.re[k] * static_cast<unsigned>(UINT8_C(2))) + er;
      zei *= (ref.im[k] * static_cast<unsigned>(UINT8_C(2))) + ei;

      while(k < max_iter) // NOLINT(altera-id-dependent-backward-branch)
      {
        ei *= (er + ref.re[k]);
        ei += (ref.im[k] * er);
        ei += ei + dy;
        er  = zer - zei + dx;

        ++k;

        zer  = er;
        zer *= (ref.re[k] * static_cast<unsigned>(UINT8_C(2))) + er;

        zei  = ei;
        zei *= (ref.im[k] * static_cast<unsigned>(UINT8_C(2))) + ei;

        const my_iteration_numeric_type quad_length { (zer + (ref.re[k] * ref.re[k])) + (zei + (ref.im[k] * ref.im[k])) };

        if(!(quad_length < base_class_type::four_iteration())) { return k; }
      }

      return max_iter;
    }
  };

  #if (defined(MANDELBROT_CXX_VERSION) && (MANDELBROT_CXX_VERSION >= 201703L))
  } // namespace ckormanyos::mandelbrot
  #else
  } // namespace mandelbrot
  } // namespace ckormanyos
  #endif

#endif // MANDELBROT_MANDELBROT_GENERATOR_PERTURBATIVE_SA_H
