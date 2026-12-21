export module Matrix;

import std;

import Assert;
import Number;
import Vector;

export namespace ikk
{
    enum struct [[nodiscard]] MatrixOrdering : std::uint8_t
    {
        RowMajor, ColumnMajor
    };

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O = MatrixOrdering::ColumnMajor>
    class [[nodiscard]] Mat final
    {
        static_assert(Rows >= 1 && Cols >= 1, "Matrix must have at least one row and column");
    public:
        enum struct Axis : std::uint8_t
        {
            Row, Column
        };

        template<Axis Axis>
        class [[nodiscard]] VecView final
        {
        public:
            inline static constexpr std::size_t Size = (Axis == Axis::Row) ? Cols : Rows;

            [[nodiscard]] inline constexpr VecView(Mat& matrix, std::size_t index) noexcept
                : m_matrix(&matrix), m_index(index)
            {
            }

            constexpr VecView(const VecView&) noexcept = delete;
            constexpr VecView(VecView&&) noexcept = default;

            constexpr VecView& operator=(const VecView&) noexcept = delete;
            constexpr VecView& operator=(VecView&&) noexcept = default;

            constexpr ~VecView() noexcept = default;

            inline constexpr const T& operator[](std::size_t i) const noexcept
            {
                return this->element(i);
            }

            inline constexpr T& operator[](std::size_t i) noexcept
            {
                return this->element(i);
            }

            inline constexpr operator Vec<Size, T>() const noexcept
            {
                Vec<Size, T> out{};
                for (std::size_t i = 0; i < Size; ++i)
                    out[i] = this->element(i);
                return out;
            }

            inline constexpr VecView& operator=(const Vec<Size, T>& vec) noexcept
            {
                for (std::size_t i = 0; i < Size; ++i)
                    this->element(i) = vec[i];
                return *this;
            }
        private:
            Mat* m_matrix = nullptr;
            std::size_t m_index = 0;

            inline constexpr T& element(std::size_t i) const noexcept
            {
                assert(i < Size);
                if constexpr (Axis == Axis::Row)
                    return (*this->m_matrix)[this->m_index, i];
                else
                    return (*this->m_matrix)[i, this->m_index];
            }
        };

        using Type = T;

        constexpr Mat() noexcept = default;
        explicit constexpr Mat(T value) noexcept;
        template<class... Args> requires (sizeof...(Args) == Rows * Cols && (Number<std::remove_cvref_t<Args>> && ...) && (std::is_constructible_v<T, Args> && ...))
        explicit constexpr Mat(Args&&... args) noexcept;

        constexpr Mat(const Mat&) noexcept = default;
        constexpr Mat(Mat&&) noexcept = default;

        constexpr Mat& operator=(const Mat&) noexcept = default;
        constexpr Mat& operator=(Mat&&) noexcept = default;

        template<MatrixOrdering U> requires (U != O)
        explicit constexpr Mat(const Mat<Rows, Cols, T, U>& other) noexcept;
        template<MatrixOrdering U> requires (U != O)
        explicit constexpr Mat(Mat<Rows, Cols, T, U>&& other) noexcept;

        template<MatrixOrdering U> requires (U != O)
        constexpr Mat& operator=(const Mat<Rows, Cols, T, U>& other) noexcept;
        template<MatrixOrdering U> requires (U != O)
        constexpr Mat& operator=(Mat<Rows, Cols, T, U>&& other) noexcept;

        constexpr ~Mat() noexcept = default;

        [[nodiscard]] static constexpr Mat Identity() noexcept requires (Rows == Cols);

        [[nodiscard]] constexpr const T& operator[](std::size_t row, std::size_t column) const noexcept;
        [[nodiscard]] constexpr T& operator[](std::size_t row, std::size_t column) noexcept;

        template<std::size_t RowIndex, std::size_t ColumnIndex>
        [[nodiscard]] constexpr const T& at() const noexcept;
        template<std::size_t RowIndex, std::size_t ColumnIndex>
        [[nodiscard]] constexpr T& at() noexcept;

        [[nodiscard]] constexpr const std::array<T, Rows * Cols>& data() const noexcept;
        [[nodiscard]] constexpr std::array<T, Rows * Cols>& data() noexcept;

