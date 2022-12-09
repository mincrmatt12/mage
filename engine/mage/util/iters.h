#pragma once

namespace mage::util {
	template<typename Iter>
	struct subrange {
		auto begin() { return _begin; }
		auto end() { return _end; }

		bool empty() const {
			return _begin == _end;
		}

		operator bool() const {
			return !empty();
		}

		subrange(Iter b, Iter e) : _begin(b), _end(e) {}
	private:
		Iter _begin, _end;
	};
}
