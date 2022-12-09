#include "mat.h"
#include <limits>

namespace mage::math {

    void from_value_t(mat3& out, const data::value_t& dv, data::serializer&) {
        auto& coll = dv.as_subnode<data::collection_node>();
        if (coll.data.size() != 9) throw data::format_error("mat3 length != 9");
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 3; ++col)
                out.data[row][col] = coll.data[row*3+col].as_number<double>();
    }

    data::value_t to_value_t(const mat3 &v, data::serializer &) {
        auto res = data::collection_node();
        res.data.resize(9);
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 3; ++col)
                res.data[row*3+col] = v.data[row][col];
        return res;
    }
}