        [[nodiscard]] constexpr Mat operator+(const Mat& rhs) const noexcept;
        [[nodiscard]] constexpr Mat operator-(const Mat& rhs) const noexcept;
        [[nodiscard]] constexpr Mat operator*(const Mat& rhs) const noexcept requires (Rows == Cols);
        [[nodiscard]] constexpr Mat operator/(const Mat& rhs) const noexcept requires (Rows == Cols);

        constexpr Mat& operator+=(const Mat& rhs) noexcept;
        constexpr Mat& operator-=(const Mat& rhs) noexcept;
        constexpr Mat& operator*=(const Mat& rhs) noexcept requires (Rows == Cols);
        constexpr Mat& operator/=(const Mat& rhs) noexcept requires (Rows == Cols);

        [[nodiscard]] constexpr Mat operator+(T scalar) const noexcept;
        [[nodiscard]] constexpr Mat operator-(T scalar) const noexcept;
        [[nodiscard]] constexpr Mat operator*(T scalar) const noexcept;
        [[nodiscard]] constexpr Mat operator/(T scalar) const noexcept;

        constexpr Mat& operator+=(T scalar) noexcept;
        constexpr Mat& operator-=(T scalar) noexcept;
        constexpr Mat& operator*=(T scalar) noexcept;
        constexpr Mat& operator/=(T scalar) noexcept;

        [[nodiscard]] constexpr Vec<Rows, T> operator*(const Vec<Cols, T>& vec) const noexcept;

        [[nodiscard]] constexpr bool operator==(const Mat&) const noexcept = default;
        [[nodiscard]] constexpr bool operator!=(const Mat&) const noexcept = default;

        constexpr void transpose() noexcept requires (Rows == Cols);
        constexpr void invert() noexcept requires (Rows == Cols);

        [[nodiscard]] constexpr Mat transposed() const noexcept requires (Rows == Cols);
        [[nodiscard]] constexpr Mat inverted() const noexcept requires (Rows == Cols);

        [[nodiscard]] constexpr VecView<Axis::Row> row(std::size_t row) const noexcept;
        [[nodiscard]] constexpr VecView<Axis::Row> row(std::size_t row) noexcept;

        [[nodiscard]] constexpr VecView<Axis::Column> column(std::size_t column) const noexcept;
        [[nodiscard]] constexpr VecView<Axis::Column> column(std::size_t column) noexcept;

        template<class Func> requires (std::invocable<Func&, T&> && std::same_as<std::invoke_result_t<Func&, T&>, void>)
        constexpr void row(std::size_t row, Func&& func) noexcept;

        template<class Func> requires (std::invocable<Func&, T&> && std::same_as<std::invoke_result_t<Func&, T&>, void>)
        constexpr void column(std::size_t column, Func&& func) noexcept;
    private:
        std::array<T, Rows * Cols> m_data{};

        [[nodiscard]] static constexpr bool tryInvert3x3ByCofactors(Mat& matrix) noexcept
            requires (Rows == 3 && FloatingPointNumber<T>);
        [[nodiscard]] static constexpr bool tryInvert4x4ByAdjugate(Mat& matrix) noexcept
            requires (Rows == 4 && FloatingPointNumber<T>);

        [[nodiscard]] static constexpr std::size_t index(std::size_t row, std::size_t col) noexcept;
    };

    template<Number T> using Mat3x3 = Mat<3, 3, T>;
    template<Number T> using Mat4x4 = Mat<4, 4, T>;

    using Mat3x3f = Mat3x3<float>;
    using Mat3x3d = Mat3x3<double>;
    using Mat3x3i = Mat3x3<std::int32_t>;
    using Mat3x3I = Mat3x3<std::int64_t>;
    using Mat3x3u = Mat3x3<std::uint32_t>;
    using Mat3x3U = Mat3x3<std::uint64_t>;

