export module dark.containers;

import std;
import <algorithm>;
import <immintrin.h>;
import <malloc.h>;
import <intrin.h>;
import <stdexcept>;

export namespace dark::containers {

    template<typename T>
    class vector {

    public:
        using value_type = T;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference = value_type&;
        using const_reference = value_type const&;
        using pointer = value_type*;
        using const_pointer = value_type const*;
        using iterator = pointer;
        using const_iterator = const_pointer;

    private:
        pointer _data = nullptr;
        size_type _size = 0;
        size_type _cap = 0;

        static constexpr size_type growth_factor = 2;
		static constexpr size_type avx_alignment = 32;

        [[nodiscard]] __forceinline static pointer allocate(const size_type n) {
            if (n == 0) return nullptr;
			const size_type align = std::max(alignof(T), avx_alignment);
			pointer p = static_cast<pointer>(_aligned_malloc(n * sizeof(T), align));
			if (!p) throw std::bad_alloc{};
            return p;
        }

        __forceinline static void deallocate(const pointer p) noexcept {
			if (p) _aligned_free(p);
        }

        template<typename... Args>
        __forceinline void construct_at(pointer p, Args&&... args) {
            std::construct_at(p, std::forward<Args>(args)...);
        }

        __forceinline void destroy_at(pointer p) noexcept {
            std::destroy_at(p);
        }

		[[nodiscard]] static bool is_avx2_supported() noexcept {

			static bool checked = false;
			static bool supported = false;

			if (checked) return supported;

			int cpuInfo[4];
			__cpuidex(cpuInfo, 7, 0);
			supported = (cpuInfo[1] & (1 << 5)) != 0;
			checked = true;

			return supported;

		}

		void bulk_copy(pointer dst, const_pointer src, size_type bytes) noexcept {

			if (bytes == 0) return;

			const bool is_aligned = (reinterpret_cast<std::uintptr_t>(dst) % avx_alignment == 0) &&
				(reinterpret_cast<std::uintptr_t>(src) % avx_alignment == 0);

			if (is_avx2_supported()) {

				const size_type step = 32;
				auto dst_bytes = std::bit_cast<std::byte*>(dst);
				auto src_bytes = std::bit_cast<const std::byte*>(src);

				size_type i = 0;

				[[msvc::flatten]]
				for (; i + step <= bytes; i += step) {

					__m256i chunk = is_aligned ? _mm256_load_si256(reinterpret_cast<const __m256i*>(src_bytes + i))
						: _mm256_loadu_si256(reinterpret_cast<const __m256i*>(src_bytes + i));

					if (is_aligned) {
						_mm256_store_si256(reinterpret_cast<__m256i*>(dst_bytes + i), chunk);
					}
					else {
						_mm256_storeu_si256(reinterpret_cast<__m256i*>(dst_bytes + i), chunk);
					}

				}

			if (i < bytes) std::memcpy(dst_bytes + i, src_bytes + i, bytes - i);

			} else {
				std::memcpy(dst, src, bytes);
			}
		}

		void grow(const size_type min_cap) {

			size_type new_cap = _cap ? _cap * growth_factor : 8;
			if (new_cap < min_cap) new_cap = min_cap;
			pointer new_data = allocate(new_cap);

			try {
				if constexpr (std::is_trivially_copyable_v<T>) {
					bulk_copy(new_data, _data, _size * sizeof(T));
				}
				else {
					std::uninitialized_copy_n(_data, _size, new_data);
				}
			}
			catch (...) {
				if constexpr (!std::is_trivially_destructible_v<T>) {
					std::destroy_n(new_data, _size);
				}
				deallocate(new_data);
				throw;
			}

			if constexpr (!std::is_trivially_destructible_v<T>) {
				std::destroy_n(_data, _size);
			}

			deallocate(_data);
			_data = new_data;
			_cap = new_cap;

		}

    public:
        /// <summary>
        /// Default constructor. Constructs an empty vector with no elements.
        /// </summary>
        vector() noexcept = default;

