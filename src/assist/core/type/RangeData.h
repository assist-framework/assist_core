#pragma once

#include <assist/core/type/fixed_array.h>

namespace assist::core {

	template <int C, class T>
	class TRange {
	public:
		typedef fixed_array<T, C> Value;

        TRange(const Value & val = Value(), T max = 255, T min = 0, T /*interval*/ = 1)
				: m_max(max), m_min(min), m_val(val) {
			for (unsigned i=0;i<C;i++) setVal(i,val[i]);
		}

		friend std::istream& operator>>(std::istream& in, TRange& t) {
			for (unsigned i=0;i<C;i++) in >> t.m_val[i];
			return in;
		}

		/// Write to an output stream
		friend std::ostream& operator<<(std::ostream& out, const TRange& t) {
			for (unsigned i=0;i<C;i++) out << t.m_val[i] << " ";
			return out;
		}

		T operator[](int i) const {
			return m_val[i];
		}

		void setVal(int i, T v) {
			if (v < m_min) v = m_min;
			else if (v > m_max) v = m_max;
			m_val[i] = v;
		}

		void setMin( T v) {
			m_min = v;
			for(unsigned i=0; i<C; ++i)
			{
				if(m_val[i]<m_min) m_val[i] = m_min;
			}
		}

		void setMax( T v) {
			m_max = v;
			for(unsigned i=0; i<C; ++i)
			{
				if(m_val[i]>m_max) m_val[i] = m_max;
			}
		}

		T min() const { return m_min; }

		T max() const { return m_max; }

	protected:
		T m_max, m_min;
		Value m_val;
	};

	template <class T>
	class TRange<1,T> {
	public:
        TRange(T val = 0, T max = 255, T min = 0, int /*interval*/ = 1) : m_max(max), m_min(min), m_val(val) {}

		void setVal(T v) {
			if (v < m_min)
				v = m_min;
			else if (v > m_max)
				v = m_max;

			m_val = v;
		}

		T getValue() const { return m_val; }

		operator T() const { return getValue(); }

		T operator=(T v) {
			setVal(v);
			return m_val;
		}

		T operator=(unsigned v) {
			setVal(v);
			return m_val;
		}

		T min() const { return m_min; }

		T max() const { return m_max; }

		void setMin( T v) {
			m_min = v;
			if(m_val<m_min) m_val = m_min;
		}

		void setMax( T v) {
			m_max = v;
			if(m_val>m_max) m_val = m_max;
		}

		friend std::istream& operator>>(std::istream& in, TRange<1,T>& t) {
			in >> t.m_val;
			return in;
		}

		/// Write to an output stream
		friend std::ostream& operator<<(std::ostream& out, const TRange<1,T>& t) {
			out << t.m_val;
			return out;
		}

		T operator[](int /*i*/) const { return m_val; }

		void setVal(int /*i*/, T v) {
			if (v < m_min)
				v = m_min;
			else if (v > m_max)
				v = m_max;

			m_val = v;
		}

	protected:
		mutable T m_max, m_min;
		T m_val;
	};

	typedef TRange<1,float> Range;
	typedef TRange<1,float> Range1;
	typedef TRange<1,int> intRange1;
	typedef TRange<2,float> Range2;
	typedef TRange<2,int> intRange2;
	typedef TRange<3,float> Range3;

}