    using Mat4x4f = Mat4x4<float>;
    using Mat4x4d = Mat4x4<double>;
    using Mat4x4i = Mat4x4<std::int32_t>;
    using Mat4x4I = Mat4x4<std::int64_t>;
    using Mat4x4u = Mat4x4<std::uint32_t>;
    using Mat4x4U = Mat4x4<std::uint64_t>;

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O = MatrixOrdering::RowMajor>
    [[nodiscard]] inline constexpr Mat<Rows, Cols, T, O> operator+(T scalar, const Mat<Rows, Cols, T, O>& mat) noexcept
    {
        return mat + scalar;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O = MatrixOrdering::RowMajor>
    [[nodiscard]] inline constexpr Mat<Rows, Cols, T, O> operator-(T scalar, const Mat<Rows, Cols, T, O>& mat) noexcept
    {
        return mat - scalar;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O = MatrixOrdering::RowMajor>
    [[nodiscard]] inline constexpr Mat<Rows, Cols, T, O> operator*(T scalar, const Mat<Rows, Cols, T, O>& mat) noexcept
    {
        return mat * scalar;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O = MatrixOrdering::RowMajor>
    [[nodiscard]] inline constexpr Mat<Rows, Cols, T, O> operator/(T scalar, const Mat<Rows, Cols, T, O>& mat) noexcept
    {
        return mat / scalar;
    }
}

namespace ikk
{
    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>::Mat(T value) noexcept
    {
        std::ranges::for_each(std::views::iota(std::size_t{0}, std::min(Rows, Cols)),
            [this, value](std::size_t index) noexcept
            {
                (*this)[index, index] = value;
            });
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<class ... Args> requires (sizeof...(Args) == Rows * Cols && (Number<std::remove_cvref_t<Args>> && ...) && (std::is_constructible_v<T, Args> && ...))
    constexpr Mat<Rows, Cols, T, O>::Mat(Args&&... args) noexcept
        : m_data{static_cast<T>(std::forward<Args>(args))...}
    {
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<MatrixOrdering U> requires (U != O)
    constexpr Mat<Rows, Cols, T, O>::Mat(const Mat<Rows, Cols, T, U>& other) noexcept
    {
        for (auto [r, c] : std::views::cartesian_product(
            std::views::iota(std::size_t{0}, Rows),
            std::views::iota(std::size_t{0}, Cols)))
            (*this)[r, c] = other[r, c];
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<MatrixOrdering U> requires (U != O)
    constexpr Mat<Rows, Cols, T, O>::Mat(Mat<Rows, Cols, T, U>&& other) noexcept
    {
        for (auto [r, c] : std::views::cartesian_product(
            std::views::iota(std::size_t{0}, Rows),
            std::views::iota(std::size_t{0}, Cols)))
            (*this)[r, c] = other[r, c];
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<MatrixOrdering U> requires (U != O)
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator=(const Mat<Rows, Cols, T, U>& other) noexcept
    {
        for (auto [r, c] : std::views::cartesian_product(
            std::views::iota(std::size_t{0}, Rows),
            std::views::iota(std::size_t{0}, Cols)))
            (*this)[r, c] = other[r, c];
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<MatrixOrdering U> requires (U != O)
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator=(Mat<Rows, Cols, T, U>&& other) noexcept
    {
        for (auto [r, c] : std::views::cartesian_product(
            std::views::iota(std::size_t{0}, Rows),
            std::views::iota(std::size_t{0}, Cols)))
            (*this)[r, c] = other[r, c];
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::Identity() noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> out{};
        std::ranges::for_each(std::views::iota(std::size_t{0}, Rows),
            [&out](std::size_t index) noexcept
            {
                out.m_data[index * (Rows + 1)] = T{1};
            });
        return out;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr const T& Mat<Rows, Cols, T, O>::operator[](std::size_t row, std::size_t column) const noexcept
    {
        return this->m_data[index(row, column)];
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr T& Mat<Rows, Cols, T, O>::operator[](std::size_t row, std::size_t column) noexcept
    {
        return this->m_data[index(row, column)];
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<std::size_t RowIndex, std::size_t ColumnIndex>
    constexpr const T& Mat<Rows, Cols, T, O>::at() const noexcept
    {
        static_assert(RowIndex < Rows && ColumnIndex < Cols, "Index out of bounds");
        return this->m_data[index(RowIndex, ColumnIndex)];
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<std::size_t RowIndex, std::size_t ColumnIndex>
    constexpr T& Mat<Rows, Cols, T, O>::at() noexcept
    {
        static_assert(RowIndex < Rows && ColumnIndex < Cols, "Index out of bounds");
        return this->m_data[index(RowIndex, ColumnIndex)];
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr const std::array<T, Rows * Cols>& Mat<Rows, Cols, T, O>::data() const noexcept
    {
        return this->m_data;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr std::array<T, Rows * Cols>& Mat<Rows, Cols, T, O>::data() noexcept
    {
        return this->m_data;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator+(const Mat& rhs) const noexcept
    {
        Mat<Rows, Cols, T, O> result = *this;
        result += rhs;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator-(const Mat& rhs) const noexcept
    {
        Mat<Rows, Cols, T, O> result = *this;
        result -= rhs;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator*(const Mat& rhs) const noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> result = *this;
        result *= rhs;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator/(const Mat& rhs) const noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> result = *this;
        result /= rhs;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator+=(const Mat& rhs) noexcept
    {
        std::ranges::transform(this->m_data, rhs.m_data, this->m_data.begin(), std::plus<>{});
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator-=(const Mat& rhs) noexcept
    {
        std::ranges::transform(this->m_data, rhs.m_data, this->m_data.begin(), std::minus<>{});
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator*=(const Mat& rhs) noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> lhs = *this;
        for (std::size_t i = 0; i < Rows; ++i)
            for (std::size_t j = 0; j < Cols; ++j)
            {
                T sum{};
                for (std::size_t k = 0; k < Cols; ++k)
                    sum += lhs[i, k] * rhs[k, j];
                (*this)[i, j] = sum;
            }
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator/=(const Mat& rhs) noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> inv = rhs;
        inv.invert();
        (*this) *= inv;
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator+(T scalar) const noexcept
    {
        Mat<Rows, Cols, T, O> result = *this;
        result += scalar;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator-(T scalar) const noexcept
    {
        Mat<Rows, Cols, T, O> result = *this;
        result -= scalar;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator*(T scalar) const noexcept
    {
        Mat<Rows, Cols, T, O> result = *this;
        result *= scalar;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::operator/(T scalar) const noexcept
    {
        Mat<Rows, Cols, T, O> result = *this;
        result /= scalar;
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator+=(T scalar) noexcept
    {
        std::ranges::transform(this->m_data, this->m_data.begin(), std::bind_back(std::plus<>{}, scalar));
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator-=(T scalar) noexcept
    {
        std::ranges::transform(this->m_data, this->m_data.begin(), std::bind_back(std::minus<>{}, scalar));
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator*=(T scalar) noexcept
    {
        std::ranges::transform(this->m_data, this->m_data.begin(), std::bind_back(std::multiplies<>{}, scalar));
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>& Mat<Rows, Cols, T, O>::operator/=(T scalar) noexcept
    {
        std::ranges::transform(this->m_data, this->m_data.begin(), std::bind_back(std::divides<>{}, scalar));
        return *this;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Vec<Rows, T> Mat<Rows, Cols, T, O>::operator*(const Vec<Cols, T>& vec) const noexcept
    {
        Vec<Rows, T> result{};
        for (std::size_t i = 0; i < Rows; ++i)
        {
            T sum{};
            for (std::size_t j = 0; j < Cols; ++j)
                sum += (*this)[i, j] * vec[j];
            result[i] = sum;
        }
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr void Mat<Rows, Cols, T, O>::transpose() noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> tmp = *this;
        std::ranges::for_each(std::views::cartesian_product(
            std::views::iota(std::size_t{0}, Rows),
            std::views::iota(std::size_t{0}, Cols)),
            [this, &tmp](const auto& indices) noexcept
            {
                const auto [row, column] = indices;
                (*this)[row, column] = tmp[column, row];
            });
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr bool Mat<Rows, Cols, T, O>::tryInvert3x3ByCofactors(Mat& matrix) noexcept requires (Rows == 3 && FloatingPointNumber<T>)
    {
        const T m00 = matrix[0, 0], m01 = matrix[0, 1], m02 = matrix[0, 2];
        const T m10 = matrix[1, 0], m11 = matrix[1, 1], m12 = matrix[1, 2];
        const T m20 = matrix[2, 0], m21 = matrix[2, 1], m22 = matrix[2, 2];

        const T cofactor00 = m11 * m22 - m12 * m21;
        const T cofactor01 = m12 * m20 - m10 * m22;
        const T cofactor02 = m10 * m21 - m11 * m20;

        const T determinant = m00 * cofactor00 + m01 * cofactor01 + m02 * cofactor02;
        if (isZero(determinant) == true)
            return false;

        const T inverseDeterminant = T{1} / determinant;
        if (std::isfinite(inverseDeterminant) == false)
            return false;

        matrix[0, 0] = cofactor00 * inverseDeterminant;
        matrix[0, 1] = (m02 * m21 - m01 * m22) * inverseDeterminant;
        matrix[0, 2] = (m01 * m12 - m02 * m11) * inverseDeterminant;
        matrix[1, 0] = cofactor01 * inverseDeterminant;
        matrix[1, 1] = (m00 * m22 - m02 * m20) * inverseDeterminant;
        matrix[1, 2] = (m02 * m10 - m00 * m12) * inverseDeterminant;
        matrix[2, 0] = cofactor02 * inverseDeterminant;
        matrix[2, 1] = (m01 * m20 - m00 * m21) * inverseDeterminant;
        matrix[2, 2] = (m00 * m11 - m01 * m10) * inverseDeterminant;
        return true;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr bool Mat<Rows, Cols, T, O>::tryInvert4x4ByAdjugate(Mat& matrix) noexcept requires (Rows == 4 && FloatingPointNumber<T>)
    {
        std::array<T, 16> elements;
        std::array<T, 16> adjugate;
        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                elements[column * 4 + row] = matrix[row, column];

        adjugate[0] =
            elements[5] * elements[10] * elements[15] - elements[5] * elements[11] * elements[14]
            - elements[9] * elements[6] * elements[15] + elements[9] * elements[7] * elements[14]
            + elements[13] * elements[6] * elements[11] - elements[13] * elements[7] * elements[10];
        adjugate[4] =
            -elements[4] * elements[10] * elements[15] + elements[4] * elements[11] * elements[14]
            + elements[8] * elements[6] * elements[15] - elements[8] * elements[7] * elements[14]
            - elements[12] * elements[6] * elements[11] + elements[12] * elements[7] * elements[10];
        adjugate[8] =
            elements[4] * elements[9] * elements[15] - elements[4] * elements[11] * elements[13]
            - elements[8] * elements[5] * elements[15] + elements[8] * elements[7] * elements[13]
            + elements[12] * elements[5] * elements[11] - elements[12] * elements[7] * elements[9];
        adjugate[12] =
            -elements[4] * elements[9] * elements[14] + elements[4] * elements[10] * elements[13]
            + elements[8] * elements[5] * elements[14] - elements[8] * elements[6] * elements[13]
            - elements[12] * elements[5] * elements[10] + elements[12] * elements[6] * elements[9];
        adjugate[1] =
            -elements[1] * elements[10] * elements[15] + elements[1] * elements[11] * elements[14]
            + elements[9] * elements[2] * elements[15] - elements[9] * elements[3] * elements[14]
            - elements[13] * elements[2] * elements[11] + elements[13] * elements[3] * elements[10];
        adjugate[5] =
            elements[0] * elements[10] * elements[15] - elements[0] * elements[11] * elements[14]
            - elements[8] * elements[2] * elements[15] + elements[8] * elements[3] * elements[14]
            + elements[12] * elements[2] * elements[11] - elements[12] * elements[3] * elements[10];
        adjugate[9] =
            -elements[0] * elements[9] * elements[15] + elements[0] * elements[11] * elements[13]
            + elements[8] * elements[1] * elements[15] - elements[8] * elements[3] * elements[13]
            - elements[12] * elements[1] * elements[11] + elements[12] * elements[3] * elements[9];
        adjugate[13] =
            elements[0] * elements[9] * elements[14] - elements[0] * elements[10] * elements[13]
            - elements[8] * elements[1] * elements[14] + elements[8] * elements[2] * elements[13]
            + elements[12] * elements[1] * elements[10] - elements[12] * elements[2] * elements[9];
        adjugate[2] =
            elements[1] * elements[6] * elements[15] - elements[1] * elements[7] * elements[14]
            - elements[5] * elements[2] * elements[15] + elements[5] * elements[3] * elements[14]
            + elements[13] * elements[2] * elements[7] - elements[13] * elements[3] * elements[6];
        adjugate[6] =
            -elements[0] * elements[6] * elements[15] + elements[0] * elements[7] * elements[14]
            + elements[4] * elements[2] * elements[15] - elements[4] * elements[3] * elements[14]
            - elements[12] * elements[2] * elements[7] + elements[12] * elements[3] * elements[6];
        adjugate[10] =
            elements[0] * elements[5] * elements[15] - elements[0] * elements[7] * elements[13]
            - elements[4] * elements[1] * elements[15] + elements[4] * elements[3] * elements[13]
            + elements[12] * elements[1] * elements[7] - elements[12] * elements[3] * elements[5];
        adjugate[14] =
            -elements[0] * elements[5] * elements[14] + elements[0] * elements[6] * elements[13]
            + elements[4] * elements[1] * elements[14] - elements[4] * elements[2] * elements[13]
            - elements[12] * elements[1] * elements[6] + elements[12] * elements[2] * elements[5];
        adjugate[3] =
            -elements[1] * elements[6] * elements[11] + elements[1] * elements[7] * elements[10]
            + elements[5] * elements[2] * elements[11] - elements[5] * elements[3] * elements[10]
            - elements[9] * elements[2] * elements[7] + elements[9] * elements[3] * elements[6];
        adjugate[7] =
            elements[0] * elements[6] * elements[11] - elements[0] * elements[7] * elements[10]
            - elements[4] * elements[2] * elements[11] + elements[4] * elements[3] * elements[10]
            + elements[8] * elements[2] * elements[7] - elements[8] * elements[3] * elements[6];
        adjugate[11] =
            -elements[0] * elements[5] * elements[11] + elements[0] * elements[7] * elements[9]
            + elements[4] * elements[1] * elements[11] - elements[4] * elements[3] * elements[9]
            - elements[8] * elements[1] * elements[7] + elements[8] * elements[3] * elements[5];
        adjugate[15] =
            elements[0] * elements[5] * elements[10] - elements[0] * elements[6] * elements[9]
            - elements[4] * elements[1] * elements[10] + elements[4] * elements[2] * elements[9]
            + elements[8] * elements[1] * elements[6] - elements[8] * elements[2] * elements[5];

        const T determinant = elements[0] * adjugate[0] + elements[1] * adjugate[4]
            + elements[2] * adjugate[8] + elements[3] * adjugate[12];
        if (isZero(determinant) == true)
            return false;

        const T inverseDeterminant = T{1} / determinant;
        if (std::isfinite(inverseDeterminant) == false)
            return false;

        for (std::size_t column = 0; column < 4; ++column)
            for (std::size_t row = 0; row < 4; ++row)
                matrix[row, column] = adjugate[column * 4 + row] * inverseDeterminant;
        return true;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr void Mat<Rows, Cols, T, O>::invert() noexcept requires (Rows == Cols)
    {
        if constexpr (Rows == 3 && FloatingPointNumber<T> == true)
        {
            if (tryInvert3x3ByCofactors(*this) == true)
                return;
        }

        if constexpr (Rows == 4 && FloatingPointNumber<T> == true)
        {
            if (tryInvert4x4ByAdjugate(*this) == true)
                return;
        }

        Mat<Rows, Cols, T, O> b = Mat<Rows, Cols, T, O>::Identity();

        for (std::size_t i = 0; i < Rows; ++i)
        {
            T pivot = (*this)[i, i];
            if (isZero(pivot) == true)
            {
                std::size_t swapRow = i + 1;
                for (std::size_t j = i + 1; j < Rows; ++j)
                {
                    if (isZero((*this)[j, i]) == false)
                    {
                        swapRow = j;
                        break;
                    }
                }

                assert(swapRow < Rows);
                if ((swapRow < Rows) == true)
                {
                    for (std::size_t k = 0; k < Rows; ++k)
                    {
                        std::swap((*this)[i, k], (*this)[swapRow, k]);
                        std::swap(b[i, k], b[swapRow, k]);
                    }
                    pivot = (*this)[i, i];
                }
            }

            if constexpr (FloatingPointNumber<T>)
            {
                const T inversePivot = T{1} / pivot;
                (*this)[i, i] /= pivot;
                if (std::isfinite(inversePivot) == true)
                {
                    for (std::size_t k = i + 1; k < Rows; ++k)
                        (*this)[i, k] = (*this)[i, k] * inversePivot;
                    for (std::size_t k = 0; k < Rows; ++k)
                        b[i, k] = b[i, k] * inversePivot;
                }
                else
                {
                    for (std::size_t k = i + 1; k < Rows; ++k)
                        (*this)[i, k] /= pivot;
                    for (std::size_t k = 0; k < Rows; ++k)
                        b[i, k] /= pivot;
                }
            }
            else
            {
                (*this)[i, i] /= pivot;
                for (std::size_t k = i + 1; k < Rows; ++k)
                    (*this)[i, k] /= pivot;
                for (std::size_t k = 0; k < Rows; ++k)
                    b[i, k] /= pivot;
            }

            if constexpr (O == MatrixOrdering::ColumnMajor)
            {
                for (std::size_t k = i + 1; k < Rows; ++k)
                {
                    const T pivotValue = (*this)[i, k];
                    for (std::size_t j = 0; j < i; ++j)
                        (*this)[j, k] -= (*this)[j, i] * pivotValue;
                    for (std::size_t j = i + 1; j < Rows; ++j)
                        (*this)[j, k] -= (*this)[j, i] * pivotValue;
                }

                for (std::size_t k = 0; k < Rows; ++k)
                {
                    const T pivotValue = b[i, k];
                    for (std::size_t j = 0; j < i; ++j)
                        b[j, k] -= (*this)[j, i] * pivotValue;
                    for (std::size_t j = i + 1; j < Rows; ++j)
                        b[j, k] -= (*this)[j, i] * pivotValue;
                }

                for (std::size_t j = 0; j < i; ++j)
                    (*this)[j, i] = T{0};
                for (std::size_t j = i + 1; j < Rows; ++j)
                    (*this)[j, i] = T{0};
            }
            else
            {
                for (std::size_t j = 0; j < Rows; ++j)
                {
                    if (j == i)
                        continue;

                    const T factor = (*this)[j, i];
                    (*this)[j, i] = T{0};
                    for (std::size_t k = i + 1; k < Rows; ++k)
                        (*this)[j, k] -= factor * (*this)[i, k];
                    for (std::size_t k = 0; k < Rows; ++k)
                        b[j, k] -= factor * b[i, k];
                }
            }
        }

        *this = std::move(b);
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::transposed() const noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> result{*this};
        result.transpose();
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O> Mat<Rows, Cols, T, O>::inverted() const noexcept requires (Rows == Cols)
    {
        Mat<Rows, Cols, T, O> result{*this};
        result.invert();
        return result;
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>::template VecView<Mat<Rows, Cols, T, O>::Axis::Row> Mat<Rows, Cols, T, O>::row(std::size_t row) const noexcept
    {
        assert(row < Rows);
        return VecView<Axis::Row>{ *this, row };
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>::template VecView<Mat<Rows, Cols, T, O>::Axis::Row> Mat<Rows, Cols, T, O>::row(std::size_t row) noexcept
    {
        assert(row < Rows);
        return VecView<Axis::Row>{ *this, row };
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>::template VecView<Mat<Rows, Cols, T, O>::Axis::Column> Mat<Rows, Cols, T, O>::column(std::size_t column) const noexcept
    {
        assert(column < Cols);
        return VecView<Axis::Column>{ *this, column };
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr Mat<Rows, Cols, T, O>::template VecView<Mat<Rows, Cols, T, O>::Axis::Column> Mat<Rows, Cols, T, O>::column(std::size_t column) noexcept
    {
        assert(column < Cols);
        return VecView<Axis::Column>{ *this, column };
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<class Func> requires (std::invocable<Func&, T&> && std::same_as<std::invoke_result_t<Func&, T&>, void>)
    constexpr void Mat<Rows, Cols, T, O>::row(std::size_t row, Func&& func) noexcept
    {
        for (T& data : this->row(row))
            std::invoke(std::forward<Func>(func), data);
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    template<class Func> requires (std::invocable<Func&, T&> && std::same_as<std::invoke_result_t<Func&, T&>, void>)
    constexpr void Mat<Rows, Cols, T, O>::column(std::size_t column, Func&& func) noexcept
    {
        for (T& data : this->column(column))
            std::invoke(std::forward<Func>(func), data);
    }

    template<std::size_t Rows, std::size_t Cols, Number T, MatrixOrdering O>
    constexpr std::size_t Mat<Rows, Cols, T, O>::index(std::size_t row, std::size_t col) noexcept
    {
        assert(row < Rows && col < Cols);
        if constexpr (O == MatrixOrdering::RowMajor)
            return (row * Cols) + col;
        else
            return (col * Rows) + row;
    }
}