        /// <summary>
        /// Constructs a vector with <paramref name="n"/> elements,
        /// each initialized to <paramref name="value"/>.
        /// </summary>
        /// <param name="n">Number of elements.</param>
        /// <param name="value">Value to initialize each element to.</param>
        explicit vector(const size_type n, const T& value = T{}) : _data(allocate(n)), _size(n), _cap(n) {

			std::uninitialized_fill_n(_data, n, value);

        }

		/// <summary>
		/// Constructs from initializer list.
		/// </summary>
		/// <param name="il">Initializer list to copy from.</param>
		vector(std::initializer_list<T> il) : vector(il.size()) {

			std::uninitialized_copy(il.begin(), il.end(), _data);

		}

        /// <summary>
        /// Clears the contents of the vector, deallocating the data pointer, and sets values to NULL/nullptr.
        /// </summary>
        ~vector() noexcept {

            clear();
            deallocate(_data);
            _data = nullptr;
            _size = _cap = 0;

        }

		/// <summary>
		/// Copy constructor.
		/// </summary>
		/// <param name="other">Vector to copy from.</param>
		vector(const vector& other) : _data(allocate(other._size)), _size(other._size), _cap(other._size) {

			if constexpr (std::is_trivially_copyable_v<T>) {
				bulk_copy(_data, other._data, _size * sizeof(T));
			}
			else {
				std::uninitialized_copy_n(other._data, _size, _data);
			}

		}

        /// <summary>
        /// Steal the fucking memory, bro!
        /// </summary>
        /// <param name="other">Rvalue reference to other vector.</param>
        vector(vector&& other) noexcept
            : _data(std::exchange(other._data, nullptr)),
            _size(std::exchange(other._size, 0)),
            _cap(std::exchange(other._cap, 0)) {
        }

        /// <summary>
        /// 
        /// </summary>
        /// <param name="rhs"></param>
        /// <returns></returns>
        vector& operator=(const vector& rhs) {
            if (this != &rhs) {
                vector tmp(rhs);
                swap(tmp);
            }
            return *this;
        }

        vector& operator=(vector&& rhs) noexcept {

            if (this != &rhs) {

                clear();
                deallocate(_data);

                _data = std::exchange(rhs._data, nullptr);
                _size = std::exchange(rhs._size, 0);
                _cap = std::exchange(rhs._cap, 0);

            }

            return *this;

        }

		/// <summary>
		/// Assignment from initializer list.
		/// </summary>
		/// <param name="il">Initializer list to assign from.</param>
		/// <returns>*this</returns>
		vector& operator=(std::initializer_list<T> il) {

			clear();
			reserve(il.size());
			std::uninitialized_copy(il.begin(), il.end(), _data);
			_size = il.size();

			return *this;

		}

        // Capacity.
		[[nodiscard]] constexpr __forceinline size_type size() const noexcept { return _size; }
		[[nodiscard]] constexpr __forceinline size_type capacity() const noexcept { return _cap; }
		[[nodiscard]] constexpr __forceinline bool empty() const noexcept { return _size == 0; }

        void reserve(size_type new_cap) {
            if (new_cap > _cap) grow(new_cap);
        }

        void shrink_to_fit() {

			if (_size == _cap) return;
			pointer new_data = allocate(_size);

			if constexpr (std::is_trivially_copyable_v<T>) {
				bulk_copy(new_data, _data, _size * sizeof(T));
			} else {
				std::uninitialized_move_n(_data, _size, new_data);
			}

			if constexpr (!std::is_trivially_destructible_v<T>) {
				std::destroy_n(_data, _size);
			}

			deallocate(_data);
			_data = new_data;
			_cap = _size;

        }

		/// <summary>
		/// Resizes the vector to new size, filling with value if larger.
		/// </summary>
		/// <param name="n">New size.</param>
		/// <param name="value">Value to fill with if expanding.</param>
		void resize(const size_type n, const T& value = T{}) {

			if (n < _size) {

				if constexpr (!std::is_trivially_destructible_v<T>) {
					std::destroy_n(_data + n, _size - n);
				}

				_size = n;

			} else if (n > _size) {

				reserve(n);
				std::uninitialized_fill_n(_data + _size, n - _size, value);
				_size = n;

			}

		}

        // Element access.
		[[nodiscard]] constexpr __forceinline reference operator[](const size_type i) noexcept { return _data[i]; }
		[[nodiscard]] constexpr __forceinline const_reference operator[](const size_type i) const noexcept { return _data[i]; }

        [[nodiscard]] reference at(size_type i) {
            if (i >= _size) throw std::out_of_range("vector::at");
            return _data[i];
        }

        [[nodiscard]] const_reference at(size_type i) const {
            if (i >= _size) throw std::out_of_range("vector::at");
            return _data[i];
        }

        [[nodiscard]] constexpr __forceinline pointer data() noexcept { return _data; }
        [[nodiscard]] constexpr __forceinline const_pointer data() const noexcept { return _data; }

		/// <summary>
		/// Returns a reference to the first element.
		/// </summary>
		/// <returns>Reference to the first element.</returns>
		[[nodiscard]] constexpr __forceinline reference front() noexcept { return _data[0]; }

		/// <summary>
		/// Returns a const reference to the first element.
		/// </summary>
		/// <returns>Const reference to the first element.</returns>
		[[nodiscard]] constexpr __forceinline const_reference front() const noexcept { return _data[0]; }

		/// <summary>
		/// Returns a reference to the last element.
		/// </summary>
		/// <returns>Reference to the last element.</returns>
		[[nodiscard]] constexpr __forceinline reference back() noexcept { return _data[_size - 1]; }

		/// <summary>
		/// Returns a const reference to the last element.
		/// </summary>
		/// <returns>Const reference to the last element.</returns>
		[[nodiscard]] constexpr __forceinline const_reference back() const noexcept { return _data[_size - 1]; }

        // Modifiers.
        template<typename... Args>
        reference emplace_back(Args&&... args) {
            if (_size == _cap) grow(_cap ? _cap * growth_factor : 8);
            construct_at(_data + _size, std::forward<Args>(args)...);
            return _data[_size++];
        }

		/// <summary>
		/// Pushes a copy of the value at the end.
		/// </summary>
		/// <param name="v">Value to push.</param>
		/// <returns>Reference to the pushed element.</returns>
		reference push_back(const_reference v) { return emplace_back(v); }

		/// <summary>
		/// Pushes a moved value at the end.
		/// </summary>
		/// <param name="v">Value to move.</param>
		/// <returns>Reference to the pushed element.</returns>
		reference push_back(T&& v) { return emplace_back(std::move(v)); }

		/// <summary>
		/// Removes the last element.
		/// </summary>
		void pop_back() noexcept {

			if (_size > 0) {
				--_size;
				destroy_at(_data + _size);
			}

		}

		/// <summary>
		/// Clears all elements without deallocating.
		/// </summary>
        void clear() noexcept {
            for (size_type i = 0; i < _size; ++i) destroy_at(_data + i);
            _size = 0;
        }

		/// <summary>
		/// Swaps contents with another vector.
		/// </summary>
		/// <param name="other">Vector to swap with.</param>
        void swap(vector& other) noexcept {
            swap(_data, other._data);
            swap(_size, other._size);
            swap(_cap, other._cap);
        }

        // Iterators.
		[[nodiscard]] constexpr __forceinline iterator begin() noexcept { return _data; }
		[[nodiscard]] constexpr __forceinline iterator end() noexcept { return _data + _size; }
		[[nodiscard]] constexpr __forceinline const_iterator begin() const noexcept { return _data; }
		[[nodiscard]] constexpr __forceinline const_iterator end() const noexcept { return _data + _size; }

    };

};